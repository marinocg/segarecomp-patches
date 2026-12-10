/* Streets of Rage 2 (Genesis, USA): native widescreen for ONE exact image, ONE native ABI 2 provider (strict C11).
 *
 * The picture stays the game's native 320 pixels. The package's typed edits (edits/stream.edits, src/stream.asm) make the game itself keep a wider band of both planes
 * current: each column streamer call is preceded by a second call for the column 0x1A0 pixels right of the plane's scroll (the original writes the one 0x150 right of
 * it), and its row streamer runs twice (from 88 pixels left of the camera and from 32 pixels right of it), and the sprite-piece clip of the game's three sprite builders is widened so the game itself submits the sprites beside the
 * picture (64 pixels at most on the right: the sprite x is 9 bits). The host shows both planes and those sprites beyond the picture.
 *
 * Fail-closed: the provider SERVES a frame (declares the scene, places the picture and answers every off-picture cell with the plane's own word, product ADR 0320
 * addendum: scenery_generic_rows) only when it can show that every off-picture cell of that frame holds the world cell the frame's own scroll puts there. Otherwise it
 * declines the frame's scenery, and the host presents it without provider scenery (the package's default side style, Comfort, then fills the margins).
 *
 * How a cell is known to be current (the STREAM TAGS, essential cross-frame state kept in `frame-end` and saved with the state): for each of the game's two plane
 * drivers (the "A" driver: scroll 0xFC1A/0xFC1E, name table at the address in 0xFC78; the "B" driver, the world camera: 0xFC22/0xFC26, 0xFC7C) a 64 x 32 table holds,
 * per plane cell, the world cell (x, y) the game last wrote there, or nothing. Entering an area whose table asks the game to redraw a plane (bits below) sets that
 * plane's cells to world 0..63 x 0..31; entering one that does not keeps only the cells inside the columns the original game had streamed for its camera (the picture
 * and the original lookahead column) and inside the rows its picture shows: each area has its own layout, and only what the original game shows is continuous with it;
 * leaving the running stage clears every tag. A frame is checked against the tags of the two latest frame ends (a cell must be current in both), so a one-frame
 * offset between the frame's VRAM and the latest frame end can never admit a stale cell.
 *
 * Streaming events. The game's streamers record the scroll they last streamed for (column: 0xFC80 / 0xFC84; row: 0xFC82 / 0xFC86); the column streamer writes the
 * 32 cells of one plane column (world column (camera + 0x150) / 8, and the edited call (camera + 0x1A0) / 8 before it; world rows vertical record / 8 .. + 31), the row
 * streamer one 44-cell row pass from a start the edited code computes from the camera at the call (the camera is not recorded). What this rests on, from the code of
 * this one image: the streamers are called only from the two plane drivers' scroll routines, each makes at most one column and one row call per run and records the
 * scroll it streamed for (the record changes only at a call, to the scroll of that call, or at the scene set-up's reset, which lands on a fixed signature: see
 * reset_signature), the B driver's routine moves its camera one pixel right and its vertical
 * scroll one pixel down at most per run (row call before the horizontal step), and the other in-stage writers of the scrolls are area set-up and a camera ease that
 * does not stream. Within one frame a driver's scroll is taken to move monotonically (ASSUMPTION; it holds for every frame end of the recorded routes, lag frames
 * included, where each record changes by one step at most per frame end). A record change between two frame ends is therefore ONE OR MORE calls: the last one at
 * the new record, any earlier ones at records strictly between the two (the INTERMEDIATE calls: possible, never assumed), each with a camera and a vertical scroll
 * inside the interval the two frame ends bracket (the camera one pixel lower: the B row call precedes its step). For every physical cell such a call may overwrite,
 * the old tag is dropped; a cell is re-tagged only where every possible writer guarantees the same world cell: the last call of a streamer supersedes its earlier
 * ones (it writes after them), the row and column streamers' writes are combined without assuming an order. On an area-entry frame a call may have read either area's
 * layout: only its world cells inside the window the original game had streamed for its camera are kept (the window keep_picture keeps: the original game shows
 * that content as streamed), and against a redraw, whose order is not known, a write is only possible; a row whose camera interval is wider than ROW_SLACK or reaches
 * left of world x 0 retags nothing it may have written. The records and scrolls are kept at every frame end, in a stage or not.
 *
 * Work-RAM facts of this one image (read-only): game mode word 0xFC02 (0x8014 while a stage runs); stage 0xFC42 and area 0xFC44 (index * 2); the layout grid width
 * 0xFC2C (0 for a one-row layout); the camera limit of each area, a ROM table at 0x3996 (a word offset per stage, then 8 bytes per area, the first the lowest value of
 * 0xFC22, i.e. minus the largest camera x of the area). Outside a running stage no scene is declared. The provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#define MODE 0xFC02U
#define MODE_STAGE 0x8014U
#define STAGE 0xFC42U
#define AREA 0xFC44U
#define GRID_W 0xFC2CU
#define RESET_KIND 0xFC18U   /* selects the B camera the scene set-up resets to */
#define LIMITS 0x3996U      /* ROM: camera limit table (declared range: 0x3996, 522 bytes) */
#define LIMITS_END 0x3BA0U
#define STAGES 8U
#define CELLS (64U * 32U)
#define NONE (-32768)
#define SPRITE_LEFT 96      /* the widened sprite clip starts 96 pixels left of the picture */
#define SPRITE_RIGHT 64     /* sprites can reach at most 64 pixels right of the picture (9-bit sprite x) */
#define MAX_SIDE 40         /* 16:9 (39 pixels per side) is the widest view this package declares */
#define COL_AHEAD 0x1A0     /* the added column streamer call's lookahead */
#define COL_ORIG 0x150      /* the original call's lookahead */
#define ROW_LEFT 88         /* the left row pass starts this far left of the camera (never left of world x 0) */
#define ROW_RIGHT 32        /* the right row pass starts this far right of the camera, inside the camera's chunk column */
#define ROW_CELLS 44        /* one row streamer pass writes 44 cells */
#define ROW_SLACK 16        /* the widest camera interval (pixels) over which a row call is still claimed: the two passes' cells then stay inside one 64-cell plane row
                             * (472 + 16 + 1 < 512 pixels), so neither can overwrite the other; the recorded routes never move a camera more than 2 pixels per frame end */

