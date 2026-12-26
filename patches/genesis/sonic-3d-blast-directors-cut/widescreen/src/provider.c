/* Sonic 3D Blast Director's Cut (Genesis): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest routines (src/mailbox.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the level itself. The game keeps nothing beside its picture: every cell of the foreground has a tile of its own in video memory, made when the cell comes into view. So this provider draws the margins from the level's map
 *     (in work RAM) and from its blocks and tiles, which src/mailbox.asm hands over from the cartridge, 1600 bytes a frame, and which it remembers while the zone lasts. The background's tiles, the colours of every line and the
 *     sprites are those of the frame, drawn in the video chip's own order. The view stays inside the level;
 * (2) the rings that lie there (from the game's own list), and everything else that moves: the edits make the game's objects, effects, lost rings and sparks visible 64 pixels further on both sides;
 * (3) the counters in the corners of the view (or, as an option, where the game puts them, or nowhere);
 * (4) a drawn GARDEN (this package's own procedural art) beside the menus and the special stage; a screen whose lines end in one colour goes on in that colour;
 * (5) a pause menu over the game's own pause, and a stage choice on the main menu.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0x0402 the vertical interrupt's routine (0x5F02 = play), 0x0412 the level editor plays, 0x0440 a demonstration, 0x06B2 the level, 0x06B8 the stage's place in the order of
 * play, 0x06BA the lives, 0x06BE on the way to a special stage, 0x0896 / 0x0898 the camera, 0x0A34 the foreground's tiles, 0x0A38 + 0x0A3C the background's blocks, 0x0A3C the foreground's, 0x0A9E / 0x0AA2 the rings (decimal,
 * binary), 0x0AA4 the clock in seconds, 0x0B2C the shield, 0x0BB0 the pause, 0x2198 ten rows of the map, 0xC358 Sonic, 0xE686 / 0xE77C the rings of each column. 0xF180-0xF7F3 is not the game's (see src/mailbox.asm).
 * At the original aspect and with the default options the provider writes no guest memory. */
#define MENU_TITLE "SONIC 3D BLAST"
#define MOD_ID "sonic-3d-blast-directors-cut-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 22U
#define LIT_CELLS 30U
#define GAME_EVERY_FRAME every_frame

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_SAFE, ITEM_TIME, ITEM_RINGS, MENU_ITEMS };

/* The panel: the meadow at night, Sonic's gold. */
#define BRIGHT 0xFFE040FFU
#define WHITE 0xF4F8F0FFU
#define DIM 0xA8D8A0FFU
#define SHADE 0x041008FFU
#define RULE 0x48A048FFU
#define CURSOR 0xE0702060U
#define PANEL_TOP 0x10482CU
#define PANEL_END 0x061810U
#define PANEL_LINE 0xF0A020FFU
#define PANEL_INNER 0x307838FFU
#include "src/kit.h"

#define INTERRUPT 0x0404U      /* the low word of the routine's address */
#define PLAYING 0x5F02U
#define PLAYING_BUSY 0x5EF8U
#define WAITING 0x5E8CU
#define EDITED 0x0412U
#define DEMO 0x0440U
#define LEVEL 0x06B2U
#define STAGE 0x06B8U
#define LIVES 0x06BAU
#define TO_SPECIAL 0x06BEU
#define KEPT_CLOCK 0x06EAU
#define CAMERA_X 0x0896U
#define CAMERA_Y 0x0898U
#define TILES 0x0A34U
#define BACK_BLOCKS 0x0A38U    /* less the foreground's */
#define BLOCKS 0x0A3CU
#define RINGS_SHOWN 0x0A9EU
#define RINGS 0x0AA2U
#define CLOCK 0x0AA4U
#define SHIELD 0x0B2CU
#define PAUSED 0x0BB0U
#define MENU_CURSOR 0x0C46U
#define MENU_CLOCK 0x0C4AU
#define MAP_ROWS 0x2198U
#define FALLS 0xC372U          /* Sonic's vertical speed, whole pixels */
#define GONE 0xC39AU
#define SAFE 0xC3D4U
#define RING_COLUMNS 0xE686U
#define RING_LIST 0xE77CU
#define MAIL_KEY 0xF180U
#define MAIL_IS 0x4D41494CU
#define MAIL_ASK 0xF184U
#define MAIL_GOT 0xF188U
#define MAIL 0xF1A0U
#define ASK_START 0xF7F0U
#define ASK 0xA550U
#define MENU_SPRITES 0xF7FCU
#define ROM_END 0x3FF5C0U
#define LEVEL_W 8160
#define CLOCK_LAST 539U        /* the clock turns red after nine minutes and ends the game after ten */
#define LIVES_MAX 99U

