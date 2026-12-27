/* Thunder Force III (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest code in the image's free space (src/stage.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the stage itself: the VDP's own words around the picture, and for the columns that lie further ahead the game's own maps in work RAM;
 * (2) the enemies, their bullets and the player's shots, which the guest code lets live until they have left the wide view and calls early enough to come in from its end;
 * (3) the status bar in its three parts over the whole view;
 * (4) a drawn hull (this package's own procedural art) where a screen has nothing beside the picture: title, choice of a stage, briefing, options, continue, ending;
 * (5) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xF2A0 the stage (0..7), 0xF2A2 one bit for each finished one, 0xF176 / 0xF178 / 0xF17A / 0xF17C the cameras of the planes A and B in quarter pixels, 0xF150 the
 * way plane B scrolls, 0xF152 / 0xF153 the priority of the planes' words, 0xA800 the ship (+2 state, +4 shield), 0xF2B4 the ships that are left, 0xF318 the game is over, 0xF31A the end of a stage.
 * The maps: plane A 512 columns of 16 blocks (0x4000) of 4 x 4 cells (0x0000), plane B 1024 columns of 8 blocks (0x6000, 0x2000).
 * The words from 0xF380 belong to the guest code (src/stage.asm). */
#define MENU_TITLE "THUNDER FORCE III"
#define MOD_ID "thunder-force-iii-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 8U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_SHIPS, ITEM_WEAPONS, ITEM_SHIELD, ITEM_CLAW, MENU_ITEMS };

/* The panel: the blue of the game's texts on black steel. */
#define BRIGHT 0x60E8FFFFU
#define WHITE 0xF0F8FFFFU
#define DIM 0xA0B8D0FFU
#define SHADE 0x000818FFU
#define RULE 0x2060C0FFU
#define CURSOR 0x2878E070U
#define PANEL_TOP 0x182848U
#define PANEL_END 0x040810U
#define PANEL_LINE 0x50A0F0FFU
#define PANEL_INNER 0x204080FFU
#include "src/kit.h"

#define STAGE 0xF2A0U
#define DONE 0xF2A2U
#define DEMO 0xF29EU
#define SCORE 0xF2A4U
#define SHIPS 0xF2B4U
#define OVER 0xF318U
#define SHIP_STATE 0xA802U
#define SHIELD 0xA804U
#define TITLE_LOGO 0x8B76U
#define MY_GO 0xF380U
#define MY_STAGE 0xF382U
#define MY_DONE 0xF384U
#define MY_PAUSE 0xF386U
#define MY_TITLE 0xF388U
#define MY_PLAY 0xF38AU
#define MY_WEAPONS 0xF38CU
#define SHIP_FLIES 0U
#define SHIP_CLAW 1U
#define SHIP_LOST 2U
#define SHIPS_MAX 99U

static const char *const k_stages[GO_CHOICES] = {"HYDRA", "GORGON", "SEIREN", "HAIDES", "ELLIS", "CERBERUS", "ORN BASE", "ORN CORE"};

