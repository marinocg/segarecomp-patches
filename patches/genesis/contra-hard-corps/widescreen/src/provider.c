/* Contra: Hard Corps (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), typed ROM edits (edits/widescreen.edits) and guest-asm blocks (src/ram_code.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the scene itself. The game's planes are 64 columns wide and it keeps them current just beside the picture, with the edits for 96 pixels; what the plane does not hold is read from the scene's own block map in work RAM. The view
 *     stays inside the map: at its ends the picture moves to one side of it. A room as wide as the picture has its own walls beside it, turned around;
 * (2) the status bar across the whole view, or the dialog text in the middle of its band;
 * (3) beside the pictures of one screen (title, briefing, endings) the picture itself, turned around row by row, and the edges of the framed ones as they are;
 * (4) a pause menu over the game's own pause, and an area choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xA002 the state (4 the title, 0xA the choice of the player, 0xD play, 0x10 the continue, 0x17 the score) and 0xA004 its step, 0xA008 a demonstration, 0xA020 the
 * scene ends when it is not 0, 0xA081 the players that take part, 0xA083 the pause, 0xA086 what stands on top (3 the status bar, 2 and 4 text), 0xA09C the kind of the map (2 .. 7 have one), 0xFA48 the scene a continue goes
 * back to. The players are at 0xD700 and 0xD780: +0x02 what they do (0x22 they die), +0x58 the frames nothing hurts them. Their records at 0xFA00 and 0xFA20: +0x0C lives, +0x0E the weapon in use, +0x0F the weapons they
 * have (bits 1 .. 4), +0x11 bombs. 0xA1F4 is the list of the parts of the status bar to draw anew. The horizontal interrupt's
 * handler runs from work RAM at 0xE004; src/ram_code.asm holds what stands in its place.
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "CONTRA: HARD CORPS"
#define MOD_ID "contra-hard-corps-widescreen"
#define PICK_HINT "C  CHOOSE AN AREA"
#define GO_CHOICES 18U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_HURT, ITEM_LIVES, ITEM_ARMED, ITEM_ARM, MENU_ITEMS };

/* The panel: the red and the steel of the title. */
#define BRIGHT 0xFFE070FFU
#define WHITE 0xF0F4FFFFU
#define DIM 0xB8B0C0FFU
#define SHADE 0x100408FFU
#define RULE 0x90404CFFU
#define CURSOR 0xC0203070U
#define PANEL_TOP 0x3C1420U
#define PANEL_END 0x10080EU
#define PANEL_LINE 0xE04838FFU
#define PANEL_INNER 0x702028FFU
#include "src/kit.h"

#define STATE 0xA002U
#define STATE_STEP 0xA004U
#define DEMO 0xA008U
#define ENDS_BY 0xA020U
#define ACTIVE 0xA080U
#define PLAYERS 0xA081U
#define PAUSE 0xA083U
#define TOP 0xA086U
#define CAMERA_X 0xA0E8U
#define CAMERA_Y 0xA0ECU
#define DRAW_ANEW 0xA1F4U
#define DRAW_ENTRIES 32U
#define PLAYER 0xD700U
#define PLAYER_SIZE 0x80U
#define P_DOES 0x02U
#define P_SAFE 0x58U
#define P_BLINK 0x1CU
#define RECORD 0xFA00U
#define RECORD_SIZE 0x20U
#define R_LIVES 0x0CU
#define R_WEAPON 0x0EU
#define R_HAS 0x0FU
#define R_BOMBS 0x11U
#define SCENE 0xFA48U
#define IN_TITLE 4U
#define IN_PLAY 0xDU
#define SHOWS_BAR 3U
#define FIRST_SCENE 0x30U
#define DYING 0x22U
#define ALL_WEAPONS 0x1EU
#define BAR_H 40