/* Areas per stage (bit n = area n): every area of every stage. */
static const uint16_t areas[STAGES] = {0x7FU, 0x7FU, 0x1FFU, 0xFFFU, 0x3FU, 0x3FU, 0x3FFU, 0x3FU};
/* The area table's redraw bytes: entering the area, the game redraws the B driver's plane (first) and the A driver's plane (second) from the layout's first two chunks. */
static const uint16_t redraw[2][STAGES] = {{0x51U, 0x31U, 0x7FU, 0x825U, 0x0DU, 0x05U, 0x009U, 0x03U},
                                           {0x51U, 0x31U, 0x7FU, 0x825U, 0x0DU, 0x25U, 0x009U, 0x03U}};
static const char *const scene_names[STAGES] = {"stage-1", "stage-2", "stage-3", "stage-4", "stage-5", "stage-6", "stage-7", "stage-8"};
static const uint16_t scroll_h[2] = {0xFC1AU, 0xFC22U}, scroll_v[2] = {0xFC1EU, 0xFC26U}, mark_col[2] = {0xFC80U, 0xFC84U}, mark_row[2] = {0xFC82U, 0xFC86U}, nt_cmd[2] = {0xFC78U, 0xFC7CU};

typedef struct Tags { int16_t x[CELLS], y[CELLS]; } Tags;
typedef struct ModState {
  Tags cur[2], prev[2];        /* per driver: after the latest frame end, after the one before */
  uint16_t stage, area;        /* raw words at the latest frame end (valid while `in_stage`) */
  uint16_t mc[2], mr[2];       /* the streamers' records at the latest frame end */
  uint16_t sc[2], vs[2];       /* the drivers' horizontal and vertical scroll at the latest frame end */
  uint16_t in_stage;           /* the latest frame end was in a running stage (1), or not (0); 2 = a read failed at the latest frame end: what happened since is unknown */
  uint16_t steady;             /* frame ends in this stage and area, the entry included (saturates at 2): 2 = both tag sets describe it */
} ModState;
static ModState st;
#define STATE_BYTES (24U + 4U * 2U * 2U * CELLS)

static uint8_t all_rows[28];