static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_stages, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"ENDLESS SHIPS", ROW_CHOICE, k_off_on, 2U, 0U}, {"ALL WEAPONS", ROW_CHOICE, k_off_on, 2U, 0U}, {"SHIELD", ROW_ACTION, NULL, 0U, 0U}, {"CLAW", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t game_in_play(const SegaModHost *h) { return get(h, MY_PLAY, 2U) == 1U && get(h, DEMO, 2U) == 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, MY_PAUSE, 2U) == 1U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, MY_TITLE, 2U) == 1U && get(h, TITLE_LOGO, 2U) == 0xFF01U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) { const uint32_t n = get(h, STAGE, 2U); return n < GO_CHOICES ? n : 0U; }
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_stages[game_here(h)]); }
/* The game counts the first five stages as one bit each and goes on to the sixth when it has all of them. */
static void order(const SegaModHost *h, uint32_t n, uint32_t done) {
  done = n >= 5U ? (1U << n) - 1U : (done & 0x1FU) == 0x1FU ? 0U : done & 0x1FU;
  (void)wr(h, MY_STAGE, 2U, n); (void)wr(h, MY_DONE, 2U, done << 8); (void)wr(h, MY_GO, 2U, 1U);
}
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (game_in_play(h) == 0U || n >= GO_CHOICES || get(h, OVER, 2U) != 0U) return 0U;
  order(h, n, get(h, DONE, 1U));
  return 1U;
}
static void game_start(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES) { st.start = 0U; return; }
  if (get(h, MY_TITLE, 2U) == 1U) order(h, n, 0U);
  else if (get(h, MY_GO, 2U) == 0U) st.start = 0U;   /* the guest code has taken it, or a demonstration came first */
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  const uint32_t state = get(h, SHIP_STATE, 2U);
  if (row == ITEM_SHIELD && state != SHIP_LOST && get(h, SHIELD, 2U) < 3U) return wr(h, SHIELD, 2U, 3U) == 0 ? 1U : 0U;
  if (row == ITEM_CLAW && state == SHIP_FLIES) return wr(h, SHIP_STATE, 2U, SHIP_CLAW) == 0 ? 1U : 0U;
  return 0U;
}
/* st.game[0]: the ships that are kept, plus one. */
static uint32_t game_word_max(uint32_t i) { return i == 0U ? SHIPS_MAX + 1U : 0U; }
static void game_keep(const SegaModHost *h) {
  const uint32_t ships = get(h, SHIPS, 2U), arms = st.option[ITEM_WEAPONS];
  if (st.option[ITEM_SHIPS] == 0U || get(h, OVER, 2U) != 0U) st.game[0] = 0U;
  else if (ships < SHIPS_MAX && ships + 1U > st.game[0]) st.game[0] = ships + 1U;
  else if (st.game[0] != 0U && ships != st.game[0] - 1U) (void)wr(h, SHIPS, 2U, st.game[0] - 1U);
  if (get(h, MY_WEAPONS, 2U) != arms) (void)wr(h, MY_WEAPONS, 2U, arms);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_ship = UNKNOWN, g_shield, g_score;
static void game_forget(void) { g_ship = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t ship = get(h, SHIP_STATE, 2U), shield = get(h, SHIELD, 2U), score = get(h, SCORE, 4U);
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U && g_ship != UNKNOWN) {
    const uint32_t more = score > g_score ? score - g_score : 0U;
    if (ship == SHIP_LOST && g_ship != SHIP_LOST) feel(h, 65535U, 50000U, 700U);
    else if (shield < g_shield && shield < 3U) feel(h, 40000U, 40000U, 200U);
    else if (more >= 3000U && more < 100000U) feel(h, 60000U, 40000U, 600U);        /* a boss, a great machine */
    else if (more >= 100U && more < 3000U) feel_lightly(h, 16000U + more * 10U, 14000U, more >= 500U ? 160U : 70U);
  }
  g_ship = ship; g_shield = shield; g_score = score;
}

/* ------------------------------------------------------------------------------------------------------------ the stage beside the picture */
#define WINDOW_COLS 60
#define WINDOW_ROWS 64
#define VALID_LEFT 4           /* cells beside the camera's column that the VDP's own plane surely holds, whichever way the stage goes */
#define VALID_RIGHT 42
#define BAR_LINES 32
static uint16_t g_words[WINDOW_COLS * WINDOW_ROWS];

/* The word of world cell (c, r) of a plane in the game's own map. */
static uint32_t map_word(const uint8_t *ram, uint32_t plane, int32_t c, int32_t r) {
  const uint32_t x = (uint32_t)c, y = (uint32_t)r;
  const uint32_t block = plane == 0U ? ram[0x4000U + ((x >> 2U) & 511U) * 16U + ((y >> 2U) & 15U)] : ram[0x6000U + ((x >> 2U) & 1023U) * 8U + ((y >> 2U) & 7U)];
  return (rd16(ram + (plane == 0U ? 0U : 0x2000U) + block * 32U + (y & 3U) * 8U + (x & 3U) * 2U) & 0x39FFU) | (ram[0xF152U + plane] != 0U ? 0x8000U : 0U);
}

