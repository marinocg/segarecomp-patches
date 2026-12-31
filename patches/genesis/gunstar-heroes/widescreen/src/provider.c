/* Gunstar Heroes (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the stage itself. The game keeps its two planes current for 64 pixels and more on both sides of the picture and draws its sprites there, so the VDP's own words are used; a column that lies further away
 *     (the view stands at a stage's end) is read from the game's own level map in work RAM, as the game would do when it gets there;
 * (2) backdrops that are only as wide as the picture (the sunset of the space port, the hall of the last fortress) go on as their own mirror image;
 *     and the walls of the railway's shafts, which end there too, go on with their own two panels, as do the stones of the pyramid's steps;
 * (3) the status bar in the corners of the whole view, over the bar's own empty cell;
 * (4) drawn hangar doors (this package's own procedural art) where a screen has nothing beside the picture: logo, title, options, story, ending and the one-screen rooms;
 * (5) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xA284 the state (8 the title, 0x20 the choice of player and weapon, 0x28 the choice of a stage, 0x34 a stage is loaded, 0x38 play) and 0xA286 its step,
 * 0xA204 the stage (a multiple of 4), 0xA212 + stage / 2 where the stage starts (0, or 4 = its last part), 0xA950 the part of the stage, 0xF705 bit 7 the pause, 0xA900 / 0xA920 the picture's and the map's camera of
 * plane A, 0xA928 the map's camera of plane B, players at 0xA400 and 0xA600: +0x24 vitality, +0x6E / +0x70 the two weapon slots.
 * The level map: 32 x 32 screens of 256 pixels (0x7000 plane A, 0x7400 plane B), each 8 x 8 blocks (0x6000, 0x6800), each 4 x 4 cells (0x4000, 0x3000).
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "GUNSTAR HEROES"
#define MOD_ID "gunstar-heroes-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 13U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_WEAPON_1, ITEM_WEAPON_2, ITEM_VITALITY, ITEM_REFILL, MENU_ITEMS };

/* The panel: the orange of the logo on gun metal. */
#define BRIGHT 0xFFC040FFU
#define WHITE 0xFFF8E8FFU
#define DIM 0xD0B8A0FFU
#define SHADE 0x180400FFU
#define RULE 0xB04818FFU
#define CURSOR 0xE0501870U
#define PANEL_TOP 0x482418U
#define PANEL_END 0x140808U
#define PANEL_LINE 0xFF7818FFU
#define PANEL_INNER 0x803010FFU
#include "src/kit.h"

#define STATE 0xA284U
#define STATE_STEP 0xA286U
#define STAGE 0xA204U
#define DONE 0xA208U           /* a bit for each of the first four stages that is cleared */
#define STARTS 0xA212U         /* one word a stage */
#define PART 0xA950U
#define PAUSE 0xF705U
#define SHAKE 0xA010U
#define PICTURE_X 0xA900U
#define PICTURE_Y 0xA904U
#define FADE 0xF75EU
#define PLAYER_1 0xA400U
#define PLAYER_2 0xA600U
#define VITALITY 0x24U
#define SLOT_1 0x6EU
#define SLOT_2 0x70U
#define IN_LOGO 0x04U
#define IN_TITLE 0x08U
#define IN_COMPANY 0x48U   /* the second logo */
#define IN_DEMO 0x14U
#define IN_CHOICE 0x20U
#define IN_STAGES 0x28U
#define IN_LOADING 0x34U
#define IN_PLAY 0x38U
#define VITALITY_FULL 100U
#define VITALITY_MAX 999U

static const char *const k_stages[GO_CHOICES] = {"PINK'S STAGE", "PINK'S BOSS", "GREEN'S STAGE", "GREEN'S BOSS", "ORANGE'S STAGE", "ORANGE'S BOSS", "BLACK'S STAGE", "BLACK'S BASE", "THE SPACE PORT", "DEEP SPACE", "DEEP SPACE END",
                                                 "THE FORTRESS", "THE LAST BOSS"};
typedef struct Place { uint8_t stage, start; } Place;
static const Place k_places[GO_CHOICES] = {{0U, 0U}, {0U, 4U}, {4U, 0U}, {4U, 4U}, {8U, 0U}, {8U, 4U}, {12U, 0U}, {12U, 4U}, {16U, 0U}, {20U, 0U}, {20U, 4U}, {24U, 0U}, {24U, 4U}};
#define WEAPONS 6U
static const char *const k_weapons[WEAPONS] = {"AS PICKED", "NONE", "FORCE", "LIGHTNING", "CHASER", "FIRE"};

static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_stages, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"WEAPON 1", ROW_CHOICE, k_weapons, WEAPONS, 0U}, {"WEAPON 2", ROW_CHOICE, k_weapons, WEAPONS, 0U}, {"FULL VITALITY", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL VITALITY", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t game_in_play(const SegaModHost *h) { return get(h, STATE, 2U) == IN_PLAY ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return (get(h, PAUSE, 1U) & 0x80U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, STATE, 2U) == IN_TITLE && get(h, FADE, 2U) == 0U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t stage = get(h, STAGE, 2U);
  uint32_t i, best = 0U;
  for (i = 0U; i < GO_CHOICES; ++i) if (k_places[i].stage == stage && (k_places[i].start == 0U || get(h, STARTS + stage / 2U, 2U) == 4U)) best = i;
  return best;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_stages[game_here(h)]); }
