/* Castle of Illusion starring Mickey Mouse (Genesis, USA/Europe): widescreen for ONE exact image, ONE native ABI 2 exact-frame provider (strict C11).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 21:9):
 * (1) the level itself: both planes rebuilt from the game's own maps in work RAM (plane A always, plane B where its map is a real map), for the frame being drawn;
 * (2) the actors the game drops at its own sprite limit, drawn with the frame's own tiles (virtual sprites); the package's guest routine keeps the objects beside the picture alive;
 * (3) the status bar over the whole view: its two borders run on to the edges and POWER, TRIES, ITEMS and SCORE spread out (or stay where the game has them);
 * (4) a drawn CASTLE WALL (this package's own procedural art) on every screen that has nothing beside the picture; it follows the brightness of the game's own palette, so it fades with the picture;
 * (5) a pause menu over the game's own pause, and a stage choice on the game's options screen.
 *
 * Work-RAM facts of this one image (big-endian). Scroll records: plane A at 0xFA80, plane B at 0xFAC0: +0 vertical scroll, +4 camera x, +8 map address (long), +12 map rows, +14 map columns (16 x 16 pixel blocks),
 * +16 block-table address (long). A block b of a table is four name-table words at table + 8 * b. 0xF300 is the game mode (0x0E a level in play, 0x0C a level loads, 0x0A the options screen, 0x22 the castle hall, 0..4 the logos),
 * 0xF320 the items, 0xF322 Mickey's power (0 dead, 1..5), 0xF324 the tries, 0xF40A an attract demo, 0xF41D the pause flag, 0xFF42 the stage (0..27, the game's own order).
 * With the default options the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define MODE 0xF300U
#define ITEMS 0xF320U
#define POWER 0xF322U
#define TRIES 0xF324U
#define DEMO 0xF40AU
#define PAUSE_FLAG 0xF41DU
#define STAGE 0xFF42U
#define HUD_SLOTS 0xF244U        /* five name-table words, one per power slot */
#define HUD_FLAGS 0xF409U        /* bit 0: the HUD row must be uploaded again */
#define HUD_SLOT_FILLED 0x807CU
#define TURNED 0x9801U           /* not 0: the toy room of 2-3 stands on its head; the game's own scroller tests this byte before it adds columns to plane A */
#define TURNED_ROW 11            /* block row n of the turned room is row 11 - n of the map */
#define MODE_LOGO_LAST 4U
#define MODE_OPTIONS 0x0AU
#define MODE_LOAD 0x0CU
#define MODE_PLAY 0x0EU
#define MODE_PASSAGE 0x10U    /* a level between two of its parts */
#define MODE_HALL 0x22U       /* the castle hall with its doors */
#define HALL_REACH 88     /* columns the hall's own planes stay right for beside the picture; a wider view ends in a pillar */
#define POWER_MAX 5U
#define TRIES_MAX 10U
#define REC_A 0xFA80U
#define REC_B 0xFAC0U
#define MAP_A 0x2000U
#define MAP_B 0x5000U
#define MAP_B_LOW 0x4800U
#define TABLE_A 0x0000U
#define TABLE_B 0x0800U
#define B_MAP_END 0x7000U
#define BLOCKS 256U
#define WCOLS 128U        /* the widest window the host accepts */
#define WROWS 32U         /* 28 visible rows + 1 partial + slack; 128 x 32 = 4096 words is the host's bound */
#define BROWS 16U         /* the second window: rows from picture line 128 down, where a band can be scrolled apart from the playfield */
#define BAND_ROW0 128
#define SLACK_LEFT 6
#define BAND_SLACK 2
#define PICTURE_W 320
#define PICTURE_H 224
#define SIDE_MAX 101      /* the margin of a 21:9 view */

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
#define PENDING_FRAMES 8U   /* a Start press opens the menu only if the game's pause flag is set within this many frames */
#define RESUME_FRAMES 12U   /* after the menu sends Start, a pause flag still set this many frames later reopens the menu */
#define GO_FRAMES 60U       /* a chosen stage waits at most this long for the game to run again */
#define STAGES 28U

/* The game's own stage order and the labels of its stage list. */
static const char *const k_stage_name[STAGES] = {"1-1", "1-2", "1-3", "1-4", "1-BOSS", "2-1", "2-2", "2-3", "2-BOSS", "3-1", "3-2", "3-3", "3-BOSS", "4-1", "4-1 B", "4-1 C", "4-1 D", "4-1 E", "4 CUP 1", "4 CUP 2",
                                                 "4 CUP 3", "4-2", "4-BOSS", "5-1", "5-1 B", "5-2", "5-BOSS", "FINAL"};

/* The mod state (saved with save states, rewind and replay; reset with the game). */
typedef struct CastleModState {
  uint32_t hud;          /* HUD_WIDE, HUD_CLASSIC */
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;       /* 0..MENU_ITEMS-1 */
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in a level waits for the game's pause flag */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
  uint32_t fire;         /* 1: refill the power at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t tries;        /* 0/1: infinite tries */
  uint32_t tries_hold;   /* the tries kept + 1, 0 = none yet */
  uint32_t invincible;   /* 0/1: the power is held full */
  uint32_t rumble;       /* 0/1: rumble the gamepad (on by default) */
  uint32_t stage;        /* the stage shown by the menu or the options screen's chooser, 0..STAGES-1 */
  uint32_t go;           /* 1..GO_FRAMES: go to that stage as soon as the game runs, 0 = no */
  uint32_t pick;         /* 1 while the chooser on the options screen is open */
  uint32_t set_stage;    /* 1: the chosen stage is written at the next post-input (options screen) */
  uint32_t in_play;      /* the stage + 1 while a level is in play (paused or not) and the player plays it, 0 otherwise */
} CastleModState;
#define STATE_WORDS 18U
static CastleModState st;

static void state_reset(void) {
  uint8_t *p = (uint8_t *)&st;
  uint32_t i;
  for (i = 0U; i < (uint32_t)sizeof st; ++i) p[i] = 0U;
  st.hud = HUD_WIDE;
  st.rumble = 1U;
}

static int rd(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }
static int wr(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }
static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }
static int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ------------------------------------------------------------------------------------------------------------ the level beside the picture */
typedef struct Plane {
  int32_t cam;            /* the game's horizontal scroll value (camera x, pixels) */
  int32_t vscroll;
  uint32_t rows, cols;    /* map size in blocks */
  uint32_t map;           /* the map's work-RAM address */
  int32_t shift_cells;    /* world cell - window plane cell (x): a multiple of 128 while the VDP's 10-bit scroll has wrapped */
  int32_t shift_rows;     /* the same for y */
  int32_t cell_x0, cell_y0;
  int32_t band_y0;        /* first plane cell row of the second (band) window */
  uint32_t window_rows;
  uint32_t turned;        /* 1: the map is shown upside down (plane A of the toy room) */
} Plane;

static uint16_t words_a[WCOLS * WROWS], words_b[WCOLS * WROWS], band_a[WCOLS * BROWS], band_b[WCOLS * BROWS];
static uint32_t g_margin;          /* the per-side margin of the latest frame: a hint for the sprite collector, never state */

static int record(const uint8_t *ram, uint32_t base, uint32_t is_b, uint32_t table, Plane *p, uint32_t *stored_cols) {
  const uint8_t *r = ram + base;
  const uint32_t map = rd16(r + 10);
  if (rd16(r + 8) != 0xFFU || rd16(r + 16) != 0xFFU || rd16(r + 18) != table) return 0;   /* the record of a running scrolling level, not a menu, cutscene or transition */
  if (is_b != 0U ? (map != MAP_B && map != MAP_B_LOW) : (map < MAP_A || map >= MAP_B_LOW)) return 0;
  p->map = map;
  p->vscroll = (int32_t)rd16(r);
  p->cam = (int32_t)rd16(r + 4);
  p->rows = rd16(r + 12);
  *stored_cols = rd16(r + 14);
  p->turned = 0U;
  return 1;
}

/* The VDP applies a 10-bit scroll: -camera wraps into [-512, 511]; the host's plane coordinate is screen position minus that value. The window is in plane cells, the maps in world cells.
 * Where the camera crosses a wrap, the records in work RAM can be a frame ahead of the scroll the picture was drawn with: how often it has wrapped is read from the frame's own scroll, or the window would stand
 * 1024 pixels beside the picture for that frame. A line that is not scrolled with the camera (a band, the status bar) tells nothing. */
#define LAG_MAX 48
static int32_t wrapped(int32_t v) { return ((v + 512) & 1023) - 512; }