/* One plane. A line that is scrolled by the camera shows the map, so its far columns are taken from there; every other line (water, clouds) shows the VDP's own plane, which goes around. */
static void serve(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t left) {
  const int32_t cx = (int32_t)(ram16(v, plane == 0U ? 0xF176U : 0xF17AU) >> 2), cy = (int32_t)(ram16(v, plane == 0U ? 0xF178U : 0xF17CU) >> 2);
  uint8_t rows[PICTURE_H / 8];
  int32_t seen_from = 0, y, hs0 = 0, vs, low = 0, high = 0, first_col, first_row, tall, c, i;
  uint32_t any = 0U;
  if (plane == 1U && ram16(v, 0xF150U) != 0U) { serve_plane(r, plane); return; }
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t hs = 0, off;
    uint32_t fits = 0U;
    if (y >= BAR_LINES && vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &hs) == 0) {
      off = ((-hs - cx + 256) & 511) - 256;   /* the frame can be a few pixels behind the camera of the work RAM */
      if (off >= -32 && off <= 32) {
        if (any == 0U) { hs0 = hs; seen_from = (cx + off) >> 3; }
        fits = hs == hs0 && vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, plane, 0U, &vs) == 0 ? 1U : 0U;
        if (fits != 0U) {
          const int32_t from = any == 0U || y + vs < low ? y + vs : low, to = any == 0U || y + vs > high ? y + vs : high;
          if (to - from >= (WINDOW_ROWS - 2) * 8) fits = 0U;
          else { low = from; high = to; any = 1U; }
        }
      }
    }
    if (fits == 0U) rows[y / 8] = (uint8_t)(rows[y / 8] | (1U << ((uint32_t)y & 7U)));
  }
  (void)r->scenery_generic_rows(plane, rows, PICTURE_H, PICTURE_H / 8U);
  if (any == 0U) return;
  first_col = (-left - hs0) >> 3; first_row = low >> 3; tall = (high >> 3) - first_row + 1;
  for (i = 0; i < tall; ++i) {
    const int32_t row = first_row + i, map_row = (cy >> 3) + (((row - (cy >> 3) + 2) & 31) - 2);
    for (c = 0; c < WINDOW_COLS; ++c) {
      const int32_t col = first_col + c, world = seen_from + col - ((-hs0) >> 3), held = world - (cx >> 3);
      uint32_t word;
      if (world < 0) word = map_word(v->work_ram, plane, -1 - world, map_row) ^ 0x0800U;   /* before the stage begins: its mirror image */
      else word = held >= -VALID_LEFT && held <= VALID_RIGHT ? cell_word(v, plane, row, col) : map_word(v->work_ram, plane, world, map_row);
      g_words[i * WINDOW_COLS + c] = (uint16_t)word;
    }
  }
  (void)r->scenery_window(plane, first_col, first_row, WINDOW_COLS, (uint32_t)tall, g_words);
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The window plane over the first 32 lines holds three panels (score, weapons, ships) and two sprites (the mark on the weapon, the speed). The wide bar is drawn whole: the panels at the left end, in the middle and at the
 * right end of the view, a girder between them. */