static int32_t s16(uint32_t v) { return (int32_t)(int16_t)(uint16_t)v; }
static int32_t fdiv(int32_t a, int32_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int32_t fmod_(int32_t a, int32_t b) { return a - b * fdiv(a, b); }
static uint32_t ru16(const uint8_t *ram, uint32_t a) { return ((uint32_t)ram[a & 0xFFFFU] << 8) | ram[(a + 1U) & 0xFFFFU]; }
static uint32_t ru32(const uint8_t *ram, uint32_t a) { return (ru16(ram, a) << 16) | ru16(ram, a + 2U); }

static void clear_tags(Tags *t) { uint32_t i; for (i = 0; i < CELLS; ++i) { t->x[i] = NONE; t->y[i] = NONE; } }
static void put(Tags *t, int32_t wx, int32_t wy) {
  const uint32_t i = (uint32_t)fmod_(wy, 32) * 64U + (uint32_t)fmod_(wx, 64);
  t->x[i] = (int16_t)wx; t->y[i] = (int16_t)wy;
}

/* One streamer's writes between two frame ends, per physical cell: 0 none; 1 SURE: certainly written last with the world cell in (x, y); 2 MAYBE: possibly written,
 * and only ever with the world cell in (x, y); 3 UNKNOWN: possibly written with a world cell that is not known. A call's world cells are a pure function of its
 * record and of the scrolls at the call, so what is uncertain is mostly WHETHER a cell was written, not with what. */
typedef struct Writes { int16_t x[CELLS], y[CELLS]; uint8_t k[CELLS]; } Writes;
static Writes w_row, w_col;

static uint32_t cell(int32_t wx, int32_t wy) { return (uint32_t)fmod_(wy, 32) * 64U + (uint32_t)fmod_(wx, 64); }
static void w_clear(Writes *w) { uint32_t i; for (i = 0; i < CELLS; ++i) w->k[i] = 0U; }
static void w_unknown(Writes *w, uint32_t i) { w->k[i] = 3U; }
static void w_sure(Writes *w, int32_t wx, int32_t wy) { const uint32_t i = cell(wx, wy); w->k[i] = 1U; w->x[i] = (int16_t)wx; w->y[i] = (int16_t)wy; }   /* a later call of the streamer */
static void w_maybe(Writes *w, int32_t wx, int32_t wy) {
  const uint32_t i = cell(wx, wy);
  if (w->k[i] == 0U) { w->k[i] = 2U; w->x[i] = (int16_t)wx; w->y[i] = (int16_t)wy; }
  else if (w->k[i] != 3U && (w->x[i] != wx || w->y[i] != wy)) w->k[i] = 3U;
}
/* an area-entry frame's writes: a world cell outside the columns and rows the original game had streamed for its camera (the window keep_picture keeps) is not known
 * to be the new area's (the call may have read either area's layout); `redrawn`: the redraw may come after a call, so a certain write is only possible */
static void w_entry(Writes *w, int32_t cam, int32_t vscroll, int redrawn) {
  const int32_t x0 = fdiv(cam, 8), x1 = fdiv(cam + COL_ORIG, 8), y0 = fdiv(vscroll, 8), y1 = fdiv(vscroll + 223, 8);
  uint32_t i;
  for (i = 0; i < CELLS; ++i) {
    if (w->k[i] == 0U || w->k[i] == 3U) continue;
    if (w->x[i] < x0 || w->x[i] > x1 || w->y[i] < y0 || w->y[i] > y1) w->k[i] = 3U;
    else if (redrawn) w->k[i] = 2U;
  }
}
static void w_unknown_all(Writes *w) { uint32_t i; for (i = 0; i < CELLS; ++i) w->k[i] = 3U; }
static void w_unknown_row(Writes *w, int32_t wy) { uint32_t c; for (c = 0; c < 64U; ++c) w->k[(uint32_t)fmod_(wy, 32) * 64U + c] = 3U; }

/* one column call at camera `p`, vertical scroll anywhere in [vlo, vhi], for both of its plane columns (the lookahead call first, then the original one: two
 * physical columns 10 apart). The call writes all 32 cells of each; a row keeps a known world cell only where every vertical scroll in the interval gives it the
 * same one. `sure`: the streamer's last call (it writes after its earlier ones); otherwise possible only. */
static void column_call(Writes *w, int32_t p, int32_t vlo, int32_t vhi, int sure) {
  static const int32_t off[2] = {COL_AHEAD, COL_ORIG};
  int32_t k, y;
  for (k = 0; k < 2; ++k) {
    const int32_t wx = fdiv(p + off[k], 8);
    if (!sure) { for (y = fdiv(vlo, 8); y <= fdiv(vhi, 8) + 31; ++y) w_maybe(w, wx, y); continue; }   /* every world row a scroll in the interval gives */
    for (y = 0; y < 32; ++y) w_unknown(w, (uint32_t)y * 64U + (uint32_t)fmod_(wx, 64));
    for (y = fdiv(vhi, 8); y <= fdiv(vlo, 8) + 31; ++y) w_sure(w, wx, y);
  }
}

/* the column calls of one record change, `m0` -> `m1` (scrolls, -camera), with the vertical scroll between `v0` and `v1`: the intermediate calls (records strictly
 * between, possible only), then the last one */
static void column_calls(Writes *w, int32_t m0, int32_t m1, int32_t v0, int32_t v1) {
  const int32_t p0 = -m0, p1 = -m1, plo = (p0 < p1 ? p0 : p1) + 1, phi = (p0 < p1 ? p1 : p0) - 1;
  const int32_t vlo = v0 < v1 ? v0 : v1, vhi = v0 < v1 ? v1 : v0;
  int32_t p;
  if (phi - plo >= 512 || vhi - vlo >= 256) { w_unknown_all(w); return; }
  for (p = plo; p <= phi; p += 8) column_call(w, p, vlo, vhi, 0);   /* one call per 8 pixels reaches every column the range does */
  if (plo <= phi) column_call(w, phi, vlo, vhi, 0);
  column_call(w, p1, vlo, vhi, 1);
}

/* the two row-pass starts (pixels) the edited row stream (src/stream.asm) computes for camera x `cam` (>= 0) */
static int32_t row_left(int32_t cam) { return cam - ROW_LEFT < 0 ? 0 : cam - ROW_LEFT; }
static int32_t row_right(int32_t cam) { const int32_t cap = (cam & ~0xFF) + 0xF8; return cam + ROW_RIGHT > cap ? cap : cam + ROW_RIGHT; }

/* one pass of a row call made at a camera in [lo, hi]: written for EVERY such camera from the start for `hi` to the end for `lo` (both starts are non-decreasing in
 * the camera), possibly from the start for `lo` to the end for `hi`; the world cell of a written plane cell is the world column there and the row */
static void row_pass(Writes *w, int32_t wy, int32_t s_lo, int32_t s_hi, int sure) {
  int32_t c;
  for (c = fdiv(s_lo, 8); c < fdiv(s_hi, 8) + ROW_CELLS; ++c)
    if (sure && c >= fdiv(s_hi, 8) && c < fdiv(s_lo, 8) + ROW_CELLS) w_sure(w, c, wy);
    else w_maybe(w, c, wy);
}

/* the row calls of one record change, `m0` -> `m1` (vertical scrolls), with the camera between `c0` and `c1` (the B driver's row call precedes its one-pixel step:
 * one pixel lower). The intermediate calls (records strictly between, either direction's row) are possible only; the last call writes the row 0xF0 below its record
 * (`dir` 1) or at it (`dir` 0), left pass then right pass; `dir` 2: either (the direction is not determined), so both rows are possible only. A camera interval wider
 * than ROW_SLACK, or one reaching left of world x 0 (the original single pass, not modelled), makes every physical row such a call may write unknown. */
static void row_calls(Writes *w, int32_t m0, int32_t m1, int dir, int32_t c0, int32_t c1) {
  const int32_t lo = (c0 < c1 ? c0 : c1) - 1, hi = c0 < c1 ? c1 : c0, a = (m0 < m1 ? m0 : m1) + 1, b = (m0 < m1 ? m1 : m0) - 1;
  const int wide = lo < 0 || hi - lo > ROW_SLACK;
  int32_t m, r;
  if (b - a >= 256) { w_unknown_all(w); return; }
  for (m = a; m <= b; ++m)
    for (r = 0; r < 2; ++r) {
      const int32_t wy = fdiv(m + (r ? 0xF0 : 0), 8);
      if (wide) { w_unknown_row(w, wy); continue; }
      row_pass(w, wy, row_left(lo), row_left(hi), 0);
      row_pass(w, wy, row_right(lo), row_right(hi), 0);
    }
  for (r = 0; r < 2; ++r) {
    const int32_t wy = fdiv(m1 + (r ? 0xF0 : 0), 8);
    if (dir != 2 && dir != r) continue;
    if (wide) { w_unknown_row(w, wy); continue; }
    row_pass(w, wy, row_left(lo), row_left(hi), dir != 2);
    row_pass(w, wy, row_right(lo), row_right(hi), dir != 2);
  }
}

/* the A driver's row direction: its streamer writes the row below when the new record is not lower than the record of ITS PREVIOUS CALL (unsigned compare), and that
 * previous call's record is the earlier frame end's record or, when several calls happened, any record strictly between the two: 1 below, 0 above, 2 not determined
 * (the unsigned compare differs across the possible previous records, e.g. when the interval holds the step from -1 to 0) */
static int a_row_dir(int32_t m0, int32_t m1) {
  const int32_t a = m0 < m1 ? m0 : m1, b = m0 < m1 ? m1 : m0;
  const uint32_t u1 = (uint32_t)m1 & 0xFFFFU;
  int32_t r;
  int seen = -1;
  if (b - a >= 256) return 2;   /* not determined (conservative; row_calls makes every row unknown from 258 on) */
  for (r = a; r <= b; ++r) {
    int dn;
    if (r == m1) continue;
    dn = u1 >= ((uint32_t)r & 0xFFFFU);
    if (seen < 0) seen = dn; else if (seen != dn) return 2;
  }
  return seen < 0 ? 2 : seen;
}

/* apply both streamers' writes to the tags (the two streamers' order is not assumed): a cell neither may have written keeps its tag; one either may have written with
 * an unknown world cell is dropped; otherwise its possible contents are the world cells the streamers write and, when neither certainly wrote it, its old content:
 * it keeps a tag only if they are all one world cell */
static void apply(Tags *t) {
  uint32_t i;
  for (i = 0; i < CELLS; ++i) {
    const uint8_t a = w_row.k[i], b = w_col.k[i];
    int32_t x = NONE, y = NONE, n = 0, same = 1;
    if (a == 0U && b == 0U) continue;
    if (a == 3U || b == 3U) { t->x[i] = NONE; t->y[i] = NONE; continue; }
    if (a != 0U) { x = w_row.x[i]; y = w_row.y[i]; ++n; }
    if (b != 0U) { if (n && (w_col.x[i] != x || w_col.y[i] != y)) same = 0; x = w_col.x[i]; y = w_col.y[i]; ++n; }
    if (a != 1U && b != 1U && (t->x[i] != x || t->y[i] != y)) same = 0;   /* possibly neither wrote it: the old content must be the same world cell */
    if (same) { t->x[i] = (int16_t)x; t->y[i] = (int16_t)y; }
    else { t->x[i] = NONE; t->y[i] = NONE; }
  }
}

/* entering an area that does not redraw this plane: each area has its own layout, which continues the previous one only where the original game shows it, so what was
 * streamed under the previous area is kept only in the columns the original game had streamed for the driver's camera (from the picture's first column to the original
 * lookahead column) and in the rows the picture shows (wholly or in part) at the change; every other cell is dropped until the game streams it again */
static void keep_picture(Tags *t, int32_t scroll, int32_t vscroll) {
  const int32_t x0 = fdiv(-scroll, 8), x1 = fdiv(-scroll + COL_ORIG, 8), y0 = fdiv(vscroll, 8), y1 = fdiv(vscroll + 223, 8);
  uint32_t i;
  for (i = 0; i < CELLS; ++i)
    if (t->y[i] < y0 || t->y[i] > y1 || t->x[i] < x0 || t->x[i] > x1) { t->x[i] = NONE; t->y[i] = NONE; }
}

static void full(Tags *t) { int32_t x, y; for (y = 0; y < 32; ++y) for (x = 0; x < 64; ++x) put(t, x, y); }

static int rd(const SegaModHost *h, uint32_t offset, uint32_t *value) { *value = 0U; return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, 2U, value); }

