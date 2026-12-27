/* Ecco: The Tides of Time (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest routines (src/widescreen.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the level and its backdrop: the game keeps the 512 pixels of both planes current around the picture, and the guest routines keep those inside the level, so the VDP's own words are the level;
 * (2) the rest of the 1024 pixels of sea bed that a stage seen from behind the dolphin and the title keep on the backdrop's plane;
 * (3) the health and air bars, the pause sign and the rings of a stage at the ends of the view;
 * (4) around a picture that is no wider than the screen its own backdrop, as in a mirror;
 * (5) a pause menu over the game's own pause, and a level choice on the title.
 *
 * The work-RAM facts come from the ROM image and from watched work memory: 0xFFA570 = the level's list of graphics (0 on the title), 0xFFA58A = what a frame does after its interrupt (a stage seen from behind sets its colours line by line), 0xFFA7D0 = the level,
 * 0xFFA7E6 = a demonstration, 0xFFAA14/16/18 = the dolphin's state, health and air, 0xFFAD9C = the camera, 0xFFADCC.. = a place to begin at, 0xFFADD7 = the pause, 0xFFAE50 = nothing hurts, 0xFFDCC6.. = the level's plane with its width in blocks of 128 pixels. */
#define MENU_TITLE "THE TIDES OF TIME"
#define MOD_ID "ecco-the-tides-of-time-widescreen"
#define PICK_HINT "C  CHOOSE A LEVEL"
#define GO_CHOICES 37U
#define LIT_CELLS 40U
#define HUD_PIECES 14U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_HEALTH, ITEM_AIR, ITEM_REFILL, MENU_ITEMS };

/* The panel: moonlight on deep water. */
#define BRIGHT 0xF8F0FFFFU
#define WHITE 0xC8D8F8FFU
#define DIM 0x90A8F0FFU
#define SHADE 0x000010FFU
#define RULE 0x4860C8FFU
#define CURSOR 0x5088F868U
#define PANEL_TOP 0x283890U
#define PANEL_END 0x080830U
#define PANEL_LINE 0xA0B0F8FFU
#define PANEL_INNER 0x3848A8FFU
#include "src/kit.h"

#define CLOCK 0xA7C8U         /* the frames since the level began */
#define LEVEL 0xA7D0U
#define DEMO 0xA7E6U
#define RECORD 0xA570U        /* the level's own list of graphics; 0 on the title and on pages without a level */
#define COLOURS 0xA58AU       /* what a frame does after its interrupt; a stage seen from behind the dolphin sets its colours line by line */
#define DOLPHIN 0xAA14U
#define HEALTH 0xAA16U
#define AIR 0xAA18U
#define PLACE 0xADCCU
#define PAUSED 0xADD7U
#define SHIELD 0xAE50U        /* nothing hurts: the cave of the title, demonstrations, scenes */
#define LEVEL_PLANE 0xDCC6U   /* the level's plane: + 0x1A its width in blocks of 128 pixels */
#define CAMERA_X 0xAD9CU
#define LEVEL_CAVE 8U
#define LEVEL_QUEEN 45U
#define QUEEN_COLS 60         /* the columns of her backdrop; behind them the plane holds parts of another picture */
#define SHAFT_COLS 40
#define LEVEL_CHOSEN 0xFEU     /* the way from the cave to the password screen */
#define CHOSEN_MARK 0x4000U   /* and a level: what the guest routine at the password screen takes as the password's level */
#define LEAVES 0x3000U         /* the dolphin leaves the level now */
#define HEALTH_FULL 0x38U
#define AIR_FULL 0x380U
#define RECORD_CAVE 0x10B946U
#define RECORD_STARS 0x1BD9C8U
#define COLOURS_STAGE 0xD87CCU
#define MAP_SPRITES 0x54U      /* register 5 while the echo map is shown: its sprite table is not the level's */
#define FIRST_SPRITE 0xA200U  /* the sprite table's copy: while a stage stands still, its first entry is a part of the pause sign, 16 x 8 pixels at x 269 */
#define SIGN_SIZE 4U
#define SIGN_X 0x18DU
#define STAGE_HEALTH 0xD62AU  /* a stage has its own health; at 0 it ends, and without all rings the game goes back to LAST_LEVEL */
#define STAGE_FULL 0x140U
#define LAST_LEVEL 0xA7E0U
#define KEPT_LEVELS 0xD30EU   /* the copy of LEVEL and LAST_LEVEL that a stage within a level puts back at its end */
#define CHOSEN 0xA7EEU        /* no code of the game uses this word */