static const char *const k_places[GO_CHOICES] = {"THE CITY", "THE HIGHWAY", "THE RUINS", "THE MOUNTAINS", "THE BASE", "THE TRAIN", "THE DESERT", "THE JUNGLE", "THE PIPE", "THE SEA", "THE FORTRESS", "THE MISSILE", "LABORATORY", "THE HIVE", "HEADQUARTERS", "SPACE", "ALIEN CELL", "THE ARENA"};
static const uint8_t k_scene[GO_CHOICES] = {0x0CU, 0x11U, 0x44U, 0x13U, 0x14U, 0x15U, 0x01U, 0x06U, 0x0AU, 0x19U, 0x1BU, 0x1DU, 0x20U, 0x23U, 0x26U, 0x29U, 0x2EU, 0x2CU};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"NEVER HURT", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"KEEP WEAPONS", ROW_CHOICE, k_off_on, 2U, 0U}, {"ALL WEAPONS NOW", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t player(uint32_t who) { return PLAYER + who * PLAYER_SIZE; }
static uint32_t record(uint32_t who) { return RECORD + who * RECORD_SIZE; }
static uint32_t is_in(const SegaModHost *h, uint32_t who) { return (get(h, PLAYERS, 1U) >> who & 1U) != 0U && get(h, player(who), 2U) != 0U && get(h, record(who) + R_LIVES, 1U) != 0U ? 1U : 0U; }

static uint32_t game_in_play(const SegaModHost *h) { return get(h, STATE, 2U) == IN_PLAY && get(h, DEMO, 2U) == 0U && get(h, ACTIVE, 1U) != 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSE, 1U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, STATE, 2U) == IN_TITLE && get(h, STATE_STEP, 2U) == 6U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t scene = get(h, SCENE, 1U);
  uint32_t i, best = 0U;   /* the area whose first scene is the nearest below */
  for (i = 0U; i < GO_CHOICES; ++i) if (k_scene[i] <= scene && (k_scene[best] > scene || k_scene[i] > k_scene[best])) best = i;
  return scene >= FIRST_SCENE && scene < 0x44U ? 0U : best;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_places[game_here(h)]); }