static const char *const k_stages[GO_CHOICES] = {"GREEN GROVE 1", "GREEN GROVE 2", "GREEN GROVE BOSS", "RUSTY RUIN 1", "RUSTY RUIN 2", "RUSTY RUIN BOSS", "SPRING STADIUM 1", "SPRING STADIUM 2", "SPRING STADIUM BOSS",
  "DIAMOND DUST 1", "DIAMOND DUST 2", "DIAMOND DUST BOSS", "VOLCANO VALLEY 1", "VOLCANO VALLEY 2", "VOLCANO VALLEY BOSS", "GENE GADGET 1", "GENE GADGET 2", "GENE GADGET BOSS", "PANIC PUPPET 1", "PANIC PUPPET 2", "PANIC PUPPET BOSS", "THE FINAL FIGHT"};
static const uint8_t k_level[GO_CHOICES] = {1U, 2U, 3U, 7U, 6U, 8U, 15U, 16U, 17U, 9U, 10U, 11U, 13U, 12U, 14U, 4U, 5U, 18U, 20U, 19U, 21U, 22U};   /* the level of each stage */
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_stages, GO_CHOICES, 0U}, {"COUNTERS", ROW_CHOICE, k_hud_names, 3U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"INFINITE LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"INVINCIBLE", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS TIME", ROW_CHOICE, k_off_on, 2U, 0U}, {"TAKE 50 RINGS", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
/* st.game[0]: the stage + 1 that GO TO waits to enter. [1]: the most lives seen, + 1. [2], [3]: the main menu's clock, and for how many frames it has moved. */
#define MENU_MOVES 8U
static uint32_t game_word_max(uint32_t i) { return i == 0U ? GO_CHOICES : i == 1U ? LIVES_MAX + 1U : i == 2U ? 0xFFFFU : i == 3U ? MENU_MOVES : 0U; }

static uint32_t plays(const SegaModHost *h) { const uint32_t at = get(h, INTERRUPT, 2U); return at == PLAYING || at == PLAYING_BUSY ? 1U : 0U; }
static uint32_t game_in_play(const SegaModHost *h) {
  const uint32_t level = get(h, LEVEL, 2U);
  return plays(h) != 0U && level >= 1U && level <= GO_CHOICES && get(h, EDITED, 2U) == 0U && get(h, DEMO, 2U) == 0U && get(h, TO_SPECIAL, 2U) == 0U && get(h, GONE, 2U) != 1U ? 1U : 0U;
}
static uint32_t game_paused(const SegaModHost *h) { return (get(h, PAUSED, 2U) & 0x8000U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) {
  const uint32_t y = get(h, MENU_SPRITES, 2U), at = get(h, MENU_CURSOR, 1U);
  return st.game[3] >= MENU_MOVES && get(h, INTERRUPT, 2U) == WAITING && at >= 1U && at <= 7U && (y == 0xA0U || y == 0xB0U) ? 1U : 0U;
}
static uint32_t game_here(const SegaModHost *h) { const uint32_t n = get(h, STAGE, 2U); return n >= 1U && n <= GO_CHOICES ? n - 1U : 0U; }
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_stages[game_here(h)]); }
/* GO TO takes the way of a lost life, which loads the level again: the level is changed once the game has left the old one. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) { st.game[0] = n + 1U; (void)wr(h, GONE, 2U, 1U); return 1U; }
static void game_start(const SegaModHost *h, uint32_t n) { if (game_title(h) != 0U) (void)wr(h, ASK_START, 2U, ASK + n); }

static uint32_t decimal(uint32_t v) { return v / 100U % 10U * 256U + v / 10U % 10U * 16U + v % 10U; }
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  uint32_t rings = get(h, RINGS, 2U);
  if (row != ITEM_RINGS || rings >= 999U) return 0U;
  rings = rings + 50U > 999U ? 999U : rings + 50U;
  return wr(h, RINGS, 2U, rings) == 0 && wr(h, RINGS_SHOWN, 2U, decimal(rings)) == 0 ? 1U : 0U;
}
static void game_keep(const SegaModHost *h) {
  const uint32_t lives = get(h, LIVES, 2U);
  if (st.option[ITEM_LIVES] == 0U) st.game[1] = 0U;
  else if (lives <= LIVES_MAX) {
    if (lives + 1U > st.game[1]) st.game[1] = lives + 1U;
    if (st.game[1] < 3U) st.game[1] = 3U;   /* two at least, so that a loss is never the last */
    if (lives + 1U < st.game[1]) (void)wr(h, LIVES, 2U, st.game[1] - 1U);
  }
  if (st.option[ITEM_SAFE] != 0U && get(h, SAFE, 2U) < 240U) (void)wr(h, SAFE, 2U, 300U);   /* the game's own invincibility, renewed: it ends by itself soon after the option is taken back */
  if (st.option[ITEM_TIME] != 0U && get(h, CLOCK, 2U) > CLOCK_LAST) (void)wr(h, CLOCK, 2U, CLOCK_LAST);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_rings = UNKNOWN, g_lives, g_shield, g_level;