static const char *const k_level_names[GO_CHOICES] = {
  "HOME BAY", "CRYSTAL SPRINGS", "FAULT ZONE", "TWO TIDES", "SKYWAY", "SKY TIDES", "TUBE OF MEDUSA", "SKYLANDS", "FIN TO FEATHER", "EAGLE'S BAY", "ASTERITE'S CAVE", "MAZE OF STONE", "FOUR ISLANDS",
  "SEA OF DARKNESS", "VENTS OF MEDUSA", "GATEWAY", "SEA OF BIRDS", "MORAY ABYSS", "THE EYE", "BIG WATER", "DEEP RIDGE", "THE HUNGRY ONES", "SECRET CAVE", "LUNAR BAY", "VORTEX ARRIVED", "GRAVITORBOX",
  "GLOBE HOLDER", "DARK SEA", "NEW MACHINE", "VORTEX QUEEN", "BLACK CLOUDS", "ASTERITE'S HOME", "AQUA TUBEWAY", "FISH CITY", "CITY OF FOREVER", "EPILOGUE", "ATLANTIS"};
static const uint8_t k_level_ids[GO_CHOICES] = {14U, 16U, 17U, 9U, 20U, 28U, 25U, 24U, 23U, 22U, 21U, 13U, 12U, 15U, 11U, 18U, 3U, 29U, 2U, 46U, 1U, 5U, 4U, 38U, 26U, 37U, 7U, 39U, 40U, 45U, 35U, 30U, 27U, 33U, 34U, 31U, 32U};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_level_names, GO_CHOICES, 0U}, {"STATUS BARS", ROW_CHOICE, k_hud_names, 3U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"ENDLESS HEALTH", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS AIR", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL HEALTH AND AIR", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t game_in_play(const SegaModHost *h) { return get(h, LEVEL, 1U) < 0x30U && get(h, RECORD, 4U) != 0U && get(h, DEMO, 1U) == 0U && get(h, SHIELD, 1U) == 0U ? 1U : 0U; }
static uint32_t in_stage(const SegaModHost *h) { return get(h, COLOURS, 4U) == COLOURS_STAGE ? 1U : 0U; }
static uint32_t health_now(const SegaModHost *h) { return get(h, in_stage(h) != 0U ? STAGE_HEALTH : HEALTH, 2U); }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSED, 1U) == 1U || (in_stage(h) != 0U && get(h, FIRST_SPRITE + 2U, 1U) == SIGN_SIZE && get(h, FIRST_SPRITE + 6U, 2U) == SIGN_X) ? 1U : 0U; }
static uint32_t game_cave(const SegaModHost *h) { return get(h, LEVEL, 1U) == LEVEL_CAVE && get(h, RECORD, 4U) == RECORD_CAVE && get(h, DEMO, 1U) == 0U && get(h, SHIELD, 1U) != 0U && get(h, CLOCK, 2U) > 16U ? 1U : 0U; }
static uint32_t g_sea;   /* the last frame was the title's wide sea: after a demonstration only the picture tells it, the level's list stays */
static uint32_t game_title(const SegaModHost *h) { return get(h, RECORD, 4U) == 0U || g_sea != 0U || game_cave(h) != 0U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t id = get(h, LEVEL, 1U);
  uint32_t n;
  for (n = GO_CHOICES - 1U; n != 0U && k_level_ids[n] != id; --n) { }
  return n;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_level_names[game_here(h)]); }