static void set_place(const SegaModHost *h, uint32_t n) {
  (void)wr(h, STAGE, 2U, k_places[n].stage);
  (void)wr(h, STARTS + k_places[n].stage / 2U, 2U, k_places[n].start);
  if (k_places[n].stage >= 16U) (void)wr(h, DONE, 1U, 0x0FU);   /* the game reaches these stages only when the first four are done */
}
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (game_in_play(h) == 0U || n >= GO_CHOICES) return 0U;
  set_place(h, n);
  (void)wr(h, STATE, 2U, IN_LOADING); (void)wr(h, STATE_STEP, 2U, 0U);
  return 1U;
}
/* The game's own order is kept: player, weapon, then the doctor's stage screen, which is passed over. */
static void game_start(const SegaModHost *h, uint32_t n) {
  if (n < GO_CHOICES && get(h, STATE, 2U) == IN_STAGES && get(h, STATE_STEP, 2U) <= 4U) { set_place(h, n); (void)wr(h, STATE, 2U, IN_LOADING); (void)wr(h, STATE_STEP, 2U, 0U); st.start = 0U; }
}
static uint32_t refill(const SegaModHost *h, uint32_t player) {
  const uint32_t v = get(h, player + VITALITY, 2U);
  if (get(h, player, 2U) == 0U || v == 0U || v >= VITALITY_FULL) return 0U;
  return wr(h, player + VITALITY, 2U, VITALITY_FULL) == 0 ? 1U : 0U;
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) { return row == ITEM_REFILL ? refill(h, PLAYER_1) | refill(h, PLAYER_2) : 0U; }
/* st.game[0..1]: the vitality that is kept for each player; st.game[2..3]: the weapon that was put into each slot, so that a picked one stays. */
static uint32_t game_word_max(uint32_t i) { return i < 2U ? VITALITY_MAX : i < 4U ? WEAPONS - 1U : 0U; }
static void game_keep(const SegaModHost *h) {
  static const uint8_t code[WEAPONS] = {0U, 0U, 4U, 8U, 12U, 16U};
  uint32_t i;
  for (i = 0U; i < 2U; ++i) {
    const uint32_t player = i == 0U ? PLAYER_1 : PLAYER_2, v = get(h, player + VITALITY, 2U);
    if (st.option[ITEM_VITALITY] == 0U || get(h, player, 2U) == 0U || v > VITALITY_MAX) st.game[i] = 0U;
    else if (v > st.game[i] || st.game[i] == 0U) st.game[i] = v;
    else if (v < st.game[i] && v != 0U) (void)wr(h, player + VITALITY, 2U, st.game[i]);   /* a vitality of 0 is a life that has ended: the game goes on from there */
  }
  for (i = 0U; i < 2U; ++i) {
    const uint32_t want = st.option[ITEM_WEAPON_1 + i];
    if (want == st.game[2U + i] || game_paused(h) != 0U) continue;
    if (want == 0U || get(h, PLAYER_1, 2U) == 0U || wr(h, PLAYER_1 + (i == 0U ? SLOT_1 : SLOT_2), 2U, code[want]) == 0) st.game[2U + i] = want;
  }
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_vitality[2] = {UNKNOWN, UNKNOWN}, g_shake;
static void game_forget(void) { g_vitality[0] = g_vitality[1] = UNKNOWN; g_shake = 0U; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t shake = get(h, SHAKE, 2U);
  uint32_t i, lost = 0U;
  if (game_in_play(h) == 0U) { game_forget(); return; }
  for (i = 0U; i < 2U; ++i) {
    const uint32_t player = i == 0U ? PLAYER_1 : PLAYER_2, v = get(h, player, 2U) != 0U ? get(h, player + VITALITY, 2U) : UNKNOWN;
    if (v != UNKNOWN && g_vitality[i] != UNKNOWN && v < g_vitality[i] && v <= VITALITY_MAX) lost += v == 0U ? 100U : g_vitality[i] - v;
    g_vitality[i] = v;
  }
  if (quiet == 0U) {
    if (lost >= 100U) feel(h, 65535U, 50000U, 800U);
    else if (lost != 0U) feel(h, 30000U + (lost > 20U ? 30000U : lost * 1500U), 30000U, 180U);
    else if (shake > g_shake && shake < 0x100U) feel_lightly(h, 24000U + (shake > 32U ? 32000U : shake * 1000U), 16000U, 80U + (shake > 32U ? 32U : shake) * 8U);   /* the game shakes the picture: an explosion, a landing */
  }
  g_shake = shake;
}

/* ------------------------------------------------------------------------------------------------------------ the stage beside the picture */
#define BAR_LINES 24
#define NO_END 0x3FFFFFFF
/* The pyramid of the first stage: the map holds its steps up to here only, and no picture of the game looks further before its top. */
#define SUMMIT 4352
#define SUMMIT_PART 0x2CU
/* Where a part of a stage begins and ends in world pixels, when the map holds nothing behind it. */
typedef struct End { uint8_t stage, from, to; int32_t left, right; } End;
#define AIRSHIP 8U
#define HULL_PART 0x1CU        /* the picture rises along the hull, which ends at HULL_END, up to the deck, which goes on: the view glides back to its place between these two heights of the camera */
#define HULL_LAST 0x24U
#define HULL_END 4416
#define HULL_LOW 768
#define HULL_HIGH 560
static const End k_ends[] = {{0U, 0U, 0xFFU, 0, 8192}, {0U, 0x1CU, 0x2BU, 0, SUMMIT}, {AIRSHIP, 0U, 0x0FU, 0, 832}, {AIRSHIP, 0x10U, 0x17U, 1024, 1856}, {AIRSHIP, 0x18U, 0x1BU, 3584, HULL_END}, {12U, 0U, 0x17U, 0, NO_END}, {16U, 0U, 0xFFU, 0, 6464}, {20U, 0x34U, 0x3BU, 512, 2088}};
/* Backdrops that end beside the picture: the first cell column and the one after the last; beyond them stands the mirror image. */
typedef struct Mirror { uint8_t stage, from, to; int32_t first, end; } Mirror;
static const Mirror k_mirrors[] = {{16U, 0U, 0xFFU, 0, 40}, {24U, 0U, 0x43U, 60, 108}, {24U, 0x44U, 0xFFU, 256, 296}};
static const Mirror k_ship = {16U, 0U, 0xFFU, 768, 808};   /* the starship that takes off, below SHIP_LIFTS in the map of plane A: only as wide as the picture too */
#define SHIP_LIFTS 256U

/* The word of world cell (c, r) of a plane in the game's level map. */
static uint32_t map_word(const uint8_t *ram, uint32_t plane, int32_t c, int32_t r) {
  const uint32_t x = (uint32_t)c, y = (uint32_t)r;
  const uint8_t *screens = ram + (plane == 0U ? 0x7000U : 0x7400U), *blocks = ram + (plane == 0U ? 0x6000U : 0x6800U), *cells = ram + (plane == 0U ? 0x4000U : 0x3000U);
  const uint32_t screen = screens[((y >> 5U) & 31U) * 32U + ((x >> 5U) & 31U)] & 31U, block = blocks[screen * 64U + ((y >> 2U) & 7U) * 8U + ((x >> 2U) & 7U)] & (plane == 0U ? 0xFFU : 0x7FU);
  return rd16(cells + block * 32U + (y & 3U) * 8U + (x & 3U) * 2U);
}
/* The walls of the railway's shafts end with the picture, the rock goes on behind them. Their outermost blocks are two panels that alternate along the whole railway; beside the picture they go on that way.
 * Returns the word of an empty cell of plane A that lies up to four blocks outside such a wall (`toward` = the step to the picture), 0 elsewhere. */
#define RAILWAY 4U
#define SPACE_PORT 16U
#define DEEP_SPACE 20U
#define SEVEN_FORCE_PART 0x30U
#define CORE_PART 0x3CU
#define FORTRESS 24U
#define THRONE_PART 0x44U      /* the room of the last fight */
#define HALL_X 512
#define PANEL_A 5U
#define PANEL_B 10U
static uint32_t map_block(const uint8_t *ram, int32_t c, int32_t r) {
  const uint32_t x = (uint32_t)c, y = (uint32_t)r, screen = ram[0x7000U + ((y >> 5U) & 31U) * 32U + ((x >> 5U) & 31U)] & 31U;
  return ram[0x6000U + screen * 64U + ((y >> 2U) & 7U) * 8U + ((x >> 2U) & 7U)];
}
static uint32_t wall_word(const uint8_t *ram, int32_t c, int32_t r, int32_t toward) {
  int32_t n;
  if (map_block(ram, c, r) != 0U) return 0U;
  for (n = 1; n <= 4; ++n) {
    const uint32_t wall = map_block(ram, c + 4 * n * toward, r);
    if (wall == 0U) continue;
    if (wall != PANEL_A && wall != PANEL_B) return 0U;
    return rd16(ram + 0x4000U + ((n & 1) != 0 ? PANEL_A + PANEL_B - wall : wall) * 32U + ((uint32_t)r & 3U) * 8U + ((uint32_t)c & 3U) * 2U);
  }
  return 0U;
}
/* While the boss of the railway is fought the planes turn round and round and the map says nothing about them: there the outermost block of the picture itself tells whether it is such a wall.
 * `col` is the plane's column of world column `c`, `edge` the first world column of that block. Same result as `wall_word`. */
static uint32_t shown_wall_word(const SegaGenesisFrameView *v, int32_t row, int32_t col, int32_t c, int32_t edge) {
  const uint8_t *cells = v->work_ram + 0x4000U + ((uint32_t)row & 3U) * 8U;
  const uint32_t odd = ((uint32_t)(c >> 2) ^ (uint32_t)(edge >> 2)) & 1U;
  uint32_t block, i;
  for (block = PANEL_A; block <= PANEL_B; block += PANEL_B - PANEL_A) {
    for (i = 0; i < 4U; ++i) if (cell_word(v, 0U, row, col - c + edge + (int32_t)i) != rd16(cells + block * 32U + i * 2U)) break;
    if (i == 4U) return rd16(cells + (odd != 0U ? PANEL_A + PANEL_B - block : block) * 32U + ((uint32_t)c & 3U) * 2U);
  }
  return 0U;
}
/* The steps of the pyramid are a band twelve blocks wide, whose lower edge a wider view reaches. Its stones repeat eight cells to the right and one down. Same result as `wall_word`. */
#define STEPS_PART 0x18U
#define STONE_FIRST 0x55U
#define STONE_LAST 0x5AU
static uint32_t stone_word(const uint8_t *ram, int32_t c, int32_t r) {
  int32_t n;
  if (map_block(ram, c, r) != 0U) return 0U;
  for (n = 1; n <= 2; ++n) {
    const uint32_t stone = map_block(ram, c - 8 * n, r - n);
    if (stone >= STONE_FIRST && stone <= STONE_LAST) return rd16(ram + 0x4000U + stone * 32U + ((uint32_t)(r - n) & 3U) * 8U + ((uint32_t)c & 3U) * 2U);
  }
  return 0U;
}
static uint32_t is_blank(const uint8_t *vram, uint32_t word) {
  const uint8_t *t = vram + (word & 0x7FFU) * 32U;
  uint32_t i;
  for (i = 0U; i < 32U; ++i) if (t[i] != 0U) return 0U;
  return 1U;
}
#define WINDOW_COLS 60
#define WINDOW_ROWS 64
static uint16_t g_words[WINDOW_COLS * WINDOW_ROWS];
#define VALID_LEFT 8           /* cells around the map's camera that the VDP's own plane surely holds */
#define VALID_RIGHT 47

/* In these parts of the railway's corridors the plane goes round and round by itself, whole as it is, while the map's camera stands still. */
static uint32_t turns(uint32_t part) { return part == 0x10U || part == 0x18U || part == 0x1CU || part == 0x20U || part == 0x40U || part == 0x44U || part == 0x4CU || part == 0x50U ? 1U : 0U; }
/* The shaft while the train goes down it: the console scrolls that plane in columns, all of which beside the picture move with its outermost ones. Nonzero when served. */
static uint32_t serve_shaft(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left) {
  const SegaGenesisFrameLine *line = &v->lines[100];
  int32_t hs, vs, other, first_col, first_row, shown, tall, c, i;
  uint32_t walls = 0U;
  if (vdp->read_hscroll(v->vram, line->registers, 0U, 100U, &hs) != 0 || vdp->read_vscroll(line->vsram, line->registers, 0U, 0U, &vs) != 0 || vdp->read_vscroll(line->vsram, line->registers, 0U, PICTURE_W / 8 - 2, &other) != 0 || vs != other) return 0U;
  first_col = (-left - hs) >> 3; first_row = vs >> 3; shown = (-hs) >> 3; tall = ((vs + PICTURE_H - 1) >> 3) - first_row + 1;
  for (i = 0; i < tall; ++i)
    for (c = 0; c < WINDOW_COLS; ++c) {
      const int32_t row = first_row + i, col = first_col + c;
      uint32_t word = cell_word(v, 0U, row, col), more = 0U;
      if (col < shown) more = shown_wall_word(v, row, col, col, (shown + 3) & ~3);
      else if (col >= shown + PICTURE_W / 8) more = shown_wall_word(v, row, col, col, ((shown + PICTURE_W / 8) & ~3) - 4);
      if (more != 0U) { word = more; ++walls; }
      g_words[i * WINDOW_COLS + c] = (uint16_t)word;
    }
  return walls != 0U && r->scenery_window(0U, first_col, first_row, WINDOW_COLS, (uint32_t)tall, g_words) == 0 ? 1U : 0U;
}
/* The aeroplane over the airship's deck: it tilts (the console scrolls its plane in columns) and flies about in the plane, whose far columns still hold what was there before it. The picture shows the VDP's words, what lies beside
 * it is taken from the map. Nonzero when served. */
#define AEROPLANE_PART 0x30U
#define AEROPLANE_ALONE 0x38U   /* from here on nothing else is in that plane */
#define BAR_ROWS 3
static uint32_t serve_tilted(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left) {
  const int32_t cam = (int32_t)ram16(v, PICTURE_X), cy = (int32_t)ram16(v, 0xA924U) >> 3;
  int32_t hs, vs, at[2] = {0, 0}, low[2] = {0, 0}, high[2] = {0, 0}, c, i, y;
  uint32_t groups = 0U, k;
  uint8_t rows[PICTURE_H / 8];
  /* The aeroplane bobs up and down while the deck below keeps its place, and the game can scroll the two a whole plane apart: one window for each. */
  for (y = BAR_ROWS * 8; y < PICTURE_H; ++y) {
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 0U, (uint32_t)y, &hs) != 0) return 0U;
    for (k = 0U; k < groups; ++k) if (hs - at[k] > -8 && hs - at[k] < 8) break;
    if (k == 2U) return 0U;
    for (i = 0; i < PICTURE_W / 8; i += 2) {
      if (vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, 0U, (uint32_t)i, &vs) != 0) return 0U;
      vs += y;
      if (k == groups) { at[k] = hs; low[k] = high[k] = vs; ++groups; }
      if (vs < low[k]) low[k] = vs;
      if (vs > high[k]) high[k] = vs;
      if ((v->lines[y].registers[11] & 4U) == 0U) break;   /* one height for the whole line */
    }
  }
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = y < BAR_ROWS ? 0xFFU : 0U;   /* the status bar lies over these lines, which can still have the scroll of the frame before */
  for (k = 0U; k < groups; ++k) if ((high[k] >> 3) - (low[k] >> 3) + 1 > WINDOW_ROWS) return 0U;
  for (k = 0U; k < groups; ++k) {
    const int32_t first_col = ((-left - at[k]) >> 3) - 1;   /* one more: a line may stand a few pixels beside the others */
    const int32_t shown = (-at[k]) >> 3, seen_from = (cam + ((-at[k] - cam + 256) & 511) - 256) >> 3, first_row = low[k] >> 3, tall = (high[k] >> 3) - first_row + 1;
    for (i = 0; i < tall; ++i) {
      const int32_t row = first_row + i, map_row = cy + (((row - cy + 2) & 31) - 2);
      for (c = 0; c < WINDOW_COLS; ++c) {
        const int32_t col = first_col + c, held = col - shown;
        g_words[i * WINDOW_COLS + c] = (uint16_t)(held >= 0 && held < PICTURE_W / 8 ? cell_word(v, 0U, row, col) : map_word(v->work_ram, 0U, seen_from + held, map_row));
      }
    }
    if (r->scenery_window(0U, first_col, first_row, WINDOW_COLS, (uint32_t)tall, g_words) != 0) return k;
  }
  (void)r->scenery_generic_rows(0U, rows, PICTURE_H, PICTURE_H / 8U);
  return 1U;
}
/* The console shows garbage in the leftmost column of a plane that is scrolled in columns; there the game puts a pile of black sprites over it. The wide view has no such column, and the pile would stand in its middle. */
#define PILE_TILE 0x28EU
static void drop_pile(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  Piece piece[80];
  uint8_t entry[80];
  uint32_t plane, k, n = sprites(v, piece), count = 0U;
  for (k = 0U; k < n; ++k)
    if ((piece[k].word & 0x7FFU) == PILE_TILE && piece[k].w == 16 && piece[k].h == 32 && piece[k].x >= -16 && piece[k].x <= 8) entry[count++] = (uint8_t)piece[k].entry;
  if (count == 0U || r->suppress_sprites(entry, count) != 0) return;
  for (plane = 0U; plane < 2U; ++plane) {
    int32_t vs;
    int16_t first;
    if (vdp->read_vscroll(v->lines[100].vsram, v->lines[100].registers, plane, 0U, &vs) != 0) continue;
    first = (int16_t)vs;
    (void)r->scenery_column_scroll(plane, -1, &first, 1U);
  }
}
/* The room of the guard devices in deep space. Its floor and its ceiling are a chequered pattern in perspective around the middle of the picture, drawn from there 32 cells to the right but only 20 to the left, and every line has
 * its own scroll. The pattern is the same on both sides of its middle: what is missing at the left is the mirror image of the right. The wall between the two repeats around the plane by itself. */