static int32_t g_falls;
static void cache_forget(void);
static void events_forget(void) { g_rings = UNKNOWN; }
static void game_forget(void) { events_forget(); cache_forget(); }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t rings = get(h, RINGS, 2U), lives = get(h, LIVES, 2U), shield = get(h, SHIELD, 2U), level = get(h, LEVEL, 2U);
  const int32_t falls = s16(get(h, FALLS, 2U));
  if (plays(h) == 0U || level == 0U || level != g_level) { events_forget(); g_level = level; g_falls = 0; return; }
  if (quiet == 0U && g_rings != UNKNOWN) {
    if (lives < g_lives) feel(h, 65535U, 30000U, 700U);
    else if ((rings < g_rings) || (shield == 0U && g_shield != 0U && (g_shield & 0x8000U) == 0U)) feel(h, 60000U, 40000U, 350U);
    else if (lives > g_lives) feel(h, 12000U, 40000U, 200U);
    else if (g_falls <= 2 && falls >= 9) feel_lightly(h, 26000U, 52000U, 150U);   /* a spring or a bumper throws him up */
    else if (g_falls <= -7 && falls >= -1) feel_lightly(h, 30000U, 12000U, 90U);  /* a hard landing */
  }
  g_rings = rings; g_lives = lives; g_shield = shield; g_falls = falls;
}

/* ------------------------------------------------------------------------------------------------------------ the level's blocks and tiles */
/* Copies of the cartridge, filled piece by piece through the mailbox. They are no part of the saved state: what is missing is asked for again. */
#define PIECE 1600U
#define BLOCK_PIECES 55U       /* both planes' blocks: at most 0x15400 bytes */
#define TILE_PIECES 77U        /* at most 0xF00 foreground tiles */
#define PIECES (BLOCK_PIECES + TILE_PIECES)
static uint8_t g_store[PIECES * PIECE];
static uint8_t g_have[PIECES];
static uint32_t g_blocks_at, g_tiles_at;   /* what the store holds */
static uint32_t g_want;                    /* the piece that is asked for, + 1 */
static uint32_t g_first_missing;           /* the first piece that this frame misses, + 1 */

/* The margins of a zone stay dark until all they show is here, then they light up. */
#define CURTAIN_STEP 17U
#define CURTAIN_WAIT 240U
static uint32_t g_curtain, g_waited, g_hole;
/* The cartridge does not change with a loaded state: only what was asked for is forgotten. */
static void cache_forget(void) { g_want = 0U; }
static uint32_t ram32(const SegaGenesisFrameView *v, uint32_t at) { return (ram16(v, at) << 16) | ram16(v, at + 2U); }
static uint32_t piece_address(uint32_t n) { return n < BLOCK_PIECES ? g_blocks_at + n * PIECE : g_tiles_at + (n - BLOCK_PIECES) * PIECE; }

/* `at` bytes into the blocks or the tiles; NULL while they are not here. */
static const uint8_t *stored(uint32_t tiles, uint32_t at) {
  const uint32_t n = at / PIECE + (tiles != 0U ? BLOCK_PIECES : 0U);
  if (n >= (tiles != 0U ? PIECES : BLOCK_PIECES)) return NULL;
  if (g_have[n] == 0U) { if (g_first_missing == 0U) g_first_missing = n + 1U; return NULL; }
  return g_store + (tiles != 0U ? BLOCK_PIECES * PIECE : 0U) + at;
}