/* The same words the game writes when a scene leads to another. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES || game_in_play(h) == 0U) return 0U;
  (void)wr(h, SCENE, 1U, k_scene[n]); (void)wr(h, ENDS_BY, 2U, 1U);
  return 1U;
}
/* A new game starts with the briefing: it is left for the chosen area. */
static void game_start(const SegaModHost *h, uint32_t n) { if (game_in_play(h) != 0U && get(h, SCENE, 1U) == FIRST_SCENE && game_go(h, n) != 0U) st.start = 0U; }
/* The game's own list of the parts of the status bar that are to be drawn: two bytes a part, a zero behind the last. */
static void draw_anew(const SegaModHost *h, uint32_t who, uint32_t part, uint32_t value) {
  uint32_t i;
  for (i = 0U; i + 1U < DRAW_ENTRIES && get(h, DRAW_ANEW + 2U * i, 1U) != 0U; ++i) { }
  if (i + 1U >= DRAW_ENTRIES || get(h, TOP, 1U) != SHOWS_BAR) return;
  (void)wr(h, DRAW_ANEW + 2U * i, 2U, (part | who << 7U) << 8U | value); (void)wr(h, DRAW_ANEW + 2U * i + 2U, 2U, 0U);
}
static uint32_t arm(const SegaModHost *h, uint32_t who) {
  const uint32_t has = get(h, record(who) + R_HAS, 1U);
  uint32_t part;
  if (is_in(h, who) == 0U) return 0U;
  if ((has & ALL_WEAPONS) == ALL_WEAPONS) return 1U;
  (void)wr(h, record(who) + R_HAS, 1U, (has | ALL_WEAPONS) & 0xFEU);
  if (get(h, record(who) + R_WEAPON, 1U) == 0U) (void)wr(h, record(who) + R_WEAPON, 1U, 1U);
  for (part = 5U; part <= 8U; ++part) draw_anew(h, who, part, 1U);
  return 1U;
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) { return row == ITEM_ARM && (arm(h, 0U) | arm(h, 1U)) != 0U ? 1U : 0U; }
static uint32_t game_word_max(uint32_t i) { return i < 2U ? 0x100U : 0U; }
static void game_keep(const SegaModHost *h) {
  uint32_t who;
  for (who = 0U; who < 2U; ++who) {
    const uint32_t at = record(who) + R_LIVES, lives = get(h, at, 1U), safe = get(h, player(who) + P_SAFE, 2U);
    if (st.option[ITEM_LIVES] == 0U || is_in(h, who) == 0U) st.game[who] = 0U;
    else if (lives + 1U > st.game[who]) st.game[who] = lives + 1U;
    else if (lives + 1U < st.game[who]) (void)wr(h, at, 1U, st.game[who] - 1U);
    if (is_in(h, who) == 0U || get(h, player(who) + P_DOES, 2U) == DYING || safe >= 0x8000U) continue;
    if (st.option[ITEM_ARMED] != 0U) (void)arm(h, who);
    if (st.option[ITEM_HURT] != 0U) {   /* the game turns the bit around in every frame of the timer, and draws the player when it is clear */
      if (safe < 2U) (void)wr(h, player(who) + P_SAFE, 2U, 2U);
      (void)wr(h, player(who) + P_BLINK, 1U, get(h, player(who) + P_BLINK, 1U) | 2U);
    }
  }
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_does = UNKNOWN, g_has = UNKNOWN, g_bombs = UNKNOWN;
static void game_forget(void) { g_does = g_has = g_bombs = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {   /* the first gamepad is player 1's */
  const uint32_t does = get(h, PLAYER + P_SAFE, 2U) >= 0x8000U ? 1U : 0U, has = get(h, RECORD + R_HAS, 1U) & ALL_WEAPONS, bombs = get(h, RECORD + R_BOMBS, 1U);
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U && g_does != UNKNOWN) {
    if (does > g_does) feel(h, 65535U, 50000U, 700U);
    else if (bombs < 0x80U && bombs < g_bombs && does == 0U) feel(h, 56000U, 40000U, 500U);
    else if ((has & ~g_has) != 0U) feel_lightly(h, 20000U, 36000U, 160U);
  }
  g_does = does; g_has = has; g_bombs = bombs;
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
#define BAR_HALF 160
#define AT_MASK (-128)         /* a sprite at the hardware's own mask position hides those after it on its lines */
static uint32_t masks_bar(const SegaGenesisFrameView *v) {
  Piece piece[80];
  const uint32_t all = sprites(v, piece);
  uint32_t i;
  for (i = 0U; i < all; ++i) if (piece[i].x == AT_MASK && piece[i].y < BAR_H && piece[i].y + piece[i].h > 0) return 1U;
  return 0U;
}
static uint8_t g_bar[2][(BAR_HALF + 64) * BAR_H * 4];
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t total, uint32_t wide, int32_t rows) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U;
  const int32_t w = total / 2;
  Piece piece[80];
  const uint32_t all = sprites(v, piece);
  uint32_t side, i, n = 0U;
  if (w > BAR_HALF + 64 || w < BAR_HALF || rows > BAR_H) return;
  for (i = 0U; i < all; ++i) if (piece[i].y < rows && piece[i].y + piece[i].h > 0 && piece[i].x >= AT_MASK) piece[n++] = piece[i];
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < rows; ++y) {
      uint32_t seen = 0U;
      while (seen < n && (piece[seen].x != AT_MASK || y < piece[seen].y || y >= piece[seen].y + piece[seen].h)) ++seen;
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : total - w + x, px = at - left, cell = wide == 0U ? px : side == 0U ? (x < BAR_HALF ? x : -1) : x >= w - BAR_HALF ? PICTURE_W - w + x : -1;
        uint32_t c = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_bar[side] + (y * w + x) * 4;
        if (cell >= 0 && cell < PICTURE_W) {
          c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 128U + (uint32_t)(cell / 8) * 2U), (uint32_t)cell & 7U, (uint32_t)y & 7U);
          for (i = 0U; i < seen; ++i) {   /* the frame around the weapon in use stands before the window */
            const uint32_t over = piece_pixel(v, &piece[i], cell - piece[i].x, y - piece[i].y);
            if (over != 0U) { if (c == 0U || (piece[i].word & 0x8000U) != 0U) c = over; break; }
          }
          (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        }
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, (uint32_t)rows, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, (uint32_t)rows, g_bar[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the scene beside the picture */
/* Plane A is a part of the scene's block map: 0xA110 / 0xA112 the size of the map in pixels - 32, 0xA140 one byte a block of 32 x 32 pixels, 0xA13C the blocks: 4 x 4 cells each. The plane holds the map from 96 pixels left of the
 * column 0xA108 to 416 right of it (with the edits); a view that is moved to one side of the picture reads the rest from the map itself. */
#define DRAWN_X 0xA108U
#define MAP_SHIFT 0xA124U
static uint32_t has_map(const SegaGenesisFrameView *v) { const uint32_t kind = ram16(v, 0xA09CU) >> 8U; return kind >= 2U && kind <= 7U ? 1U : 0U; }
static uint32_t map_word(const SegaGenesisFrameView *v, int32_t c, int32_t r) {
  const uint32_t x = (uint32_t)c, y = (uint32_t)r, how = ram16(v, MAP_SHIFT);
  uint32_t row = y * 8U & ram16(v, 0xA112U), block;
  row = how == 0xE943U ? row << 4U : how == 0xE743U ? row << 3U : how == 0xE543U ? row << 2U : how == 0xE343U ? row << 1U : how == 0xE24BU ? row >> 1U : row;
  block = v->work_ram[(ram16(v, 0xA142U) + row + ((x * 8U & ram16(v, 0xA110U)) >> 5U)) & 0xFFFFU];
  return ram16(v, (ram16(v, 0xA13EU) + block * 32U + (y & 3U) * 8U + (x & 3U) * 2U) & 0xFFFEU);
}

/* Scenes that share a map with others: where the room around the camera begins and ends in the map's pixels. The view stays inside; a room as wide as the picture has its own walls beside it, turned around. HELD: the game draws
 * other things over the map or loads the tiles of the next part later, so the view shows only what the plane holds. */
enum { ROOM_MAP, ROOM_HELD };
typedef struct Room { uint8_t scene, kind; uint16_t from, to; } Room;
static const Room k_rooms[] = {{0x01U, ROOM_HELD, 0U, 0x1000U}, {0x07U, ROOM_MAP, 0x600U, 0x1000U}, {0x08U, ROOM_MAP, 0U, 0x340U}, {0x0BU, ROOM_MAP, 0U, 0x340U}, {0x10U, ROOM_MAP, 0U, 0x2000U}, {0x1CU, ROOM_MAP, 0U, 0xA00U},
                               {0x23U, ROOM_MAP, 0xE00U, 0xF40U}, {0x26U, ROOM_HELD, 0U, 0x1900U}, {0x2AU, ROOM_MAP, 0U, 0x1940U}, {0x2CU, ROOM_MAP, 0x100U, 0x240U},
                               {0x30U, ROOM_MAP, 0U, 0x140U}, {0x31U, ROOM_MAP, 0U, 0x140U}, {0x32U, ROOM_MAP, 0U, 0x140U}, {0x33U, ROOM_MAP, 0U, 0x140U}, {0x34U, ROOM_MAP, 0U, 0x140U}, {0x3BU, ROOM_MAP, 0x400U, 0x540U}};
static uint32_t room_of(const SegaGenesisFrameView *v, uint32_t scene, int32_t *from, int32_t *to) {
  const int32_t cam = s16(ram16(v, CAMERA_X));
  uint32_t i;
  *from = 0; *to = (int32_t)ram16(v, 0xA110U) + 32;
  for (i = 0U; i < sizeof k_rooms / sizeof k_rooms[0]; ++i)
    if (k_rooms[i].scene == scene && cam >= (int32_t)k_rooms[i].from - 16 && cam + PICTURE_W <= (int32_t)k_rooms[i].to + 16) { *from = k_rooms[i].from; *to = k_rooms[i].to; return k_rooms[i].kind; }
  return ROOM_MAP;
}
#define WINDOW 64
static uint16_t g_words[WINDOW * WINDOW];
static int32_t mirrored(int32_t c, int32_t from, int32_t to, uint32_t *turned) {   /* a column of the room for any column */
  *turned = 0U;
  if (c < from) { c = 2 * from - 1 - c; *turned = 0x0800U; } else if (c >= to) { c = 2 * to - 1 - c; *turned = 0x0800U; }
  return c < from ? from : c >= to ? to - 1 : c;
}
/* The lines whose scroll fits (`same`: the plane column at the picture's left edge) are drawn from a window of words, the others from the VDP's own plane. */
static int32_t window_rows(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t cam, int32_t reach, int32_t *hs0, int32_t *first_row) {
  uint8_t rows[PICTURE_H / 8];
  int32_t y, low = 0, high = 0, vs = 0, nearest = reach + 1;
  uint32_t any = 0U;
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = ((int32_t)v->lines[0].registers[18] & 0x1F) * 8; y < PICTURE_H; ++y) {   /* the line that is the nearest to the camera leads */
    int32_t hs = 0, off;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &hs) != 0) continue;
    off = ((-hs - cam + 256) & 511) - 256;
    if (off < 0) off = -off;
    if (off < nearest) { nearest = off; *hs0 = hs; }
  }
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t hs = 0, off;
    uint32_t fits = 0U;
    if (y >= ((int32_t)v->lines[0].registers[18] & 0x1F) * 8 && vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &hs) == 0 && vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, plane, 0U, &vs) == 0) {
      off = ((-hs - cam + 256) & 511) - 256;
      if (off >= -reach && off <= reach) {
        const int32_t from = any == 0U || y + vs < low ? y + vs : low, to = any == 0U || y + vs > high ? y + vs : high;
        if (to - from < (WINDOW - 2) * 8 && hs - *hs0 <= 16 && *hs0 - hs <= 16) { low = from; high = to; any = 1U; fits = 1U; }
      }
    }
    if (fits == 0U) rows[y / 8] = (uint8_t)(rows[y / 8] | (1U << ((uint32_t)y & 7U)));
  }
  (void)r->scenery_generic_rows(plane, rows, PICTURE_H, PICTURE_H / 8U);
  *first_row = low >> 3;
  return any == 0U ? 0 : (high >> 3) - *first_row + 1;
}
/* The hive's shaft stands alone in the map: beside its two walls there is nothing. The wall is a pattern of five tiles, turned around after each five; it goes on to both sides. */
#define HIVE 0x23U
#define SHAFT 0x198
#define SHAFT_END 0x1C0
static uint32_t shaft_word(const SegaGenesisFrameView *v, int32_t c, int32_t r) {
  const uint32_t edge = c < SHAFT ? map_word(v, SHAFT, r) - 1U : map_word(v, SHAFT_END - 1, r) - 4U;
  int32_t at = (c < SHAFT ? c - (SHAFT - 1) : c - (SHAFT_END - 5)) % 10;
  if (edge < 0x100U || edge > 0x118U || (c >= SHAFT && c < SHAFT_END)) return 0U;
  if (at < 0) at += 10;
  return at < 5 ? edge + (uint32_t)at : (edge + (uint32_t)(9 - at)) | 0x0800U;
}
static void serve_map(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t from, int32_t to, uint32_t scene) {
  const int32_t cam = s16(ram16(v, CAMERA_X)), cy = s16(ram16(v, CAMERA_Y)), drawn = s16(ram16(v, DRAWN_X));
  int32_t hs = 0, first_row = 0, i, c;
  const int32_t tall = window_rows(r, v, vdp, 0U, cam, 32, &hs, &first_row), first_col = ((-left - hs) >> 3) - 3;
  const int32_t seen = (cam + ((-hs - cam + 256) & 511) - 256) >> 3;   /* the map's column at the plane's column -hs / 8 */
  for (i = 0; i < tall; ++i) {
    const int32_t row = first_row + i, map_row = (cy >> 3) + (((row - (cy >> 3) + 4) & 63) - 4);
    for (c = 0; c < WINDOW; ++c) {
      const int32_t col = first_col + c, shift = seen - ((-hs) >> 3);
      uint32_t turned;
      const int32_t world = mirrored(col + shift, from / 8, to / 8, &turned);
      g_words[i * WINDOW + c] = (uint16_t)((world * 8 >= drawn - 96 && world * 8 < drawn + 416 ? cell_word(v, 0U, row, world - shift) : map_word(v, world, map_row)) ^ turned);
      if (scene == HIVE && g_words[i * WINDOW + c] == 0U) g_words[i * WINDOW + c] = (uint16_t)shaft_word(v, world, map_row);
    }
  }
  if (tall > 0) (void)r->scenery_window(0U, first_col, first_row, WINDOW, (uint32_t)tall, g_words);
}
/* A plane that holds a picture of 320 pixels and nothing beside it goes on turned around, row by row: only what reaches the picture's edge does. FIRE: a wall of fire from the left edge goes on as it is, to both sides. ALONE: what stands beside the picture in the plane comes in later. LONE: only its edges go on, as they are. */
enum { AS_PICTURE, AS_FIRE, AS_ALONE, AS_LONE };
static void serve_picture(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t left, uint32_t how) {
  int32_t hs = 0, first_row = 0, i, c;
  int32_t tall, first_col;
  if (plane_cols(v->lines[0].registers) != 64U) { serve_plane(r, plane); return; }
  tall = window_rows(r, v, vdp, plane, 0, how == AS_FIRE ? 256 : 16, &hs, &first_row); first_col = ((-left - hs) >> 3) - 3;
  for (i = 0; i < tall; ++i) {
    const int32_t row = first_row + i;
    const uint32_t blank = cell_word(v, plane, row, 40);
    uint32_t alone = 1U, turned;
    for (c = 41; c < 64 && alone != 0U && how != AS_ALONE && how != AS_LONE; ++c) if (cell_word(v, plane, row, c) != blank) alone = 0U;
    for (c = 0; c < WINDOW; ++c) {
      const int32_t col = first_col + c, from = how == AS_FIRE ? (-hs + 7) >> 3 : 0, to = how == AS_FIRE ? (-hs + PICTURE_W) >> 3 : 40;
      int32_t own = col;
      turned = 0U;
      if (how == AS_FIRE) own = col < from ? from : col >= to ? to - 1 : col;
      else if (how == AS_LONE) own = col < 0 ? 0 : col >= 40 ? 39 : col;
      else if (alone != 0U && (col < 0 || col >= 40)) { if (cell_word(v, plane, row, col < 0 ? 0 : 39) != blank) own = mirrored(col, 0, 40, &turned); else own = 40; }
      g_words[i * WINDOW + c] = (uint16_t)(cell_word(v, plane, row, own) ^ turned);
    }
  }
  if (tall > 0) (void)r->scenery_window(plane, first_col, first_row, WINDOW, (uint32_t)tall, g_words);
}

