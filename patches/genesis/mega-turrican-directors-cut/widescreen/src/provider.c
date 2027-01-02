/* Mega Turrican - Director's Cut (Genesis, World): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), typed ROM edits (edits/widescreen.edits) and one guest-asm block (src/pieces.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the stage itself: the game keeps the whole map of a stage in work RAM, and what lies beside the picture is read from there. The view stays between the two ends of a stage. A plane that the game does not fill from a
 *     map goes around after 512 pixels, and is shown as it stands;
 * (2) everybody in it: with the edits the game's own enemies, shots and things live, move and are drawn beside the old picture;
 * (3) the score, the energy, the lives and the mines at the ends of the view;
 * (4) a pause menu, and a choice of the stage before a new game.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian), the same for both copies of the game in it: 0xBC14 the code that runs in every frame (one for a stage, one for the title and the other screens), 0xBC5A the colours on the
 * screen, 0x086C a counter of the title, 0xBC70 a demonstration, 0xBC50 the stage's record, 0xBF1E the stage (0 .. 6), 0xBD26 the stage is over, 0xBCFB Turrican is lost, 0xBC6C the cheats (bits 0 to 3; here also bits 4 to 6: the
 * stage that GO TO asks for, + 1, and bit 7: the pause), 0xBF20 the energy (0 .. 0x40), 0xBF22 the energy is filled, 0xBF26 the lives (two decimal digits), 0xBF27 the frames of the running second, 0xBD0D the mines.
 * The two planes, 0xDFCE and 0xE002: 0x00 / 0x02 where the picture stands in the plane, 0x06 / 0x08 the camera (both less 16), 0x0E / 0x10 the size of the map in blocks, 0x16 the map (one byte each), 0x1A the blocks (2 x 2 cells).
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "MEGA TURRICAN"
#define MOD_ID "mega-turrican-directors-cut-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 7U
#define GO_PAUSED 0
#define LIT_CELLS 8U
#define GAME_EVERY_FRAME every_frame
enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_ENERGY, ITEM_LIVES, ITEM_TIME, ITEM_REFILL, MENU_ITEMS };
/* The panel: the red and the steel of the game's letters. */
#define BRIGHT 0xFF5030FFU
#define WHITE 0xF0F0F0FFU
#define DIM 0xB0B0C0FFU
#define SHADE 0x080808FFU
#define RULE 0x704038FFU
#define CURSOR 0xA8302080U
#define PANEL_TOP 0x242430U
#define PANEL_END 0x0C0C12U
#define PANEL_LINE 0xC8C8D8FFU
#define PANEL_INNER 0x585868FFU
#include "src/kit.h"

#define EVERY 0xBC14U
#define IN_STAGE_A 0x1D14U     /* the two copies of the game */
#define IN_STAGE_B 0x121D48U
#define IN_SCREEN_A 0x6C42U
#define IN_SCREEN_B 0x126CC0U
#define IN_SIGN_A 0x8906U
#define IN_SIGN_B 0x12892EU
#define COLOURS 0xBC5AU
#define TITLE_COLOURS_A 0x7E64U
#define TITLE_COLOURS_B 0x127EB0U
#define TITLE_COUNTER 0x086CU
#define DEMO 0xBC70U
#define RECORD 0xBC50U
#define STAGE 0xBF1EU
#define OVER 0xBD26U
#define LOST 0xBCFBU
#define CHEATS 0xBC6CU
#define ENERGY 0xBF20U
#define ENERGY_FULL 0x40U
#define FILLING 0xBF22U
#define LIVES 0xBF26U
#define FRAMES 0xBF27U
#define MINES 0xBD0DU
#define MINES_FULL 3U
#define PLANE_A 0xDFCEU
#define PLANE_B 0xE002U