/* What the mailbox brought; and the level that is loaded now. 1 = there is one. */
static uint32_t collect(const SegaGenesisFrameView *v) {
  const uint32_t blocks = ram32(v, BLOCKS), tiles = ram32(v, TILES), level = ram16(v, LEVEL);
  uint32_t i;
  if (level < 1U || level > GO_CHOICES || blocks < 0x200U || blocks >= ROM_END || tiles < 0x200U || tiles >= ROM_END || ((blocks | tiles) & 1U) != 0U) { g_want = 0U; return 0U; }
  if (blocks != g_blocks_at) { for (i = 0U; i < BLOCK_PIECES; ++i) g_have[i] = 0U; g_blocks_at = blocks; g_want = g_curtain = g_waited = 0U; }
  if (tiles != g_tiles_at) { for (i = BLOCK_PIECES; i < PIECES; ++i) g_have[i] = 0U; g_tiles_at = tiles; g_want = g_curtain = g_waited = 0U; }
  if (g_want != 0U && ram32(v, MAIL_GOT) == piece_address(g_want - 1U) && ram32(v, MAIL_KEY) == 0U) {
    for (i = 0U; i < PIECE; ++i) g_store[(g_want - 1U) * PIECE + i] = v->work_ram[MAIL + i];
    g_have[g_want - 1U] = 1U;
    g_want = 0U;
  }
  g_first_missing = 0U;
  return 1U;
}
/* The next piece: what the frame missed, else the next one of the zone. */
static void choose_piece(void) {
  uint32_t i;
  if (g_want != 0U) return;
  if (g_first_missing == 0U) for (i = 0U; i < PIECES; ++i) if (g_have[i] == 0U) { g_first_missing = i + 1U; break; }
  if (g_first_missing == 0U) return;
  if (piece_address(g_first_missing - 1U) + PIECE > ROM_END) { for (i = 0U; i < PIECE; ++i) g_store[(g_first_missing - 1U) * PIECE + i] = 0U; g_have[g_first_missing - 1U] = 1U; return; }   /* past the end of the cartridge */
  g_want = g_first_missing;
}
static void every_frame(const SegaModHost *h) {
  const uint32_t now = get(h, MENU_CLOCK, 2U), level = get(h, LEVEL, 2U);
  if (g_want != 0U) { (void)wr(h, MAIL_ASK, 4U, piece_address(g_want - 1U)); (void)wr(h, MAIL_KEY, 4U, MAIL_IS); }
  if (now == st.game[2]) st.game[3] = 0U; else if (st.game[3] < MENU_MOVES) ++st.game[3];
  st.game[2] = now;
  if (st.game[0] != 0U && get(h, INTERRUPT, 2U) == WAITING) {
    static const uint16_t clear[] = {KEPT_CLOCK, 0x06E6U, 0x06E8U, 0x06F0U, 0x06F2U, 0x06F4U, 0x06F6U, 0x06F8U, 0x06FAU};
    uint32_t i;
    if (level >= 1U && level <= GO_CHOICES) {
      (void)wr(h, STAGE, 2U, st.game[0]);
      (void)wr(h, LEVEL, 2U, k_level[st.game[0] - 1U]);
      (void)wr(h, LIVES, 2U, get(h, LIVES, 2U) + 1U);   /* the way of a lost life takes one */
      for (i = 0U; i < (uint32_t)(sizeof clear / sizeof clear[0]); ++i) (void)wr(h, clear[i], 2U, 0U);
    }
    st.game[0] = 0U;
  }
}

/* The words of a cell of the level: a row of the map has three bytes for each block of 32 pixels, for both planes. 0 = not here yet. */
typedef struct Cell { uint32_t front, front_tile, back; } Cell;   /* the front's tile is counted from the zone's first, the back's lies in video memory */
static uint32_t level_cell(const SegaGenesisFrameView *v, int32_t cx, int32_t cy, Cell *cell) {
  const uint8_t *map, *front, *back;
  uint32_t a, b, turn;
  cell->front = cell->front_tile = cell->back = 0U;
  if (cx < 0 || cx >= LEVEL_W / 8 || cy < 0 || cy >= 512) return 1U;
  map = v->work_ram + MAP_ROWS + (uint32_t)(cy / 4 % 10) * 0x300U + (uint32_t)(cx / 4) * 3U;
  a = ((uint32_t)map[0] << 8 | map[2]) & 0xFFF0U; b = (uint32_t)map[1] << 8 | (map[2] & 15U) << 4;
  turn = (b & 16U) != 0U ? 1U : 0U;
  front = stored(0U, (a & 0xFFE0U) + (uint32_t)(cy & 3) * 8U + (uint32_t)(turn != 0U ? 3 - (cx & 3) : (cx & 3)) * 2U);
  back = stored(0U, (ram32(v, BACK_BLOCKS) & 0x1FFFFU) + (b & 0xFFE0U) + (uint32_t)(cy & 3) * 8U + (uint32_t)(cx & 3) * 2U);
  if (front == NULL || back == NULL) return 0U;
  cell->front = rd16(front) ^ (turn != 0U ? 0x0800U : 0U) ^ ((a & 16U) != 0U ? 0x8000U : 0U);
  cell->front_tile = (cell->front & 0x7FFU) + ((cell->front & 0x4000U) != 0U ? 0x800U : 0U);
  cell->front &= 0xB800U;
  cell->back = rd16(back) | (ram16(v, LEVEL) < 4U ? 0x2000U : 0U);
  return 1U;
}
/* The frame shows this level: the background's words are those of the map. */
static uint32_t level_shown(const SegaGenesisFrameView *v, int32_t cam_x, int32_t cam_y) {
  const uint16_t *reg = v->lines[PICTURE_H / 2].registers;
  uint32_t right = 0U, seen = 0U;
  int32_t i;
  if ((reg[2] & 0x38U) != 0x30U || (reg[4] & 7U) != 7U || (reg[16] & 0x33U) != 1U || (reg[11] & 7U) != 0U || (reg[12] & 0x81U) != 0x81U) return 0U;
  for (i = 0; i < 24; ++i) {
    const int32_t cx = (cam_x + 24 + i * 67 % 272) >> 3, cy = (cam_y + 12 + i * 37 % 196) >> 3;
    Cell cell;
    if (level_cell(v, cx, cy, &cell) == 0U) continue;
    ++seen;
    if (cell_word(v, 1U, cy, cx) == (cell.back & ((cell.back & 0x8000U) != 0U && (cell.front & 0x8000U) == 0U ? 0U : 0xFFFFU))) ++right;
  }
  return seen >= 8U && right * 10U >= seen * 7U ? 1U : 0U;
}

