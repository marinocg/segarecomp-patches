/* Aladdin (Genesis, USA): widescreen for ONE exact image, ONE native ABI 2 exact-frame provider (strict C11), together with the injected hooks of src/streaming.asm and the typed edits of
 * edits/aladdin.edits.
 *
 * The picture stays the game's native 320 pixels. The injected hooks make the game stream its level map into the WHOLE 512-pixel plane instead of its own 368-pixel window, so the VDP plane holds the real
 * level beside the picture; the sprite-window edit makes the game's sprite builder also emit the object pieces beside it. This provider:
 * (1) declares the current level while one is in play, (2) marks every produced row of both planes as answered by the VDP's own name-table words beside the picture, (3) keeps the view inside the level:
 * the view's world window is the picture's window widened by the margin on each side and clamped to the level's horizontal extent, and the picture is placed inside it (product ADR 0315), so the view never
 * shows a column beyond the level's ends (the streamed 32-column window is clamped to the same extent),
 * (4) draws the game's own HUD at the corners of the WHOLE screen: the hud_hide hook moves the HUD's sprite pieces below the visible lines, and this provider finds them in the frame's sprite table, decodes the
 * same tiles with the frame's own palette and draws them as four RGBA layers anchored to the presentation's corners (at 4:3 exactly where the game draws them), and
 * (5) replaces the game's plain pause with a pause menu drawn over the paused picture (the game's pause itself still runs: the menu is shown while the game's own pause flag is set and closes by sending the game
 * its own Start press). Options: HUD layout (WIDE: screen corners, CLASSIC: the original positions, OFF), apple turbo (A held is delivered as A pressed every other frame), refill health.
 *
 * A level is in play while the game's per-frame plane-streaming dispatcher runs (a `before` function hook on it observes only; it is called from the level loop and the level's scroll-in, never from the title,
 * story, transition or level-complete screens). The play state is latched while the screen's palette set stays the same, so a paused level (the loop stops, the picture does not) keeps its view.
 * Work-RAM facts of this one image: the long at 0xFF7DF2 points at the running screen's palette set; the byte at 0xFF7E26 is the level code; the word at 0xFF7DF6 is the camera x (the picture's left column is
 * world x camera + 16); the word at 0xFF7DB6 is the level's width in 16-pixel blocks; the byte at 0xFFF158 is non-zero while the game's pause routine runs, and that routine keeps the undimmed palette at
 * 0xFF8800 (64 words); the byte at 0xFFEFFA is the health (8 when a level starts). The only guest write is the health byte, and only when the player chooses REFILL HEALTH in the menu. */
#include <segarecomp_mod_genesis.h>

#define RAM_BASE 0x7DB0U      /* 0xFF7DB0 .. 0xFF7E2F */
#define RAM_LEN 0x80U
#define WIDTH_BLOCKS 0x7DB6U
#define PALETTE_SET 0x7DF2U
#define CAM_X 0x7DF6U
#define LEVEL 0x7E26U
#define PAUSE_FLAG 0xF158U
#define SAVED_PALETTE 0x8800U
#define HEALTH 0xEFFAU
#define HEALTH_FULL 8U
#define LEVEL_CODES 13U
#define FRAME_ROWS 224U
#define PICTURE_W 320
#define PICTURE_H 224

#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define BTN_START 0x80U

#define HUD_WIDE 0U
#define HUD_CLASSIC 1U
#define HUD_OFF 2U
#define MENU_ITEMS 4U
#define PENDING_FRAMES 8U   /* a Start press opens the menu only if the game's pause flag is set within this many frames */
#define RESUME_FRAMES 12U   /* after the menu sends Start, a pause flag still set this many frames later reopens the menu */