#define CHEQUER_END 52
#define CHEQUER_COLS 96
static void serve_core(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t right) {
  uint8_t rows[PICTURE_H / 8];
  int32_t y, hs, vs, turn = 0, first_col = 0, end_col = 0, first_row = 0, end_row = 0, row, col;
  uint32_t any = 0U;
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = 0; y < PICTURE_H; ++y) {
    uint32_t fits = 0U;
    if (y >= BAR_LINES && vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &hs) == 0 && vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, 1U, 0U, &vs) == 0) {
      const int32_t at = (y + vs) >> 3, whole = hs - (((hs + 256) & 511) - 256), from = (-left - hs) >> 3, to = ((PICTURE_W + right - 1 - hs) >> 3) + 1;
      if (is_blank(v->vram, cell_word(v, 1U, at, CHEQUER_END - 1)) == 0U && is_blank(v->vram, cell_word(v, 1U, at, CHEQUER_END)) != 0U && is_blank(v->vram, cell_word(v, 1U, at, 63)) != 0U && (any == 0U || whole == turn)) {
        const int32_t a = any == 0U || from < first_col ? from : first_col, b = any == 0U || to > end_col ? to : end_col, c = any == 0U || at < first_row ? at : first_row, d = any == 0U || at >= end_row ? at + 1 : end_row;
        if (b - a <= CHEQUER_COLS && (b - a) * (d - c) <= WINDOW_COLS * WINDOW_ROWS) { first_col = a; end_col = b; first_row = c; end_row = d; turn = whole; any = fits = 1U; }
      }
    }
    if (fits == 0U) rows[y / 8] = (uint8_t)(rows[y / 8] | (1U << ((uint32_t)y & 7U)));
  }
  (void)r->scenery_generic_rows(1U, rows, PICTURE_H, PICTURE_H / 8U);
  if (any == 0U) return;
  for (row = first_row; row < end_row; ++row)
    for (col = first_col; col < end_col; ++col) {
      int32_t c = col + turn / 8;
      uint32_t flip = 0U;
      if (c < 0) { c = PICTURE_W / 8 - 1 - c; flip = 0x0800U; }
      if (c >= CHEQUER_END) { c = 2 * CHEQUER_END - 1 - c; flip ^= 0x0800U; }
      g_words[(row - first_row) * (end_col - first_col) + col - first_col] = (uint16_t)(cell_word(v, 1U, row, c) ^ flip);
    }
  (void)r->scenery_window(1U, first_col, first_row, (uint32_t)(end_col - first_col), (uint32_t)(end_row - first_row), g_words);
}
/* One plane: a line that is scrolled by the map's camera shows the map, so its far columns are taken from there; every other line (a backdrop that repeats, clouds, ground) shows the VDP's own plane. */
static void serve(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t left, const Mirror *mirror) {
  /* The sky of the space port stands still, also where the game lets the map's camera of that plane run on (from the starship on). */
  const int32_t cx = plane != 0U && ram16(v, STAGE) == SPACE_PORT ? 0 : (int32_t)ram16(v, plane == 0U ? 0xA920U : 0xA928U), cy = (int32_t)ram16(v, plane == 0U ? 0xA924U : 0xA92CU);
  /* In two parts (the deck of the airship, deep space) the game keeps the map's camera of plane A 64 pixels behind the picture: the VDP's plane then ends with the picture, and what lies ahead is only in the map. On the flight back it stands 96 pixels ahead. */
  const int32_t ahead = (int32_t)ram16(v, PICTURE_X) - cx, lead = plane == 0U && (ahead == 64 || ahead == -96) ? ahead : 0;
  /* Deep space is flown in all four directions, and the plane is only filled on the side ahead: there it is trusted inside the picture alone. */
  const int32_t deep = plane == 0U && ram16(v, STAGE) == DEEP_SPACE ? 1 : 0, valid_from = deep != 0 ? lead / 8 : -VALID_LEFT, valid_to = deep != 0 ? lead / 8 + PICTURE_W / 8 - 1 : VALID_RIGHT;
  /* For the fight with Seven Force the game takes its camera 1024 pixels back in the map and leaves the planes as they are. */
  const int32_t back = deep != 0 && ram16(v, PART) == SEVEN_FORCE_PART && cx < 3072 ? 128 : 0;
  uint8_t rows[PICTURE_H / 8];
  int32_t seen_from = 0, y, hs0 = 0, vs, low = 0, high = 0, first_col, first_row, tall, c, i;
  uint32_t any = 0U;
  if ((v->lines[100].registers[11] & 4U) != 0U) {
    const uint32_t stage = ram16(v, STAGE);
    if (plane == 0U && stage == RAILWAY && serve_shaft(r, v, vdp, left) != 0U) return;
    if (plane == 0U && stage == AIRSHIP && ram16(v, PART) >= AEROPLANE_PART && serve_tilted(r, v, vdp, left) != 0U) return;
    serve_plane(r, plane);
    return;
  }
  if (plane == 0U && ram16(v, STAGE) == RAILWAY && turns(ram16(v, PART)) != 0U) { serve_plane(r, plane); return; }
  if (plane == 0U && ram16(v, STAGE) == AIRSHIP && ram16(v, PART) >= AEROPLANE_ALONE && serve_tilted(r, v, vdp, left) != 0U) return;
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t hs = 0, off;
    uint32_t fits = 0U;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &hs) == 0) {
      off = ((-hs - cx - lead + 256) & 511) - 256;   /* the frame can be a few pixels behind the camera of the work RAM */
      if (off >= -32 && off <= 32) {
        if (any == 0U) { hs0 = hs; seen_from = (cx + lead + off) >> 3; }
        fits = hs == hs0 && vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, plane, 0U, &vs) == 0 ? 1U : 0U;   /* the game can scroll every line up and down on its own */
        if (fits != 0U) {
          const int32_t from = any == 0U || y + vs < low ? y + vs : low, to = any == 0U || y + vs > high ? y + vs : high;
          if (to - from >= (WINDOW_ROWS - 2) * 8) fits = 0U;
          else { low = from; high = to; any = 1U; }
        }
      }
    }
    if (fits == 0U || y < 24) rows[y / 8] = (uint8_t)(rows[y / 8] | (1U << ((uint32_t)y & 7U)));
  }
  (void)r->scenery_generic_rows(plane, rows, PICTURE_H, PICTURE_H / 8U);
  if (any == 0U) return;
  first_col = (-left - hs0) >> 3; first_row = low >> 3; tall = (high >> 3) - first_row + 1;
  for (i = 0; i < tall; ++i) {
    const int32_t row = first_row + i, map_row = (cy >> 3) + (((row - (cy >> 3) + 2) & 31) - 2);
    for (c = 0; c < WINDOW_COLS; ++c) {
      const int32_t col = first_col + c, world = seen_from + col - ((-hs0) >> 3), held = world - (cx >> 3);   /* the world column of this place of the view; the VDP's plane is current around the map's camera */
      uint32_t word;
      word = held >= valid_from && held <= valid_to ? cell_word(v, plane, row, col) : map_word(v->work_ram, plane, world + back, map_row);
      if (mirror != NULL && (world < mirror->first || world >= mirror->end)) {
        const int32_t seen = world < mirror->first ? 2 * mirror->first - 1 - world : 2 * mirror->end - 1 - world;
        if (seen >= mirror->first && seen < mirror->end && is_blank(v->vram, word) != 0U) word = map_word(v->work_ram, plane, seen, map_row) ^ 0x0800U;
      }
      if (plane == 0U && (held < 0 || held >= PICTURE_W / 8)) {
        const uint32_t stage = ram16(v, STAGE), part = ram16(v, PART);
        uint32_t more = 0U;
        if (stage == RAILWAY) {
          more = shown_wall_word(v, row, col, world, held < 0 ? ((cx >> 3) + 3) & ~3 : (((cx >> 3) + PICTURE_W / 8) & ~3) - 4);
          if (more == 0U) more = wall_word(v->work_ram, world, map_row, held < 0 ? 1 : -1);
        }
        else if (stage == 0U && held > 0 && part >= STEPS_PART && part < SUMMIT_PART) more = stone_word(v->work_ram, world, map_row);
        if (more != 0U) word = more;
      }
      g_words[i * WINDOW_COLS + c] = (uint16_t)word;
    }
  }
  (void)r->scenery_window(plane, first_col, first_row, WINDOW_COLS, (uint32_t)tall, g_words);
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The bar is the window plane over the first 24 lines and a few sprites (the weapons). Nothing else is ever drawn there, so the wide bar is drawn whole: its left half at the left end of the view, its right half at the
 * right end, the bar's own empty cell between them. */