static int known(uint32_t stage, uint32_t area) {
  return (stage & 1U) == 0U && (area & 1U) == 0U && stage / 2U < STAGES && area / 2U < 16U && ((areas[stage / 2U] >> (area / 2U)) & 1U) != 0U;
}

/* The scene set-up's reset: the only writer of the records other than the streamer calls sets the four scrolls to fixed values and copies them to the records (A column,
 * A row, B column, B row): 0, 0, 0, 0 (0, 0, 0xFFA0, 0 when the word at 0xFC18 is 2), or 0xFFA0, 0x0400, 0xFFA0, 0. A record change that lands on one of these may be
 * that reset, not a call. */
static int reset_signature(const uint32_t mc[2], const uint32_t mr[2], uint32_t kind) {
  if (mr[1] != 0U) return 0;
  if (mc[0] == 0U && mr[0] == 0U && (mc[1] == 0U || (mc[1] == 0xFFA0U && kind == 2U))) return 1;
  return mc[0] == 0xFFA0U && mr[0] == 0x0400U && mc[1] == 0xFFA0U;
}
/* A reset followed, in the same frame end, by streaming calls (or by another set-up write of a scroll) leaves records off the signature. The B driver's streamer
 * moves right and down only (one pixel per run), so a B record moves back only after a non-streaming scroll write (the set-up, or the camera ease); one that moved
 * back to within RESET_REACH pixels of a reset camera (0 or 96, whatever the word at 0xFC18 holds: the third signature puts B at 96 for any value) with the vertical
 * record within RESET_REACH of 0 is taken as a possible reset too (after an ease that is a false trigger: coverage, not soundness). */