/* The game leaves a level when the dolphin has gone through its end: the next level's number, no place in it, and the two flags of a dolphin that is out of the picture. */
static uint32_t leave_for(const SegaModHost *h, uint32_t level) {
  if (wr(h, LEVEL, 1U, level) != 0) return 1U;
  (void)wr(h, PLACE, 4U, UNKNOWN);
  (void)wr(h, PLACE + 4U, 4U, UNKNOWN);
  (void)wr(h, PLACE + 8U, 2U, 0xFFFFU);
  if (in_stage(h) != 0U) { (void)wr(h, LAST_LEVEL, 1U, level); (void)wr(h, KEPT_LEVELS, 2U, level << 8U | level); (void)wr(h, STAGE_HEALTH, 2U, 0U); }   /* a stage ends, and the game goes "back" */
  else (void)wr(h, DOLPHIN, 2U, get(h, DOLPHIN, 2U) | LEAVES);
  return 1U;
}
static uint32_t game_go(const SegaModHost *h, uint32_t n) { return health_now(h) == 0U ? 0U : leave_for(h, k_level_ids[n]); }
/* The title leads into a cave whose songs lead to a new game or to the password; the choice leaves it the way to the password. */
static uint32_t g_clock;
static void game_start(const SegaModHost *h, uint32_t n) {
  const uint32_t clock = get(h, CLOCK, 2U), runs = clock == g_clock + 1U ? 1U : 0U;   /* while the cave is loaded the clock stands, with the count of the last demonstration */
  g_clock = clock;
  if (st.pick == 0U && runs != 0U && game_cave(h) != 0U) { (void)wr(h, CHOSEN, 2U, CHOSEN_MARK | k_level_ids[n]); (void)leave_for(h, LEVEL_CHOSEN); st.start = 0U; }
}

