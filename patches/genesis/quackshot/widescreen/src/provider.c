/* QuackShot (Genesis, World, Rev A): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), a few typed ROM edits (edits/widescreen.edits) and one guest-asm block (src/pieces.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the level itself: the game keeps the whole map of an area in work RAM, and both planes are read from there. The view stays between the two ends of an area;
 * (2) everybody in it: with the edits the game's own people and things live, move and are drawn beside the old picture;
 * (3) the status panel over the whole width of the view;
 * (4) a pause menu: the game pauses with the screen of Donald's things, and B opens it there; and a choice of the stage before a new game.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xFF18 what runs (3 the plane flies to, 4 a level is loaded, 5 a level is played, 8 Donald's things, 0x0B START / OPTIONS; 0x80 in its high byte once it has been set up), 0x8FA4
 * the step of Donald's things, 0xEE5E a demonstration. 0x8F34 where in the world (1 .. 9), 0x8F74 the way in, 0x8F36 the area; 0xEEBF .. 0xEECB the places that were reached, 0xEE61 a level is entered anew, 0x8FA6 how long it
 * stays dark. 0x8F96 the power (0 .. 8), 0x8F9A the temper (0 .. 5), 0x8F98 the lives, 0x8F90 / 0x8F92 popcorn and bubble gum, 0xEEE7 Donald has the gum, 0xEE5B the panel shows them anew.
 * The two planes, 0x8500 and 0x8540: 0x00 / 0x04 the last and the first place of the camera, 0x10 the screens of the area (32 in a row, one byte each), 0x14 what each screen is made of (16 x 16 blocks), 0x18 the blocks (2 x 2 cells),
 * 0x20 / 0x24 the camera.
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "QUACKSHOT"
#define MOD_ID "quackshot-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 47U
#define GO_PAUSED 0
#define LIT_CELLS 8U
#define GAME_EVERY_FRAME every_frame
enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_POWER, ITEM_LIVES, ITEM_AMMO, ITEM_REFILL, MENU_ITEMS };
/* The panel: the green frame of the game's own boxes. */
#define BRIGHT 0xFFE840FFU
#define WHITE 0xF0F0F0FFU
#define DIM 0xA8C8A0FFU
#define SHADE 0x080808FFU
#define RULE 0x408840FFU
#define CURSOR 0x50A84880U
#define PANEL_TOP 0x202820U
#define PANEL_END 0x0C100CU
#define PANEL_LINE 0x70C868FFU
#define PANEL_INNER 0x286028FFU
#include "src/kit.h"

#define RUNS 0xFF18U
#define FLIES 3U
#define LOADS 4U
#define PLAYS 5U
#define THINGS 8U
#define CHOOSES 0x800BU         /* START / OPTIONS */
#define THINGS_STEP 0x8FA4U
#define DEMO 0xEE5EU
#define WORLD 0x8F34U
#define WAY_IN 0x8F74U
#define AREA 0x8F36U
#define REACHED 0xEEBFU
#define REACHED_N 13U
#define ANEW 0xEE61U
#define DARK 0x8FA6U
#define DYING 0xEE58U
#define POWER 0x8F96U
#define POWER_FULL 8U
#define TEMPER 0x8F9AU
#define TEMPER_FULL 5U
#define LIVES 0x8F98U
#define CORN 0x8F90U
#define GUM 0x8F92U
#define HAS_GUM 0xEEE7U
#define AMMO_FULL 99U
#define SHOW_AMMO 0xEE5BU
#define PLANES 0x8500U
#define PANEL 192              /* the first line of the status panel's window */
#define PANEL_H 32

