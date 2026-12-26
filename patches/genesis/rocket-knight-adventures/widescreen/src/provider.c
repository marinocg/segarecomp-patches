/* Rocket Knight Adventures (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), a few typed ROM edits (edits/widescreen.edits) and one guest-asm block (src/ram_code.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the section itself. The game keeps its plane current for 32 pixels on both sides of the picture, with the edits for 96; what the plane does not hold is read from the game's own block map in work RAM, as the game would do when it gets there. The
 *     game's own sprites are drawn 64 pixels beside the picture without help;
 * (2) the status bar across the whole view, its own row of ornaments between the two halves;
 * (3) drawn castle hangings (this package's own procedural art) where a screen has nothing beside the picture: logos, title, options, stage cards, story and the rooms of one screen;
 * (4) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xB002 the state (1 the title, 3 play is prepared, 4 play, 7 a demonstration) and 0xB004 its step, 0xB028 the step of a section (0 it is loaded, 1 the stage
 * card, 3 play), 0xB014 the pause, 0xFB12 the section, 0xB1D0 the kind of its map (2 .. 6; 0, 1 and 9 have none), 0xB1D2 / 0xB1D6 the picture's camera, 0xB1E4 the width of the map in pixels - 32 and 0xB1E6 the height,
 * 0xB1FA the map: one byte a block of 32 x 32 pixels, 0xB1EC bytes a row, wrapped by 0xB1A4 and 0xB1A6; 0xB1F6 the blocks: 4 x 4 cells each. The player is at 0xC000: +0x02 what it does, +0x40 its life (0 .. 0x3F).
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "ROCKET KNIGHT ADVENTURES"
#define MOD_ID "rocket-knight-adventures-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 28U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_LIFE, ITEM_LIVES, ITEM_REFILL, ITEM_NINE, MENU_ITEMS };

/* The panel: the gold and the knight's blue of the status bar. */
#define BRIGHT 0xFFD840FFU
#define WHITE 0xF0F8FFFFU
#define DIM 0xA8C0E8FFU
#define SHADE 0x000818FFU
#define RULE 0xB07818FFU
#define CURSOR 0x3070E070U
#define PANEL_TOP 0x182C60U
#define PANEL_END 0x080C20U
#define PANEL_LINE 0xE0A020FFU
#define PANEL_INNER 0x704810FFU
#include "src/kit.h"

#define STATE 0xB002U
#define STATE_STEP 0xB004U
#define DEMO 0xB008U
#define PAUSE 0xB014U
#define FADE 0xB018U
#define STEP 0xB028U
#define NO_CARD 0xB05AU
#define CAMERA_X 0xB1D2U
#define CAMERA_Y 0xB1D6U
#define MAP_KIND 0xB1D0U
#define SHAKE_X 0xB3AAU
#define SHAKE_Y 0xB3B4U
#define PLAYER_DOES 0xC002U
#define LIFE 0xC040U
#define LIVES 0xFB0CU
#define SECTION 0xFB12U
#define LIFE_KEPT 0xFB14U
#define LINES_ARMED 0xE000U    /* two words: the colours of the lines under water wait, and which line handler a section has */
#define IN_TITLE 1U
#define IN_PLAY 4U
#define IN_DEMO 7U
#define PROLOGUE 0x2CU
#define SLOPE 0x1EU
#define FAREWELL 0x2DU         /* a scene of one screen first, then a way that has a map */
#define STORY_ROOMS 0x31U      /* the throne room and what follows it: pictures of one screen */
#define MACHINE 0x16U          /* plane A is the machine itself, moved about: beside the picture stands its other end */
#define ESCAPE 0x30U           /* a way that has a map first, then a night sky of one screen */
#define DYING 0x24U
#define LIFE_FULL 0x3FU