static void refill(const SegaModHost *h, uint32_t health, uint32_t air) {   /* never revives */
  const uint32_t now = health_now(h), breath = get(h, AIR, 2U), stage = in_stage(h), full = stage != 0U ? STAGE_FULL : HEALTH_FULL;
  if (now == 0U) return;
  if (health != 0U && now < full) (void)wr(h, stage != 0U ? STAGE_HEALTH : HEALTH, 2U, full);
  if (air != 0U && breath < AIR_FULL) (void)wr(h, AIR, 2U, AIR_FULL);
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) { if (row != ITEM_REFILL) return 0U; refill(h, 1U, 1U); return 1U; }
static uint32_t game_word_max(uint32_t i) { (void)i; return 0U; }
static void game_keep(const SegaModHost *h) { if (st.option[ITEM_HEALTH] != 0U || st.option[ITEM_AIR] != 0U) refill(h, st.option[ITEM_HEALTH], st.option[ITEM_AIR]); }

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_health = UNKNOWN, g_air = UNKNOWN, g_level = UNKNOWN;
static void game_forget(void) { g_health = g_air = g_level = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t health = health_now(h), air = get(h, AIR, 2U), level = get(h, LEVEL, 1U), where = level | in_stage(h) << 8U;
  if (get(h, DEMO, 1U) != 0U || get(h, RECORD, 4U) == 0U || get(h, SHIELD, 1U) != 0U || level >= 0x30U || (health == 0U && g_health == UNKNOWN)) { game_forget(); return; }
  if (quiet == 0U && g_health != UNKNOWN && where == g_level) {
    if (health == 0U && g_health != 0U) feel(h, 65535U, 32000U, 700U);                           /* the end of a try */
    else if (health + 1U < g_health) feel(h, 40000U, 52000U, 220U);                              /* bitten, stung or crushed */
    else if (health < g_health) feel_lightly(h, 26000U, 12000U, 120U);                           /* no air left: the health goes bit by bit */
    else if (health > g_health && st.option[ITEM_HEALTH] == 0U) feel_lightly(h, 0U, 24000U, 70U);   /* a fish, a healing song */
    else if (air > g_air + 16U && st.option[ITEM_AIR] == 0U) feel_lightly(h, 12000U, 20000U, 110U);   /* a breath */
  }
  g_health = health; g_air = air; g_level = where;
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
/* The picture's own nearest columns as in a mirror, beside it: the backdrop's for a one-screen picture, and both planes' for the lines of a stage whose picture is only 320 pixels wide (the water above, the surf and a night's sky). A stage's sea floor is 1024 pixels wide and is served from the plane. */
static uint32_t line_ends(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t y) {
  int32_t x;
  uint32_t left = 0U, right = 0U, beside = 0U;
  for (x = 0; x < 16; ++x) { left |= plane_pixel(v, vdp, 0U, x, y); right |= plane_pixel(v, vdp, 0U, PICTURE_W - 1 - x, y); }
  if (left != 0U && right != 0U) return 1U;
  for (x = 0; x < 16; ++x) { left |= plane_pixel(v, vdp, 1U, x, y); right |= plane_pixel(v, vdp, 1U, PICTURE_W - 1 - x, y); beside |= plane_pixel(v, vdp, 1U, PICTURE_W + x, y); }
  return left != 0U && right != 0U && beside == 0U ? 1U : 0U;
}
/* The echo map stands on the front plane, which hides the backdrop at the picture's edges: its outer 16 columns go on there and back again, water and the ends of its golden frame. */
#define EDGE_COLS 16
static uint32_t front_framed(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  int32_t x, y, full = 0;
  for (y = 0; y < PICTURE_H; y += 8) {
    uint32_t whole = 1U;
    for (x = 0; x < EDGE_COLS && whole != 0U; x += 3) if (plane_pixel(v, vdp, 0U, x, y) == 0U || plane_pixel(v, vdp, 0U, PICTURE_W - 1 - x, y) == 0U) whole = 0U;
    full += (int32_t)whole;
  }
  return full >= 26 ? 1U : 0U;   /* of 28 lines */
}
static void draw_mirror(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t stage) {
  uint8_t shown[PICTURE_H];
  const uint32_t framed = stage == 0U ? front_framed(v, vdp) : 0U;
  uint32_t right;
  int32_t x, y;
  for (y = 0; y < PICTURE_H; ++y) shown[y] = stage == 0U || line_ends(v, vdp, y) != 0U ? 0xFFU : 0U;
  for (right = 0U; right < 2U; ++right) {
    for (y = 0; y < PICTURE_H; ++y)
      for (x = 0; x < m; ++x) {
        uint8_t *d = g_side[right] + ((size_t)y * (size_t)m + (size_t)x) * 4U;
        int32_t in = right != 0U ? x : m - 1 - x, from;   /* counted from the picture's edge */
        uint32_t b;
        if (framed != 0U) { in %= 2 * EDGE_COLS; if (in >= EDGE_COLS) in = 2 * EDGE_COLS - 1 - in; }
        from = right != 0U ? PICTURE_W - 1 - in : in;
        b = stage != 0U || framed != 0U ? plane_pixel(v, vdp, 0U, from, y) : 0U;
        if (b == 0U) b = plane_pixel(v, vdp, 1U, from, y);
        (void)vdp->cram_rgb(v->lines[y].cram, b != 0U ? b & 63U : v->lines[y].registers[7] & 63U, d);
        d[3] = shown[y];
      }
    if (layer_open(r, right != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)m, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, PICTURE_H, g_side[right], (uint32_t)m * 4U);
  }
}

/* The front plane of the 1024-pixel pictures holds the title's words and parts of the next things beside the picture: there it is answered with an empty cell. */
#define EMPTY_COLS 64U
#define EMPTY_ROWS 64
static uint16_t g_empty[EMPTY_COLS * EMPTY_ROWS];
static void front_empty(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  int16_t delta[PICTURE_H];
  int32_t hs = 0, vs = 0, y, top = 0, bottom = 0;
  uint32_t cell, i;
  for (cell = 0U; cell < 0x600U; ++cell) {
    for (i = 0U; i < 32U && v->vram[cell * 32U + i] == 0U; ++i) { }
    if (i == 32U) break;
  }
  if (cell == 0x600U) return;
  for (y = 0; y < PICTURE_H; ++y) {   /* each line has its own scroll in a stage: all are counted from the picture's edge */
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 0U, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, 0U, 0U, &vs) != 0) return;
    delta[y] = (int16_t)(hs >> 3);
    if (y == 0 || (y + vs) >> 3 < top) top = (y + vs) >> 3;
    if (y == 0 || (y + vs) >> 3 > bottom) bottom = (y + vs) >> 3;
  }
  for (i = 0U; i < EMPTY_COLS * EMPTY_ROWS; ++i) g_empty[i] = (uint16_t)cell;
  (void)r->scenery_window(0U, -10, top, EMPTY_COLS, EMPTY_ROWS, g_empty);
  if (bottom >= top + EMPTY_ROWS) (void)r->scenery_window(0U, -10, bottom + 1 - EMPTY_ROWS, EMPTY_COLS, EMPTY_ROWS, g_empty);
  (void)r->scenery_row_origin(0U, delta, PICTURE_H, (uint32_t)sizeof delta);
}

/* How many columns of the backdrop's plane hold a picture: some backdrops are 320 or 448 pixels wide and leave the rest of their 512 empty. */
static int32_t backdrop_cols(const SegaGenesisFrameView *v) {
  int32_t cols = 64, row, first, seen = 0;
  uint32_t blank = cell_word(v, 1U, 8, 63);
  if (v->work_ram[LEVEL] == LEVEL_QUEEN) return QUEEN_COLS;
  for (first = 63; first >= 40; --first) {
    for (row = 4; row < 26 && cell_word(v, 1U, row, first) == blank; ++row) { }
    if (row < 26) break;
    cols = first;
  }
  for (row = 4; row < 26; ++row) seen += cell_word(v, 1U, row, 38) != blank ? 1 : 0;
  return seen > 10 && (cols == 40 || cols == 56) ? cols : 64;
}