static const char *const k_places[GO_CHOICES] = {"STAGE 1", "STAGE 2", "STAGE 3", "STAGE 4", "STAGE 5", "STAGE 6", "STAGE 7"};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"HUD", ROW_CHOICE, k_hud_names, 3U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"ENDLESS ENERGY", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS TIME", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL ALL", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
/* st.game[0]: the title's counter, st.game[1]: for how many frames more the title is taken for shown (its counter stands still on the other screens), st.game[2]: the lives that are kept, + 1. */
static uint32_t in_stage(const SegaModHost *h) { const uint32_t e = get(h, EVERY, 4U); return (e == IN_STAGE_A || e == IN_STAGE_B) && get(h, DEMO, 1U) == 0U && get(h, RECORD, 4U) != 0U ? 1U : 0U; }
static uint32_t game_in_play(const SegaModHost *h) { return in_stage(h); }
static uint32_t game_paused(const SegaModHost *h) { return in_stage(h) != 0U && (get(h, CHEATS, 1U) & 0x80U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { (void)h; return st.game[1] != 0U ? 1U : 0U; }
static void every_frame(const SegaModHost *h) {
  const uint32_t n = get(h, TITLE_COUNTER, 4U), every = get(h, EVERY, 4U), colours = get(h, COLOURS, 4U);
  const uint32_t here = (every == IN_SCREEN_A && colours == TITLE_COLOURS_A) || (every == IN_SCREEN_B && colours == TITLE_COLOURS_B) ? 1U : 0U;
  if (here != 0U && n != st.game[0]) st.game[1] = 4U;
  else if (here == 0U) st.game[1] = 0U;
  else if (st.game[1] != 0U) --st.game[1];
  st.game[0] = n;
}
static uint32_t game_here(const SegaModHost *h) { const uint32_t n = get(h, STAGE, 2U); return n < GO_CHOICES ? n : 0U; }
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_places[game_here(h)]); }
static void ask(const SegaModHost *h, uint32_t n) { (void)wr(h, CHEATS, 1U, (get(h, CHEATS, 1U) & 0x8FU) | (n << 4U)); }
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES || in_stage(h) == 0U || get(h, OVER, 1U) != 0U || get(h, LOST, 1U) != 0U) return 0U;
  ask(h, n + 1U);
  (void)wr(h, OVER, 1U, 0xFFU);
  return 1U;
}
/* A new game goes to the chosen stage (new_game in src/pieces.asm). A demonstration does not. */
static void game_start(const SegaModHost *h, uint32_t n) {
  const uint32_t e = get(h, EVERY, 4U), demo = get(h, DEMO, 1U);
  if (e == IN_STAGE_A || e == IN_STAGE_B) {
    if ((get(h, CHEATS, 1U) & 0x70U) != 0U && demo == 0U && get(h, RECORD, 4U) == 0U) return;
    if (demo != 0U) ask(h, 0U);   /* the choice is kept for the title that comes back */
    else st.start = 0U;
    return;
  }
  ask(h, n < GO_CHOICES ? n + 1U : 0U);
}
static uint32_t fill_energy(const SegaModHost *h) {
  if (in_stage(h) == 0U || get(h, LOST, 1U) != 0U) return 0U;
  if (get(h, ENERGY, 1U) < ENERGY_FULL && get(h, FILLING, 1U) == 0U) (void)wr(h, FILLING, 1U, 1U);   /* the game fills it itself */
  return 1U;
}
static uint32_t game_word_max(uint32_t i) { return i == 0U ? 0xFFFFU : i == 1U ? 4U : i == 2U ? 0x9AU : 0U; }
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row != ITEM_REFILL || fill_energy(h) == 0U) return 0U;
  if (get(h, MINES, 1U) < MINES_FULL) (void)wr(h, MINES, 1U, MINES_FULL);
  return 1U;
}
static void game_keep(const SegaModHost *h) {
  const uint32_t lives = get(h, LIVES, 1U);
  if (st.option[ITEM_ENERGY] != 0U) (void)fill_energy(h);
  if (st.option[ITEM_TIME] != 0U) (void)wr(h, FRAMES, 1U, 0x3BU);
  if (st.option[ITEM_LIVES] == 0U || lives > 0x99U) { st.game[2] = 0U; return; }
  if (lives + 1U > st.game[2]) st.game[2] = lives + 1U;
  if (lives + 1U < st.game[2]) (void)wr(h, LIVES, 1U, st.game[2] - 1U);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_energy = UNKNOWN, g_mines = UNKNOWN, g_lost, g_hurt;
static void game_forget(void) { g_energy = g_mines = UNKNOWN; g_lost = g_hurt = 0U; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t energy = get(h, ENERGY, 1U), mines = get(h, MINES, 1U), lost = get(h, LOST, 1U) != 0U ? 1U : 0U;
  if (in_stage(h) == 0U) { game_forget(); return; }
  if (g_hurt != 0U) --g_hurt;
  if (quiet == 0U) {
    if (lost != 0U && g_lost == 0U) feel(h, 65535U, 50000U, 700U);
    else if (g_mines != UNKNOWN && mines + 1U == g_mines && lost == 0U) feel(h, 52000U, 40000U, 500U);
    else if (g_energy != UNKNOWN && energy < g_energy && g_hurt == 0U) { feel_lightly(h, 36000U, 30000U, 200U); g_hurt = 10U; }   /* the energy falls by one in every frame after a hit */
  }
  g_energy = energy; g_mines = mines; g_lost = lost;
}

/* ------------------------------------------------------------------------------------------------------------ the figures */
/* They are the first sprites of the table: nine that always stand there, eleven digits and a sprite for each mine. The score, the lives at the left end of the view, the time in the middle, the energy and the mines at the right
 * end; or all of them where the old picture would stand in the middle of the view; or nowhere. */
#define HUD_FIXED 20U
#define HUD_W 176
#define HUD_MORE (80U - HUD_FIXED)
static uint8_t g_figures[3][HUD_W * PICTURE_H * 4];
static uint32_t figures(const SegaGenesisFrameView *v, const Piece *p, uint32_t n) {   /* how many there are, 0 if they are not there */
  uint32_t k;
  if (n < HUD_FIXED || (p[0].word & 0x7FFU) != 0x1DFU || (p[2].word & 0x7FFU) != 0x1D0U || (p[4].word & 0x7FFU) != 0x1DBU) return 0U;
  k = v->work_ram[MINES];
  if (k > HUD_MORE) k = 0U;
  return HUD_FIXED + k <= n ? HUD_FIXED + k : n;
}
static void draw_figures(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t how) {
  Piece piece[80];
  uint8_t entry[80];
  const uint32_t n = figures(v, piece, sprites(v, piece));
  int32_t x0[3] = {PICTURE_W, PICTURE_W, PICTURE_W}, x1[3] = {0, 0, 0}, y0[3] = {PICTURE_H, PICTURE_H, PICTURE_H}, y1[3] = {0, 0, 0}, px, py;
  uint32_t i, k, part[80];
  if (n == 0U || hud_can_move(r) == 0U) return;
  for (i = 0U; i < n; ++i) {
    const Piece *p = &piece[i];
    entry[i] = (uint8_t)p->entry;
    k = part[i] = i >= HUD_FIXED || p->x >= 200 ? 2U : p->x >= 120 ? 1U : 0U;
    if (p->x < 0 || p->y < 0 || p->x + p->w > PICTURE_W || p->y + p->h > PICTURE_H) return;
    if (p->x < x0[k]) x0[k] = p->x;
    if (p->x + p->w > x1[k]) x1[k] = p->x + p->w;
    if (p->y < y0[k]) y0[k] = p->y;
    if (p->y + p->h > y1[k]) y1[k] = p->y + p->h;
  }
  if (how != HUD_OFF) {
    uint32_t area = 0U;
    for (k = 0U; k < 3U; ++k) { if (x1[k] <= x0[k] || x1[k] - x0[k] > HUD_W) return; area += (uint32_t)((x1[k] - x0[k]) * (y1[k] - y0[k])); }
    if (g_layers + 3U > 4U || g_layer_px + area > 65536U) return;   /* no room beside the menu: the game's own stay */
    for (k = 0U; k < 3U; ++k) {
      const int32_t w = x1[k] - x0[k], hh = y1[k] - y0[k], at = how == HUD_WIDE ? (int32_t)k * m : m;
      int32_t b;
      for (b = 0; b < w * hh * 4; ++b) g_figures[k][b] = 0U;
      for (i = n; i-- > 0U;) {   /* the first of the table is the nearest */
        const Piece *p = &piece[i];
        if (part[i] != k) continue;
        for (py = 0; py < p->h; ++py) for (px = 0; px < p->w; ++px) {
          const uint32_t c = piece_pixel(v, p, px, py);
          uint8_t *d = g_figures[k] + ((size_t)(p->y - y0[k] + py) * (size_t)w + (size_t)(p->x - x0[k] + px)) * 4U;
          if (c != 0U && vdp->cram_rgb(v->lines[p->y + py].cram, c, d) == 0) d[3] = 0xFFU;
        }
      }
      if (layer_open(r, 0U, 1U, x0[k] + at, y0[k], (uint32_t)w, (uint32_t)hh, 2U) == 0U) return;
      (void)r->overlay_bitmap(0, 0, (uint32_t)w, (uint32_t)hh, g_figures[k], (uint32_t)w * 4U);
    }
  } else if (g_layers == 0U) {   /* a sprite is left out only where something else is drawn */
    static const uint8_t k_clear[4] = {0U, 0U, 0U, 0U};
    if (layer_open(r, 0U, 1U, 0, 0, 1U, 1U, 1U) != 0U) (void)r->overlay_bitmap(0, 0, 1U, 1U, k_clear, 4U);
  }
  (void)r->suppress_sprites(entry, n);
}

/* ------------------------------------------------------------------------------------------------------------ the far right */
/* The VDP places a sprite up to 383 pixels right of the picture's left edge. At the beginning of a stage the view looks 128 pixels to the right: what the game's table places in the last 64 of them (its words hold the place in
 * full) is drawn here, and left out of the picture, where it would come around at the left end. */
#define FAR_X 384
static uint8_t g_far[SIDE_MAX * PICTURE_H * 4];
static uint32_t whole_x(const SegaGenesisFrameView *v, const Piece *p) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  return rd16(v->vram + ((sat + p->entry * 8U + 6U) & 0xFFFEU));
}
static void draw_far(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w) {
  Piece piece[80], far_piece[80];
  uint8_t entry[80];
  const uint32_t n = sprites(v, piece);
  uint32_t i, k = 0U, gone = 0U, any = 0U;
  int32_t x, y;
  for (i = 0U; i < n; ++i) {
    const uint32_t raw = whole_x(v, &piece[i]);
    if (raw >= 0x200U) entry[gone++] = (uint8_t)piece[i].entry;
    if (raw >= 0x1E0U && raw < 0x280U && piece[i].y < PICTURE_H) { far_piece[k] = piece[i]; far_piece[k].x = (int32_t)raw - 128; if (far_piece[k].x + far_piece[k].w > FAR_X) ++k; }
  }
  if (gone != 0U && g_layers != 0U && hud_can_move(r) != 0U) (void)r->suppress_sprites(entry, gone);
  if (k == 0U || w <= 0) return;
  if (w > SIDE_MAX) w = SIDE_MAX;
  for (y = 0; y < PICTURE_H; ++y)
    for (x = 0; x < w; ++x) {
      uint8_t *d = g_far + (y * w + x) * 4;
      uint32_t c = 0U;
      d[0] = d[1] = d[2] = d[3] = 0U;
      for (i = 0U; i < k && c == 0U; ++i) c = piece_pixel(v, &far_piece[i], FAR_X + x - far_piece[i].x, y - far_piece[i].y);
      if (c != 0U && vdp->cram_rgb(v->lines[y].cram, c, d) == 0) { d[3] = 0xFFU; any = 1U; }
    }
  if (any != 0U && layer_open(r, 2U, 1U, 0, 0, (uint32_t)w, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, PICTURE_H, g_far, (uint32_t)w * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the stage */
#define WIN_COLS 60
#define WIN_ROWS 30
static uint16_t g_level[2][WIN_COLS * WIN_ROWS];
typedef struct Level { uint32_t map, blocks, rows_seen; int32_t w, h, x, y, hs, vs, off_x, off_y; uint8_t row_is_map[WIN_ROWS]; } Level;   /* x, y: the place of the picture's corner in the map; off_*: from the plane to the map */
/* `v` between -of / 2 and of / 2 - 1. */
static int32_t around(int32_t v, int32_t of) { return (((v + of / 2) % of) + of) % of - of / 2; }
static uint32_t level_word(const uint8_t *ram, const Level *l, int32_t cx, int32_t cy) {
  const int32_t across = l->w * 2, x = ((cx % across) + across) % across;
  const uint32_t block = ram[(l->map + (uint32_t)((cy >> 1) * l->w + (x >> 1))) & 0xFFFFU];
  return rd16(ram + ((l->blocks + block * 8U + ((uint32_t)cy & 1U) * 4U + ((uint32_t)x & 1U) * 2U) & 0xFFFEU));
}
static uint32_t own_word(const SegaGenesisFrameView *v, uint32_t base, int32_t cx, int32_t cy) { return rd16(v->vram + ((base + ((uint32_t)cy & 31U) * 128U + ((uint32_t)cx & 63U) * 2U) & 0xFFFEU)); }
/* Which rows of the plane show the map: most of what stands in the picture is what the map says (the game changes a cell here and there). The other rows go around after 512 pixels. */
static void find_rows(const SegaGenesisFrameView *v, uint32_t base, Level *l) {
  int32_t row, col;
  l->rows_seen = 0U;
  for (row = 0; row < WIN_ROWS; ++row) {
    const int32_t cy = (l->vs >> 3) + row, my = cy + l->off_y / 8;
    int32_t same = 0, seen = 0;
    l->row_is_map[row] = 0U;
    if (my < 0 || my >= l->h * 2) continue;
    for (col = 1; col < 39; col += 2) { const int32_t cx = ((-l->hs) >> 3) + col; ++seen; same += own_word(v, base, cx, cy) == level_word(v->work_ram, l, cx + l->off_x / 8, my) ? 1 : 0; }
    if (same * 3 >= seen * 2) { l->row_is_map[row] = 1U; ++l->rows_seen; }
  }
  for (row = 1; row + 1 < WIN_ROWS; ++row) if (l->row_is_map[row] == 0U && l->row_is_map[row - 1] != 0U && l->row_is_map[row + 1] != 0U) { l->row_is_map[row] = 1U; ++l->rows_seen; }   /* a row that the game changed more */
}
static int32_t whole_blocks(int32_t v) { return v - (((v % 16) + 16) % 16); }   /* down to 16 pixels */
static Level level_of(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane) {
  const uint16_t *reg = v->lines[PICTURE_H / 2].registers;
  const uint32_t at = plane == 0U ? PLANE_A : PLANE_B, base = plane_base(reg, plane);
  Level l;
  int32_t hs[PICTURE_H / 8], i, k, best = 0;
  l.rows_seen = 0U; l.hs = l.vs = l.x = l.y = l.off_x = l.off_y = 0; l.map = l.blocks = 0U; l.w = l.h = 0;
  for (i = 0; i < WIN_ROWS; ++i) l.row_is_map[i] = 0U;
  if (ram16(v, at + 0x16U) != 0xFFFFU || ram16(v, at + 0x1AU) != 0xFFFFU || (reg[16] & 0x33U) != 1U) return l;
  l.w = s16(ram16(v, at + 0xEU)); l.h = s16(ram16(v, at + 0x10U)); l.map = ram16(v, at + 0x18U); l.blocks = ram16(v, at + 0x1CU);
  if (l.w < 20 || l.w > 1024 || l.h < 14 || l.h > 1024 || l.w * l.h > 0x6000) return l;
  if (vdp->read_vscroll(v->lines[PICTURE_H / 2].vsram, reg, plane, 0U, &l.vs) != 0) return l;
  for (i = 0; i < PICTURE_H / 8; ++i) if (vdp->read_hscroll(v->vram, v->lines[i * 8 + 4].registers, plane, (uint32_t)(i * 8 + 4), &hs[i]) != 0) return l;
  for (i = 0; i < PICTURE_H / 8; ++i) { int32_t same = 0; for (k = 0; k < PICTURE_H / 8; ++k) same += hs[k] == hs[i] ? 1 : 0; if (same > best) { best = same; l.hs = hs[i]; } }
  l.x = s16(ram16(v, at + 6U)) + 16 + around(-l.hs - s16(ram16(v, at)) - 16, 512);
  l.y = s16(ram16(v, at + 8U)) + 16 + around(l.vs - s16(ram16(v, at + 2U)) - 16, 256);
  l.off_x = l.x + l.hs; l.off_y = l.y - l.vs;
  /* The game fills the plane by blocks of 16 pixels. Where the plane and the map stand a part of a block apart, it takes the block before or the one after: the one that the picture shows is taken. */
  {
    const int32_t x0 = whole_blocks(l.off_x), y0 = whole_blocks(l.off_y), nx = x0 == l.off_x ? 1 : 2, ny = y0 == l.off_y ? 1 : 2;
    Level best_of = l;
    for (k = 0; k < nx * ny; ++k) {
      l.off_x = x0 + (k % nx) * 16; l.off_y = y0 + (k / nx) * 16;
      find_rows(v, base, &l);
      if (k == 0 || l.rows_seen > best_of.rows_seen) best_of = l;
    }
    l = best_of;
  }
  return l;
}
/* What is in the picture stays as the VDP has it; the cells beside it come from the map. */
static void draw_level(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, uint32_t plane, const Level *l, int32_t left) {
  const uint32_t base = plane_base(v->lines[PICTURE_H / 2].registers, plane);
  const int32_t x0 = (-l->hs - left - 8) >> 3, y0 = l->vs >> 3;
  uint8_t own[PICTURE_H / 8];
  int32_t row, col, y;
  if (l->rows_seen < 4U) { serve_plane(r, plane); return; }
  for (row = 0; row < PICTURE_H / 8; ++row) own[row] = 0U;
  for (y = 0; y < PICTURE_H; ++y) { row = ((l->vs + y) >> 3) - y0; if (row >= WIN_ROWS || l->row_is_map[row] == 0U) own[y / 8] = (uint8_t)(own[y / 8] | 1U << (y & 7)); }
  for (row = 0; row < WIN_ROWS; ++row)
    for (col = 0; col < WIN_COLS; ++col) {
      const int32_t cx = x0 + col, cy = y0 + row, on_x = cx * 8 + l->hs, my = cy + l->off_y / 8;
      g_level[plane][row * WIN_COLS + col] = (uint16_t)(l->row_is_map[row] == 0U || (on_x > -8 && on_x < PICTURE_W) ? own_word(v, base, cx, cy) : level_word(v->work_ram, l, cx + l->off_x / 8, my));
    }
  (void)r->scenery_window(plane, x0, y0, WIN_COLS, WIN_ROWS, g_level[plane]);
  (void)r->scenery_generic_rows(plane, own, PICTURE_H, PICTURE_H / 8U);
}

/* The maker's sign stands more than once in its plane: beside the picture goes the empty cell of its corner. */
static void leave_alone(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane) {
  const uint16_t *reg = v->lines[PICTURE_H / 2].registers;
  int32_t hs = 0, vs = 0, i;
  if (vdp->read_hscroll(v->vram, reg, plane, PICTURE_H / 2U, &hs) != 0 || vdp->read_vscroll(v->lines[PICTURE_H / 2].vsram, reg, plane, 0U, &vs) != 0) return;
  for (i = 0; i < WIN_ROWS * WIN_COLS; ++i) g_level[plane][i] = (uint16_t)cell_word(v, plane, (vs + 7) >> 3, (-hs + 7) >> 3);   /* its picture is 256 pixels wide */
  (void)r->scenery_window(plane, (-hs - 104) >> 3, vs >> 3, WIN_COLS, WIN_ROWS, g_level[plane]);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  const uint8_t *ram;
  uint32_t every, shown;
  (void)draw_sides; (void)rgba_of; (void)hud_move; (void)hud_leave_out;   /* of the kit: not needed here */
  if (f == NULL) return;
  v = f->frame; ram = v->work_ram;
  every = ram16(v, EVERY) << 16U | ram16(v, EVERY + 2U);
  shown = (v->lines[PICTURE_H / 2].registers[1] & 0x40U) != 0U ? 1U : 0U;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, get(h, EVERY, 4U) == IN_SCREEN_B ? 44 : 2);   /* SCORE ATTACK has words at the foot */
  if (shown == 0U || v->width != (uint32_t)PICTURE_W || (every != IN_STAGE_A && every != IN_STAGE_B) || ram16(v, RECORD + 2U) == 0U) {
    if (m == 0) return;
    (void)f->render->scene("screen", 6U);
    if (every == IN_SIGN_A || every == IN_SIGN_B) { leave_alone(f->render, v, f->vdp, 0U); leave_alone(f->render, v, f->vdp, 1U); }
    else { serve_plane(f->render, 0U); serve_plane(f->render, 1U); }
    return;
  }
  (void)ram;
  if (m != 0) (void)f->render->scene("stage", 5U);
  if (m == 0) { if (st.option[ITEM_HUD] == HUD_OFF) draw_figures(f->render, v, f->vdp, 0, HUD_OFF); return; }
  {
    const Level a = level_of(v, f->vdp, 0U), b = level_of(v, f->vdp, 1U);
    const int32_t left = a.rows_seen >= 4U ? placement(m, a.x, 0, a.w * 16) : m;
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    draw_level(f->render, v, 0U, &a, left);
    draw_level(f->render, v, 1U, &b, left);
    draw_figures(f->render, v, f->vdp, m, st.option[ITEM_HUD]);
    draw_far(f->render, v, f->vdp, PICTURE_W + 2 * m - left - FAR_X);
  }
}