/* Where in the world, the way in, and the area that it leads to. */
static const struct { uint8_t world, way, area; } k_go[GO_CHOICES] = {
  {1U, 0U, 0U}, {1U, 1U, 1U}, {1U, 3U, 2U},
  {2U, 0U, 0U}, {2U, 1U, 1U}, {2U, 2U, 2U}, {2U, 3U, 3U},
  {3U, 0U, 0U}, {3U, 1U, 1U}, {3U, 2U, 2U}, {3U, 3U, 3U}, {3U, 4U, 4U}, {3U, 5U, 5U}, {3U, 6U, 6U},
  {4U, 0U, 0U}, {4U, 1U, 1U}, {4U, 2U, 2U}, {4U, 3U, 3U}, {4U, 4U, 4U},
  {5U, 0U, 0U}, {5U, 1U, 1U}, {5U, 2U, 2U}, {5U, 3U, 3U},
  {6U, 0U, 0U}, {6U, 1U, 2U}, {6U, 2U, 3U}, {6U, 3U, 4U}, {6U, 4U, 5U}, {6U, 5U, 6U}, {6U, 6U, 7U}, {6U, 7U, 8U}, {6U, 8U, 1U},
  {7U, 0U, 0U}, {7U, 1U, 1U}, {7U, 2U, 2U}, {7U, 3U, 3U}, {7U, 4U, 4U}, {7U, 5U, 5U},
  {8U, 0U, 0U}, {8U, 1U, 1U}, {8U, 2U, 2U}, {8U, 3U, 3U}, {8U, 4U, 4U},
  {9U, 0U, 0U}, {9U, 1U, 1U}, {9U, 2U, 2U}, {9U, 3U, 3U}};
static const char *const k_places[GO_CHOICES] = {
  "DUCKBURG 1", "DUCKBURG 2", "DUCKBURG 3",
  "MEXICO 1", "MEXICO 2", "MEXICO 3", "MEXICO 4",
  "TRANSYLVANIA 1", "TRANSYLVANIA 2", "TRANSYLVANIA 3", "TRANSYLVANIA 4", "TRANSYLVANIA 5", "TRANSYLVANIA 6", "TRANSYLVANIA 7",
  "VIKING SHIP 1", "VIKING SHIP 2", "VIKING SHIP 3", "VIKING SHIP 4", "VIKING SHIP 5",
  "SOUTH POLE 1", "SOUTH POLE 2", "SOUTH POLE 3", "SOUTH POLE 4",
  "MAHARAJAH 1", "MAHARAJAH 2", "MAHARAJAH 3", "MAHARAJAH 4", "MAHARAJAH 5", "MAHARAJAH 6", "MAHARAJAH 7", "MAHARAJAH 8", "MAHARAJAH 9",
  "EGYPT 1", "EGYPT 2", "EGYPT 3", "EGYPT 4", "EGYPT 5", "EGYPT 6",
  "HIDEOUT 1", "HIDEOUT 2", "HIDEOUT 3", "HIDEOUT 4", "HIDEOUT 5",
  "THE ISLAND 1", "THE ISLAND 2", "THE ISLAND 3", "THE ISLAND 4"};
static const char *const k_worlds[10] = {"QUACKSHOT", "DUCKBURG", "MEXICO", "TRANSYLVANIA", "VIKING SHIP", "SOUTH POLE", "MAHARAJAH'S PALACE", "EGYPT", "HIDEOUT", "THE ISLAND"};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"STATUS PANEL", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"FULL POWER", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS AMMO", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL ALL", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
/* st.game[0]: 1 while this menu was asked for on the screen of Donald's things; st.game[1]: B was held; st.game[2]: the lives that are kept, + 1. */
static uint32_t runs(const SegaModHost *h) { return get(h, RUNS, 2U) & 0x7FFFU; }
static uint32_t game_in_play(const SegaModHost *h) { const uint32_t r = runs(h); return (r == PLAYS || r == THINGS) && get(h, DEMO, 1U) == 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return runs(h) == THINGS && st.game[0] != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, RUNS, 2U) == CHOOSES ? 1U : 0U; }
static void every_frame(const SegaModHost *h) {   /* the screen of Donald's things has no use for B */
  const uint32_t b = (st.prev & BTN_B) != 0U ? 1U : 0U, things = runs(h) == THINGS && get(h, THINGS_STEP, 2U) == 1U ? 1U : 0U;
  if (runs(h) != THINGS) st.game[0] = 0U;
  else if (things != 0U && b != 0U && st.game[1] == 0U && st.menu == 0U && st.resume_wait == 0U && st.in_play != 0U) { st.game[0] = 1U; st.pending = 1U; }
  st.game[1] = b;
}
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t world = get(h, WORLD, 2U), area = get(h, AREA, 2U);
  uint32_t i, n = 0U;
  for (i = 0U; i < GO_CHOICES; ++i) if (k_go[i].world == world && (k_go[i].area == area || k_go[i].area == 0U)) n = i;
  return n;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { const uint32_t w = get(h, WORLD, 2U); (void)append(line, 0U, cap, k_worlds[w < 10U ? w : 0U]); }