/* The backdrop with its empty columns answered by the picture's own nearest ones, as in a mirror. A line may scroll by its own distance, so each is counted from the one of the middle line. */
#define BACK_COLS 96
#define BACK_ROWS 42
static uint16_t g_back[BACK_COLS * BACK_ROWS];
static uint32_t serve_backdrop(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t cols) {
  int16_t delta[PICTURE_H];
  int32_t y, c, row, hs = 0, vs = 0, middle, least = 0, most = 0, x0, y0;
  if (vdp->read_hscroll(v->vram, v->lines[112].registers, 1U, 112U, &hs) != 0 || vdp->read_vscroll(v->lines[112].vsram, v->lines[112].registers, 1U, 1U, &vs) != 0) return 0U;
  middle = ((-hs + 128) & 511) - 128;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t near;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &hs) != 0) return 0U;
    near = middle + ((((-hs - middle) & 511) ^ 256) - 256);
    delta[y] = (int16_t)((near + hs) / 8);
    if (near - middle < least) least = near - middle;
    if (near - middle > most) most = near - middle;
  }
  if (most - least > 176) return 0U;
  x0 = (middle + least - 2 * SIDE_MAX) >> 3; y0 = (vs >> 3) - 6;
  for (row = 0; row < BACK_ROWS; ++row)
    for (c = 0; c < BACK_COLS; ++c) {
      const int32_t col = x0 + c, in = col & 63, right = col * 8 - middle >= PICTURE_W / 2 ? 1 : 0;
      const int32_t from = in < cols ? in : right != 0 ? 2 * cols - 1 - in : 63 - in;
      g_back[row * BACK_COLS + c] = (uint16_t)(cell_word(v, 1U, y0 + row, from) ^ (in < cols ? 0U : 0x0800U));
    }
  (void)r->scenery_window(1U, x0, y0, BACK_COLS, BACK_ROWS, g_back);
  (void)r->scenery_row_origin(1U, delta, PICTURE_H, (uint32_t)sizeof delta);
  return 1U;
}

/* The bars and the pause sign: small sprites near the head of the table, at the right of the picture. Where a level scrolls in strips, the game hides the picture's first 16 pixels behind plain sprites: those are left out too. */
static uint32_t bar_pieces(const SegaGenesisFrameView *v, HudPiece *out, uint32_t *bars, uint32_t stage) {
  Piece p[80];
  const uint32_t n = sprites(v, p);
  uint32_t i, k = 0U;
  for (i = 0U; i < n && k < HUD_PIECES; ++i) {
    const int32_t line = p[i].y - 10;
    if (stage != 0U && line == 0 && p[i].w == 16 && p[i].h == 16 && p[i].x >= 9 && p[i].x <= 87 && (p[i].x - 9) % 13 == 0) { out[k].p = p[i]; out[k].right = 0U; ++k; continue; }   /* the rings still to swim through */
    if (p[i].h != 8 || p[i].x < 246 || p[i].x + p[i].w > 316 || (p[i].word & 0xE000U) != 0xE000U || (line != 0 && line != 10 && line != 18 && line != 26 && line != 34)) continue;
    out[k].p = p[i]; out[k].right = 1U; ++k;
  }
  *bars = k;
  for (i = 0U; i < n && i < 10U && (v->lines[0].registers[11] & 4U) != 0U; ++i)
    if (p[i].x == -1 && p[i].w == 16 && p[i].h == 32) { out[k].p = p[i]; out[k].right = 0U; ++k; }
  return k;
}
static void draw_bars(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t stage) {
  HudPiece list[HUD_PIECES + 10U];
  uint32_t n, bars;
  if (hud_can_move(r) == 0U) return;
  n = bar_pieces(v, list, &bars, stage);
  if (st.option[ITEM_HUD] == HUD_WIDE && bars != 0U) hud_move(r, v, vdp, list, bars);
  else if (n != 0U && layer_open(r, 0U, 1U, 0, 0, 1U, 1U, 0U) != 0U) {   /* sprites are left out only together with something drawn: here one clear pixel */
    static const uint8_t clear[4] = {0U, 0U, 0U, 0U};
    (void)r->overlay_bitmap(0, 0, 1U, 1U, clear, 4U);
    if (st.option[ITEM_HUD] == HUD_OFF) hud_leave_out(r, list, bars);
  }
  if (n > bars) hud_leave_out(r, list + bars, n - bars);
}