/* The road that is seen from behind stands once in plane A, and every line of it is moved on its own: where the plane begins anew beside the picture there is no second road, but the fields of plane B. */
#define ROAD_COLS 128
#define ROAD_ROWS 30
#define HORIZON 16U            /* the row of the plane where the road begins; above it is the sky */
static uint16_t g_road[ROAD_COLS * ROAD_ROWS];
static void serve_road(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left) {
  int32_t copy[ROAD_ROWS], first_col = 0, first_row = 0, y, c, i, hs = 0, vs = 0;
  for (i = 0; i < ROAD_ROWS; ++i) copy[i] = 0;
  for (y = PICTURE_H - 1; y >= 0; --y) {
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 0U, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, 0U, 0U, &vs) != 0) { serve_plane(r, 0U); return; }
    hs = ((hs + 512) & 1023) - 512;
    if (y == PICTURE_H - 1) first_row = vs >> 3;
    i = ((y + vs) >> 3) - first_row;
    if (i >= 0 && i < ROAD_ROWS) copy[i] = (256 - hs) >> 9;   /* which copy of the plane is the road in the picture */
    if (y == PICTURE_H - 1 || (-hs - left) >> 3 < first_col) first_col = (-hs - left) >> 3;
  }
  for (i = 0; i < ROAD_ROWS; ++i) {
    const uint32_t road = ((uint32_t)(first_row + i) & 31U) >= HORIZON ? 1U : 0U;
    for (c = 0; c < ROAD_COLS; ++c) {
      const int32_t col = first_col + c - copy[i] * 64;
      g_road[i * ROAD_COLS + c] = (uint16_t)cell_word(v, 0U, first_row + i, road != 0U && (col < 0 || col >= 64) ? 63 : col);
    }
  }
  (void)r->scenery_window(0U, first_col, first_row, ROAD_COLS, ROAD_ROWS, g_road);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