#define BAR_HALF 160
#define BAR_VIEW_HALF (BAR_HALF + SIDE_MAX)
#define PANEL_2 128
#define PANEL_3 256
static uint8_t g_bar[2][BAR_VIEW_HALF * BAR_LINES * 4];
static uint32_t bar_shown(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[0].registers[18] & 0x9FU) == (uint32_t)BAR_LINES / 8U && (v->lines[0].registers[17] & 0x9FU) == 0U ? 1U : 0U; }
static uint32_t girder(int32_t y) {
  static const uint8_t shade[BAR_LINES] = {0, 0, 40, 96, 150, 110, 70, 52, 44, 40, 38, 36, 34, 32, 32, 32, 32, 32, 32, 34, 36, 38, 40, 44, 52, 70, 110, 150, 96, 40, 0, 0};
  const int32_t s = shade[y];
  return rgba_of(s, s, s + (s != 0 ? 12 : 0));
}
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t wide) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U;
  const int32_t total = PICTURE_W + 2 * m, w = total / 2;
  Piece piece[80];
  uint32_t side, k, n;
  if (w > BAR_VIEW_HALF || w < BAR_HALF) return;
  n = sprites(v, piece);
  for (k = 0U; k < n; ++k) if (piece[k].y < 0 || piece[k].y + piece[k].h > BAR_LINES || (piece[k].word & 0x8000U) == 0U) piece[k].h = 0;
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < BAR_LINES; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : total - w + x;   /* the view's column, then the picture's column that is shown there */
        int32_t from = at - m;
        uint32_t c = 0U, plain = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_bar[side] + (y * w + x) * 4;
        if (wide != 0U) from = at < PANEL_2 ? at : at >= total - (PICTURE_W - PANEL_3) ? at - total + PICTURE_W : from >= PANEL_2 && from < PANEL_3 ? from : -1;
        if (from >= 0 && from < PICTURE_W) {
          for (k = 0U; k < n && c == 0U; ++k) if (piece[k].h != 0) c = piece_pixel(v, &piece[k], from - piece[k].x, y - piece[k].y);
          if (c == 0U) c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 128U + (uint32_t)(from / 8) * 2U), (uint32_t)from & 7U, (uint32_t)y & 7U);
          (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        } else plain = girder(y);
        d[0] = plain != 0U ? (uint8_t)(plain >> 24) : rgb[0]; d[1] = plain != 0U ? (uint8_t)(plain >> 16) : rgb[1]; d[2] = plain != 0U ? (uint8_t)(plain >> 8) : rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, BAR_LINES, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, BAR_LINES, g_bar[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the hull */
/* The hull of a great ship: plates in blue steel, a lit duct along the picture, rows of windows. */
static uint32_t hull(int32_t u, int32_t y, uint32_t right) {
  const int32_t plate = (y + u / 2 + (right != 0U ? 20 : 0)) % 44, seam = (u - 16) % 26, grain = (u * 7 + y * 13) % 5, window = (y + 11) % 44, far = u / 3;
  int32_t red, green, blue;
  if (u < 2) return u == 0 ? 0x02040AFFU : 0x88B8E8FFU;
  if (u < 5) return 0x182438FFU;
  if (u < 9) { const int32_t glow = 60 - 12 * (u < 7 ? 6 - u : u - 7) + ((y / 4) % 6 == 0 ? -50 : 0); return rgba_of(24 + glow / 2, 110 + glow, 190 + glow); }
  if (u < 12) return 0x182438FFU;
  if (u < 14) return u == 12 ? 0x7088A8FFU : 0x060A14FFU;
  red = 50 - far; green = 62 - far; blue = 88 - far;
  if (plate == 0) { red += 44; green += 48; blue += 54; }
  else if (plate == 1 || seam == 0) { red -= 30; green -= 34; blue -= 40; }
  else if (seam == 1) { red += 16; green += 18; blue += 22; }
  if (window > 18 && window < 23 && u > 22 && seam > 5 && seam < 20 && seam % 5 != 0) return ((y + 11) / 44 + (u - 16) / 26 * 3 + seam / 5) % 4 != 0 ? rgba_of(255, 214 - window, 120) : rgba_of(40, 44, 60);
  return rgba_of(red + grain, green + grain, blue + grain);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  if (f == NULL) return;
  v = f->frame;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 24);
  if (m == 0) return;
  if (ram16(v, MY_PLAY) == 1U && v->width == (uint32_t)PICTURE_W && bar_shown(v) != 0U) {
    (void)f->render->scene("stage", 5U);
    (void)f->render->view_left((uint32_t)placement(m, 0, -SIDE_MAX, PICTURE_W + SIDE_MAX), (uint32_t)m);   /* the stage goes on to both sides */
    serve(f->render, v, f->vdp, 0U, m);
    serve(f->render, v, f->vdp, 1U, m);
    draw_bar(f->render, v, f->vdp, m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, hull, m, brightness(v, f->vdp)); }
}