#define BAR_HALF 160
#define BAR_VIEW_HALF (BAR_HALF + 64)
static uint8_t g_bar[2][BAR_VIEW_HALF * BAR_LINES * 4];
static uint32_t bar_shown(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[0].registers[18] & 0x9FU) == (uint32_t)BAR_LINES / 8U && (v->lines[0].registers[17] & 0x9FU) == 0U ? 1U : 0U; }
/* Two layers, one from each end of the view to its middle; `left` view columns lie left of the picture, `right` right of it. */
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t right, uint32_t wide) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U, empty = rd16(v->vram + base);
  const int32_t total = PICTURE_W + left + right, w = total / 2;
  Piece piece[80];
  uint32_t side, k, n;
  if (w > BAR_VIEW_HALF || w < BAR_HALF) return;
  n = sprites(v, piece);
  for (k = 0U; k < n; ++k)   /* the bar's own sprites are the weapon icons; anything else up there is behind the bar */
    if (piece[k].y != 8 || piece[k].w != 16 || piece[k].h != 16 || (piece[k].word & 0x8000U) == 0U || (piece[k].x != 112 && piece[k].x != 128 && piece[k].x != 272 && piece[k].x != 288)) piece[k].h = 0;
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < BAR_LINES; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : total - w + x;   /* the view's column, then the picture's column that is shown there */
        const int32_t from = wide == 0U ? at - left : at < BAR_HALF ? at : at >= total - BAR_HALF ? at - total + PICTURE_W : -1;
        uint32_t c = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_bar[side] + (y * w + x) * 4;
        if (from >= 0 && from < PICTURE_W) {
          for (k = 0U; k < n && c == 0U; ++k) if (piece[k].h != 0) c = piece_pixel(v, &piece[k], from - piece[k].x, y - piece[k].y);
          if (c == 0U) c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 128U + (uint32_t)(from / 8) * 2U), (uint32_t)from & 7U, (uint32_t)y & 7U);
        } else c = tile_pixel(v->vram, empty, 0U, (uint32_t)y & 7U);
        (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, BAR_LINES, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, BAR_LINES, g_bar[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the hangar */
/* A steel door with a warning stripe along its edge, ribs, rivets and a glow of fire from below. */
static uint32_t hangar(int32_t u, int32_t y, uint32_t right) {
  const int32_t band = (u + y + (int32_t)right * 8) / 8 & 1, rib = (y + 8) % 56, fire = y > 120 ? (y - 120) / 2 : 0, grain = (u * 5 + y * 11) % 7;
  int32_t red, green, blue;
  if (u < 2) return u == 0 ? 0x100804FFU : 0xFFB040FFU;
  if (u < 12) { const int32_t k = 100 - (u - 2) * 4; return band != 0 ? rgba_of(232 * k / 100, 140 * k / 100, 16 * k / 100) : rgba_of(36, 26, 22); }
  if (u < 14) return 0x100804FFU;
  red = 78 - u / 4; green = 74 - u / 4; blue = 82 - u / 4;
  if (rib < 2) { red += 60; green += 56; blue += 56; }
  else if (rib < 4) { red -= 40; green -= 40; blue -= 40; }
  else if (rib > 24 && rib < 44 && u > 22) { const int32_t in = rib == 25 || rib == 43 || (u - 23) % 34 == 0 ? -30 : -18; red += in; green += in; blue += in; }   /* sunk panels */
  if ((u - 18) % 17 == 0 && (rib == 8 || rib == 50)) { red += 70; green += 66; blue += 60; }
  if ((u - 19) % 17 == 0 && (rib == 9 || rib == 51)) { red -= 36; green -= 36; blue -= 36; }
  return rgba_of(red + fire * 2 + grain, green + fire * 3 / 4 + grain, blue - fire / 3 + grain);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t state, stage, part, i, one_screen;
  if (f == NULL) return;
  v = f->frame;
  state = ram16(v, STATE); stage = ram16(v, STAGE); part = ram16(v, PART);
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 2);
  if (m == 0) return;
  one_screen = stage == 12U && part >= 0x18U ? 1U : 0U;
  if (state == IN_LOGO || state == IN_COMPANY) { (void)f->render->scene("screen", 6U); return; }   /* the logos stand on black */
  if ((state == IN_PLAY || (state == IN_DEMO && bar_shown(v) != 0U)) && v->width == (uint32_t)PICTURE_W && one_screen == 0U) {
    const Mirror *mirror = NULL;
    int32_t left = m, hs = 0, cam = (int32_t)ram16(v, PICTURE_X), late;
    if (f->vdp->read_hscroll(v->vram, v->lines[200].registers, 0U, 200U, &hs) == 0) { late = ((-hs - cam + 256) & 511) - 256; if (late >= -32 && late <= 32) cam += late; }
    for (i = 0U; i < sizeof k_ends / sizeof k_ends[0]; ++i)
      if (k_ends[i].stage == stage && part >= k_ends[i].from && part <= k_ends[i].to) left = placement(m, cam, k_ends[i].left, k_ends[i].right);
    if (stage == AIRSHIP && part >= HULL_PART && part <= HULL_LAST) {
      const int32_t y = (int32_t)ram16(v, PICTURE_Y), up = y >= HULL_LOW ? 0 : y <= HULL_HIGH ? HULL_LOW - HULL_HIGH : HULL_LOW - y;
      left = placement(m, cam, 0, HULL_END + m * up / (HULL_LOW - HULL_HIGH));
    }
    if (stage == FORTRESS && part < THRONE_PART) {   /* the hall around the screen is little wider than the picture: the view stays on it while the picture pans */
      int32_t hall = (int32_t)ram16(v, 0xA928U);
      if (f->vdp->read_hscroll(v->vram, v->lines[200].registers, 1U, 200U, &hs) == 0) { late = ((-hs - hall + 256) & 511) - 256; if (late >= -32 && late <= 32) hall += late; }
      left = m + hall - HALL_X; left = left < 0 ? 0 : left > 2 * m ? 2 * m : left;
    }
    if (stage == 0U && part == SUMMIT_PART) left = placement(m, cam, 0, 2 * cam + PICTURE_W - (SUMMIT - PICTURE_W));   /* on the top the map goes on: the view glides back to its place as the picture moves */
    for (i = 0U; i < sizeof k_mirrors / sizeof k_mirrors[0]; ++i) if (k_mirrors[i].stage == stage && part >= k_mirrors[i].from && part <= k_mirrors[i].to) mirror = &k_mirrors[i];
    (void)f->render->scene("stage", 5U);
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    if (stage == DEEP_SPACE && part >= CORE_PART) serve_plane(f->render, 0U);   /* the railing of the core repeats around the plane */
    else serve(f->render, v, f->vdp, 0U, left, stage == SPACE_PORT && ram16(v, 0xA924U) >= SHIP_LIFTS ? &k_ship : NULL);
    if (stage == DEEP_SPACE && part >= CORE_PART) serve_core(f->render, v, f->vdp, left, 2 * m - left);
    else serve(f->render, v, f->vdp, 1U, left, mirror);
    if (stage == AIRSHIP && part >= AEROPLANE_PART) drop_pile(f->render, v, f->vdp);
    if (bar_shown(v) != 0U) draw_bar(f->render, v, f->vdp, left, 2 * m - left, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, hangar, m, brightness(v, f->vdp)); }
}