/* ------------------------------------------------------------------------------------------------------------ the margins */
#define MARGIN_W 256
static uint8_t g_margin[2][MARGIN_W * PICTURE_H * 4];
static uint8_t g_ink[MARGIN_W * PICTURE_H];      /* colours */
static uint8_t g_over[MARGIN_W * PICTURE_H];     /* how near each is: 0 the backdrop, 1 and 2 low planes, 3 low sprites, 4 and 5 high planes, 6 high sprites, 7 a counter; bit 7: taken by a sprite */

static uint32_t tile_nibble(const uint8_t *t, uint32_t px, uint32_t py) { const uint8_t two = t[py * 4U + px / 2U]; return (px & 1U) != 0U ? two & 15U : (uint32_t)two >> 4; }

/* The two planes of the level from picture column x0 on, w columns wide. */
static void ink_level(const SegaGenesisFrameView *v, int32_t cam_x, int32_t cam_y, int32_t x0, int32_t w, int32_t at) {
  int32_t cx, cy;
  for (cy = cam_y >> 3; cy * 8 < cam_y + PICTURE_H; ++cy)
    for (cx = (cam_x + x0) >> 3; cx * 8 < cam_x + x0 + w; ++cx) {
      const uint8_t *tile;
      Cell cell;
      uint32_t near, far;
      int32_t px, py;
      if (level_cell(v, cx, cy, &cell) == 0U) { g_hole = 1U; continue; }
      tile = cell.front_tile != 0U ? stored(1U, cell.front_tile * 32U) : NULL;
      if (tile == NULL && cell.front_tile != 0U) g_hole = 1U;
      near = (cell.front & 0x8000U) != 0U ? 5U : (cell.back & 0x8000U) != 0U ? 1U : 2U;   /* the game lets the background stand before a low foreground by changing the planes */
      far = (cell.back & 0x8000U) == 0U ? 1U : (cell.front & 0x8000U) != 0U ? 4U : 2U;
      for (py = 0; py < 8; ++py) {
        const int32_t y = cy * 8 + py - cam_y;
        if (y < 0 || y >= PICTURE_H) continue;
        for (px = 0; px < 8; ++px) {
          const int32_t x = cx * 8 + px - cam_x - x0;
          uint32_t c = 0U, b, o = 0U;
          int32_t d;
          if (x < 0 || x >= w) continue;
          b = tile_pixel(v->vram, cell.back, (uint32_t)px, (uint32_t)py);
          if (b != 0U) { c = b; o = far; }
          if (tile != NULL && near > o) {
            const uint32_t n = tile_nibble(tile, (cell.front & 0x0800U) != 0U ? 7U - (uint32_t)px : (uint32_t)px, (cell.front & 0x1000U) != 0U ? 7U - (uint32_t)py : (uint32_t)py);
            if (n != 0U) { c = (cell.front >> 13 & 3U) * 16U + n; o = near; }
          }
          d = y * MARGIN_W + at + x;
          g_ink[d] = (uint8_t)c; g_over[d] = (uint8_t)o;
        }
      }
    }
}
/* A sprite, moved dx to the right; `o` 7 for a counter. */
static void ink_piece(const SegaGenesisFrameView *v, const Piece *p, int32_t dx, int32_t x0, int32_t w, uint32_t o) {
  int32_t px, py;
  if (p->x + dx + p->w <= x0 || p->x + dx >= x0 + w) return;
  for (py = 0; py < p->h; ++py) for (px = 0; px < p->w; ++px) {
    const int32_t x = p->x + dx + px - x0, y = p->y + py, d = y * MARGIN_W + x;
    uint32_t c;
    if (x < 0 || x >= w || y < 0 || y >= PICTURE_H || ((g_over[d] & 0x80U) != 0U && o != 7U)) continue;
    c = piece_pixel(v, p, px, py);
    if (c == 0U) continue;
    if (o == 7U) { g_ink[d] = (uint8_t)c; g_over[d] = 7U; continue; }
    if (o > (g_over[d] & 7U)) { g_ink[d] = (uint8_t)c; g_over[d] = (uint8_t)o; }
    g_over[d] |= 0x80U;   /* the first sprite takes the place, even behind a plane */
  }
}