static const char *const k_places[GO_CHOICES] = {
  "STAGE 1", "1 THE CLIFFS", "1 THE CASTLE", "1 THE TOWER", "STAGE 2", "2 THE FALLS", "2 THE CAVE", "2 THE RAILS", "2 THE STAIRS", "2 THE AIRSHIP", "STAGE 3", "3 THE LAVA", "3 THE CRANE", "3 THE FLOOD",
  "STAGE 4", "4 THE CREW", "4 THE ENGINE", "STAGE 5", "5 THE WORKS", "5 THE FACTORY", "5 THE THRONE", "STAGE 6", "6 THE FLEET", "STAGE 7", "7 THE HALL", "7 THE STARS", "7 THE CORE", "7 THE ESCAPE"};
static const uint8_t k_section[GO_CHOICES] = {0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x25U, 0x06U, 0x07U, 0x0BU, 0x0CU, 0x28U, 0x29U, 0x2AU, 0x2BU,
                                              0x0DU, 0x0EU, 0x0FU, 0x17U, 0x10U, 0x12U, 0x15U, 0x19U, 0x1AU, 0x1BU, 0x1CU, 0x1FU, 0x20U, 0x22U};

static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"FULL LIFE", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL LIFE", ROW_ACTION, NULL, 0U, 0U}, {"NINE LIVES", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t game_in_play(const SegaModHost *h) { return get(h, STATE, 2U) == IN_PLAY && get(h, DEMO, 2U) == 0U && get(h, STEP, 2U) == 3U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSE, 1U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, STATE, 2U) == IN_TITLE && get(h, STATE_STEP, 2U) >= 1U && get(h, FADE, 2U) == 0U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {   /* the choice that was reached last: the same section, or the nearest one before it */
  const uint32_t section = get(h, SECTION, 2U);
  uint32_t i, best = 0U, near = 0xFFU;
  for (i = 0U; i < GO_CHOICES; ++i) if (k_section[i] <= section && section - k_section[i] < near) { near = section - k_section[i]; best = i; }
  return best;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_places[game_here(h)]); }
/* The same words the game writes when a section ends; it then loads the new one, with its card where a stage begins. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (get(h, STATE, 2U) != IN_PLAY || get(h, DEMO, 2U) != 0U || n >= GO_CHOICES) return 0U;
  (void)wr(h, SECTION, 2U, k_section[n]); (void)wr(h, NO_CARD, 2U, 0U); (void)wr(h, LIFE_KEPT, 2U, LIFE_FULL); (void)wr(h, LINES_ARMED, 4U, 0U); (void)wr(h, STEP, 4U, 0U);
  return 1U;
}
/* A new game starts with the prologue: it is left for the chosen stage. */
static void game_start(const SegaModHost *h, uint32_t n) {
  if (get(h, STATE, 2U) == IN_PLAY && get(h, DEMO, 2U) == 0U && get(h, SECTION, 2U) == PROLOGUE && game_go(h, n) != 0U) st.start = 0U;
}
static uint32_t alive(const SegaModHost *h) { const uint32_t v = get(h, LIFE, 2U); return v != 0U && v <= LIFE_FULL && get(h, PLAYER_DOES, 2U) != DYING ? 1U : 0U; }
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row == ITEM_REFILL) return alive(h) != 0U && wr(h, LIFE, 2U, LIFE_FULL) == 0 ? 1U : 0U;
  return row == ITEM_NINE && wr(h, LIVES, 2U, 9U) == 0 ? 1U : 0U;
}
/* st.game[0]: the lives that are kept, as the game counts them (two decimal digits), + 1. */
static uint32_t game_word_max(uint32_t i) { return i == 0U ? 0x100U : 0U; }
static void game_keep(const SegaModHost *h) {
  const uint32_t lives = get(h, LIVES, 2U);
  if (st.option[ITEM_LIFE] != 0U && alive(h) != 0U && get(h, LIFE, 2U) != LIFE_FULL) (void)wr(h, LIFE, 2U, LIFE_FULL);
  if (st.option[ITEM_LIVES] == 0U || lives > 0x99U) st.game[0] = 0U;
  else if (lives + 1U > st.game[0]) st.game[0] = lives + 1U;
  else if (lives + 1U < st.game[0]) (void)wr(h, LIVES, 2U, st.game[0] - 1U);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_life = UNKNOWN, g_section = UNKNOWN, g_shaking;
static void game_forget(void) { g_life = g_section = UNKNOWN; g_shaking = 0U; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t life = get(h, LIFE, 2U), section = get(h, SECTION, 2U), shaking = get(h, SHAKE_X, 4U) != 0U || get(h, SHAKE_Y, 4U) != 0U ? 1U : 0U;
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U && g_life != UNKNOWN && section == g_section) {
    const uint32_t before = g_life > LIFE_FULL ? 0U : g_life, now = life > LIFE_FULL ? 0U : life;
    if (now == 0U && before != 0U) feel(h, 65535U, 50000U, 800U);
    else if (now < before) feel(h, 34000U + (before - now > 30U ? 30U : before - now) * 1000U, 32000U, 200U);
    else if (shaking != 0U && g_shaking == 0U) feel_lightly(h, 36000U, 18000U, 240U);   /* a landing, an explosion */
  }
  g_life = life; g_section = section; g_shaking = shaking;
}