static void place(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t is_b, Plane *p, int32_t left) {
  int32_t across = p->cam + wrapped(-p->cam), down = p->vscroll - wrapped(p->vscroll);
  int32_t vs, y, s;
  for (y = 0; y < PICTURE_H; y += 8)
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, is_b, (uint32_t)y, &s) == 0) {
      const int32_t off = wrapped(p->cam + s);
      if (off >= -LAG_MAX && off <= LAG_MAX) { across = p->cam + s - off; break; }
    }
  for (y = 0; y < PICTURE_H; y += 8)
    if (vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, is_b, 0U, &s) == 0) {
      const int32_t off = wrapped(p->vscroll - s);
      if (off >= -LAG_MAX && off <= LAG_MAX) { down = p->vscroll - s - off; break; }
    }
  vs = p->vscroll - down;
  p->shift_cells = across / 8;
  p->shift_rows = down / 8;
  p->cell_x0 = ((p->cam - left) >> 3) - SLACK_LEFT - p->shift_cells;
  p->cell_y0 = (vs >> 3) - 1;
  p->band_y0 = ((BAND_ROW0 + vs) >> 3) - 1;
  p->window_rows = WROWS;
}

/* The name-table words of a window: beyond a level's first or last column the level plane repeats its edge column (a floor continues flat); a background map that tiles keeps tiling. */
static int build_plane(const uint8_t *ram, const Plane *p, uint32_t table, uint32_t wrap, uint16_t *out) {
  uint32_t r, c;
  for (r = 0U; r < p->window_rows; ++r) {
    const int32_t cy = p->cell_y0 + (int32_t)r + p->shift_rows, wy = p->turned != 0U ? 2 * TURNED_ROW + 1 - cy : cy, by = wy >> 1;
    for (c = 0U; c < WCOLS; ++c) {
      const int32_t wx = p->cell_x0 + (int32_t)c + p->shift_cells;
      int32_t bx = wx >> 1;
      uint32_t b = 0U;
      if (wrap != 0U) bx = bx & (int32_t)(p->cols - 1U);
      else bx = clampi(bx, 0, (int32_t)p->cols - 1);
      if (by >= 0 && (uint32_t)by < p->rows) b = ram[p->map + (uint32_t)by * p->cols + (uint32_t)bx];
      out[r * WCOLS + c] = (uint16_t)(rd16(ram + table + 8U * b + 2U * ((uint32_t)(wy & 1) * 2U + (uint32_t)(wx & 1))) ^ (p->turned != 0U ? 0x1000U : 0U));
    }
  }
  return 1;
}

typedef struct Scene { uint32_t a_rows, a_cols, b_rows, b_stride; const char *name; uint32_t b_generic; } Scene;   /* b_generic: plane B is left to the VDP-derived extension (product ADR 0314), see below */
static const Scene scenes[] = {
  {16U, 240U, 16U, 32U, "a16x240-b16", 1U}, {48U, 160U, 16U, 32U, "a48x160-b16", 1U}, {48U, 128U, 48U, 32U, "a48x128-b48", 1U}, {16U, 32U, 16U, 32U, "a16x32-b16", 1U},
  {192U, 48U, 192U, 32U, "a192x48-b192", 1U}, {32U, 112U, 32U, 32U, "a32x112-b32", 1U}, {14U, 320U, 14U, 32U, "a14x320-b14", 1U}, {17U, 32U, 17U, 32U, "a17x32-b17", 1U},
  {80U, 80U, 80U, 80U, "a80x80-b80x80", 0U}, {32U, 128U, 32U, 128U, "a32x128-b32x128", 0U}, {96U, 64U, 96U, 32U, "a96x64-b96", 0U},
  {48U, 160U, 48U, 32U, "a48x160-b48", 0U}, {48U, 256U, 48U, 32U, "a48x256-b48", 1U}, {16U, 160U, 16U, 32U, "a16x160-b16", 1U}, {32U, 32U, 32U, 32U, "a32x32-b32", 1U}, {80U, 128U, 80U, 128U, "a80x128-b80x128", 0U}, {16U, 64U, 16U, 32U, "a16x64-b16", 1U}, {31U, 240U, 31U, 32U, "a31x240-b31", 1U},
};
#define SCENE_COUNT (sizeof scenes / sizeof scenes[0])

/* 0 = no verified level, else 1 + the index in `scenes`. Fills both planes from the frame's own work RAM. */
static uint32_t classify(const uint8_t *ram, Plane *a, Plane *b) {
  uint32_t cols_a = 0U, cols_b = 0U, id = 0U, i;
  if (record(ram, REC_A, 0U, TABLE_A, a, &cols_a) == 0 || record(ram, REC_B, 1U, TABLE_B, b, &cols_b) == 0) return 0U;
  a->cols = cols_a;
  for (i = 0U; i < SCENE_COUNT; ++i)
    if (a->rows == scenes[i].a_rows && a->cols == scenes[i].a_cols && b->rows == scenes[i].b_rows) { id = i + 1U; b->cols = scenes[i].b_stride; }
  if (id == 0U) return 0U;
  if (a->map + a->rows * a->cols > b->map || b->map + b->rows * b->cols > B_MAP_END) return 0U;
  if (a->vscroll >= (int32_t)a->rows * 16 || a->cam < 0 || a->cam >= (int32_t)a->cols * 16) return 0U;
  if (scenes[id - 1U].b_generic == 0U && (b->vscroll >= (int32_t)b->rows * 16 + 512 || b->cam < 0 || b->cam >= (int32_t)a->cols * 16)) return 0U;   /* a backdrop read from its map; one that tiles may stand anywhere */
  return id;
}

/* The columns of the planned total (2 * margin) that lie left of the picture, as a pure function of the camera (no state: replay, rewind and load see the same value for the same camera).
 * `range` is the camera's last value (level width - 320). The view is aligned left at the level's first column, centred in the middle and aligned right at its last column, as a side-scroller wants, but the
 * picture is not moved with the camera: while `left` changes, the picture's own parallax layers (the guest draws them for ITS camera, scroll k * camera) are offset from the view's world by (1 - k) * left, so they
 * drift against the foreground at (1 - k) * d(left)/d(camera) of the camera's speed. A 1:1 slide (left = camera) froze the world in the view while every background layer slid backwards, which is the dizzying parallax.
 * `left` therefore ramps slowly, over RAMP_DEN margins of camera travel at each end (at most 1/RAMP_DEN of a pixel per camera pixel, and never more than the camera moved, so no void is shown left of the level
 * and the view's right edge never passes the level's end), and is constant everywhere else. A level too short for the ramp keeps the plain rule: the picture at the left until the camera is `margin` in. */
#define RAMP_DEN 6
static int32_t placement(int32_t cam, int32_t range, int32_t margin) {
  int64_t zone, lo, hi;
  if (cam < 0) cam = 0;
  if (range < 2 * margin) return cam < margin ? cam : margin;   /* the level is narrower than the planned total: no room for a ramp at each end */
  if (cam > range) cam = range;
  zone = range / 2 < (int64_t)RAMP_DEN * margin ? range / 2 : (int64_t)RAMP_DEN * margin;   /* >= margin: a slope of at most 1 */
  lo = cam < zone ? cam : zone;
  hi = range - cam < zone ? range - cam : zone;
  return (int32_t)(((int64_t)margin * lo) / zone + (int64_t)margin - ((int64_t)margin * hi) / zone);
}

/* ---- Actors beyond the hardware sprite range (presentation only; no guest write) ----
 * The game's object sprite builder assembles each sprite piece's hardware entry (y, size, link, attribute) in its work-RAM sprite buffer, then asks one routine whether the piece's x is inside the range it keeps
 * (sprite x 0x60 .. 0x1DF, i.e. screen -32 .. 351) and silently drops it otherwise, unless its object is flagged never-clipped. A `before` function hook on that routine observes every piece at that moment (d0 = x, a0 =
 * the object, a2 = the buffer position just after the attribute), before the decision, so the dropped pieces can be drawn as virtual sprites with the game's own art (tile, palette, flips from the attribute word,
 * read from the frame's own VRAM/CRAM by the host). Nothing is written to the guest, and a piece the game keeps is never drawn twice: only pieces outside the kept range are collected. */
#define COLLECT_MAX 128U         /* scratch for the frame's candidate pieces (in the game's order); the host takes at most GENESIS_VSPRITE_MAX of them, chosen when the view is known */
#define VIEW_SLACK 8             /* pixels of tolerance around the presented view (the camera moves a little between the frame-end read and the frame the host produces) */
#define PIECE_X_LO 0x60
#define PIECE_X_HI 0x1E0
#define OBJECT_FLAGS 0xEU        /* byte at object + 0xE: bit 5 = never clipped */
#define OBJECT_LO 0xA000U
#define SPRITE_BUFFER_LO 0xF506U /* the buffer position of an x slot (entry base + 6 .. ) inside the buffer at 0xF500 */
#define SPRITE_BUFFER_HI 0xF800U
typedef struct Piece { int16_t x, y; uint16_t attr; uint8_t size; uint8_t edge; } Piece;   /* edge: 0 = draw whole (the game dropped it), 1 = only the part right of the raster, 2 = only the part left of it (the game keeps the piece, the hardware cannot show that part) */
#define RASTER_W 320
#define RASTER_H 224
static GenesisVirtualSpriteSet vset;

/* The builds of the sprite buffer the game made last. A build starts when the buffer position goes back; the frame being drawn may show the build before the newest one (the game uploads the buffer in the next
 * vertical blank, later when it is slow), so each build keeps the first pieces the game itself kept and the frame's own sprite table tells which build is on the screen. */