/* The counters: 0 none, 1 those at the left, 2 those at the right. */
static uint32_t counter_of(const Piece *p) {
  const uint32_t t = p->word & 0x7FFU;
  if (p->x < 0 || p->x + p->w > PICTURE_W || (p->y >= 44 && p->y < 184)) return 0U;   /* two letters of a zone's name use the same tiles */
  if ((t >= 0x6A0U && t < 0x6C0U) || (t >= 0x7A8U && t < 0x7C0U && p->y >= 0 && p->y < 44)) return p->x < PICTURE_W / 2 ? 1U : 2U;
  return 0U;
}

/* The rings of the columns that the game itself does not look at. */
static void ink_rings(const SegaGenesisFrameView *v, int32_t cam_x, int32_t cam_y, int32_t x0, int32_t w) {
  const int32_t first = (cam_x + 24) >> 5, last = first + ((first << 5) - cam_x + 120 < 128 ? 10 : 9);   /* the ones it does */
  int32_t c;
  for (c = (cam_x + x0 - 16) >> 5; c * 32 - 8 < cam_x + x0 + w; ++c) {
    const uint32_t list = c >= 0 && c < (int32_t)(RING_LIST - RING_COLUMNS) ? v->work_ram[RING_COLUMNS + (uint32_t)c] : 0U;
    uint32_t i;
    if (list == 0U || (c >= first && c <= last)) continue;
    for (i = 0U; i < 32U; ++i) {
      const uint32_t e = RING_LIST + (list + i) * 10U;
      int32_t y, shade;
      if (e + 10U > MAIL_KEY) break;
      y = s16(ram16(v, e + 4U)); shade = s16(ram16(v, e + 6U));
      if (y != 0) {
        Piece ring = {80U, 0x47D4U, c * 32 - cam_x - 8, 0, 16, 16}, dark = {80U, 0x67E2U, c * 32 - cam_x - 8, 0, 16, 8};
        ring.y = (y < 0 ? -y : y) - cam_y - 16; dark.y = (shade < 0 ? -shade : shade) - cam_y - 4;
        ink_piece(v, &ring, 0, x0, w, 3U);
        ink_piece(v, &dark, 0, x0, w, 3U);
      }
      if (y < 0) break;
    }
  }
}