/* ------------------------------------------------------------------------------------------------------------ the section beside the picture */
/* The word of world cell (c, r) of plane A in the game's block map. */
static uint32_t map_word(const SegaGenesisFrameView *v, int32_t c, int32_t r) {
  const uint8_t *ram = v->work_ram;
  const uint32_t x = (uint32_t)c, y = (uint32_t)r;
  const uint32_t column = ((x * 8U & ram16(v, 0xB1E4U)) >> 5U) & ram16(v, 0xB1A4U), row = (((y * 8U & ram16(v, 0xB1E6U)) >> 5U) * ram16(v, 0xB1ECU)) & ram16(v, 0xB1A6U);
  const uint32_t block = ram[(ram16(v, 0xB1FCU) + row + column) & 0xFFFFU];
  return ram16(v, (ram16(v, 0xB1F8U) + block * 32U + (y & 3U) * 8U + (x & 3U) * 2U) & 0xFFFEU);
}
static uint32_t has_map(const SegaGenesisFrameView *v) { const uint32_t kind = ram16(v, MAP_KIND); return kind >= 2U && kind <= 8U && ram16(v, 0xB1ECU) != 0U ? 1U : 0U; }
#define WINDOW_COLS 64
#define WINDOW_ROWS 64
#define SLOPE_COLS 128
#define SLOPE_ROWS 30
static uint16_t g_words[WINDOW_COLS * WINDOW_ROWS], g_slope[SLOPE_COLS * SLOPE_ROWS];

/* Sections that share a map with others, or whose map holds something behind the scene: where the room begins and ends in world pixels, and what stands beside it. */
enum { ROOM_OPEN, ROOM_MIRROR };   /* the view stays inside; the wall on its left stands on its right too, turned around */
typedef struct Room { uint8_t section, kind; int32_t from, to; } Room;
static const Room k_rooms[] = {{0x04U, ROOM_OPEN, 0xE80, 0x1040}, {0x0DU, ROOM_OPEN, 0x2000, 0x2300}, {0x0EU, ROOM_OPEN, 0x2300, 0x2D00}, {0x0FU, ROOM_OPEN, 0x2CC0, 0x2E80},
                               {0x1DU, ROOM_OPEN, 0x600, 0x800}, {0x1FU, ROOM_OPEN, 0x800, 0xC00}, {0x20U, ROOM_MIRROR, 0xC10, 0xD50}, {0x21U, ROOM_OPEN, 0xE00, 0x1000}, {0x2BU, ROOM_OPEN, 0xD00, 0xEC0}};