#define FIRE_WALL 0x27U
#define ENDINGS 0x35U         /* the scenes 0x35 .. 0x43 are pictures of one screen, but one */
#define ENDINGS_LAST 0x43U
#define FALLING 0x0DU         /* a building falls through plane B */
#define ROAD_FROM 0x44U       /* the byte at SCENE is where a CONTINUE goes back to: the road ahead of it has this one */
#define ROAD_FLAG 0xA09EU
static uint32_t an_ending(uint32_t scene) { return scene >= ENDINGS && scene <= ENDINGS_LAST && scene != 0x3BU ? 1U : 0U; }
static uint32_t shown_as(uint32_t scene) {   /* letters, faces and small framed pictures stand alone */
  return scene == FIRE_WALL ? AS_FIRE : scene == FALLING ? AS_ALONE : scene == 0x3AU || scene == 0x3CU || scene == 0x3DU || scene == 0x41U || scene == 0x42U ? AS_LONE : AS_PICTURE;
}
static uint32_t on_road(const SegaGenesisFrameView *v, uint32_t scene) { return scene == ROAD_FROM && (ram16(v, ROAD_FLAG) >> 8U) != 0U ? 1U : 0U; }
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t state, scene, plays, kind;
  int32_t band, left = m;
  (void)draw_sides; (void)rgba_of;   /* of the kit: this game needs no painted sides */
  if (f == NULL) return;
  v = f->frame; state = ram16(v, STATE); scene = ram16(v, SCENE) >> 8U;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 209);
  band = ((int32_t)v->lines[0].registers[18] & 0x9F) * 8;
  if (m == 0) {   /* the viewer does not know the mask: with it the bar is drawn here at the original aspect too */
    if (state == IN_PLAY && band > 0 && band <= BAR_H && v->width == (uint32_t)PICTURE_W && masks_bar(v) != 0U) draw_bar(f->render, v, f->vdp, 0, PICTURE_W, 0U, band);
    return;
  }
  plays = state == IN_PLAY && (ram16(v, ACTIVE) >> 8U) != 0U && v->width == (uint32_t)PICTURE_W ? 1U : 0U;
  (void)f->render->scene(plays != 0U ? "stage" : "screen", plays != 0U ? 5U : 6U);
  if (plays != 0U && has_map(v) != 0U && an_ending(scene) == 0U && on_road(v, scene) == 0U) {
    int32_t from, to;
    kind = room_of(v, scene, &from, &to);
    if (to - from > PICTURE_W) left = placement(m, s16(ram16(v, CAMERA_X)), from, to);
    if (kind == ROOM_HELD) left = left > 96 ? 96 : left < 2 * m - 88 ? 2 * m - 88 : left;
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    serve_map(f->render, v, f->vdp, left, from, to, scene);
  } else { (void)f->render->view_left((uint32_t)left, (uint32_t)m); if (plays != 0U && on_road(v, scene) != 0U) serve_road(f->render, v, f->vdp, left); else serve_picture(f->render, v, f->vdp, 0U, left, plays != 0U && an_ending(scene) != 0U ? shown_as(scene) : AS_PICTURE); }
  if (plays != 0U && on_road(v, scene) != 0U) serve_plane(f->render, 1U); else serve_picture(f->render, v, f->vdp, 1U, left, plays == 0U ? AS_PICTURE : shown_as(scene));
  if (band > 0 && band <= BAR_H && v->width == (uint32_t)PICTURE_W) draw_bar(f->render, v, f->vdp, m, PICTURE_W + 2 * m, st.option[ITEM_HUD] == HUD_WIDE && (ram16(v, TOP) >> 8U) == SHOWS_BAR ? 1U : 0U, band);
}