static uint32_t paint_margins(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t cam_x, int32_t cam_y, int32_t left, int32_t right) {
  static uint8_t rgb[PICTURE_H][64][3];
  static HudPiece counters[80];
  static uint8_t counts[80];
  Piece list[80];
  const uint32_t n = sprites(v, list);
  uint32_t i, side, moved = 0U, hidden = st.option[ITEM_HUD] == HUD_OFF ? 1U : 0U;
  int32_t over[2] = {0, 0}, y, x;
  for (i = 0U; i < n; ++i) {
    const uint32_t k = hud_can_move(r) != 0U && st.option[ITEM_HUD] != HUD_CLASSIC ? counter_of(&list[i]) : 0U;
    counts[i] = (uint8_t)k;
    if (k == 0U) continue;
    counters[moved].p = list[i]; counters[moved].right = k - 1U; ++moved;
    if (k == 1U && list[i].x + list[i].w - left > over[0]) over[0] = list[i].x + list[i].w - left;
    if (k == 2U && PICTURE_W - list[i].x - right > over[1]) over[1] = PICTURE_W - list[i].x - right;
  }
  if (moved != 0U && (g_layer_px + (uint32_t)((left + over[0] + right + over[1]) * PICTURE_H) > 65536U || left + over[0] > MARGIN_W || right + over[1] > MARGIN_W)) hidden = 1U;   /* no room beside the menu: no counters while it is open */
  if (hidden != 0U) over[0] = over[1] = 0;
  for (y = 0; y < PICTURE_H; ++y) {
    x = y > 0 ? 1 : 0;
    for (i = 0U; x != 0 && i < 128U; ++i) if (v->lines[y].cram[i] != v->lines[y - 1].cram[i]) x = 0;
    for (i = 0U; i < 64U; ++i) {
      if (x != 0) { rgb[y][i][0] = rgb[y - 1][i][0]; rgb[y][i][1] = rgb[y - 1][i][1]; rgb[y][i][2] = rgb[y - 1][i][2]; }
      else if (vdp->cram_rgb(v->lines[y].cram, i, rgb[y][i]) != 0) return 0U;
    }
  }
  g_hole = 0U;
  for (side = 0U; side < 2U; ++side) {
    const int32_t own = side == 0U ? left : right, w = own + over[side], x0 = side == 0U ? -left : PICTURE_W - over[1], at = side == 0U ? 0 : over[1];
    if (w <= 0) continue;
    for (y = 0; y < PICTURE_H; ++y) for (x = 0; x < w; ++x) { g_ink[y * MARGIN_W + x] = 0U; g_over[y * MARGIN_W + x] = 0U; }
    if (own > 0) {
      const int32_t from = side == 0U ? -left : PICTURE_W;
      ink_level(v, cam_x, cam_y, from, own, at);
      for (i = 0U; i < n; ++i) if (counts[i] == 0U && list[i].x > -100) ink_piece(v, &list[i], 0, x0, w, (list[i].word & 0x8000U) != 0U ? 6U : 3U);
      ink_rings(v, cam_x, cam_y, x0, w);
    }
    for (y = 0; y < PICTURE_H; ++y) for (x = 0; x < over[side]; ++x) g_over[y * MARGIN_W + (side == 0U ? own + x : x)] = 0U;   /* over the picture only the counters are drawn */
    if (hidden == 0U) for (i = moved; i-- > 0U;) if (counters[i].right == side) ink_piece(v, &counters[i].p, side == 0U ? -left : right, x0, w, 7U);
    for (y = 0; y < PICTURE_H; ++y) for (x = 0; x < w; ++x) {
      const uint32_t o = g_over[y * MARGIN_W + x] & 7U, inside = side == 0U ? x >= own : x < at;
      const uint8_t *c = rgb[y][o != 0U ? g_ink[y * MARGIN_W + x] & 63U : v->lines[y].registers[7] & 63U];
      uint8_t *d = g_margin[side] + (y * w + x) * 4;
      const uint32_t lit = o == 7U ? 255U : g_curtain;
      d[0] = (uint8_t)(c[0] * lit / 255U); d[1] = (uint8_t)(c[1] * lit / 255U); d[2] = (uint8_t)(c[2] * lit / 255U); d[3] = inside != 0U && o != 7U ? 0U : 0xFFU;
    }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, PICTURE_H, g_margin[side], (uint32_t)w * 4U);
  }
  if (g_hole != 0U && brightness(v, vdp) == 0U) g_curtain = 0U;   /* black before a stage begins */
  if (g_curtain < 255U && (g_curtain != 0U || g_hole == 0U || ++g_waited > CURTAIN_WAIT)) g_curtain += CURTAIN_STEP;
  hud_leave_out(r, counters, moved);
  return 1U;
}

/* ------------------------------------------------------------------------------------------------------------ the garden */
/* A floor of diamonds, as the zones have it, behind a hedge that grows along the picture. */
static uint32_t garden(int32_t u, int32_t y, uint32_t right) {
  const int32_t wave = (y * 5 % 23 > 11 ? 23 - y * 5 % 23 : y * 5 % 23) / 3 + (y % 14 > 7 ? 14 - y % 14 : y % 14) / 2, hedge = 7 + wave, a = u + 2 * y + (right != 0U ? 32 : 0), b = u - 2 * y + 1024, grain = (u * 7 + y * 13) % 5;
  const int32_t da = a & 63, db = b & 63, lit = 255 - y / 3;
  if (u < 2) return u == 0 ? 0x081808FFU : 0x185818FFU;
  if (u < hedge) { const int32_t leaf = (u * 3 + y * 5 + u * y / 7) % 9; return leaf < 2 ? 0x0C4010FFU : leaf < 5 ? rgba_of(32, 112 + grain * 4, 24) : rgba_of(80, 176 + grain * 5, 40); }
  if (u < hedge + 2) return 0x061C08FFU;
  if (y % 46 > 38 && u >= hedge + 6 && u < hedge + 13) {   /* a flower */
    const int32_t dx = u - hedge - 9, dy = y % 46 - 42, r = dx * dx + dy * dy;
    if (r < 3) return 0xFFE050FFU;
    if (r < 13 && (dx * dy != 0 || r < 10)) return 0x5060E0FFU;
  }
  if (da < 2 || db < 2) return 0x301000FFU;
  if (((a >> 6) + (b >> 6)) % 2 != 0) return rgba_of((232 + grain) * lit / 255, (132 + grain) * lit / 255, 8);
  return rgba_of((176 + grain) * lit / 255, (72 + grain) * lit / 255, 4);
}