/* Scene ids follow the game's own level order (its level script plays the codes 1, 3, 0, 4, 5, 7, 8, 9, 10, 12, 11); codes 2 and 6 are never played and declare nothing. */
static const uint8_t stage_of_code[LEVEL_CODES] = {3U, 1U, 0U, 2U, 4U, 5U, 0U, 6U, 7U, 8U, 9U, 11U, 10U};
static const char *const scene_name[11] = {"stage-01", "stage-02", "stage-03", "stage-04", "stage-05", "stage-06", "stage-07", "stage-08", "stage-09", "stage-10", "stage-11"};

static uint32_t scene_idx;  /* 0 = nothing declared this frame, else the stage number (1..11) */
static int32_t cam_x;       /* the camera x at the latest frame end */
static int32_t level_w;     /* the level width in pixels at the latest frame end */
static uint32_t dispatched;  /* the streaming dispatcher ran since the latest frame end */
static uint32_t play_palette = 0xFFFFFFFFUL;   /* the palette set latched while the level is in play (all ones: no level) */

/* The mod state (saved with save states, rewind and replay; reset with the game). */
typedef struct AladdinModState {
  uint32_t hud;          /* HUD_WIDE, HUD_CLASSIC, HUD_OFF */
  uint32_t turbo;        /* 0/1 */
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;       /* 0..MENU_ITEMS-1 */
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons held when the menu closed: kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in a level waits for the game's pause flag */
  uint32_t fire;         /* 1: refill the health at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
} AladdinModState;
#define STATE_WORDS 10U
static AladdinModState st;

static void state_reset(void) {
  st.hud = HUD_WIDE; st.turbo = 0U; st.menu = 0U; st.cursor = 0U; st.prev = 0U; st.suppress = 0U; st.pending = 0U; st.fire = 0U; st.refilled = 0U; st.resume_wait = 0U;
}

static int rd(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static uint32_t paused(const SegaModHost *h) { uint32_t v = 0U; return rd(h, PAUSE_FLAG, 1U, &v) == 0 && v != 0U ? 1U : 0U; }

static uint32_t classify(const SegaModHost *h) {
  uint32_t palette = 0U, level = 0U, cam = 0U, width = 0U;
  const uint32_t ran = dispatched;
  dispatched = 0U;
  if (rd(h, PALETTE_SET, 4U, &palette) || rd(h, LEVEL, 1U, &level) || rd(h, CAM_X, 2U, &cam) || rd(h, WIDTH_BLOCKS, 2U, &width)) { play_palette = 0xFFFFFFFFUL; return 0U; }
  if (ran != 0U) play_palette = palette;
  else if (palette != play_palette) play_palette = 0xFFFFFFFFUL;
  if (play_palette == 0xFFFFFFFFUL || level >= LEVEL_CODES || width == 0U || width > 0x400U) return 0U;
  cam_x = (int32_t)(int16_t)cam;
  if (stage_of_code[level] == 0U) return 0U;
  level_w = (int32_t)width * 16;
  return stage_of_code[level];
}

/* The world x of the picture's left column. The camera word says camera + 16, but in some levels the streamed plane is scrolled a few pixels beyond it (a stable offset of 5 to 17 pixels was
 * measured in one level): the frame's own horizontal scroll of the streamed plane (0xFFF165 non-zero: plane B) is what the picture shows, so an offset of at most 32 pixels is taken from it. */
static int32_t picture_left(const SegaGenesisFeatures *f) {
  const SegaGenesisFrameView *v = f->frame;
  int32_t hs = 0, cam, d;
  if (v == NULL || f->vdp == NULL || f->vdp->read_hscroll == NULL || v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count <= 100U) return cam_x + 16;
  if (f->vdp->read_hscroll(v->vram, v->lines[100].registers, v->work_ram[0xF165] != 0U ? 1U : 0U, 100U, &hs) != 0) return cam_x + 16;
  cam = (int32_t)(int16_t)(uint16_t)(((uint32_t)v->work_ram[CAM_X] << 8) | v->work_ram[CAM_X + 1U]);
  d = ((-hs - (cam + 16)) % 512 + 512 + 256) % 512 - 256;
  return d >= -32 && d <= 32 ? cam + 16 + d : cam_x + 16;
}

/* The placement, a pure function of the frame (replay, rewind and load see the same value for the same state): the view's left world x is the centred one clamped to [0, width - view]. */
static uint32_t placement_left(int32_t margin, int32_t pic_left) {
  const int32_t view_w = PICTURE_W + 2 * margin;
  int32_t view_left = pic_left - margin, left;
  if (level_w <= view_w) return (uint32_t)margin;   /* a level narrower than the view: centred */
  if (view_left > level_w - view_w) view_left = level_w - view_w;
  if (view_left < 0) view_left = 0;
  left = pic_left - view_left;
  if (left < 0) left = 0;
  if (left > 2 * margin) left = 2 * margin;
  return (uint32_t)left;
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

static uint32_t menu_input(uint32_t pad, uint32_t edge) {
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) != 0U) {
    const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U;
    if (st.cursor == 0U) { if (confirm != 0U) return menu_resume(pad); }
    else if (st.cursor == 1U) st.hud = (edge & BTN_LEFT) != 0U ? (st.hud + 2U) % 3U : (st.hud + 1U) % 3U;
    else if (st.cursor == 2U) st.turbo ^= 1U;
    else if (confirm != 0U) st.fire = 1U;
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  if (st.menu != 0U) { (void)h->input_set(1U, menu_input(pad, edge)); return; }
  out = pad;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if (st.turbo != 0U && scene_idx != 0U && (out & BTN_A) != 0U && (h->frame & 1U) != 0U) out &= ~BTN_A;   /* apple turbo: A released on every odd guest frame while held */
  if ((edge & BTN_START) != 0U && scene_idx != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

static void post_input(const SegaModHost *h) {
  uint32_t hp = 0U;
  if (st.fire == 0U) return;
  st.fire = 0U;
  if (rd(h, HEALTH, 1U, &hp) != 0 || hp == 0U || hp > HEALTH_FULL) return;   /* never revives, never lowers */
  if (hp == HEALTH_FULL || h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, HEALTH, 1U, HEALTH_FULL) == 0) st.refilled = 1U;
}

static void frame_end(const SegaModHost *h) {
  const uint32_t p = (scene_idx = classify(h), paused(h));
  if (st.menu != 0U) { if (p == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (p != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (p == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ the HUD */
/* The HUD's pieces are found in the frame's own sprite table (palette line 3, patterns 0x680..0x7FF, y moved by hud_hide) and grouped by the screen quarter they belong to. Each group is drawn into a fixed
 * rectangle of the picture (all of its pieces fit) and that rectangle is a layer anchored to the same corner: of the picture (CLASSIC) or of the whole presentation (WIDE); at 4:3 both are the original. */
typedef struct HudGroup { int16_t x, y; uint16_t w, h; uint8_t anchor; } HudGroup;
static const HudGroup k_groups[4] = {{8, 4, 144U, 48U, 0U}, {200, 16, 112U, 32U, 2U}, {8, 176, 56U, 40U, 6U}, {224, 184, 88U, 32U, 8U}};
#define HUD_PIX (144U * 48U)
static uint8_t g_hud[4][HUD_PIX * 4U];
typedef struct HudPiece { int16_t x, y; uint8_t w, h; uint16_t attr; } HudPiece;
#define MAX_PIECES 32U
static HudPiece g_pieces[MAX_PIECES];
static uint32_t g_piece_count;

static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }

static void find_pieces(const SegaGenesisFrameView *v) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint32_t idx = 0U, n;
  g_piece_count = 0U;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e;
    uint32_t y, link, attr, tile;
    if (sat + idx * 8U + 8U > 65536U) break;
    e = v->vram + sat + idx * 8U;
    y = rd16(e) & 0x3FFU; link = e[3] & 0x7FU; attr = rd16(e + 4); tile = attr & 0x7FFU;
    if (((attr >> 13) & 3U) == 3U && tile >= 0x680U && y >= 0x180U && y < 0x180U + PICTURE_H && g_piece_count < MAX_PIECES) {
      HudPiece *pc = &g_pieces[g_piece_count++];
      pc->x = (int16_t)((int32_t)(rd16(e + 6) & 0x1FFU) - 128); pc->y = (int16_t)((int32_t)y - 0x180); pc->w = (uint8_t)(((e[2] >> 2) & 3U) + 1U); pc->h = (uint8_t)((e[2] & 3U) + 1U); pc->attr = (uint16_t)attr;
    }
    if (link == 0U || link >= 80U) break;
    idx = link;
  }
}

/* Draws piece `pc` into an RGBA buffer of `bw` x `bh` whose top-left is picture pixel (ox, oy); `cram` (NULL: the frame's line of each row) gives the colours. The first piece drawn on a pixel wins (sprite order). */
static void draw_piece(const HudPiece *pc, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const uint8_t *cram, uint8_t *buf, int32_t bw, int32_t bh, int32_t ox, int32_t oy) {
  const uint32_t attr = pc->attr, pal = (attr >> 13) & 3U, hf = (attr >> 11) & 1U, vf = (attr >> 12) & 1U;
  int32_t cx, cy, px, py;
  for (cx = 0; cx < pc->w; ++cx)
    for (cy = 0; cy < pc->h; ++cy) {
      const uint32_t tile = ((attr & 0x7FFU) + (uint32_t)(cx * pc->h + cy)) & 0x7FFU;
      const int32_t dcx = hf != 0U ? pc->w - 1 - cx : cx, dcy = vf != 0U ? pc->h - 1 - cy : cy;
      for (py = 0; py < 8; ++py)
        for (px = 0; px < 8; ++px) {
          const int32_t sx = vf != 0U ? 7 - py : py, sxx = hf != 0U ? 7 - px : px;
          const uint8_t b = v->vram[(tile * 32U + (uint32_t)sx * 4U + (uint32_t)sxx / 2U) & 0xFFFFU];
          const uint32_t ci = (sxx & 1) != 0 ? (b & 0x0FU) : (uint32_t)(b >> 4);
          const int32_t x = pc->x + dcx * 8 + px - ox, y = pc->y + dcy * 8 + py - oy, line = pc->y + dcy * 8 + py;
          uint8_t rgb[3], *d;
          if (ci == 0U || x < 0 || y < 0 || x >= bw || y >= bh) continue;
          d = buf + ((size_t)y * (size_t)bw + (size_t)x) * 4U;
          if (d[3] != 0U) continue;
          if (cram == NULL) {
            const uint32_t li = line < 0 ? 0U : (uint32_t)line >= v->line_count ? v->line_count - 1U : (uint32_t)line;
            if (vdp->cram_rgb(v->lines[li].cram, pal * 16U + ci, rgb) != 0) continue;
          } else if (vdp->cram_rgb(cram, pal * 16U + ci, rgb) != 0) continue;
          d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
        }
    }
}

static uint32_t group_of(const HudPiece *pc) { return (pc->x >= 160 ? 1U : 0U) + (pc->y >= 112 ? 2U : 0U); }

static void draw_hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  uint32_t g, i, k;
  for (g = 0U; g < 4U; ++g) {
    const HudGroup *gr = &k_groups[g];
    uint32_t any = 0U;
    int32_t dx, dy;
    for (k = 0U; k < (uint32_t)gr->w * gr->h * 4U; ++k) g_hud[g][k] = 0U;
    for (i = 0U; i < g_piece_count; ++i)
      if (group_of(&g_pieces[i]) == g) { draw_piece(&g_pieces[i], v, vdp, NULL, g_hud[g], gr->w, gr->h, gr->x, gr->y); any = 1U; }
    if (any == 0U) continue;
    dx = (gr->anchor % 3U) == 0U ? gr->x : gr->x + (int32_t)gr->w - PICTURE_W;
    dy = (gr->anchor / 3U) == 0U ? gr->y : gr->y + (int32_t)gr->h - PICTURE_H;
    if (r->overlay_layer_bitmap(g + 1U, gr->anchor, st.hud == HUD_WIDE ? 1U : 0U, dx, dy, gr->w, gr->h, 0U) != 0 || r->overlay_target(g + 1U) != 0) return;
    (void)r->overlay_bitmap(0, 0, gr->w, gr->h, g_hud[g], (uint32_t)gr->w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the pause menu */
#define MENU_W 240
#define MENU_H 196
static uint8_t g_menu[MENU_W * MENU_H * 4];

/* A 5 x 7 pixel font (this package's own), one byte per row, bit 4 = the left column. */
static const char k_glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789<>/-:.+";
static const uint8_t k_glyphs[][7] = {
  {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
  {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 2, 18, 12}, {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
  {17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
  {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4}, {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4}, {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
  {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}, {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14}, {14, 17, 1, 2, 4, 8, 31}, {31, 2, 4, 2, 1, 17, 14},
  {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14}, {6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8}, {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
  {2, 4, 8, 16, 8, 4, 2}, {8, 4, 2, 1, 2, 4, 8}, {1, 2, 2, 4, 8, 8, 16}, {0, 0, 0, 31, 0, 0, 0}, {0, 12, 12, 0, 12, 12, 0}, {0, 0, 0, 0, 0, 12, 12}, {0, 4, 4, 31, 4, 4, 0}};

static void put(int32_t x, int32_t y, uint32_t rgba) {
  uint8_t *d;
  if (x < 0 || y < 0 || x >= MENU_W || y >= MENU_H) return;
  d = g_menu + ((size_t)y * MENU_W + (size_t)x) * 4U;
  d[0] = (uint8_t)(rgba >> 24); d[1] = (uint8_t)(rgba >> 16); d[2] = (uint8_t)(rgba >> 8); d[3] = (uint8_t)rgba;
}

static void fill(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) { int32_t i, j; for (j = 0; j < h; ++j) for (i = 0; i < w; ++i) put(x + i, y + j, rgba); }

/* Blends `rgba` (straight alpha) over the panel's own pixels (the panel stays as opaque as it was). */
static void tint(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) {
  const uint32_t a = rgba & 0xFFU;
  int32_t i, j, k;
  for (j = y; j < y + h; ++j)
    for (i = x; i < x + w; ++i) {
      uint8_t *d;
      if (i < 0 || j < 0 || i >= MENU_W || j >= MENU_H) continue;
      d = g_menu + ((size_t)j * MENU_W + (size_t)i) * 4U;
      for (k = 0; k < 3; ++k) d[k] = (uint8_t)((d[k] * (255U - a) + ((rgba >> (24 - 8 * k)) & 0xFFU) * a + 127U) / 255U);
    }
}

static int32_t text_w(const char *s, int32_t scale) { int32_t n = 0; while (s[n] != 0) ++n; return n == 0 ? 0 : (n * 6 - 1) * scale; }

static void text(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) {
  for (; *s != 0; ++s, x += 6 * scale) {
    uint32_t gi = 0U;
    int32_t r, c;
    while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *s) ++gi;
    if (k_glyph_chars[gi] == 0) continue;   /* space and anything else: blank */
    for (r = 0; r < 7; ++r)
      for (c = 0; c < 5; ++c)
        if ((k_glyphs[gi][r] >> (4 - c)) & 1U) {
          if (shadow != 0U) fill(x + c * scale + 1, y + r * scale + 1, scale, scale, shadow);
          fill(x + c * scale, y + r * scale, scale, scale, rgba);
        }
  }
}

static void text_center(int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text((MENU_W - text_w(s, scale)) / 2, y, s, scale, rgba, shadow); }

/* Copies the HUD group g (drawn with the undimmed palette) so that its visible content starts at (x, y); align 1 = right edge at x. */
static void blit_group(uint32_t g, int32_t x, int32_t y, uint32_t align_right) {
  const HudGroup *gr = &k_groups[g];
  int32_t x0 = gr->w, x1 = -1, y0 = gr->h, y1 = -1, i, j;
  for (j = 0; j < gr->h; ++j)
    for (i = 0; i < gr->w; ++i)
      if (g_hud[g][((size_t)j * gr->w + (size_t)i) * 4U + 3U] != 0U) { if (i < x0) x0 = i; if (i > x1) x1 = i; if (j < y0) y0 = j; if (j > y1) y1 = j; }
  if (x1 < 0) return;
  if (align_right != 0U) x -= x1 - x0 + 1;
  for (j = y0; j <= y1; ++j)
    for (i = x0; i <= x1; ++i) {
      const uint8_t *s = g_hud[g] + ((size_t)j * gr->w + (size_t)i) * 4U;
      if (s[3] != 0U) put(x + i - x0, y + j - y0, ((uint32_t)s[0] << 24) | ((uint32_t)s[1] << 16) | ((uint32_t)s[2] << 8) | 0xFFU);
    }
}

static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const char *const hud_names[3] = {"< WIDE >", "< CLASSIC >", "< OFF >"};
  static const char *const labels[MENU_ITEMS] = {"RESUME", "HUD", "APPLE TURBO", "REFILL HEALTH"};
  const uint32_t gold = 0xFFD65AFFU, shade = 0x3C1400FFU, white = 0xF4ECD8FFU, dim = 0xB4A0C8FFU;
  char stage[9] = "STAGE 00";
  int32_t x, y;
  uint32_t i, g, k;
  /* panel: a translucent night-sky gradient, cut corners, a dark / gold / dark-gold frame */
  for (y = 0; y < MENU_H; ++y)
    for (x = 0; x < MENU_W; ++x) {
      const int32_t ex = x < MENU_W - 1 - x ? x : MENU_W - 1 - x, ey = y < MENU_H - 1 - y ? y : MENU_H - 1 - y;
      const uint32_t rr = (uint32_t)(44 - 32 * y / MENU_H), gg = (uint32_t)(18 - 8 * y / MENU_H), bb = (uint32_t)(80 - 40 * y / MENU_H);
      uint32_t c = (rr << 24) | (gg << 16) | (bb << 8) | 0xE6U;
      if (ex + ey < 4) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 4) c = 0x140800FFU;
      else if (ex <= 2 || ey <= 2 || ex + ey <= 6) c = 0xE8B040FFU;
      else if (ex == 3 || ey == 3 || ex + ey == 7) c = 0x8C5A14FFU;
      put(x, y, c);
    }
  text_center(10, "PAUSED", 3, gold, shade);
  if (scene_idx >= 1U && scene_idx <= 11U) { stage[6] = (char)('0' + scene_idx / 10U); stage[7] = (char)('0' + scene_idx % 10U); text_center(36, stage, 1, dim, 0U); }
  fill(20, 47, MENU_W - 40, 1, 0xE8B040C0U);
  /* the game's own HUD, undimmed (the pause routine keeps the palette it dims at 0xFF8800) */
  if (v->work_ram != NULL) {
    for (g = 0U; g < 4U; ++g) {
      const HudGroup *gr = &k_groups[g];
      for (k = 0U; k < (uint32_t)gr->w * gr->h * 4U; ++k) g_hud[g][k] = 0U;
      for (i = 0U; i < g_piece_count; ++i) if (group_of(&g_pieces[i]) == g) draw_piece(&g_pieces[i], v, vdp, v->work_ram + SAVED_PALETTE, g_hud[g], gr->w, gr->h, gr->x, gr->y);
    }
    blit_group(0U, 16, 54, 0U); blit_group(1U, MENU_W - 16, 58, 1U); blit_group(2U, 16, 90, 0U); blit_group(3U, MENU_W - 16, 98, 1U);
  }
  fill(20, 120, MENU_W - 40, 1, 0xE8B040C0U);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 128 + (int32_t)i * 13;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? gold : white;
    const char *value = i == 1U ? hud_names[st.hud] : i == 2U ? (st.turbo != 0U ? "< ON >" : "< OFF >") : i == 3U && st.refilled != 0U ? "FULL" : "";
    if (sel != 0U) { tint(14, iy - 3, MENU_W - 28, 13, 0xE8B04050U); text(18 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, gold, shade); }
    text(30, iy, labels[i], 1, col, shade);
    text(MENU_W - 22 - text_w(value, 1), iy, value, 1, col, shade);
  }
  fill(20, MENU_H - 20, MENU_W - 40, 1, 0xE8B04080U);
  text_center(MENU_H - 14, "A SELECT   B OR START RESUME", 1, dim, 0U);
  if (r->overlay_layer_bitmap(1U, 4U, 1U, 0, 0, MENU_W, MENU_H, 3U) != 0 || r->overlay_target(1U) != 0) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

static void provider_render(const SegaModHost *h) {
  static const uint8_t all_rows[FRAME_ROWS / 8U] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                     0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  if (features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  if (scene_idx != 0U) {
    { const char *n = scene_name[scene_idx - 1U]; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
    (void)render->scenery_generic_rows(0U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    (void)render->scenery_generic_rows(1U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    {
      uint32_t m = 0U;
      if (render->view_margin(&m) == 0 && m != 0U && m <= 96U) (void)render->view_left(placement_left((int32_t)m, picture_left(features)), m);
    }
  }
  /* the HUD and the menu: any frame (the HUD is wherever the game draws it, bonus rounds included) */
  if (features->frame != NULL && features->vdp != NULL && features->frame->vram != NULL && features->frame->lines != NULL && features->frame->line_count != 0U) {
    find_pieces(features->frame);
    if (st.menu != 0U) draw_menu(h, render, features->frame, features->vdp);
    else if (st.hud != HUD_OFF && g_piece_count != 0U) draw_hud(render, features->frame, features->vdp);
  }
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { scene_idx = 0U; cam_x = 0; level_w = 0; dispatched = 0U; play_palette = 0xFFFFFFFFUL; state_reset(); }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) frame_end(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

/* The streaming dispatcher's `before` hook: only records that a level frame ran. */
static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) {
  (void)state; (void)h; (void)hook_id;
  dispatched = 1U;
  return 0;
}

/* The mod state is the options and the menu (10 big-endian words). The view is rebuilt from the guest's RAM once the level loop runs again (one frame later; a level loaded while paused is shown centred
 * until it is resumed). */
static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  const uint32_t v[STATE_WORDS] = {st.hud, st.turbo, st.menu, st.cursor, st.prev, st.suppress, st.pending, st.fire, st.refilled, st.resume_wait};
  uint32_t i;
  (void)state;
  if (cap < STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS * 4U; ++i) out[i] = (uint8_t)(v[i / 4U] >> (24U - 8U * (i % 4U)));
  *len = STATE_WORDS * 4U;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  uint32_t v[STATE_WORDS], i;
  (void)state;
  if (len != STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS; ++i) v[i] = ((uint32_t)in[4U * i] << 24U) | ((uint32_t)in[4U * i + 1U] << 16U) | ((uint32_t)in[4U * i + 2U] << 8U) | (uint32_t)in[4U * i + 3U];
  if (v[0] > HUD_OFF || v[1] > 1U || v[2] > 1U || v[3] >= MENU_ITEMS || v[4] > 0xFFU || v[5] > 0xFFU || v[6] > PENDING_FRAMES || v[7] > 1U || v[8] > 1U || v[9] > RESUME_FRAMES) return 1;
  st.hud = v[0]; st.turbo = v[1]; st.menu = v[2]; st.cursor = v[3]; st.prev = v[4]; st.suppress = v[5]; st.pending = v[6]; st.fire = v[7]; st.refilled = v[8]; st.resume_wait = v[9];
  scene_idx = 0U; dispatched = 0U; play_palette = 0xFFFFFFFFUL;
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 3U, SEGA_MOD_PLATFORM, "aladdin-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