#define RESET_REACH 16
static int reset_reached(uint32_t mc0, uint32_t mr0, uint32_t mc1, uint32_t mr1) {
  const int32_t c0 = -s16(mc0), c1 = -s16(mc1), v0 = s16(mr0), v1 = s16(mr1);
  const int near = v1 >= 0 && v1 <= RESET_REACH && ((c1 >= 0 && c1 <= RESET_REACH) || (c1 >= 96 && c1 <= 96 + RESET_REACH));
  return near && (c1 < c0 || v1 < v0);
}

static void frame_end(const SegaModHost *h) {
  uint32_t mode, stage, area, kind, sc[2], vs[2], mc[2], mr[2], d;
  int ok = rd(h, MODE, &mode) == 0 && rd(h, STAGE, &stage) == 0 && rd(h, AREA, &area) == 0 && rd(h, RESET_KIND, &kind) == 0;
  for (d = 0; d < 2U && ok; ++d)
    ok = rd(h, scroll_h[d], &sc[d]) == 0 && rd(h, scroll_v[d], &vs[d]) == 0 && rd(h, mark_col[d], &mc[d]) == 0 && rd(h, mark_row[d], &mr[d]) == 0;
  st.prev[0] = st.cur[0];
  st.prev[1] = st.cur[1];
  if (!ok || mode != MODE_STAGE || !known(stage, area)) {
    clear_tags(&st.cur[0]); clear_tags(&st.cur[1]);
    st.in_stage = ok ? 0U : 2U; st.steady = 0U;
    if (ok) for (d = 0; d < 2U; ++d) { st.mc[d] = (uint16_t)mc[d]; st.mr[d] = (uint16_t)mr[d]; st.sc[d] = (uint16_t)sc[d]; st.vs[d] = (uint16_t)vs[d]; }
    return;
  }
  if (st.in_stage == 2U) {
    /* recovering from a failed read: no event since the last good frame end is known (an area change, a redraw, a reset, calls), so nothing is inferred: the records
     * become the new baseline and no cell is tagged until the game streams it again */
    clear_tags(&st.cur[0]); clear_tags(&st.cur[1]);
    for (d = 0; d < 2U; ++d) { st.mc[d] = (uint16_t)mc[d]; st.mr[d] = (uint16_t)mr[d]; st.sc[d] = (uint16_t)sc[d]; st.vs[d] = (uint16_t)vs[d]; }
    st.stage = (uint16_t)stage; st.area = (uint16_t)area; st.in_stage = 1U; st.steady = 1U;
    return;
  }
  if (st.in_stage && stage == st.stage && area == st.area &&
      ((reset_signature(mc, mr, kind) && (mc[0] != st.mc[0] || mc[1] != st.mc[1] || mr[0] != st.mr[0] || mr[1] != st.mr[1])) ||
       reset_reached(st.mc[1], st.mr[1], mc[1], mr[1]))) {
    /* possibly the scene set-up's reset: the records changed without a streamer call, and the scene loader around it may draw: no tag is trusted */
    clear_tags(&st.cur[0]); clear_tags(&st.cur[1]);
    for (d = 0; d < 2U; ++d) { st.mc[d] = (uint16_t)mc[d]; st.mr[d] = (uint16_t)mr[d]; st.sc[d] = (uint16_t)sc[d]; st.vs[d] = (uint16_t)vs[d]; }
    return;
  }
  {
    const int entry = !st.in_stage || stage != st.stage || area != st.area;   /* a new area: the game's redraw */
    for (d = 0; d < 2U; ++d) {
      if (entry) {
        if ((redraw[d ^ 1U][stage / 2U] >> (area / 2U)) & 1U) full(&st.cur[d]);
        else keep_picture(&st.cur[d], s16(sc[d]), s16(vs[d]));
      }
      w_clear(&w_row); w_clear(&w_col);
      if (mc[d] != st.mc[d]) column_calls(&w_col, s16(st.mc[d]), s16(mc[d]), s16(st.vs[d]), s16(vs[d]));
      if (mr[d] != st.mr[d]) {
        const int dir = d == 1U ? 1 : a_row_dir(s16(st.mr[d]), s16(mr[d]));   /* the B driver always streams the row below */
        row_calls(&w_row, s16(st.mr[d]), s16(mr[d]), dir, -s16(st.sc[d]), -s16(sc[d]));
      }
      if (entry) {   /* around the area change: which area's layout a call read, and its order against the redraw, are not known */
        const int redrawn = (int)((redraw[d ^ 1U][stage / 2U] >> (area / 2U)) & 1U);
        w_entry(&w_row, -s16(sc[d]), s16(vs[d]), redrawn); w_entry(&w_col, -s16(sc[d]), s16(vs[d]), redrawn);
      }
      apply(&st.cur[d]);
    }
    if (entry) st.steady = 1U;
    else if (st.steady < 2U) ++st.steady;
  }
  for (d = 0; d < 2U; ++d) { st.mc[d] = (uint16_t)mc[d]; st.mr[d] = (uint16_t)mr[d]; st.sc[d] = (uint16_t)sc[d]; st.vs[d] = (uint16_t)vs[d]; }
  st.stage = (uint16_t)stage; st.area = (uint16_t)area; st.in_stage = 1U;
}