static const Room *room_of(const SegaGenesisFrameView *v) {
  const uint32_t section = ram16(v, SECTION);
  uint32_t i;
  for (i = 0U; i < sizeof k_rooms / sizeof k_rooms[0]; ++i) if (k_rooms[i].section == section) return &k_rooms[i];
  return NULL;
}
static uint32_t g_blank;   /* a word that shows nothing: tile 0 of this game is a picture */
static void find_blank(const uint8_t *vram) {
  uint32_t t, i;
  for (t = 1U; t < 2048U; ++t) { for (i = 0U; i < 32U && vram[t * 32U + i] == 0U; ++i) { } if (i == 32U) break; }
  g_blank = t & 2047U;
}
static uint32_t beside(const SegaGenesisFrameView *v, const Room *room, int32_t c, int32_t r) {
  uint32_t turned = 0U;
  if (room != NULL && room->kind == ROOM_MIRROR && c * 8 >= room->to) { c = room->from / 8 - 1 - (c - room->to / 8); turned = 0x0800U; }
  return c < 0 || c * 8 >= (int32_t)ram16(v, 0xB1E4U) + 32 ? g_blank : map_word(v, c, r) ^ turned;
}

/* Plane A: a line that is scrolled by the camera (the heat over lava lets lines sway a few pixels) shows the map; every other line shows the VDP's own plane. */
static void serve_map(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, const Room *room) {
  const int32_t cx = s16(ram16(v, CAMERA_X)), cy = s16(ram16(v, CAMERA_Y));
  uint8_t rows[PICTURE_H / 8];
  int32_t seen_from = 0, y, hs0 = 0, vs = 0, low = 0, high = 0, first_col, first_row, tall, c, i;
  uint32_t any = 0U;
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t hs = 0, off;
    uint32_t fits = 0U;
    if (y >= 32 && vdp->read_hscroll(v->vram, v->lines[y].registers, 0U, (uint32_t)y, &hs) == 0) {
      off = ((-hs - cx + 256) & 511) - 256;   /* the frame can be a few pixels behind the camera of the work RAM, or shaken */
      if (off >= -32 && off <= 32) {
        if (any == 0U) { hs0 = hs; seen_from = (cx + off) >> 3; }
        fits = hs - hs0 <= 16 && hs0 - hs <= 16 && vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, 0U, 0U, &vs) == 0 ? 1U : 0U;
        if (fits != 0U) {
          const int32_t from = any == 0U || y + vs < low ? y + vs : low, to = any == 0U || y + vs > high ? y + vs : high;
          if (to - from >= (WINDOW_ROWS - 2) * 8) fits = 0U;
          else { low = from; high = to; any = 1U; }
        }
      }
    }
    if (fits == 0U) rows[y / 8] = (uint8_t)(rows[y / 8] | (1U << ((uint32_t)y & 7U)));
  }
  (void)r->scenery_generic_rows(0U, rows, PICTURE_H, PICTURE_H / 8U);
  if (any == 0U) return;
  first_col = ((-left - hs0) >> 3) - 3; first_row = low >> 3; tall = (high >> 3) - first_row + 1;
  for (i = 0; i < tall; ++i) {
    const int32_t row = first_row + i, map_row = (cy >> 3) + (((row - (cy >> 3) + 4) & 63) - 4);
    for (c = 0; c < WINDOW_COLS; ++c) {
      const int32_t col = first_col + c, world = seen_from + col - ((-hs0) >> 3), held = world - (cx >> 3);   /* the plane is current in the picture */
      g_words[i * WINDOW_COLS + c] = (uint16_t)(held >= 0 && held < 40 ? cell_word(v, 0U, row, col) : beside(v, room, world, map_row));
    }
  }
  (void)r->scenery_window(0U, first_col, first_row, WINDOW_COLS, (uint32_t)tall, g_words);
}