static void send(const SegaModHost *h, uint32_t n) {
  uint32_t i;
  for (i = 0U; i < REACHED_N; ++i) (void)wr(h, REACHED + i, 1U, 0U);   /* else the game enters a place again where it was left */
  (void)wr(h, WORLD, 2U, k_go[n].world); (void)wr(h, WAY_IN, 2U, k_go[n].way);
}
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES || get(h, RUNS, 2U) != PLAYS || get(h, DYING, 1U) != 0U) return 0U;
  send(h, n);
  (void)wr(h, DARK, 2U, 60U); (void)wr(h, ANEW, 1U, 1U); (void)wr(h, RUNS, 2U, LOADS);
  return 1U;
}
/* A new game goes to the chosen stage while the plane flies. */
static void game_start(const SegaModHost *h, uint32_t n) {
  const uint32_t r = runs(h);
  if (n >= GO_CHOICES || get(h, DEMO, 1U) != 0U || r == LOADS || r == PLAYS) { st.start = 0U; return; }
  if (r == FLIES) send(h, n);
}
static void fill_ammo(const SegaModHost *h) {
  uint32_t k, changed = 0U;
  for (k = 0U; k < 2U; ++k) if ((k == 0U || get(h, HAS_GUM, 1U) != 0U) && get(h, k == 0U ? CORN : GUM, 2U) < AMMO_FULL) { (void)wr(h, k == 0U ? CORN : GUM, 2U, AMMO_FULL); changed = 1U; }
  if (changed != 0U) (void)wr(h, SHOW_AMMO, 1U, 1U);
}
static uint32_t fill_power(const SegaModHost *h) {
  const uint32_t power = get(h, POWER, 2U);
  if (power == 0U || get(h, DYING, 1U) != 0U) return 0U;
  if (power < POWER_FULL) (void)wr(h, POWER, 2U, POWER_FULL);
  return 1U;
}
static uint32_t game_word_max(uint32_t i) { return i < 2U ? 1U : i == 2U ? 100U : 0U; }
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row != ITEM_REFILL || fill_power(h) == 0U) return 0U;
  fill_ammo(h);
  return 1U;
}
static void game_keep(const SegaModHost *h) {
  const uint32_t lives = get(h, LIVES, 2U);
  if (st.option[ITEM_POWER] != 0U) (void)fill_power(h);
  if (st.option[ITEM_AMMO] != 0U) fill_ammo(h);
  if (st.option[ITEM_LIVES] == 0U || lives > 99U) { st.game[2] = 0U; return; }
  if (lives + 1U > st.game[2]) st.game[2] = lives + 1U;
  if (lives + 1U < st.game[2]) (void)wr(h, LIVES, 2U, st.game[2] - 1U);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_power = UNKNOWN, g_temper = UNKNOWN, g_dying;
static void game_forget(void) { g_power = g_temper = UNKNOWN; g_dying = 0U; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t power = get(h, POWER, 2U), temper = get(h, TEMPER, 2U), dying = get(h, DYING, 1U) != 0U ? 1U : 0U;
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U) {
    if (dying != 0U && g_dying == 0U) feel(h, 65535U, 50000U, 700U);
    else if (g_power != UNKNOWN && power < g_power) feel(h, 40000U, 34000U, 250U);
    else if (g_temper != UNKNOWN && temper == TEMPER_FULL && g_temper < TEMPER_FULL) feel(h, 48000U, 52000U, 900U);   /* Donald loses it */
  }
  g_power = power; g_temper = temper; g_dying = dying;
}

/* ------------------------------------------------------------------------------------------------------------ the status panel */
/* The window plane covers the lowest lines. The host keeps a window in the middle of the view and leaves the backdrop beside it, so the panel is drawn whole: power, temper and lives at the left end, what Donald shoots with in the
 * middle and the points at the right end (or all of it in the middle); the plain blue between them goes on. */