/* the frame's plane registers must hold one value for the whole picture (base addresses, plane size, scroll modes, display width) */
static int layout_steady(const SegaGenesisFrameView *v) {
  static const struct { uint8_t reg, mask; } used[] = {{2U, 0x38U}, {4U, 0x07U}, {11U, 0x07U}, {12U, 0x87U}, {13U, 0x3FU}, {16U, 0x33U}};
  const uint16_t *ref = v->lines[112].registers;
  uint32_t line, i;
  for (line = 0U; line < 224U; ++line)
    for (i = 0U; i < sizeof used / sizeof used[0]; ++i)
      if (((v->lines[line].registers[used[i].reg] ^ ref[used[i].reg]) & used[i].mask) != 0U) return 0;
  return 1;
}

typedef struct Check {
  const Tags *t[2];            /* the driver's tags at the two latest frame ends */
  int32_t hs[224], vs[224];    /* per line, the frame's scroll unwrapped to the driver's camera */
  int32_t grid_cells;          /* the layout's width in cells (0 = not bounded by a grid) */
} Check;

static int32_t unwrap(int32_t value, int32_t near) { return value + 1024 * fdiv(near - value + 512, 1024); }

/* does screen column x hold, on every line, the world cell the frame's scroll maps there, in both tag sets? */
static int column_current(const Check *c, int32_t x) {
  uint32_t line, k;
  for (line = 0U; line < 224U; ++line) {
    const int32_t wx = fdiv(x - c->hs[line], 8), wy = fdiv((int32_t)line + c->vs[line], 8);
    uint32_t i;
    if (wx < 0 || (c->grid_cells > 0 && wx >= c->grid_cells)) return 0;   /* left of the area's first column, or right of its grid */
    i = (uint32_t)fmod_(wy, 32) * 64U + (uint32_t)fmod_(wx, 64);
    for (k = 0; k < 2U; ++k)
      if (c->t[k]->x[i] != wx || c->t[k]->y[i] != wy) return 0;
  }
  return 1;
}