/* Plane B of one section is a slope of light, drawn once across the plane and scrolled line by line: beside its first and its last column stands its mirror image, not its other end. */
static void serve_slope(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left) {
  int32_t from[SLOPE_ROWS], first_col = 0, first_row = 0, y, c, i, hs = 0, vs = 0;
  for (i = 0; i < SLOPE_ROWS; ++i) from[i] = 0;
  for (y = PICTURE_H - 1; y >= 0; --y) {
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, 1U, 0U, &vs) != 0) { serve_plane(r, 1U); return; }
    if (y == PICTURE_H - 1) first_row = vs >> 3;
    i = ((y + vs) >> 3) - first_row;
    if (i >= 0 && i < SLOPE_ROWS) from[i] = -hs >> 9;   /* which copy of the plane the row starts in */
    if (y == PICTURE_H - 1 || (-hs - left) >> 3 < first_col) first_col = (-hs - left) >> 3;
  }
  for (i = 0; i < SLOPE_ROWS; ++i)
    for (c = 0; c < SLOPE_COLS; ++c) {
      const int32_t col = first_col + c - from[i] * 64;
      g_slope[i * SLOPE_COLS + c] = (uint16_t)(col < 0 ? cell_word(v, 1U, first_row + i, -1 - col) ^ 0x0800U : col >= 64 ? cell_word(v, 1U, first_row + i, 127 - col) ^ 0x0800U : cell_word(v, 1U, first_row + i, col));
    }
  (void)r->scenery_window(1U, first_col, first_row, SLOPE_COLS, SLOPE_ROWS, g_slope);
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The bar is the window plane over the first 32 lines and no sprite is ever shown there. Its ornament repeats every 16 pixels, so the wide bar is drawn whole: the lives and the score at the left end of the view, the
 * rocket and the life at the right end, the ornament between them. */
#define BAR_LINES 32
#define BAR_HALF 160
#define BAR_VIEW_HALF (BAR_HALF + 64)
static uint8_t g_bar[2][BAR_VIEW_HALF * BAR_LINES * 4];
static uint32_t bar_shown(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[0].registers[18] & 0x9FU) == (uint32_t)BAR_LINES / 8U && (v->lines[0].registers[17] & 0x9FU) == 0U ? 1U : 0U; }
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t total, uint32_t wide) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U;
  const int32_t w = total / 2;
  uint32_t side;
  if (w > BAR_VIEW_HALF || w < BAR_HALF) return;
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < BAR_LINES; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : total - w + x;   /* the view's column, then the picture's column that is shown there */
        int32_t from = wide == 0U ? at - left : at < BAR_HALF ? at : at >= total - BAR_HALF ? at - total + PICTURE_W : (at - BAR_HALF) & 15;
        uint32_t c;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_bar[side] + (y * w + x) * 4;
        if (from < 0 || from >= PICTURE_W) from &= 15;
        c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 128U + (uint32_t)(from / 8) * 2U), (uint32_t)from & 7U, (uint32_t)y & 7U);
        (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, BAR_LINES, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, BAR_LINES, g_bar[side], (uint32_t)w * 4U);
  }
}

/* The game hides the sprites that rise behind the status bar with two sprites at the hardware's own mask position. In scenes without the bar they would be seen: what the mask covers whole is left out. */
static void hide_masked(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v) {
  Piece piece[80];
  HudPiece hidden[80];
  static const uint8_t k_clear[4] = {0U, 0U, 0U, 0U};
  uint32_t i, n, count = 0U, masked = 0U;
  if (hud_can_move(r) == 0U || bar_shown(v) != 0U) return;
  n = sprites(v, piece);
  for (i = 0U; i < n; ++i) {
    if (piece[i].x == -128 && piece[i].y == 0 && piece[i].h == BAR_LINES) masked = 1U;
    else if (masked != 0U && piece[i].x != -128 && piece[i].y > -piece[i].h && piece[i].y + piece[i].h <= BAR_LINES) { hidden[count].p = piece[i]; hidden[count].right = 0U; ++count; }
  }
  if (count == 0U) return;
  hud_leave_out(r, hidden, count);
  if (layer_open(r, 0U, 0U, 0, 0, 1U, 1U, 1U) != 0U) (void)r->overlay_bitmap(0, 0, 1U, 1U, k_clear, 4U);   /* sprites are only left out of a frame in which something is drawn: one clear pixel is */
}