#define SETS 3U
#define MARKS 6U
typedef struct Mark { uint16_t x, y, attr; } Mark;
typedef struct Set { Piece p[COLLECT_MAX]; uint32_t n, marks, age; Mark m[MARKS]; } Set;
static Set g_set[SETS];
static uint32_t g_set_at, g_buffer_at;
static uint32_t lost_logged, lost_prev, lost_scratch;   /* diagnostics only: a visible piece that the budgets cannot take is logged when it starts, never lost in silence */

/* The part of a collected piece the provider asks the host to draw, as [x0, x1) in screen pixels: a dropped piece whole, a kept edge piece only the part the raster does not show (edge 1: right of it, edge 2: left of it). */
static int piece_region(const Piece *p, int32_t *x0, int32_t *x1) {
  const int32_t w = (int32_t)(((p->size >> 2) & 3U) + 1U) * 8, h = (int32_t)((p->size & 3U) + 1U) * 8;
  *x0 = p->x;
  *x1 = p->x + w;
  if (p->edge == 1U && *x0 < RASTER_W) *x0 = RASTER_W;
  if (p->edge == 2U && *x1 > 0) *x1 = 0;
  return *x0 < *x1 && p->y + h > 0 && p->y < RASTER_H;   /* a piece with no vertical overlap with the raster rows is shown by nobody (the presented view is as tall as the raster) */
}
/* Whether any pixel of the piece's drawn part can lie in the presented view [lo, hi) (screen x, the picture's left edge is 0). */
static int piece_visible(const Piece *p, int32_t lo, int32_t hi) {
  int32_t x0, x1;
  if (!piece_region(p, &x0, &x1)) return 0;
  /* the tolerance does not apply to an edge that is the picture's own (no extension on that side): nothing is presented beyond it, however the camera moves */
  return x1 > (lo == 0 ? 0 : lo - VIEW_SLACK) && x0 < (hi == RASTER_W ? RASTER_W : hi + VIEW_SLACK);
}

static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) {
  uint32_t d0 = 0U, a0 = 0U, a2 = 0U, yw = 0U, size = 0U, attr = 0U, flags = 0U, edge = 0U;
  int32_t x;
  Set *s;
  (void)state;
  (void)hook_id;
  if (h->read(SEGA_GEN_SPACE_M68K_HOOK_REGS, 0U, 4U, &d0) != 0 || h->read(SEGA_GEN_SPACE_M68K_HOOK_REGS, 8U, 4U, &a0) != 0 || h->read(SEGA_GEN_SPACE_M68K_HOOK_REGS, 10U, 4U, &a2) != 0) return 0;
  x = (int32_t)(int16_t)(uint16_t)(d0 & 0xFFFFU);
  a2 &= 0xFFFFU;
  if (a2 < SPRITE_BUFFER_LO || a2 >= SPRITE_BUFFER_HI) return 0;
  if (a2 < g_buffer_at) { g_set_at = (g_set_at + 1U) % SETS; g_set[g_set_at].n = 0U; g_set[g_set_at].marks = 0U; g_set[g_set_at].age = 0U; }   /* a new build */
  g_buffer_at = a2;
  s = &g_set[g_set_at];
  a0 &= 0xFFFFU;
  if (a0 < OBJECT_LO || a0 + OBJECT_FLAGS >= SPRITE_BUFFER_HI) return 0;   /* only objects inside the declared range are read */
  if (rd(h, a0 + OBJECT_FLAGS, 1U, &flags) != 0) return 0;
  if ((flags & 0x20U) != 0U && (x < PIECE_X_LO || x >= PIECE_X_HI)) return 0;   /* a never-clipped object is kept by the game at any x: outside the sprite table's range the hardware wraps it, which is not reproduced here */
  if (rd(h, a2 - 6U, 2U, &yw) != 0 || rd(h, a2 - 4U, 1U, &size) != 0 || rd(h, a2 - 2U, 2U, &attr) != 0) return 0;
  if (x >= PIECE_X_LO && x < PIECE_X_HI) {   /* the hardware draws this piece, but only inside the 320 columns: its part beside the picture is submitted, clipped, so no picture pixel is drawn twice */
    const int32_t sx = x - 128, w = (int32_t)(((size >> 2) & 3U) + 1U) * 8;
    if (s->marks < MARKS) { s->m[s->marks].x = (uint16_t)x; s->m[s->marks].y = (uint16_t)yw; s->m[s->marks].attr = (uint16_t)attr; ++s->marks; }
    if (sx >= 0 && sx + w <= RASTER_W) return 0;
    edge = sx < 0 ? 2U : 1U;
  }
  {   /* the coarse filter: a piece no view could show never takes a place; the exact choice is made at render, when the view is known */
    Piece c;
    c.x = (int16_t)(x - 128);
    c.y = (int16_t)((int32_t)(int16_t)(uint16_t)yw - 128);
    c.attr = (uint16_t)attr;
    c.size = (uint8_t)size;
    c.edge = (uint8_t)edge;
    if (!piece_visible(&c, -2 * (int32_t)g_margin, RASTER_W + 2 * (int32_t)g_margin)) return 0;
    if (s->n >= COLLECT_MAX) { ++lost_scratch; return 0; }
    s->p[s->n++] = c;
  }
  return 0;
}

static void actors_next(void) { uint32_t i; for (i = 0U; i < SETS; ++i) if (g_set[i].age < 255U) ++g_set[i].age; }

/* The build the frame's own sprite table shows: the newest one whose marks are all in it. */
static const Set *shown_set(const SegaGenesisFrameView *v) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint32_t k;
  for (k = 0U; k < SETS; ++k) {
    const Set *s = &g_set[(g_set_at + SETS - k) % SETS];
    uint32_t i, j, found = 0U;
    if (s->n == 0U || s->age > 4U) continue;
    for (i = 0U; i < s->marks; ++i)
      for (j = 0U; j < 80U; ++j) {
        const uint8_t *e = v->vram + ((base + j * 8U) & 0xFFF8U);
        if (((rd16(e) ^ s->m[i].y) & 0x3FFU) == 0U && ((rd16(e + 6) ^ s->m[i].x) & 0x1FFU) == 0U && rd16(e + 4) == s->m[i].attr) { ++found; break; }
      }
    if (found == s->marks) return s;
  }
  return NULL;
}

/* The exact choice (render phase): the pieces whose drawn part is in the view [lo, hi), in the game's order (so the priority bit and the relative order of the pieces are the game's), at most GENESIS_VSPRITE_MAX of them.
 * A visible piece the full host budget cannot take is counted and logged, never dropped silently. */
static void submit_actors(const SegaModHost *h, const SegaGenesisRenderApi *render, const Set *s, int32_t lo, int32_t hi) {
  uint32_t i, n = 0U, lost = 0U;
  for (i = 0U; i < s->n; ++i) {
    GenesisVirtualSprite *c = &vset.sprites[n];
    const Piece *p = &s->p[i];
    if (p->x < -900 || p->x > 900 || p->y < -900 || p->y > 900) continue;
    if (!piece_visible(p, lo, hi)) continue;
    if (n >= GENESIS_VSPRITE_MAX) { ++lost; continue; }
    { uint8_t *z = (uint8_t *)c; uint32_t b; for (b = 0U; b < (uint32_t)sizeof *c; ++b) z[b] = 0U; }
    c->provenance = (uint8_t)GENESIS_VSPRITE_GAME_STATE_VERIFIED;
    c->layer = (uint8_t)((p->attr & 0x8000U) != 0U ? GENESIS_VSPRITE_LAYER_ABOVE_ALL : GENESIS_VSPRITE_LAYER_BETWEEN);   /* the piece's own priority bit (bit 15 of the attribute word): a priority-0 piece sits behind high-priority planes, as the hardware draws it */
    c->width_cells = (uint8_t)(((p->size >> 2) & 3U) + 1U);
    c->height_cells = (uint8_t)((p->size & 3U) + 1U);
    c->palette = (uint8_t)((p->attr >> 13) & 3U);
    c->h_flip = (uint8_t)((p->attr >> 11) & 1U);
    c->v_flip = (uint8_t)((p->attr >> 12) & 1U);
    c->tile_index = (uint16_t)(p->attr & 0x7FFU);
    if (p->edge != 0U) { c->flags = (uint8_t)GENESIS_VSPRITE_FLAG_HARDWARE_PIECE; c->has_clip = 1U; c->clip_y = 0; c->clip_h = RASTER_H; c->clip_w = 1024U; c->clip_x = (int16_t)(p->edge == 1U ? RASTER_W : -1024); }
    c->x = p->x;
    c->y = p->y;
    ++n;
  }
  lost += lost_scratch;
  lost_scratch = 0U;
  if (lost != 0U && lost_prev == 0U && lost_logged < 8U) {
    static const char msg[] = "castle: more pieces beside the picture than the sprite budget; the later ones of the frame are not drawn";
    if (h->log != NULL) h->log(msg, (uint32_t)(sizeof msg - 1U));
    ++lost_logged;
  }
  lost_prev = lost;
  if (n == 0U) return;
  vset.space = (uint8_t)GENESIS_VSPRITE_SPACE_PRESENTATION;
  vset.budget_mode = (uint8_t)GENESIS_VSPRITE_BUDGET_EXTENDED;
  vset.count = n;
  (void)render->virtual_sprites(&vset);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). */