static int prepare_check(Check *c, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const uint8_t *ram, unsigned plane, uint32_t driver) {
  const int32_t near_h = s16(ru16(ram, scroll_h[driver])), near_v = s16(ru16(ram, scroll_v[driver]));
  uint32_t line;
  c->t[0] = &st.cur[driver]; c->t[1] = &st.prev[driver];
  c->grid_cells = (int32_t)(ru16(ram, GRID_W) & 0x7FU) * 32;
  for (line = 0U; line < 224U; ++line) {
    int32_t h = 0, w = 0;
    if (vdp->read_hscroll(v->vram, v->lines[line].registers, plane, line, &h) != 0 || vdp->read_vscroll(v->lines[line].vsram, v->lines[line].registers, plane, 0U, &w) != 0) return 0;
    c->hs[line] = unwrap(h, near_h);
    c->vs[line] = unwrap(w, near_v);
  }
  return 1;
}

static uint32_t nt_base(uint32_t cmd) { return ((cmd >> 16) & 0x3FFFU) | ((cmd & 3U) << 14); }

static int rom16(const SegaModHost *h, uint32_t a, int32_t *value) {
  uint32_t v = 0U;
  if (a < LIMITS || a + 2U > LIMITS_END || h->read(SEGA_GEN_SPACE_M68K_ROM, a, 2U, &v) != SEGA_MOD_OK) return 0;
  *value = s16(v);
  return 1;
}

/* the largest camera x of the area (minus its 0xFC22 limit) */
static int area_end(const SegaModHost *h, uint32_t stage, uint32_t area, int32_t *cam_max) {
  int32_t off = 0, limit = 0;
  const int32_t entry = (int32_t)(LIMITS + 2U * stage);
  if (!rom16(h, (uint32_t)entry, &off) || entry + off < 0 || !rom16(h, (uint32_t)(entry + off) + 8U * area, &limit)) return 0;
  *cam_max = -limit;
  return 1;
}

static void render(const SegaModHost *h) {
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  const SegaGenesisFrameView *v;
  const SegaGenesisVdpHelpers *vdp;
  const uint8_t *ram;
  static Check chk[2];
  uint32_t want, stage, area, plane, driver[2], d;
  int32_t side, lim, lmax, rmax, lo, hi, left, x, cam_max = 0;
  if (features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL || features->frame == NULL || features->vdp == NULL) return;
  render = features->render; v = features->frame; vdp = features->vdp; ram = v->work_ram;
  if (render->view_left == NULL || render->decline == NULL || render->scenery_generic_rows == NULL || render->scene == NULL) return;
  if (ram == NULL || v->vram == NULL || v->lines == NULL) return;
  want = v->requested & SEGA_GEN_COMPONENT_SCENERY;
  side = (int32_t)v->side;
  if (want == 0U || side <= 0) return;   /* Original or exact 4:3: nothing beside the picture */
  stage = ru16(ram, STAGE); area = ru16(ram, AREA);
  if (ru16(ram, MODE) != MODE_STAGE || !known(stage, area)) { (void)render->decline(want, SEGA_GEN_REASON_UNSUPPORTED_SCENE); return; }
  if (side > MAX_SIDE || v->height != 224U || v->line_count < 224U || st.in_stage != 1U || st.steady < 2U || st.stage != stage || st.area != area) {
    (void)render->decline(want, SEGA_GEN_REASON_BAD_STATE);   /* wider than declared, another picture height, or an area the two latest frame ends did not both describe */
    return;
  }
  stage /= 2U; area /= 2U;
  if (!layout_steady(v) || vdp->vscroll_is_per_column(v->lines[112].registers) != 0 || (v->lines[112].registers[16] & 0x33U) != 0x01U) {
    (void)render->decline(want, SEGA_GEN_REASON_BAD_SCROLL);   /* a raster change of the plane layout, per-column vertical scroll, or a plane that is not 64 x 32 cells */
    return;
  }
  for (plane = 0U; plane < 2U; ++plane) {   /* which driver streams into this VDP plane: the one whose name-table address it shows */
    const uint32_t base = plane == 0U ? ((uint32_t)(v->lines[112].registers[2] & 0x38U) << 10) : ((uint32_t)(v->lines[112].registers[4] & 0x07U) << 13);
    driver[plane] = 2U;
    for (d = 0; d < 2U; ++d)
      if (nt_base(ru32(ram, nt_cmd[d])) == base) driver[plane] = d;
    if (driver[plane] == 2U || (plane == 1U && driver[1] == driver[0]) || !prepare_check(&chk[plane], v, vdp, ram, plane, driver[plane])) {
      (void)render->decline(want, SEGA_GEN_REASON_BAD_STATE);
      return;
    }
  }
  for (plane = 0U; plane < 2U; ++plane)   /* the frame itself: every cell of the picture must be the world cell the tags predict, or the frame is a transition */
    for (x = 0; x < 320; x += x == 312 ? 7 : 8)
      if (!column_current(&chk[plane], x)) { (void)render->decline(want, SEGA_GEN_REASON_MISMATCH); return; }
  lim = 2 * side;
  for (lmax = 0; lmax < lim && lmax < SPRITE_LEFT; ++lmax) {   /* the band left of the picture that both planes hold */
    for (plane = 0U; plane < 2U; ++plane)
      if (!column_current(&chk[plane], -1 - lmax)) break;
    if (plane < 2U) break;
  }
  for (rmax = 0; rmax < lim && rmax < SPRITE_RIGHT; ++rmax) {
    for (plane = 0U; plane < 2U; ++plane)
      if (!column_current(&chk[plane], 320 + rmax)) break;
    if (plane < 2U) break;
  }
  {   /* never beyond the world the game shows at the area's largest camera x */
    const int32_t cam = -s16(ru16(ram, scroll_h[1]));
    if (!area_end(h, stage, area, &cam_max)) { (void)render->decline(want, SEGA_GEN_REASON_BAD_STATE); return; }
    if (rmax > cam_max - cam) rmax = cam_max - cam < 0 ? 0 : cam_max - cam;
  }
  lo = lim - rmax;
  hi = lmax;
  if (lo > hi) { (void)render->decline(want, SEGA_GEN_REASON_MISMATCH); return; }
  left = side < lo ? lo : (side > hi ? hi : side);
  { const char *n = scene_names[stage]; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
  (void)render->view_left((uint32_t)left, (uint32_t)side);
  for (d = 0; d < sizeof all_rows; ++d) all_rows[d] = 0xFFU;
  (void)render->scenery_generic_rows(0U, all_rows, 224U, sizeof all_rows);
  (void)render->scenery_generic_rows(1U, all_rows, 224U, sizeof all_rows);
}

static void reset(void);

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  reset();
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void reset(void) {
  uint32_t d;
  for (d = 0; d < 2U; ++d) { clear_tags(&st.cur[d]); clear_tags(&st.prev[d]); st.mc[d] = 0U; st.mr[d] = 0U; st.sc[d] = 0U; st.vs[d] = 0U; }
  st.stage = 0U; st.area = 0U; st.in_stage = 0U; st.steady = 0U;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) reset();
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) frame_end(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) render(host);
}