/* Where a level scrolls in strips, the VDP has no scroll of its own for the strip that is partly shown at the picture's left edge. Without the plain sprites before it, it goes on with its neighbour's. */
static void serve_edge_strip(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  uint32_t plane;
  if (vdp->vscroll_is_per_column(v->lines[8].registers) == 0 || r->size < offsetof(SegaGenesisRenderApi, scenery_column_scroll) + sizeof r->scenery_column_scroll || r->scenery_column_scroll == NULL) return;
  for (plane = 0U; plane < 2U; ++plane) {
    int32_t vs = 0;
    int16_t value;
    if (vdp->read_vscroll(v->lines[8].vsram, v->lines[8].registers, plane, 0U, &vs) != 0) return;
    value = (int16_t)vs;
    (void)r->scenery_column_scroll(plane, -1, &value, 1U);
  }
}

static void draw_level(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const int32_t wide = (int32_t)ram16(v, LEVEL_PLANE + 0x1AU) * 128, near = (int32_t)ram16(v, CAMERA_X), cols = backdrop_cols(v);
  int32_t hs = 0, cam, left;
  if (vdp->read_hscroll(v->vram, v->lines[100].registers, 0U, 100U, &hs) != 0) return;
  cam = near + ((((-hs - wide - near) & 511) ^ 256) - 256);   /* the frame shows the camera of its own scroll, not the next one; the game counts a level's own width in */
  left = cols == SHAFT_COLS ? m : placement(m, cam, 0, wide);   /* a shaft is a picture of the screen's width */
  (void)r->view_left((uint32_t)(left < 0 ? 0 : left > 2 * m ? 2 * m : left), (uint32_t)m);
  serve_plane(r, 0U);
  if (cols == 64 || serve_backdrop(r, v, vdp, cols) == 0U) serve_plane(r, 1U);
  serve_edge_strip(r, v, vdp);
  draw_bars(r, v, vdp, 0U);
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t record, wide, cave, planes, stage;
  (void)&draw_sides; (void)&rgba_of;   /* the kit's drawn walls: every picture of this game goes on by itself */
  if (f == NULL) return;
  v = f->frame;
  record = ram16(v, RECORD) << 16U | ram16(v, RECORD + 2U); wide = ram16(v, LEVEL_PLANE + 0x1AU); planes = (uint32_t)v->lines[0].registers[16] & 0x33U;
  stage = (ram16(v, COLOURS) << 16U | ram16(v, COLOURS + 2U)) == COLOURS_STAGE && planes == 3U ? 1U : 0U;
  cave = stage == 0U && record == RECORD_CAVE && v->work_ram[LEVEL] == LEVEL_CAVE && v->work_ram[SHIELD] != 0U && v->work_ram[DEMO] == 0U ? 1U : 0U;
  g_sea = planes == 3U && stage == 0U ? 1U : 0U;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if ((cave != 0U || g_sea != 0U) && brightness(v, f->vdp) > 128U) draw_pick(f->render, cave != 0U ? 6 : PICTURE_H - PICK_H - 6);   /* the cave has its signs at the top */
  if (m == 0) return;
  if (planes == 3U) {   /* 1024 pixels of sea: the title, and a stage seen from behind the dolphin */
    (void)f->render->scene("stage", 5U);
    serve_plane(f->render, 1U);
    front_empty(f->render, v, f->vdp);
    if (stage != 0U) { draw_mirror(f->render, v, f->vdp, m, 1U); draw_bars(f->render, v, f->vdp, 1U); }
  } else if (record != 0U && ((uint32_t)v->lines[0].registers[5] & 0x7FU) == MAP_SPRITES && front_framed(v, f->vdp) != 0U) {   /* the echo map, in the middle of a level */
    (void)f->render->scene("screen", 6U);
    draw_mirror(f->render, v, f->vdp, m, 0U);
  } else if (record != 0U && record != RECORD_STARS && (planes & 3U) == 1U && wide >= 3U && wide <= 256U) {
    (void)f->render->scene("level", 5U);
    draw_level(f->render, v, f->vdp, m);
  } else {
    (void)f->render->scene("screen", 6U);
    draw_mirror(f->render, v, f->vdp, m, 0U);
  }
}