#define UNKNOWN 0xFFFFFFFFUL
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_prev_power = UNKNOWN, g_prev_tries = UNKNOWN;
static uint32_t g_rumbling;       /* 1 while a non-zero request may still be running */

static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}

/* A reset or a loaded state: the remembered words belong to another moment (nothing is replayed from them). */
static void rumble_forget(void) { g_prev_power = UNKNOWN; g_prev_tries = UNKNOWN; g_rumble_cue = 0U; }

/* The game's events, read at the frame end from the words the package already reads: a hit, a lost try, a new try, power back. */
static void rumble_events(const SegaModHost *h, uint32_t mode, uint32_t paused) {
  uint32_t power = 0U, tries = 0U;
  const uint32_t ok = st.in_play != 0U && mode == MODE_PLAY && rd(h, POWER, 2U, &power) == 0 && rd(h, TRIES, 2U, &tries) == 0 && power <= POWER_MAX && tries <= TRIES_MAX ? 1U : 0U;
  if (st.rumble == 0U || st.menu != 0U || paused != 0U) {   /* silence; the events seen meanwhile are not replayed */
    if (g_rumbling != 0U) rumble(h, 0U, 0U, 0U);
    if (g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }
  } else if (ok != 0U && g_prev_tries != UNKNOWN) {
    if (tries + 1U == g_prev_tries || (power == 0U && g_prev_power != 0U)) rumble(h, 65535U, 32000U, 600U);   /* a lost try */
    else if (tries == g_prev_tries + 1U && st.tries == 0U) rumble(h, 12000U, 40000U, 160U);                      /* a new try */
    else if (power < g_prev_power) rumble(h, 42000U, 60000U, 200U);                                             /* a hit */
    else if (power == g_prev_power + 1U && st.invincible == 0U) rumble(h, 6000U, 26000U, 90U);                    /* power back */
  }
  g_rumble_cue = 0U;
  if (ok != 0U) { g_prev_power = power; g_prev_tries = tries; }
  else rumble_forget();
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
enum { ITEM_RESUME, ITEM_STAGE, ITEM_HUD, ITEM_RUMBLE, ITEM_TRIES, ITEM_INVINCIBLE, ITEM_REFILL, MENU_ITEMS };

static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

static void step_stage(uint32_t back) { st.stage = back != 0U ? (st.stage + STAGES - 1U) % STAGES : (st.stage + 1U) % STAGES; }

static uint32_t menu_input(uint32_t pad, uint32_t edge) {
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) != 0U) {
    const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U, back = (edge & BTN_LEFT) != 0U ? 1U : 0U;
    switch (st.cursor) {
      case ITEM_RESUME: if (confirm != 0U) return menu_resume(pad); break;
      case ITEM_STAGE:
        if (confirm == 0U) step_stage(back);
        else { st.go = 1U; return menu_resume(pad); }
        break;
      case ITEM_HUD: st.hud ^= 1U; break;
      case ITEM_RUMBLE: st.rumble ^= 1U; if (st.rumble != 0U) g_rumble_cue = 1U; break;
      case ITEM_TRIES: st.tries ^= 1U; st.tries_hold = 0U; break;
      case ITEM_INVINCIBLE: st.invincible ^= 1U; break;
      default: if (confirm != 0U) st.fire = 1U; break;
    }
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The chooser on the options screen: C opens it, Left and Right change the stage, A or C takes it, B leaves it. */
static uint32_t pick_input(uint32_t edge) {
  if ((edge & (BTN_LEFT | BTN_RIGHT)) != 0U) step_stage((edge & BTN_LEFT) != 0U ? 1U : 0U);
  if ((edge & (BTN_A | BTN_C | BTN_START)) != 0U) { st.pick = 0U; st.set_stage = 1U; }
  else if ((edge & BTN_B) != 0U) st.pick = 0U;
  return 0U;
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out, mode = 0U;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  if (st.menu != 0U) { (void)h->input_set(1U, menu_input(pad, edge)); return; }
  if (st.pick != 0U) { st.suppress = pad; (void)h->input_set(1U, pick_input(edge)); return; }
  out = pad;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if ((edge & BTN_C) != 0U && rd(h, MODE, 2U, &mode) == 0 && mode == MODE_OPTIONS) {
    uint32_t v = 0U;
    st.stage = rd(h, STAGE, 2U, &v) == 0 && v < STAGES ? v : 0U;
    st.pick = 1U; st.suppress |= BTN_C; out &= ~BTN_C;
  }
  if ((edge & BTN_START) != 0U && st.in_play != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

/* Full power exactly as the game's own refresh leaves it: the word, the five slots of the status bar and the upload flag. */
static uint32_t fill_power(const SegaModHost *h) {
  uint32_t flags = 0U, i;
  if (rd(h, HUD_FLAGS, 1U, &flags) != 0 || wr(h, POWER, 2U, POWER_MAX) != 0) return 0U;
  for (i = 0U; i < POWER_MAX; ++i) if (wr(h, HUD_SLOTS + 2U * i, 2U, HUD_SLOT_FILLED) != 0) return 0U;
  return wr(h, HUD_FLAGS, 1U, flags | 1U) == 0 ? 1U : 0U;
}

static void post_input(const SegaModHost *h) {
  uint32_t v = 0U, mode = 0U, paused = 0U, demo = 0U;
  if (rd(h, MODE, 2U, &mode) != 0 || rd(h, PAUSE_FLAG, 1U, &paused) != 0 || rd(h, DEMO, 1U, &demo) != 0) return;
  if (st.set_stage != 0U) { if (mode == MODE_OPTIONS) (void)wr(h, STAGE, 2U, st.stage); st.set_stage = 0U; }
  if (demo != 0U) { st.fire = 0U; st.go = 0U; return; }
  if (mode == MODE_OPTIONS) st.tries_hold = 0U;   /* a new game starts: its own tries */
  /* infinite tries: the highest count seen is kept (two at least, so that the next loss is never the last); a loss is written back */
  if (st.tries != 0U && (mode == MODE_PLAY || mode == MODE_LOAD) && rd(h, TRIES, 2U, &v) == 0 && v <= TRIES_MAX) {
    if (v + 1U > st.tries_hold) st.tries_hold = v + 1U;
    if (st.tries_hold < 3U) st.tries_hold = 3U;
    if (v + 1U < st.tries_hold) (void)wr(h, TRIES, 2U, st.tries_hold - 1U);
  }
  /* invincible / refill: a power that a hit lowered (and did not empty) is full again: never revives */
  if ((st.invincible != 0U || st.fire != 0U) && mode == MODE_PLAY && rd(h, POWER, 2U, &v) == 0 && v != 0U && v <= POWER_MAX)
    if ((v == POWER_MAX || fill_power(h) != 0U) && st.fire != 0U) st.refilled = 1U;
  st.fire = 0U;
  if (st.go != 0U && st.menu == 0U && st.resume_wait == 0U && paused == 0U) {   /* the game's own way into a stage: the stage word, then the mode that loads it */
    if (mode == MODE_PLAY && wr(h, STAGE, 2U, st.stage) == 0) (void)wr(h, MODE, 2U, MODE_LOAD);
    st.go = 0U;
  } else if (st.go != 0U && ++st.go > GO_FRAMES) st.go = 0U;
}

static void frame_end(const SegaModHost *h) {
  uint32_t mode = 0U, p = 0U, demo = 0U, stage = 0U;
  if (rd(h, MODE, 2U, &mode) != 0 || rd(h, PAUSE_FLAG, 1U, &p) != 0 || rd(h, DEMO, 1U, &demo) != 0 || rd(h, STAGE, 2U, &stage) != 0) return;
  p &= 1U;
  st.in_play = mode == MODE_PLAY && demo == 0U && stage < STAGES ? stage + 1U : 0U;
  if (mode != MODE_OPTIONS) st.pick = 0U;
  rumble_events(h, mode, p);
  if (st.menu != 0U) { if (p == 0U || st.in_play == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (p != 0U && st.in_play != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; st.stage = stage; }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (p == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ layers and text */
static uint32_t g_layers, g_layer_px;   /* at most four layers a frame, sharing 65536 pixels: the walls or the status bar, then the menu or the chooser */

static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (g_layers >= 4U || g_layer_px + w * h > 65536U) return 0U;
  if (r->overlay_layer_bitmap(g_layers + 1U, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(g_layers + 1U) != 0) return 0U;
  g_layer_px += w * h;
  return ++g_layers;
}

#define MENU_W 200
#define MENU_H 146
static uint8_t g_menu[MENU_W * MENU_H * 4];
static uint8_t *g_buf = g_menu;
static int32_t g_bw = MENU_W, g_bh = MENU_H;

/* A 5 x 7 pixel font (this package's own), one byte per row, bit 4 = the left column. */
static const char k_glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789<>/-:.+'";
static const uint8_t k_glyphs[][7] = {
  {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
  {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 2, 18, 12}, {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
  {17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
  {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4}, {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4}, {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
  {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}, {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14}, {14, 17, 1, 2, 4, 8, 31}, {31, 2, 4, 2, 1, 17, 14},
  {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14}, {6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8}, {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
  {2, 4, 8, 16, 8, 4, 2}, {8, 4, 2, 1, 2, 4, 8}, {1, 2, 2, 4, 8, 8, 16}, {0, 0, 0, 31, 0, 0, 0}, {0, 12, 12, 0, 12, 12, 0}, {0, 0, 0, 0, 0, 12, 12}, {0, 4, 4, 31, 4, 4, 0}, {4, 4, 8, 0, 0, 0, 0}};

static void put(int32_t x, int32_t y, uint32_t rgba) {
  uint8_t *d;
  if (x < 0 || y < 0 || x >= g_bw || y >= g_bh) return;
  d = g_buf + ((size_t)y * (size_t)g_bw + (size_t)x) * 4U;
  d[0] = (uint8_t)(rgba >> 24); d[1] = (uint8_t)(rgba >> 16); d[2] = (uint8_t)(rgba >> 8); d[3] = (uint8_t)rgba;
}

static void fill(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) { int32_t i, j; for (j = 0; j < h; ++j) for (i = 0; i < w; ++i) put(x + i, y + j, rgba); }

/* Blends `rgba` (straight alpha) over the buffer's own pixels (they stay as opaque as they were). */
static void tint(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) {
  const uint32_t a = rgba & 0xFFU;
  int32_t i, j, k;
  for (j = y; j < y + h; ++j)
    for (i = x; i < x + w; ++i) {
      uint8_t *d;
      if (i < 0 || j < 0 || i >= g_bw || j >= g_bh) continue;
      d = g_buf + ((size_t)j * (size_t)g_bw + (size_t)i) * 4U;
      for (k = 0; k < 3; ++k) d[k] = (uint8_t)((d[k] * (255U - a) + ((rgba >> (24 - 8 * k)) & 0xFFU) * a + 127U) / 255U);
    }
}

static int32_t text_w(const char *s, int32_t scale) { int32_t n = 0; while (s[n] != 0) ++n; return n == 0 ? 0 : (n * 6 - 1) * scale; }

/* Draws `s`; `outline` (0 = none) is drawn around every glyph pixel first, `shadow` (0 = none) one pixel down-right. */
static void text_fx(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow, uint32_t outline) {
  int32_t pass;
  for (pass = 0; pass < 3; ++pass) {
    int32_t cx = x;
    const char *t;
    if ((pass == 0 && outline == 0U) || (pass == 1 && shadow == 0U)) continue;
    for (t = s; *t != 0; ++t, cx += 6 * scale) {
      uint32_t gi = 0U;
      int32_t r, c;
      while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *t) ++gi;
      if (k_glyph_chars[gi] == 0) continue;   /* space and anything else: blank */
      for (r = 0; r < 7; ++r)
        for (c = 0; c < 5; ++c)
          if ((k_glyphs[gi][r] >> (4 - c)) & 1U) {
            if (pass == 0) fill(cx + c * scale - 1, y + r * scale - 1, scale + 2, scale + 2, outline);
            else if (pass == 1) fill(cx + c * scale + 1, y + r * scale + 1, scale, scale, shadow);
            else fill(cx + c * scale, y + r * scale, scale, scale, rgba);
          }
    }
  }
}

static void text(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text_fx(x, y, s, scale, rgba, shadow, 0U); }

static void text_center(int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text((g_bw - text_w(s, scale)) / 2, y, s, scale, rgba, shadow); }

/* A royal board: deep violet, darker towards the bottom, cut corners, a gold frame. */
static void board(void) {
  int32_t x, y;
  for (y = 0; y < g_bh; ++y)
    for (x = 0; x < g_bw; ++x) {
      const int32_t ex = x < g_bw - 1 - x ? x : g_bw - 1 - x, ey = y < g_bh - 1 - y ? y : g_bh - 1 - y;
      const uint32_t rr = (uint32_t)(52 - 28 * y / g_bh), gg = (uint32_t)(28 - 14 * y / g_bh), bb = (uint32_t)(104 - 48 * y / g_bh);
      uint32_t c = (rr << 24) | (gg << 16) | (bb << 8) | 0xF0U;
      if (ex + ey < 4) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 4) c = 0x100820FFU;
      else if (ex <= 2 || ey <= 2 || ex + ey <= 6) c = 0xE8B030FFU;
      else if (ex == 3 || ey == 3 || ex + ey == 7) c = 0x80581CFFU;
      put(x, y, c);
    }
}

#define GOLD 0xFFD850FFU
#define SHADE 0x100420FFU
#define WHITE 0xF8F0FFFFU
#define DIM 0xB8A8E0FFU

static uint32_t append(char *line, uint32_t n, uint32_t cap, const char *t) { while (*t != 0 && n + 1U < cap) line[n++] = *t++; line[n] = 0; return n; }

static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const labels[MENU_ITEMS] = {"RESUME", "GO TO STAGE", "STATUS BAR", "RUMBLE", "INFINITE TRIES", "INVINCIBLE", "REFILL POWER"};
  char line[24];
  uint32_t i, n;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  board();
  text_center(8, "ONCE UPON A PAUSE", 1, GOLD, SHADE);
  if (st.in_play != 0U) { n = append(line, 0U, sizeof line, "STAGE "); (void)append(line, n, sizeof line, k_stage_name[st.in_play - 1U]); text_center(20, line, 1, DIM, 0U); }
  fill(16, 31, MENU_W - 32, 1, 0xE8B030C0U);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 38 + (int32_t)i * 13;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? GOLD : WHITE;
    const uint32_t on = i == ITEM_RUMBLE ? st.rumble : i == ITEM_TRIES ? st.tries : st.invincible;
    const char *value = "";
    if (i == ITEM_STAGE) { n = append(line, 0U, sizeof line, "< "); n = append(line, n, sizeof line, k_stage_name[st.stage]); (void)append(line, n, sizeof line, " >"); value = line; }
    else if (i == ITEM_HUD) value = st.hud == HUD_WIDE ? "< WIDE >" : "< CLASSIC >";
    else if (i == ITEM_REFILL) value = st.refilled != 0U ? "FULL" : "";
    else if (i != ITEM_RESUME) value = on != 0U ? "< ON >" : "< OFF >";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, 0xE8B03050U); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, GOLD, SHADE); }
    text(24, iy, labels[i], 1, col, SHADE);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, SHADE);
  }
  fill(16, MENU_H - 17, MENU_W - 32, 1, 0xE8B03080U);
  text_center(MENU_H - 12, st.cursor == ITEM_STAGE ? "A GO THERE   B RESUME" : "A SELECT   B RESUME", 1, DIM, 0U);
  if (layer_open(r, 4U, 0U, 0, -12, MENU_W, MENU_H, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* The stage chooser of the options screen: a hint while it is closed. */
#define PICK_W 150
#define PICK_H 28
static uint8_t g_pick[PICK_W * PICK_H * 4];

static void draw_pick(const SegaGenesisRenderApi *r, uint32_t stage) {
  char line[24];
  uint32_t n;
  g_buf = g_pick; g_bw = PICK_W; g_bh = PICK_H;
  board();
  n = append(line, 0U, sizeof line, st.pick != 0U ? "< STAGE " : "START AT STAGE ");
  n = append(line, n, sizeof line, k_stage_name[st.pick != 0U ? st.stage : stage]);
  if (st.pick != 0U) (void)append(line, n, sizeof line, " >");
  text_center(6, line, 1, st.pick != 0U ? GOLD : WHITE, SHADE);
  text_center(16, st.pick != 0U ? "A TAKE IT   B BACK" : "C CHOOSE A STAGE", 1, DIM, 0U);
  if (layer_open(r, 0U, 0U, 8, 172, PICK_W, PICK_H, 2U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, PICK_W, PICK_H, g_pick, PICK_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The bar (and the text box of the castle's hall) is the VDP window over the last lines of the picture. It is drawn anew over the whole width of the view from the window's own cells: a row that repeats two cells (the
 * borders) runs on to the edges, and with WIDE the four groups of the status bar spread out. */
#define BAR_H_MAX 64
static uint8_t g_bar[(PICTURE_W + 2 * SIDE_MAX) * BAR_H_MAX * 4];
typedef struct Group { uint8_t first, cells; } Group;
static const Group k_groups[4] = {{2U, 6U}, {12U, 8U}, {21U, 8U}, {30U, 8U}};   /* POWER, TRIES, ITEMS, SCORE */

static uint32_t window_cell(const SegaGenesisFrameView *v, uint32_t row, uint32_t col) {
  const uint32_t base = ((uint32_t)v->lines[PICTURE_H - 1].registers[3] & 0x3CU) << 10U;
  return rd16(v->vram + ((base + row * 128U + col * 2U) & 0xFFFEU));
}

static void draw_cell(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w, int32_t y0, int32_t x, uint32_t row, uint32_t word) {
  int32_t px, py;
  for (py = 0; py < 8; ++py) {
    const int32_t line = (int32_t)row * 8 + py;
    const uint8_t *t = v->vram + (word & 0x7FFU) * 32U + (uint32_t)((word & 0x1000U) != 0U ? 7 - py : py) * 4U;
    if (line < y0 || line >= PICTURE_H) continue;
    for (px = 0; px < 8; ++px) {
      const uint32_t sx = (uint32_t)((word & 0x0800U) != 0U ? 7 - px : px), ci = (sx & 1U) != 0U ? t[sx / 2U] & 15U : (uint32_t)t[sx / 2U] >> 4U;
      uint8_t rgb[3], *d;
      if (ci == 0U || x + px < 0 || x + px >= w || vdp->cram_rgb(v->lines[line].cram, ((word >> 13U) & 3U) * 16U + ci, rgb) != 0) continue;
      d = g_bar + ((size_t)(line - y0) * (size_t)w + (size_t)(x + px)) * 4U;
      d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2];
    }
  }
}

/* `left` = the bar's columns left of the picture, `inset` = the view's columns beside the bar on either side, `keep` = 1: the bar is left in g_bar for draw_backdrop. */
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w, int32_t left, int32_t inset, uint32_t keep) {
  const uint32_t reg = v->lines[PICTURE_H - 1].registers[18];
  const uint32_t row0 = reg == 0x80U && rd16(v->work_ram + MODE) == MODE_PASSAGE ? 24U : reg & 31U;   /* the turning toy room: the window lies over the whole picture, the bar where it always is */
  const int32_t y0 = (int32_t)row0 * 8, bh = PICTURE_H - y0;
  uint32_t row, i, wide;
  int32_t x, at;
  if ((reg & 0x80U) == 0U || bh <= 0 || bh > BAR_H_MAX) return;
  for (i = 0U; i < (uint32_t)(w * bh); ++i) { g_bar[i * 4U] = 0U; g_bar[i * 4U + 1U] = 0U; g_bar[i * 4U + 2U] = 0U; g_bar[i * 4U + 3U] = 0xFFU; }
  wide = st.hud == HUD_WIDE && row0 == 24U && window_cell(v, 25U, 2U) == 0x8029U && window_cell(v, 25U, 12U) == 0x807AU && window_cell(v, 25U, 23U) == 0x8022U && window_cell(v, 25U, 30U) == 0x802CU ? 1U : 0U;
  for (row = row0; row < 28U; ++row) {
    const uint32_t c0 = window_cell(v, row, 0U), c1 = window_cell(v, row, 1U);
    const uint32_t runs = c0 == window_cell(v, row, 38U) && c1 == window_cell(v, row, 39U) && c0 == window_cell(v, row, 20U) && c1 == window_cell(v, row, 21U) && c0 != c1 ? 1U : 0U;
    if (runs != 0U) {   /* a border: from the first view column on, in step with the picture's own cells */
      for (x = left % 16 - 16; x < w; x += 8) draw_cell(v, vdp, w, y0, x, row, (((x - left) >> 3) & 1) == 0 ? c0 : c1);
    } else if (wide == 0U) {
      for (i = 0U; i < 40U; ++i) draw_cell(v, vdp, w, y0, left + (int32_t)i * 8, row, window_cell(v, row, i));
    }
  }
  if (wide != 0U) {
    const int32_t gap = (w - 32 - 30 * 8) / 3;
    at = 16;
    for (i = 0U; i < 4U; ++i) {
      uint32_t c;
      if (i == 3U) at = w - 16 - k_groups[3].cells * 8;   /* flush right */
      for (c = 0U; c < k_groups[i].cells; ++c)
        for (row = 25U; row < 27U; ++row) draw_cell(v, vdp, w, y0, at + (int32_t)c * 8, row, window_cell(v, row, k_groups[i].first + c));
      at += k_groups[i].cells * 8 + gap;
    }
  }
  if (keep != 0U) return;
  /* at most 256 columns a layer: one at each end of the bar, a third in the middle of the widest views */
  at = w / 2 > 256 ? 256 : w / 2;
  if (layer_open(r, 6U, 1U, inset, 0, (uint32_t)at, (uint32_t)bh, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)at, (uint32_t)bh, g_bar, (uint32_t)w * 4U);
  x = w - at > 256 ? 256 : w - at;
  if (layer_open(r, 8U, 1U, -inset, 0, (uint32_t)x, (uint32_t)bh, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)x, (uint32_t)bh, g_bar + (size_t)(w - x) * 4U, (uint32_t)w * 4U);
  if (at + x < w) {
    const int32_t mid = w - at - x;
    if (layer_open(r, 6U, 1U, inset + at, 0, (uint32_t)mid, (uint32_t)bh, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)mid, (uint32_t)bh, g_bar + (size_t)at * 4U, (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the castle wall */
static uint32_t hash2(int32_t a, int32_t b) { uint32_t h = (uint32_t)a * 0x9E3779B1U ^ (uint32_t)b * 0x85EBCA77U; h ^= h >> 15; h *= 0x2C1B3C6DU; return h ^ (h >> 13); }

/* The wall's colour `u` pixels from its inner edge on line `y`: a stone pillar beside the picture, then courses of violet-grey blocks with a narrow window every other storey. Procedural, no asset. */
static uint32_t wall_rgba(int32_t u, int32_t y) {
  const int32_t row = y / 16, by = y % 16, shift = (row & 1) * 14, bx = (u + shift) % 28, col = (u + shift) / 28;
  uint32_t base = 74U + (hash2(col, row) & 15U), n = hash2(u, y) & 7U;
  uint32_t k, red, green, blue;
  if (u < 12) {   /* the pillar: rounded, with a gold cord on the edge and a ring every 56 lines */
    static const uint8_t round[12] = {0U, 0U, 58U, 78U, 96U, 108U, 112U, 106U, 94U, 78U, 60U, 40U};
    const int32_t ring = (y + 28) % 56;
    if (u < 2) return u == 0 ? 0x2A1808FFU : ((y / 2) & 1) != 0 ? 0xD8A030FFU : 0x9A6A1CFFU;
    k = round[u] + n;
    if (ring < 6) return ((200U * k / 120U) << 24) | ((146U * k / 120U) << 16) | ((44U * k / 120U) << 8) | 0xFFU;
    k = k * (uint32_t)(300 - y / 2) / 300U;
    return ((k * 98U / 100U) << 24) | ((k * 90U / 100U) << 16) | ((k * 132U / 100U) << 8) | 0xFFU;
  }
  {   /* a lancet window with a starry sky */
    const int32_t wx = (u - 12) % 64 - 40, wy = y % 112 - 62, half = wy < -14 ? 10 - (-14 - wy) * (-14 - wy) / 16 : 10;
    if (wx > -half - 2 && wx < half + 2 && wy > -28 && wy < 32) {
      if (wx <= -half || wx >= half || wy > 28) return 0x6A5A8CFFU;
      if (wx == 0 || (wy & 15) == 9) return 0x3A3054FFU;
      if ((hash2(u + 7, y + 3) & 127U) == 0U) return 0xE8E0B0FFU;
      return (((uint32_t)(14 + (wy + 28) / 4)) << 24) | ((uint32_t)(16 + (wy + 28) / 3) << 16) | ((uint32_t)(52 + (wy + 28)) << 8) | 0xFFU;
    }
  }
  if (by == 0 || bx == 0) k = 34U;                       /* mortar */
  else if (by == 1 || bx == 1) k = base + 22U;            /* the lit edge */
  else if (by == 15 || bx == 27) k = base - 20U;          /* the shaded edge */
  else k = base + n;
  if (u < 18) k = k * (uint32_t)(u - 6) / 12U;            /* the pillar's shadow */
  k = k * (uint32_t)(320 - y) / 320U;
  red = k * 84U / 100U; green = k * 78U / 100U; blue = k * 118U / 100U;
  return (red << 24) | (green << 16) | (blue << 8) | 0xFFU;
}

static uint8_t g_side[2][SIDE_MAX * PICTURE_H * 4];
static uint32_t g_wall[SIDE_MAX * PICTURE_H];   /* the wall, drawn once */
static uint32_t g_wall_ready;

/* The brightness of the frame's palette, 0 (a black screen) .. 255. */
static uint32_t brightness(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  uint32_t best = 0U, i, c;
  if ((v->lines[v->line_count / 2U].registers[1] & 0x40U) == 0U) return 0U;   /* the display is off */
  for (i = 0U; i < 64U; ++i) {
    uint8_t rgb[3];
    if (vdp->cram_rgb(v->lines[v->line_count / 2U].cram, i, rgb) != 0) continue;
    for (c = 0U; c < 3U; ++c) if (rgb[c] > best) best = rgb[c];
  }
  return best;
}

/* The two margins as the wall at brightness `lit` (0 = black). */
static void draw_walls(const SegaGenesisRenderApi *r, int32_t m, uint32_t lit) {
  uint32_t s;
  int32_t u, y;
  if (g_wall_ready == 0U) { for (y = 0; y < PICTURE_H; ++y) for (u = 0; u < SIDE_MAX; ++u) g_wall[y * SIDE_MAX + u] = wall_rgba(u, y); g_wall_ready = 1U; }
  for (s = 0U; s < 2U; ++s) {
    uint8_t *d = g_side[s];
    for (y = 0; y < PICTURE_H; ++y)
      for (u = 0; u < m; ++u, d += 4) {
        const uint32_t c = g_wall[y * SIDE_MAX + (s == 0U ? m - 1 - u : u)];
        d[0] = (uint8_t)((c >> 24) * lit / 255U); d[1] = (uint8_t)(((c >> 16) & 255U) * lit / 255U); d[2] = (uint8_t)(((c >> 8) & 255U) * lit / 255U); d[3] = 0xFFU;
      }
    if (layer_open(r, s == 0U ? 0U : 2U, 1U, 0, 0, (uint32_t)m, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, PICTURE_H, g_side[s], (uint32_t)m * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the view */
static const uint8_t k_all_rows[PICTURE_H / 8] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                  0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};

/* The toy room turns over in a passage: every line of plane A has its own vertical scroll, and the plane holds the room in its first 24 rows and nothing below. Both windows together have rows -8 to 55. */
#define TURN_ROWS 24
static void submit_turn(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, Plane *a, int32_t left) {
  const uint8_t *const ram = v->work_ram;
  uint16_t *const w[2] = {words_a, words_b};
  uint32_t i, k;
  place(v, vdp, 0U, a, left);
  a->cell_y0 = -8;
  for (i = 0U; i < 2U; ++i, a->cell_y0 += (int32_t)WROWS) {
    (void)build_plane(ram, a, TABLE_A, 0U, w[i]);
    for (k = 0U; k < WCOLS * WROWS; ++k) if (a->cell_y0 + (int32_t)(k / WCOLS) < 0 || a->cell_y0 + (int32_t)(k / WCOLS) >= TURN_ROWS) w[i][k] = 0U;
    (void)r->scenery_window(0U, a->cell_x0, a->cell_y0, WCOLS, WROWS, w[i]);
  }
  (void)r->scenery_generic_rows(1U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
}

/* Submits the level for the view that starts `left` pixels left of the picture. Returns 0 when a map word is out of range. */
static void submit_scenery(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, Plane *a, Plane *b, const Scene *s, int32_t left) {
  const uint8_t *const ram = v->work_ram;
  const int32_t band_x0 = -((left + 7) / 8) - BAND_SLACK;   /* a band that is not scrolled: its cells are the screen's own */
  Plane ba, bb;
  place(v, vdp, 0U, a, left); place(v, vdp, 1U, b, left);
  ba = *a; bb = *b;
  ba.cell_x0 = bb.cell_x0 = band_x0; ba.cell_y0 = a->band_y0; bb.cell_y0 = b->band_y0; ba.window_rows = bb.window_rows = BROWS;
  (void)build_plane(ram, a, TABLE_A, 0U, words_a);
  (void)build_plane(ram, &ba, TABLE_A, 0U, band_a);
  (void)r->scenery_window(0U, a->cell_x0, a->cell_y0, WCOLS, WROWS, words_a);
  (void)r->scenery_window(0U, band_x0, a->band_y0, WCOLS, BROWS, band_a);
  if (s->b_generic != 0U) { (void)r->scenery_generic_rows(1U, k_all_rows, PICTURE_H, PICTURE_H / 8U); return; }   /* a background that tiles: the VDP's own plane is exact */
  (void)build_plane(ram, b, TABLE_B, b->cols == 32U ? 1U : 0U, words_b);
  (void)build_plane(ram, &bb, TABLE_B, b->cols == 32U ? 1U : 0U, band_b);
  (void)r->scenery_window(1U, b->cell_x0, b->cell_y0, WCOLS, WROWS, words_b);
  (void)r->scenery_window(1U, band_x0, b->band_y0, WCOLS, BROWS, band_b);
}

/* The boss of the fourth world lays a mask over the lines where its body goes under the stream: sprites with one tile, some at horizontal position 0, all left of the picture. A mask shows nothing, but its
 * tiles would stand in the left margin of a wide view; the scenery is drawn over them again. */
#define MASK_X0 (-128)
#define MASK_W 96
#define MASK_H 64
static uint8_t g_mask[MASK_W * MASK_H * 4];

/* The palette entry a plane shows at a screen place, 0 = nothing, bit 7 = in front. */
static uint32_t plane_pixel(const SegaGenesisFrameView *v, uint32_t word, int32_t x, int32_t y) {
  const uint32_t px = (uint32_t)(x & 7) ^ ((word & 0x0800U) != 0U ? 7U : 0U), py = (uint32_t)(y & 7) ^ ((word & 0x1000U) != 0U ? 7U : 0U), t = v->vram[(word & 0x7FFU) * 32U + py * 4U + px / 2U];
  const uint32_t ci = (px & 1U) != 0U ? t & 15U : t >> 4U;
  return ci == 0U ? 0U : ((word >> 13U) & 3U) * 16U + ci + ((word & 0x8000U) != 0U ? 0x80U : 0U);
}

static void cover_masks(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const Plane *a, int32_t left) {
  static const uint32_t cells[4] = {32U, 64U, 32U, 128U};
  const uint32_t base = (uint32_t)(v->lines[0].registers[5] & 0x7EU) << 9, size = v->lines[0].registers[16], pw = cells[size & 3U], ph = cells[(size >> 4) & 3U];
  const uint32_t plane_b = (uint32_t)(v->lines[0].registers[4] & 7U) << 13;
  const int32_t bar = (int32_t)(v->lines[PICTURE_H - 1].registers[18] & 31U) * 8, top = bar - MASK_H, from = -left > MASK_X0 ? -left : MASK_X0, to = MASK_X0 + MASK_W;
  uint32_t i, k, at = 0U, any = 0U, tiles = 0U, tile[4];
  int32_t x, y;
  if (top < 0 || from >= to) return;
  for (i = 0U; i < 80U; ++i) {   /* the masks' tiles, then every piece left of the picture that has one of them */
    const uint8_t *e = v->vram + ((base + at * 8U) & 0xFFF8U);
    if ((rd16(e + 6U) & 0x1FFU) == 0U && (rd16(e) & 0x3FFU) != 0U && tiles < 4U) tile[tiles++] = rd16(e + 4U);
    at = e[3] & 0x7FU;
    if (at == 0U || at >= 80U) break;
  }
  if (tiles == 0U) return;
  at = 0U;
  for (i = 0U; i < 80U; ++i) {
    const uint8_t *m = v->vram + ((base + at * 8U) & 0xFFF8U);
    for (k = 0U; k < tiles; ++k)
      if (rd16(m + 4U) == tile[k] && (rd16(m + 6U) & 0x1FFU) < 0x60U) {
          const int32_t mx = (int32_t)(rd16(m + 6U) & 0x1FFU) - 128, my = (int32_t)(rd16(m) & 0x3FFU) - 128, mw = ((m[2] >> 2) & 3) * 8 + 8, mh = (m[2] & 3) * 8 + 8;
          for (y = my < top ? top : my; y < my + mh && y < bar; ++y) {
            int32_t ha = 0, va = 0, hb = 0, vb = 0;
            const SegaGenesisFrameLine *l = &v->lines[y];
            if (vdp->read_hscroll(v->vram, l->registers, 0U, (uint32_t)y, &ha) != 0 || vdp->read_hscroll(v->vram, l->registers, 1U, (uint32_t)y, &hb) != 0 || vdp->read_vscroll(l->vsram, l->registers, 0U, 0U, &va) != 0 ||
                vdp->read_vscroll(l->vsram, l->registers, 1U, 0U, &vb) != 0) continue;
            for (x = mx < from ? from : mx; x < mx + mw && x < to; ++x) {
              const int32_t ax = x - ha, ay = y + va, cx = (ax >= 0 ? ax >> 3 : -((7 - ax) >> 3)) - a->cell_x0, cy = (ay >> 3) - a->cell_y0;
              const uint32_t bx = (uint32_t)(x - hb) & (pw * 8U - 1U), by = (uint32_t)(y + vb) & (ph * 8U - 1U);
              uint32_t pa, pb, c;
              uint8_t *d = g_mask + ((size_t)(y - top) * MASK_W + (size_t)(x - MASK_X0)) * 4U;
              if (cx < 0 || cx >= (int32_t)WCOLS || cy < 0 || cy >= (int32_t)WROWS) continue;
              if (any == 0U) { uint32_t n; for (n = 0U; n < (uint32_t)sizeof g_mask; ++n) g_mask[n] = 0U; any = 1U; }
              pa = plane_pixel(v, words_a[cy * (int32_t)WCOLS + cx], ax, ay);
              pb = plane_pixel(v, rd16(v->vram + ((plane_b + ((by >> 3) * pw + (bx >> 3)) * 2U) & 0xFFFEU)), (int32_t)bx, (int32_t)by);
              c = pa != 0U && (pb == 0U || pa >= 0x80U || pb < 0x80U) ? pa : pb != 0U ? pb : (uint32_t)l->registers[7] & 0x3FU;
              if (vdp->cram_rgb(l->cram, c & 0x3FU, d) == 0) d[3] = 0xFFU;
            }
          }
          break;
      }
    at = m[3] & 0x7FU;
    if (at == 0U || at >= 80U) break;
  }
  if (any != 0U && layer_open(r, 0U, 1U, left + from, top, (uint32_t)(to - from), MASK_H, 0U) != 0U)
    (void)r->overlay_bitmap(0, 0, (uint32_t)(to - from), MASK_H, g_mask + (size_t)(from - MASK_X0) * 4U, MASK_W * 4U);
}

/* In the middle of the turn the game lays the empty window over the whole picture, and beside a window the host has nothing to show: the backdrop, plane B, is drawn there from the frame's own VRAM.
 * Four layers have to do: each side with its part of the status bar below it, and the bar under the picture in two halves. */
static uint8_t g_back[2][2 * SIDE_MAX * PICTURE_H * 4];
static void draw_backdrop(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w, int32_t left) {
  const uint32_t base = (uint32_t)(v->lines[0].registers[4] & 7U) << 13;
  uint32_t s;
  if (v->lines[0].registers[16] != 0x11U) return;   /* 64 x 64 cells */
  for (s = 0U; s < 2U; ++s) {
    const int32_t from = s == 0U ? -left : PICTURE_W, cols = s == 0U ? left : w - left - PICTURE_W;
    uint8_t *d = g_back[s];
    int32_t x, y;
    if (cols <= 0 || cols > 2 * SIDE_MAX) continue;
    for (y = 0; y < TURN_ROWS * 8; ++y) {
      const SegaGenesisFrameLine *l = &v->lines[y];
      int32_t hs = 0, vs = 0;
      if (vdp->read_hscroll(v->vram, l->registers, 1U, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(l->vsram, l->registers, 1U, 0U, &vs) != 0) return;
      for (x = from; x < from + cols; ++x, d += 4) {
        const uint32_t bx = (uint32_t)(x - hs) & 511U, by = (uint32_t)(y + vs) & 511U;
        uint32_t c = plane_pixel(v, rd16(v->vram + ((base + ((by >> 3) * 64U + (bx >> 3)) * 2U) & 0xFFFEU)), (int32_t)bx, (int32_t)by);
        if (c == 0U) c = (uint32_t)l->registers[7];
        d[3] = vdp->cram_rgb(l->cram, c & 0x3FU, d) == 0 ? 0xFFU : 0U;
      }
    }
    for (y = 0; y < PICTURE_H - TURN_ROWS * 8; ++y)
      for (x = 0; x < cols * 4; ++x) *d++ = g_bar[(size_t)(y * w + left + from) * 4U + (size_t)x];
    if (layer_open(r, s == 0U ? 0U : 2U, 1U, 0, 0, (uint32_t)cols, PICTURE_H, 0U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)cols, PICTURE_H, g_back[s], (uint32_t)cols * 4U);
  }
  for (s = 0U; s < 2U; ++s) {
    const int32_t at = left + (int32_t)s * (PICTURE_W / 2);
    if (layer_open(r, 0U, 1U, at, TURN_ROWS * 8, PICTURE_W / 2, PICTURE_H - TURN_ROWS * 8, 1U) != 0U) (void)r->overlay_bitmap(0, 0, PICTURE_W / 2, PICTURE_H - TURN_ROWS * 8, g_bar + (size_t)at * 4U, (uint32_t)w * 4U);
  }
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  uint32_t mode, turning, covered, id = 0U;
  int32_t m, left;
  Plane a, b;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->vdp == NULL || (v = f->frame) == NULL) return;
  if (v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count < (uint32_t)PICTURE_H) return;
  r = f->render;
  g_layers = 0U; g_layer_px = 0U;
  m = v->side > SIDE_MAX || v->width != (uint32_t)PICTURE_W ? 0 : (int32_t)v->side;   /* the margin this very frame is produced with; 0 at the original aspect */
  g_margin = (uint32_t)m;
  mode = rd16(v->work_ram + MODE);
  if (mode == MODE_PLAY || mode == MODE_PASSAGE) id = classify(v->work_ram, &a, &b);
  if (id != 0U && m != 0) {
    const Scene *s = &scenes[id - 1U];
    uint32_t len = 0U;
    while (s->name[len] != 0) ++len;
    (void)r->scene(s->name, len);
    left = placement(a.cam, (int32_t)a.cols * 16 - PICTURE_W, m);
    a.turned = v->work_ram[TURNED] != 0U ? 1U : 0U;
    turning = mode == MODE_PASSAGE && a.rows == 14U ? 1U : 0U;   /* the toy room is the only level of 14 rows */
    if (turning != 0U) submit_turn(r, v, f->vdp, &a, left);
    else submit_scenery(r, v, f->vdp, &a, &b, s, left);
    (void)r->view_left((uint32_t)left, (uint32_t)m);
    { const Set *s_now = shown_set(v); if (s_now != NULL) submit_actors(h, r, s_now, -left, PICTURE_W + 2 * m - left); }
    covered = turning != 0U && v->lines[PICTURE_H / 2].registers[18] == 0x80U ? 1U : 0U;
    draw_bar(r, v, f->vdp, PICTURE_W + 2 * m, left, 0, covered);
    if (covered != 0U) draw_backdrop(r, v, f->vdp, PICTURE_W + 2 * m, left);
    else if (turning == 0U && s->b_generic != 0U && st.menu == 0U) cover_masks(r, v, f->vdp, &a, left);
  } else if (m != 0 && mode == MODE_HALL) {   /* the hall is 512 pixels of plane that the game keeps right around the picture */
    const int32_t strip = m > HALL_REACH ? m - HALL_REACH : 0;
    const Set *now = shown_set(v);
    (void)r->scene("hall", 4U);
    (void)r->scenery_generic_rows(0U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
    (void)r->scenery_generic_rows(1U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
    if (strip != 0) draw_walls(r, strip, brightness(v, f->vdp));
    if (now != NULL) submit_actors(h, r, now, -m, PICTURE_W + m);
    draw_bar(r, v, f->vdp, PICTURE_W + 2 * (m - strip), m - strip, strip, 0U);
  } else if (m != 0) {
    draw_walls(r, m, mode <= MODE_LOGO_LAST || mode == MODE_LOAD ? 0U : brightness(v, f->vdp));
  }
  if (st.menu != 0U) draw_menu(h, r);
  else if (mode == MODE_OPTIONS && brightness(v, f->vdp) > 128U) draw_pick(r, rd16(v->work_ram + STAGE) < STAGES ? rd16(v->work_ram + STAGE) : 0U);
}

/* ------------------------------------------------------------------------------------------------------------ the provider */
static void actors_reset(void) { g_set_at = 0U; g_buffer_at = 0U; { uint32_t i; for (i = 0U; i < SETS; ++i) g_set[i].n = 0U; } }

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  if (host->platform != SEGA_MOD_PLATFORM || host->platform_features == NULL) return 1;
  state_reset();
  return 0;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { state_reset(); rumble_forget(); actors_reset(); }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) { frame_end(host); actors_next(); }
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

/* The mod state as STATE_WORDS big-endian words, each with the largest value it can have. */
static void state_words(uint32_t *w, int out) {
  uint32_t *f[STATE_WORDS] = {&st.hud, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.resume_wait, &st.fire, &st.refilled, &st.tries, &st.tries_hold, &st.invincible,
                              &st.rumble, &st.stage, &st.go, &st.pick, &st.set_stage, &st.in_play};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}
static const uint32_t k_state_max[STATE_WORDS] = {HUD_CLASSIC, 1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, 1U, 1U, 1U, TRIES_MAX + 1U, 1U,
                                                  1U, STAGES - 1U, GO_FRAMES, 1U, 1U, STAGES};

static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  uint32_t v[STATE_WORDS], i;
  (void)state;
  if (cap < STATE_WORDS * 4U) return 1;
  state_words(v, 1);
  for (i = 0U; i < STATE_WORDS * 4U; ++i) out[i] = (uint8_t)(v[i / 4U] >> (24U - 8U * (i % 4U)));
  *len = STATE_WORDS * 4U;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  uint32_t v[STATE_WORDS], i;
  (void)state;
  if (len != STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS; ++i) {
    v[i] = (rd16(in + 4U * i) << 16U) | rd16(in + 4U * i + 2U);
    if (v[i] > k_state_max[i]) return 1;
  }
  state_words(v, 0);
  rumble_forget();
  actors_reset();   /* the pieces are collected again from the next frame's hook calls */
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "castle-of-illusion-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
