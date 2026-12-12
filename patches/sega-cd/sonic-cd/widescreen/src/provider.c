/*
 * Sonic CD (USA) authored widescreen, presentation only: a native ABI 2 minor 7 provider for the Sega CD (segarecomp_mod_scd.h, product ADR 0358).
 * Disc identity (segarecomp.disc.v1) f616ea18f5d37aa24be84aeb48635f1fc1d6890f23347612ce0fab0bb2239b92.
 *
 * What it does. In the exact-frame `render` callback (capability frame.vdp: once per presented frame, against copies of that frame) it answers the plane A (foreground) cells of the
 * widescreen extension columns with the name-table words the game itself would have drawn there: level layout (main work RAM) -> 256 x 256 chunk (main Word RAM, the live copy the game
 * plays from, read through frame.word_ram) -> 16 x 16 block (main work RAM) -> four name-table words, with the game's own priority, palette and flip rules. Plane B is left to the
 * host's VDP-derived generic extension (ADR 0314). Nothing is written to the guest, nothing is remembered between frames, nothing is drawn by the provider itself.
 *
 * When it answers. Only when the frame provably shows a running stage of the verified scope, from the game's own state cross-checked against the frame's own VDP state:
 *   1. main Word RAM is the main processor's at the frame's end and starts with the stage-program header every ordinary stage program carries (else UNSUPPORTED_SCENE: title, special stage,
 *      D.A. Garden, cut scenes and any load in progress, where Word RAM belongs to the other processor or holds another program);
 *   2. the stage is running (game-mode byte 0, not initialising; level-started flag set; no time warp pending; not a demo) and zone / act / time period are a verified entry of k_scope
 *      (else BAD_STATE or UNSUPPORTED_SCENE);
 *   3. LOAD GENERATION: the foreground layout in work RAM has the fingerprint of the verified stage file of that entry (FNV-1a 32 of its 512 foreground bytes). A layout of another
 *      stage file, period or load does not match and the frame is declined (BAD_STATE); the fingerprint is a property of the user's own disc, no layout byte is stored here;
 *   4. the frame's VDP state is the stage's configuration on every line (H40, 224 lines, 64 x 32 planes, plane A at 0xC000, per-line horizontal and full-screen vertical scroll, no window,
 *      display on) (else BAD_SCROLL); the scroll the VDP applied is the game's camera within one frame of movement (the work-RAM camera is already the NEXT frame's) (else BAD_SCROLL);
 *   5. IDENTITY: every plane A cell of the visible picture, read from the frame's own name table, equals the reconstruction exactly, except the boundary 16-pixel block columns and
 *      rows of the picture, which the game can still be drawing while the frame is displayed (see identity_check). Layout, blocks and chunks are therefore the ones the game
 *      drew this very picture from; a snapshot that disagrees anywhere else (a stale load, a block the game replaced during the active display, a fade over another scene) is declined
 *      as MISMATCH.
 * A cell of the extension that cannot be derived unambiguously (left of the level's first column, beyond its 64 chunks, a blank chunk whose block-0 art is not blank) declines the scenery
 * of the frame (BAD_STATE): the host then shows its generic extension. A declined frame is a refusal, never a fault.
 *
 * Placement: the picture stays centred (no view_left): the host's default. A native provider is trusted code compiled into the program; it is not sandboxed. Strict C11, SDK headers only.
 */
#include <segarecomp_mod_scd.h>

/* ---- main work RAM (offsets into the 64 KiB copy; identical in every ordinary stage program of this disc) */
#define WK_BLOCKS 0x2000U          /* 16 x 16 blocks: 8 bytes each (four name-table words TL TR BL BR), at most 1024 */
#define WK_LEVEL_STARTED 0x1957U   /* byte: 1 once the stage has started */
#define WK_ZONE 0x1506U            /* byte: zone 0..6 */
#define WK_ACT 0x1507U             /* byte: act 0..2 */
#define WK_DEMO 0x1580U            /* word: non-zero while a demo plays */
#define WK_TIME_ZONE 0x152EU       /* byte: period 0 past, 1 present, 2 future; bit 7 = a time warp is pending */
#define WK_GOOD_FUTURE 0x156AU     /* byte: 1 good future */
#define WK_LAYOUT 0xA000U          /* 8 rows of 0x80 bytes: foreground chunk ids in bytes 0..0x3F of each row (bit 7 ignored, 0 = blank chunk) */
#define WK_GAME_MODE 0xF600U       /* byte: 0 = running stage, bit 7 = initialising */
#define WK_CAMX 0xF700U            /* word: foreground camera x of the NEXT frame at the frame's end */
#define WK_CAMY 0xF704U
#define LAYOUT_ROWS 8U
#define LAYOUT_FG_COLS 0x40U
#define WORLD_W 16384                    /* 64 chunks of 256 px */
#define WORLD_H_MASK 0x7FFU              /* the layout wraps vertically every 8 chunks, as the game addresses it */