/* A picture whose lines all end in one colour goes on in it. The logos and the film are 256 pixels wide: beside them stands the colour that most of their edge has, black beside the film. */
static uint32_t draw_ends(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  uint32_t side;
  int32_t x, y;
  static uint8_t ends[2][PICTURE_H];
  uint32_t many[64] = {0U}, most = 0U;
  const uint32_t film = v->width == 256U && ram16(v, LEVEL) == 0U ? 1U : 0U;
  for (side = 0U; side < 2U; ++side) for (y = 0; y < PICTURE_H; ++y) {
    uint8_t first[3] = {0U, 0U, 0U}, rgb[3] = {0U, 0U, 0U};
    const uint32_t back = v->lines[y].registers[7] & 63U;
    for (x = 0; x < 8; ++x) {
      const int32_t at = side == 0U ? x : (int32_t)v->width - 1 - x;
      uint32_t a = plane_pixel(v, vdp, 0U, at, y), b = plane_pixel(v, vdp, 1U, at, y);
      const uint32_t c = (v->lines[y].registers[1] & 0x40U) == 0U ? back : a != 0U && ((a & 0x100U) != 0U || (b & 0x100U) == 0U) ? a & 63U : b != 0U ? b & 63U : a != 0U ? a & 63U : back;
      (void)vdp->cram_rgb(v->lines[y].cram, c, rgb);
      if (x == 0) { first[0] = rgb[0]; first[1] = rgb[1]; first[2] = rgb[2]; ends[side][y] = (uint8_t)c; ++many[c]; }
      else if (film == 0U && (first[0] != rgb[0] || first[1] != rgb[1] || first[2] != rgb[2])) return 0U;
    }
  }
  if (film != 0U) {
    for (x = 1; x < 64; ++x) if (many[x] > many[most]) most = (uint32_t)x;
    if (ends[0][2] == ends[1][2] && ends[0][2] == ends[0][PICTURE_H - 3]) most = ends[0][2];   /* the bars above and below the film */
    for (side = 0U; side < 2U; ++side) for (y = 0; y < PICTURE_H; ++y) ends[side][y] = (uint8_t)most;
  }
  for (side = 0U; side < 2U; ++side) {
    for (y = 0; y < PICTURE_H; ++y) for (x = 0; x < m; ++x) { uint8_t *d = g_margin[side] + (y * m + x) * 4; (void)vdp->cram_rgb(v->lines[y].cram, ends[side][y], d); d[3] = 0xFFU; }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)m, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, PICTURE_H, g_margin[side], (uint32_t)m * 4U);
  }
  return 1U;
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  int32_t hs = 0, vs = 0, cam_x, cam_y, left;
  uint32_t level;
  if (f == NULL) return;
  v = f->frame;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) > 128U) draw_pick(f->render, 3);
  if (m == 0) { g_want = 0U; return; }
  level = collect(v);
  if (level != 0U && v->width == (uint32_t)PICTURE_W && f->vdp->read_hscroll(v->vram, v->lines[100].registers, 0U, 100U, &hs) == 0 && f->vdp->read_vscroll(v->lines[100].vsram, v->lines[100].registers, 0U, 0U, &vs) == 0) {
    int32_t late_x, late_y;
    cam_x = (int32_t)ram16(v, CAMERA_X); cam_y = (int32_t)ram16(v, CAMERA_Y);
    late_x = (((-hs - cam_x) & 511) ^ 256) - 256; late_y = (((vs - cam_y) & 255) ^ 128) - 128;   /* the frame shows the camera of its own scroll, not the next one */
    if (late_x >= -40 && late_x <= 40 && late_y >= -40 && late_y <= 40) { cam_x += late_x; cam_y += late_y; }
    if (cam_x >= 0 && cam_x <= LEVEL_W - PICTURE_W && cam_y >= 0 && cam_y <= 3872 && level_shown(v, cam_x, cam_y) != 0U) {
      left = placement(m, cam_x, 0, LEVEL_W);
      (void)f->render->scene("level", 5U);
      (void)f->render->view_left((uint32_t)left, (uint32_t)m);
      (void)paint_margins(f->render, v, f->vdp, cam_x, cam_y, left, 2 * m - left);
      choose_piece();
      return;
    }
    if (cam_x >= 0 && cam_x <= LEVEL_W - PICTURE_W && cam_y >= 0 && cam_y <= 3872 && ram16(v, INTERRUPT) != 0U) {   /* the level is being loaded: what its margins will need */
      left = placement(m, cam_x, 0, LEVEL_W);
      ink_level(v, cam_x, cam_y, -left, left, 0); ink_level(v, cam_x, cam_y, PICTURE_W, 2 * m - left, 0);
    }
    choose_piece();
  }
  (void)f->render->scene("screen", 6U);
  if (draw_ends(f->render, v, f->vdp, m) == 0U) draw_sides(f->render, garden, m, brightness(v, f->vdp));
}