/* ------------------------------------------------------------------------------------------------------------ the hangings */
/* A castle wall: a gold post at the picture's edge, a blue hanging with a gold border and a rocket flame in its middle, big stones around it, a torch's light from above. */
static uint32_t hanging(int32_t u, int32_t y, uint32_t right) {
  const int32_t grain = (u * 7 + y * 13 + (u ^ y)) % 6, light = y < 90 ? (90 - y) / 3 : 0;
  int32_t red, green, blue;
  (void)right;
  if (u < 2) return u == 0 ? 0x100800FFU : 0xFFE070FFU;
  if (u < 10) {
    const int32_t knob = y % 32, k = 100 - (u - 2) * 8 - (knob > 26 ? 34 : knob == 0 ? -20 : 0);
    return rgba_of(208 * k / 100, 136 * k / 100, 24 * k / 100);
  }
  if (u < 12) return 0x140A04FFU;
  if (u >= 20 && u < 56 && y >= 24 && y < 190 - (u < 38 ? 38 - u : u - 37)) {   /* the hanging, its lower end pointed */
    const int32_t in = u - 20 < 55 - u ? u - 20 : 55 - u, foot = 190 - (u < 38 ? 38 - u : u - 37) - y, fold = (u - 20) % 9 < 4 ? 8 : -6;
    const int32_t cx = u < 38 ? 37 - u : u - 38, fy = y - 72;
    if (y < 28) return rgba_of(188 + light, 124 + light, 30);
    if (in < 3 || foot < 4) return in == 0 || foot == 1 ? 0x604010FFU : rgba_of(214 + fold, 156 + fold, 40);
    if (fy >= 0 && fy < 48 && cx <= (fy < 24 ? fy / 3 : (47 - fy) / 3) + 1) return cx <= (fy < 24 ? fy / 6 : (47 - fy) / 6) ? rgba_of(255, 224, 96) : rgba_of(224, 72 + fold, 24);
    return rgba_of(24 + fold / 2 + light / 2, 52 + fold + light / 2, 128 + fold * 2 + light);
  }
  {
    const int32_t course = y / 20, bx = (u + (course & 1) * 17) % 34, by = y % 20, tone = ((u + (course & 1) * 17) / 34 * 5 + course * 3) % 4 * 5;
    red = 62 + tone + light; green = 60 + tone + light * 3 / 4; blue = 74 + tone + light / 3;
    if (bx == 0 || by == 0) { red -= 38; green -= 36; blue -= 36; }
    else if (bx == 1 || by == 1) { red += 18; green += 18; blue += 18; }
    else if (bx == 33 || by == 19) { red -= 14; green -= 14; blue -= 14; }
  }
  return rgba_of(red - u / 5 + grain, green - u / 5 + grain, blue - u / 5 + grain);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t state, step, section;
  if (f == NULL) return;
  v = f->frame;
  state = ram16(v, STATE); step = ram16(v, STEP);
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 20);
  if ((state == IN_PLAY || state == IN_DEMO) && step >= 2U) hide_masked(f->render, v);
  if (m == 0) return;
  section = ram16(v, SECTION);
  if ((state == IN_PLAY || state == IN_DEMO) && step >= 2U && v->width == (uint32_t)PICTURE_W && section < STORY_ROOMS && (section != FAREWELL || has_map(v) != 0U)) {
    const Room *room = room_of(v);
    const uint32_t mapped = has_map(v), walls = section == MACHINE || (section == ESCAPE && mapped == 0U) ? 1U : 0U;
    int32_t left = m;
    (void)f->render->scene("stage", 5U);
    if (mapped != 0U && walls == 0U) left = room != NULL && room->kind == ROOM_OPEN ? placement(m, s16(ram16(v, CAMERA_X)), room->from, room->to) : placement(m, s16(ram16(v, CAMERA_X)), 0, (int32_t)ram16(v, 0xB1E4U) + 32);
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    if (mapped != 0U) find_blank(v->vram);
    if (mapped != 0U) serve_map(f->render, v, f->vdp, left, room); else serve_plane(f->render, 0U);
    if (section == SLOPE) serve_slope(f->render, v, f->vdp, left); else serve_plane(f->render, 1U);
    if (walls != 0U) draw_sides(f->render, hanging, m, brightness(v, f->vdp));
    if (bar_shown(v) != 0U && (walls == 0U || st.menu == 0U)) draw_bar(f->render, v, f->vdp, left, PICTURE_W + 2 * m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, hanging, m, brightness(v, f->vdp)); }
}