/* ---- main Word RAM (2M mode, main-owned for the whole stage; the manifest declares exactly these two ranges) */
#define WR_HEADER 0x0000U          /* the stage program's 20-byte program header */
#define WR_CHUNKS 0x10000U         /* 256 x 256 chunks: 0x200 bytes (16 x 16 block words) each; chunk id n (1..127) is chunk n - 1 */
#define WR_CHUNK_BYTES 0x200U
#define CHUNK_IDS 127U

/* ---- the VDP configuration of a running stage */
#define PLANE_A_BASE 0xC000U
#define PLANE_W 64U
#define PLANE_H 32U
#define LINES 224U
#define WIDTH 320
#define CAMERA_SLACK 64            /* |displayed camera - work-RAM camera| bound: the camera moves at most 16 px per frame */

#define MAX_COLS 128U
#define MAX_ROWS 64U

#define REASON_UNSUPPORTED_SCENE SEGA_GEN_REASON_UNSUPPORTED_SCENE
#define REASON_BAD_STATE SEGA_GEN_REASON_BAD_STATE
#define REASON_BAD_SCROLL SEGA_GEN_REASON_BAD_SCROLL
#define REASON_MISMATCH SEGA_GEN_REASON_MISMATCH

/* The verified scope: zone, act, period, and the foreground-layout fingerprint of that stage file of this disc. Palmtree Panic act 1, Present only (SEG-148-T017).
 * SCD_FP_R11A can be overridden at compile time ONLY by the synthetic test (a fabricated layout has another fingerprint). */
#ifndef SCD_FP_R11A
#define SCD_FP_R11A 0x0BA736C9U
#endif
typedef struct ScopeEntry { uint8_t zone, act, period; uint32_t fingerprint; } ScopeEntry;
static const ScopeEntry k_scope[] = {{0U, 0U, 1U, SCD_FP_R11A}};

typedef struct Frame {
  const SegaModHost *host;
  const uint8_t *ram;
  int off[LINES];     /* world x of screen column 0, per line (the displayed foreground camera) */
  int hs[LINES];      /* the plane A horizontal scroll the VDP applies to the line, as the host reads it */
  int vs;             /* the plane A vertical scroll (full screen), as the host reads it */
  int camy;           /* the displayed foreground camera y (vs unwrapped near the work-RAM camera) */
  int blank_ok;       /* block 0 is blank art: a blank chunk renders transparent whatever the game's flip */
} Frame;

static Frame g_f;
static uint16_t g_words[2][MAX_COLS * MAX_ROWS];
static uint8_t g_asked[2][MAX_COLS * MAX_ROWS];
static int16_t g_delta[LINES];