/* state.mod (schema 2): twelve header words, then the four tag tables (cur A, cur B, prev A, prev B; x then y), all big-endian */
static void put16(uint8_t **p, uint32_t v) { (*p)[0] = (uint8_t)(v >> 8); (*p)[1] = (uint8_t)v; *p += 2; }
static uint32_t get16(const uint8_t **p) { const uint32_t v = ((uint32_t)(*p)[0] << 8) | (*p)[1]; *p += 2; return v; }

static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  const Tags *t[4] = {&st.cur[0], &st.cur[1], &st.prev[0], &st.prev[1]};
  uint8_t *p = out;
  uint32_t k, i;
  (void)state;
  if (cap < STATE_BYTES) return 1;
  put16(&p, st.stage); put16(&p, st.area); put16(&p, st.mc[0]); put16(&p, st.mc[1]); put16(&p, st.mr[0]); put16(&p, st.mr[1]); put16(&p, st.in_stage); put16(&p, st.steady);
  put16(&p, st.sc[0]); put16(&p, st.sc[1]); put16(&p, st.vs[0]); put16(&p, st.vs[1]);
  for (k = 0; k < 4U; ++k) {
    for (i = 0; i < CELLS; ++i) put16(&p, (uint16_t)t[k]->x[i]);
    for (i = 0; i < CELLS; ++i) put16(&p, (uint16_t)t[k]->y[i]);
  }
  *len = STATE_BYTES;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  Tags *t[4] = {&st.cur[0], &st.cur[1], &st.prev[0], &st.prev[1]};
  const uint8_t *p = in;
  uint32_t head[12], k, i;
  (void)state;
  if (len != STATE_BYTES) return 1;
  for (k = 0; k < 12U; ++k) head[k] = get16(&p);
  if (head[6] > 2U || head[7] > 2U || (head[6] != 1U && head[7] != 0U) || (head[6] == 1U && head[7] == 0U) || (head[6] == 1U && !known(head[0], head[1]))) return 1;
  if (head[6] != 1U) {   /* out of a stage, or lost after a failed read: the provider itself never keeps a current tag then, so a state that has one is not its own */
    const uint8_t *q = in + 24U;
    for (i = 0; i < 2U * 2U * CELLS; ++i, q += 2) if (((uint32_t)q[0] << 8 | q[1]) != (uint16_t)NONE) return 1;
  }
  st.stage = (uint16_t)head[0]; st.area = (uint16_t)head[1]; st.mc[0] = (uint16_t)head[2]; st.mc[1] = (uint16_t)head[3]; st.mr[0] = (uint16_t)head[4]; st.mr[1] = (uint16_t)head[5];
  st.in_stage = (uint16_t)head[6]; st.steady = (uint16_t)head[7];
  st.sc[0] = (uint16_t)head[8]; st.sc[1] = (uint16_t)head[9]; st.vs[0] = (uint16_t)head[10]; st.vs[1] = (uint16_t)head[11];
  for (k = 0; k < 4U; ++k) {
    for (i = 0; i < CELLS; ++i) t[k]->x[i] = (int16_t)(uint16_t)get16(&p);
    for (i = 0; i < CELLS; ++i) t[k]->y[i] = (int16_t)(uint16_t)get16(&p);
  }
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 2U, SEGA_MOD_PLATFORM, "streets-of-rage-2-native-widescreen", 1U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