#define LEFT_PART 160          /* the picture's columns where the three parts end */
#define MIDDLE_PART 239
#define PLAIN 122              /* a column of the panel that shows nothing */
static uint32_t window_word(const SegaGenesisFrameView *v, int32_t row, int32_t col) {
  const uint32_t base = ((uint32_t)v->lines[PANEL + 8].registers[3] & 0x3CU) << 10U;
  return rd16(v->vram + ((base + (uint32_t)row * 128U + (uint32_t)col * 2U) & 0xFFFEU));
}
static uint32_t panel_shown(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[PANEL + 8].registers[18] & 0x9FU) == 0x98U ? 1U : 0U; }
static uint8_t g_panel[2][(PICTURE_W / 2 + SIDE_MAX) * PANEL_H * 4];
static void draw_panel(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t wide) {
  const int32_t total = PICTURE_W + 2 * m, w = total / 2;
  uint32_t side;
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < PANEL_H; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : w + x, line = PANEL + y, in = at - m;
        int32_t px = PLAIN;
        uint32_t c;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_panel[side] + (y * w + x) * 4;
        if (wide == 0U) { if (in >= 0 && in < PICTURE_W) px = in; }
        else if (at < LEFT_PART) px = at;
        else if (in >= LEFT_PART && in < MIDDLE_PART) px = in;
        else if (at - 2 * m >= MIDDLE_PART) px = at - 2 * m;
        c = tile_pixel(v->vram, window_word(v, line / 8, px / 8), (uint32_t)px & 7U, (uint32_t)line & 7U);
        (void)vdp->cram_rgb(v->lines[line].cram, c != 0U ? c : (uint32_t)v->lines[line].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, PANEL, (uint32_t)w, PANEL_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, PANEL_H, g_panel[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the far right */
/* The VDP places a sprite up to 383 pixels right of the picture's left edge. At the beginning of an area the view looks 128 pixels to the right: what the game's table places in the last 64 of them (its words hold the place
 * in full) is drawn here. */
#define FAR_X 384
static uint8_t g_far[SIDE_MAX * PANEL * 4];
static uint32_t whole_x(const SegaGenesisFrameView *v, const Piece *p) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  return rd16(v->vram + ((sat + p->entry * 8U + 6U) & 0xFFFEU));
}
static void draw_far(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w) {
  Piece piece[80], far_piece[80];
  const uint32_t n = sprites(v, piece);
  uint32_t i, k = 0U, any = 0U;
  int32_t x, y;
  if (w <= 0 || w > SIDE_MAX) return;
  for (i = 0U; i < n; ++i) {
    const uint32_t raw = whole_x(v, &piece[i]);
    if (raw >= 0x1E0U && raw < 0x280U && piece[i].y < PANEL) { far_piece[k] = piece[i]; far_piece[k].x = (int32_t)raw - 128; if (far_piece[k].x + far_piece[k].w > FAR_X) ++k; }
  }
  if (k == 0U) return;
  for (y = 0; y < PANEL; ++y)
    for (x = 0; x < w; ++x) {
      uint8_t *d = g_far + (y * w + x) * 4;
      uint32_t c = 0U;
      d[0] = d[1] = d[2] = d[3] = 0U;
      for (i = 0U; i < k && c == 0U; ++i) c = piece_pixel(v, &far_piece[i], FAR_X + x - far_piece[i].x, y - far_piece[i].y);
      if (c != 0U && vdp->cram_rgb(v->lines[y].cram, c, d) == 0) { d[3] = 0xFFU; any = 1U; }
    }
  if (any != 0U && layer_open(r, 2U, 1U, 0, 0, (uint32_t)w, PANEL, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, PANEL, g_far, (uint32_t)w * 4U);
}
/* Where the view looks left instead, those would come around at its left end: they are left out. */
static void leave_far(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v) {
  Piece piece[80];
  uint8_t entry[80];
  const uint32_t n = sprites(v, piece);
  uint32_t i, k = 0U;
  for (i = 0U; i < n; ++i) if (whole_x(v, &piece[i]) >= 0x200U) entry[k++] = (uint8_t)piece[i].entry;
  if (k != 0U && hud_can_move(r) != 0U) (void)r->suppress_sprites(entry, k);
}

/* ------------------------------------------------------------------------------------------------------------ the level */
#define WIN_COLS 60
#define WIN_ROWS 30
#define ROUND_COLS 128         /* a plane whose lines scroll on their own: wherever they stand */
static uint16_t g_level[2][ROUND_COLS * WIN_ROWS];
typedef struct Level { uint32_t at, screens, made, blocks; int32_t x, y, from, to; } Level;
static Level level_of(const SegaGenesisFrameView *v, uint32_t plane) {
  Level l;
  l.at = PLANES + plane * 0x40U;
  l.to = s16(ram16(v, l.at)) + PICTURE_W; l.from = s16(ram16(v, l.at + 4U));
  l.screens = ram16(v, l.at + 0x12U); l.made = ram16(v, l.at + 0x16U); l.blocks = ram16(v, l.at + 0x1AU);
  l.y = s16(ram16(v, l.at + 0x20U)); l.x = s16(ram16(v, l.at + 0x24U));
  return l;
}
static uint32_t level_word(const uint8_t *ram, const Level *l, int32_t cx, int32_t cy) {
  const uint32_t x = (uint32_t)cx & 1023U, y = (uint32_t)(cy < 0 ? 0 : cy) & 1023U, screen = ram[(l->screens + (y >> 5U) * 32U + (x >> 5U)) & 0xFFFFU];
  const uint32_t block = ram[(l->made + screen * 256U + (y >> 1U & 15U) * 16U + (x >> 1U & 15U)) & 0xFFFFU];
  return rd16(ram + ((l->blocks + block * 8U + (y & 1U) * 4U + (x & 1U) * 2U) & 0xFFFEU));
}
/* After how many cells an area's map goes around: what the view shows before its first column (the back plane is slower than the front one and begins later; two rooms are not wider than the picture). */
static int32_t around(const uint8_t *ram, const Level *l, int32_t cy) {
  const uint32_t at = l->screens + ((uint32_t)(cy < 0 ? 0 : cy) >> 5U & 31U) * 32U;
  return ram[at & 0xFFFFU] == ram[(at + 2U) & 0xFFFFU] || ram[at & 0xFFFFU] != ram[(at + 3U) & 0xFFFFU] ? 64 : 96;
}
/* `v` rounded to the nearest multiple of `of`. */
static int32_t nearest(int32_t v, int32_t of) { const int32_t u = v + of / 2, r = ((u % of) + of) % of; return u - r; }
/* What is in the picture stays as the VDP has it (the game changes some of it there); the cells beside it come from the map. */
static void draw_level(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t left) {
  const Level l = level_of(v, plane);
  const uint16_t *reg = v->lines[PANEL / 2].registers;
  const uint32_t base = plane_base(reg, plane);
  int32_t hs[PANEL / 8], vs = 0, main_hs = 0, best = 0, i, k, x0, y0, off_x, off_y, cols = WIN_COLS, row, col;
  uint8_t own[PICTURE_H / 8];
  if (vdp->read_vscroll(v->lines[PANEL / 2].vsram, reg, plane, 0U, &vs) != 0) return;
  for (i = 0; i < PANEL / 8; ++i) if (vdp->read_hscroll(v->vram, v->lines[i * 8 + 4].registers, plane, (uint32_t)(i * 8 + 4), &hs[i]) != 0) return;
  for (i = 0; i < PANEL / 8; ++i) { int32_t same = 0; for (k = 0; k < PANEL / 8; ++k) same += hs[k] == hs[i] ? 1 : 0; if (same > best) { best = same; main_hs = hs[i]; } }
  for (i = 0; i < PICTURE_H / 8; ++i) { own[i] = i >= PANEL / 8 || hs[i] != main_hs ? 0xFFU : 0U; }
  if (plane != 0U && (reg[11] & 3U) != 0U) { for (i = 0; i < PANEL / 8; ++i) own[i] = 0U; cols = ROUND_COLS; }   /* it goes around after 512 pixels, and so do its lines */
  off_x = nearest(l.x + main_hs, 512); off_y = nearest(l.y - vs, 256);
  if (cols == ROUND_COLS) { off_x = 0; x0 = -48; } else x0 = (-main_hs - left - 8) >> 3;
  y0 = (vs >> 3) - 1;
  for (row = 0; row < WIN_ROWS; ++row)
    for (col = 0; col < cols; ++col) {
      const int32_t cx = x0 + col, cy = y0 + row, on_x = cx * 8 + main_hs, map_y = cy + off_y / 8;
      int32_t map_x = cx + off_x / 8;
      uint32_t word;
      if (cols != ROUND_COLS && on_x > -8 && on_x < PICTURE_W) word = rd16(v->vram + ((base + ((uint32_t)cy & 31U) * 128U + ((uint32_t)cx & 63U) * 2U) & 0xFFFEU));
      else {
        if (cols == ROUND_COLS) map_x &= 63;
        else if (map_x < 0) map_x += around(v->work_ram, &l, map_y);
        word = level_word(v->work_ram, &l, map_x, map_y);
      }
      g_level[plane][row * cols + col] = (uint16_t)word;
    }
  (void)r->scenery_window(plane, x0, y0, (uint32_t)cols, WIN_ROWS, g_level[plane]);
  (void)r->scenery_generic_rows(plane, own, PICTURE_H, PICTURE_H / 8U);
}

/* ------------------------------------------------------------------------------------------------------------ the boxes on green checks */
/* START / OPTIONS, the options and the screen of Donald's things: one plane holds the boxes and the checks around them, 40 cells wide. The checks go on beside them. */
static uint32_t beside_word(const SegaGenesisFrameView *v, uint32_t plane, uint32_t row, uint32_t col) { return rd16(v->vram + ((plane_base(v->lines[0].registers, plane) + (row & 31U) * 128U + (col & 63U) * 2U) & 0xFFFEU)); }
static void draw_checks(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, uint32_t plane) {
  const uint32_t a = beside_word(v, plane, 0U, 0U), b = beside_word(v, plane, 0U, 1U);
  int32_t row, col;
  if (a == b || a != beside_word(v, plane, 1U, 1U) || b != beside_word(v, plane, 1U, 0U) || b != beside_word(v, plane, 0U, 39U) || a != beside_word(v, plane, 1U, 39U)) { serve_plane(r, plane); return; }
  for (row = 0; row < WIN_ROWS + 2; ++row)
    for (col = 0; col < WIN_COLS; ++col) {
      const int32_t x = col - 10;
      g_level[plane][row * WIN_COLS + col] = (uint16_t)beside_word(v, plane, (uint32_t)row, x >= 0 && x < PICTURE_W / 8 ? (uint32_t)x : (uint32_t)x & 1U);
    }
  (void)r->scenery_window(plane, -10, 0, WIN_COLS, WIN_ROWS + 2, g_level[plane]);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void draw_hint(const SegaGenesisRenderApi *r) {   /* on the screen of Donald's things */
  static uint8_t hint[96 * 11 * 4];
  g_buf = hint; g_bw = 96; g_bh = 11;
  fill(0, 0, g_bw, g_bh, 0x101810E0U);
  text_center(2, "B  OPTIONS MENU", 1, WHITE, 0U);
  if (layer_open(r, 1U, 1U, 0, 178, 96U, 11U, 2U) != 0U) (void)r->overlay_bitmap(0, 0, 96U, 11U, hint, 96U * 4U);
}
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t what, shown;
  (void)draw_sides; (void)rgba_of; (void)hud_move;   /* of the kit: not needed here */
  if (f == NULL) return;
  v = f->frame; what = ram16(v, RUNS) & 0x7FFFU;
  shown = (v->lines[PICTURE_H / 2].registers[1] & 0x40U) != 0U ? 1U : 0U;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 2);
  else if (what == THINGS && st.in_play != 0U && st.resume_wait == 0U && ram16(v, THINGS_STEP) == 1U && shown != 0U && panel_shown(v) != 0U) draw_hint(f->render);
  if (m == 0) return;
  if (shown == 0U || v->width != (uint32_t)PICTURE_W || what != PLAYS) {
    (void)f->render->scene("screen", 6U);
    if (shown != 0U && v->width == (uint32_t)PICTURE_W) { draw_checks(f->render, v, 0U); draw_checks(f->render, v, 1U); }
    else { serve_plane(f->render, 0U); serve_plane(f->render, 1U); }
    if (shown != 0U && v->width == (uint32_t)PICTURE_W && panel_shown(v) != 0U) draw_panel(f->render, v, f->vdp, m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
    return;
  }
  (void)f->render->scene("stage", 5U);
  {
    const Level l = level_of(v, 0U);
    const int32_t left = placement(m, l.x, l.from, l.to);
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    draw_level(f->render, v, f->vdp, 0U, left);
    draw_level(f->render, v, f->vdp, 1U, left);
    if (panel_shown(v) != 0U) draw_panel(f->render, v, f->vdp, m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
    if (left >= 64) leave_far(f->render, v);
    else draw_far(f->render, v, f->vdp, PICTURE_W + 2 * m - left - FAR_X);
  }
}