static unsigned u16(const uint8_t *r, unsigned a) { return ((unsigned)r[a & 0xFFFFU] << 8) | r[(a + 1U) & 0xFFFFU]; }
static int floor_div(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int unwrap(int v, int ref, int period) {
  int d = (v - ref) % period;
  if (d < 0) d += period;
  if (d >= period / 2) d -= period;
  return ref + d;
}

static uint32_t layout_fingerprint(const uint8_t *ram) {
  uint32_t h = 0x811C9DC5U;
  for (unsigned row = 0U; row < LAYOUT_ROWS; ++row)
    for (unsigned c = 0U; c < LAYOUT_FG_COLS; ++c) {
      h ^= ram[WK_LAYOUT + row * 0x80U + c];
      h *= 0x01000193U;
    }
  return h;
}

/* The name-table word of foreground world cell (cx, cy), exactly as the game's block drawing builds it: -1 when it cannot be derived (outside the level's 64 chunks, a Word RAM word main did
 * not own at the frame's end, a blank chunk whose block-0 art is not blank). A blank chunk (id 0) makes the game draw block 0 with the flip bits of the previous block it drew, so its
 * cells are answered only when block 0 is blank art (then every flip renders the same transparent cell). */
static int world_cell(const Frame *f, int cx, int cy, int *blank) {
  unsigned x, y, id, block_word, block, col, row, word;
  uint32_t v = 0U;
  *blank = 0;
  if (cx < 0 || cx >= WORLD_W / 8) return -1;
  x = (unsigned)cx * 8U;
  y = ((unsigned)cy * 8U) & WORLD_H_MASK;
  id = f->ram[WK_LAYOUT + (y >> 8) * 0x80U + (x >> 8)] & 0x7FU;
  if (id == 0U) {
    *blank = 1;
    return f->blank_ok ? 0 : -1;
  }
  if (f->host->read(SEGA_SCD_SPACE_MAIN_WORD_RAM, WR_CHUNKS + (id - 1U) * WR_CHUNK_BYTES + ((y & 0xFFU) >> 4) * 32U + ((x & 0xFFU) >> 4) * 2U, 2U, &v) != SEGA_MOD_OK) return -1;
  block_word = (unsigned)v & 0xFFFFU;
  block = block_word & 0x3FFU;
  col = (x & 15U) >> 3;
  row = (y & 15U) >> 3;
  if ((block_word & 0x0800U) != 0U) col ^= 1U;
  if ((block_word & 0x1000U) != 0U) row ^= 1U;
  word = u16(f->ram, WK_BLOCKS + block * 8U + (row * 2U + col) * 2U);
  word ^= block_word & 0x1800U; /* the block's flips apply to every cell of it */
  return (int)word;
}

static unsigned scope_check(const SegaModHost *host, const uint8_t *ram) {
  static const uint32_t header[5] = {0x00000000U, 0x00000000U, 0x00200100U, 0x0020010CU, 0x00200112U}; /* flags, origin, size: 0; entry, H-INT, V-INT in Word RAM */
  const unsigned period = ram[WK_TIME_ZONE] & 0x7FU;
  for (unsigned i = 0U; i < 5U; ++i) {
    uint32_t w = 0U;
    if (host->read(SEGA_SCD_SPACE_MAIN_WORD_RAM, WR_HEADER + i * 4U, 4U, &w) != SEGA_MOD_OK || w != header[i]) return REASON_UNSUPPORTED_SCENE;
  }
  if (ram[WK_GAME_MODE] != 0U || ram[WK_LEVEL_STARTED] != 1U || (ram[WK_TIME_ZONE] & 0x80U) != 0U) return REASON_BAD_STATE;
  if (u16(ram, WK_DEMO) != 0U) return REASON_UNSUPPORTED_SCENE;
  if (ram[WK_ZONE] > 6U || ram[WK_ACT] > 2U || period > 2U || ram[WK_GOOD_FUTURE] > 1U) return REASON_BAD_STATE;
  for (unsigned i = 0U; i < sizeof k_scope / sizeof k_scope[0]; ++i)
    if (k_scope[i].zone == ram[WK_ZONE] && k_scope[i].act == ram[WK_ACT] && k_scope[i].period == period)
      return layout_fingerprint(ram) == k_scope[i].fingerprint ? 0U : REASON_BAD_STATE;
  return REASON_UNSUPPORTED_SCENE;
}

static unsigned vdp_check(Frame *f, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  const int camx = (int)u16(f->ram, WK_CAMX), camy = (int)u16(f->ram, WK_CAMY);
  if (v->width != (uint32_t)WIDTH || v->height != LINES || v->line_count < LINES) return REASON_BAD_SCROLL;
  for (unsigned l = 0U; l < LINES; ++l) {
    const uint16_t *r = v->lines[l].registers;
    int32_t ha = 0, va = 0;
    if ((r[1] & 0x40U) == 0U || (r[12] & 0x8FU) != 0x81U || (r[16] & 0x33U) != 0x01U || (r[11] & 3U) != 3U || vdp->vscroll_is_per_column(r) || ((unsigned)(r[2] & 0x38U) << 10) != PLANE_A_BASE ||
        r[17] != 0U || r[18] != 0U)
      return REASON_BAD_SCROLL;
    if (vdp->read_hscroll(v->vram, r, 0U, l, &ha) != 0 || vdp->read_vscroll(v->lines[l].vsram, r, 0U, 0U, &va) != 0) return REASON_BAD_SCROLL;
    if (l == 0U) f->vs = (int)va;
    else if ((int)va != f->vs) return REASON_BAD_SCROLL; /* full-screen vertical scroll changed within the frame */
    f->hs[l] = (int)ha;
    f->off[l] = unwrap(-(int)ha, camx, 1024);
    if (f->off[l] - camx > CAMERA_SLACK || camx - f->off[l] > CAMERA_SLACK) return REASON_BAD_SCROLL;
  }
  f->camy = unwrap(f->vs, camy, 1024);
  if (f->camy - camy > CAMERA_SLACK || camy - f->camy > CAMERA_SLACK) return REASON_BAD_SCROLL;
  return 0U;
}

/* Every visible plane A cell of the frame's own name table must equal the reconstruction, except the boundary block columns and rows of the picture (the 16-pixel block containing
 * screen column 0, the one containing column 319, and likewise lines 0 and 223). The game draws the block column/row a camera move exposes in its vertical-blank routine, which on this
 * machine can still be running when the active display starts (the product's VRAM journal records those writes during the frame), so the frame-start name table shown here can still
 * hold the plane's previous content there. Which edge was exposed depends on the PREVIOUS frame's camera, which a stateless provider does not have, so every boundary block is exempt;
 * every other visible cell must match exactly. */
static unsigned identity_check(const Frame *f, const SegaGenesisFrameView *v) {
  const int row_top = floor_div(f->camy, 16), row_bottom = floor_div(f->camy + (int)LINES - 1, 16);
  int last_row = 1 << 30, last_hs = 1 << 30;
  for (unsigned l = 0U; l < LINES; ++l) {
    const int prow = floor_div((int)l + f->vs, 8);
    const int col_left = floor_div(f->off[l], 16), col_right = floor_div(f->off[l] + WIDTH - 1, 16);
    if (prow == last_row && f->hs[l] == last_hs) continue; /* the same cells as the previous line */
    last_row = prow;
    last_hs = f->hs[l];
    for (int x = 0; x < WIDTH; ++x) {
      const int pcol = floor_div(x - f->hs[l], 8), wcx = floor_div(x + f->off[l], 8), wcy = floor_div((int)l + f->camy, 8);
      unsigned at, vw;
      int w, blank;
      if (x != 0 && floor_div(x - 1 - f->hs[l], 8) == pcol) continue; /* one check per cell */
      at = PLANE_A_BASE + ((((unsigned)prow & (PLANE_H - 1U)) * PLANE_W) + ((unsigned)pcol & (PLANE_W - 1U))) * 2U;
      vw = u16(v->vram, at);
      w = world_cell(f, wcx, wcy, &blank);
      if (w < 0) return REASON_MISMATCH;
      if (blank ? (vw & ~0x1800U) == 0U : (unsigned)w == vw) continue; /* a blank chunk: block 0 drawn with the game's stale flip bits */
      if (floor_div(wcx, 2) == col_left || floor_div(wcx, 2) == col_right || floor_div(wcy, 2) == row_top || floor_div(wcy, 2) == row_bottom) continue; /* a boundary block: drawn late */
      return REASON_MISMATCH;
    }
  }
  return 0U;
}

/* One window per side (left, right) over the world columns the host asks there, keyed by world column through the per-row origin delta. Returns 0 or a decline reason. */
static unsigned build_windows(const Frame *f, const SegaGenesisRenderApi *api, unsigned left_px, unsigned right_px) {
  const int rmin = floor_div(f->vs, 8), rmax = floor_div((int)LINES - 1 + f->vs, 8), rows = rmax - rmin + 1, wshift = (f->camy - f->vs) / 8;
  int c0[2] = {1 << 30, 1 << 30}, c1[2] = {-(1 << 30), -(1 << 30)};
  if (rows < 1 || rows > (int)MAX_ROWS) return REASON_BAD_SCROLL;
  for (unsigned l = 0U; l < LINES; ++l) {
    g_delta[l] = (int16_t)((f->hs[l] + f->off[l]) / 8); /* a multiple of 128 cells: the host's plane column + delta = the world column */
    for (unsigned s = 0U; s < 2U; ++s) {
      const int xa = s == 0U ? -(int)left_px : WIDTH, xb = s == 0U ? -1 : WIDTH - 1 + (int)right_px;
      if ((s == 0U ? left_px : right_px) == 0U) continue;
      if (floor_div(xa + f->off[l], 8) < c0[s]) c0[s] = floor_div(xa + f->off[l], 8);
      if (floor_div(xb + f->off[l], 8) > c1[s]) c1[s] = floor_div(xb + f->off[l], 8);
    }
  }
  for (unsigned s = 0U; s < 2U; ++s) {
    unsigned cols, i;
    if (c1[s] < c0[s]) continue;
    cols = (unsigned)(c1[s] - c0[s] + 1);
    if (cols > MAX_COLS || cols * (unsigned)rows > MAX_COLS * 32U) return REASON_BAD_SCROLL;
    for (i = 0U; i < cols * (unsigned)rows; ++i) { g_words[s][i] = 0U; g_asked[s][i] = 0U; }
    for (unsigned l = 0U; l < LINES; ++l) {
      const int xa = s == 0U ? -(int)left_px : WIDTH, xb = s == 0U ? -1 : WIDTH - 1 + (int)right_px;
      const int r = floor_div((int)l + f->vs, 8) - rmin;
      for (int c = floor_div(xa + f->off[l], 8); c <= floor_div(xb + f->off[l], 8); ++c) {
        const unsigned idx = (unsigned)r * cols + (unsigned)(c - c0[s]);
        int w, blank;
        if (g_asked[s][idx] != 0U) continue;
        w = world_cell(f, c, rmin + r + wshift, &blank);
        if (w < 0) return REASON_BAD_STATE; /* a cell that cannot be derived unambiguously: no scenery this frame */
        g_words[s][idx] = (uint16_t)w;
        g_asked[s][idx] = 1U;
      }
    }
  }
  if (api->scene("stage", 5U) != SEGA_MOD_OK) return 0U;
  for (unsigned s = 0U; s < 2U; ++s)
    if (c1[s] >= c0[s] && api->scenery_window(0U, c0[s], rmin, (uint32_t)(c1[s] - c0[s] + 1), (uint32_t)rows, g_words[s]) != SEGA_MOD_OK) return 0U;
  (void)api->scenery_row_origin(0U, g_delta, LINES, LINES * 2U);
  return 0U;
}

static void render(const SegaModHost *host, const SegaCdFeatures *feat) {
  const SegaGenesisRenderApi *api = feat->render;
  const SegaGenesisFrameView *v = feat->frame;
  const SegaGenesisVdpHelpers *vdp = feat->vdp;
  Frame *f = &g_f;
  unsigned reason;
  if ((v->requested & SEGA_GEN_COMPONENT_SCENERY) == 0U || v->side == 0U) return; /* nothing beside the picture is shown: nothing to answer */
  if (v->work_ram == NULL || v->vram == NULL || v->lines == NULL) {
    (void)api->decline(SEGA_GEN_COMPONENT_SCENERY, REASON_BAD_STATE);
    return;
  }
  f->host = host;
  f->ram = v->work_ram;
  reason = scope_check(host, f->ram);
  if (reason == 0U) reason = vdp_check(f, v, vdp);
  if (reason == 0U) {
    f->blank_ok = u16(f->ram, WK_BLOCKS) == 0U && u16(f->ram, WK_BLOCKS + 2U) == 0U && u16(f->ram, WK_BLOCKS + 4U) == 0U && u16(f->ram, WK_BLOCKS + 6U) == 0U;
    for (unsigned i = 0U; i < 32U && f->blank_ok; ++i) f->blank_ok = v->vram[i] == 0U; /* pattern 0 is blank art */
    reason = identity_check(f, v);
  }
  if (reason == 0U) reason = build_windows(f, api, v->side, v->side); /* centred: `side` columns each side */
  if (reason != 0U) (void)api->decline(SEGA_GEN_COMPONENT_SCENERY, reason);
}

static void phase(void *state, const SegaModHost *host) {
  const SegaCdFeatures *f = (const SegaCdFeatures *)host->platform_features;
  (void)state;
  if (host->phase != SEGA_MOD_PHASE_RENDER || f == NULL || f->size < sizeof(SegaCdFeatures) || f->render == NULL || f->frame == NULL || f->vdp == NULL) return;
  render(host, f);
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "sonic-cd.widescreen", 1U, NULL, phase, NULL, NULL, NULL,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = NULL;
  return &provider;
}
