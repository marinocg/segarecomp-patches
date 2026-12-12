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
 * A cell of the extension that cannot be derived unambiguously (a blank chunk whose block-0 art is not blank, a Word RAM word main did not own) declines the scenery of the frame
 * (BAD_STATE): the host then shows its generic extension. A declined frame is a refusal, never a fault.
 *
 * Placement: the picture is centred, except when the level ends closer to the picture than the margin (the camera near the first column or near the end of the 64th chunk): there is no
 * level to show beyond that end, so the picture is placed off centre (view_left, ADR 0315) and the same total of columns is shown with fewer on that side and more on the other. A
 * declined frame declares no placement and is shown centred. A native provider is trusted code compiled into the program; it is not sandboxed. Strict C11, SDK headers only.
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
#define LAYOUT_BG 0x40U            /* the background chunk ids: bytes 0x40..0x7F of each row */
#define WK_BGCAMS 0xF708U          /* three background cameras of 8 bytes: word x at +0, word y at +4 (the y of the first is the background's vertical scroll) */
#define BG_CAMERAS 3U
#define WORLD_W 16384                    /* 64 chunks of 256 px */
#define WORLD_H_MASK 0x7FFU              /* the layout wraps vertically every 8 chunks, as the game addresses it */

/* ---- main Word RAM (2M mode, main-owned for the whole stage; the manifest declares exactly these two ranges) */
#define WR_HEADER 0x0000U          /* the stage program's 20-byte program header */
#define WR_CHUNKS 0x10000U         /* 256 x 256 chunks: 0x200 bytes (16 x 16 block words) each; chunk id n (1..127) is chunk n - 1 */
#define WR_CHUNK_BYTES 0x200U
#define CHUNK_IDS 127U

/* ---- the VDP configuration of a running stage */
#define PLANE_A_BASE 0xC000U
#define PLANE_B_BASE 0xE000U
#define PLANE_W 64U
#define PLANE_H 32U
#define LINES 224U
#define WIDTH 320
#define CAMERA_SLACK 64            /* |displayed camera - work-RAM camera| bound: the camera moves at most 16 px per frame */
#define BG_SLACK 24                /* the same for a background camera (a line further away does not follow it) */
#define BG_SLOTS_MAX 8U
#define BG_ZONES ((1U << 0) | (1U << 4) | (1U << 5) | (1U << 6)) /* PPZ, WWZ, SSZ, MMZ: see build_background */

#define MAX_COLS 128U
#define MAX_ROWS 64U

#define REASON_UNSUPPORTED_SCENE SEGA_GEN_REASON_UNSUPPORTED_SCENE
#define REASON_BAD_STATE SEGA_GEN_REASON_BAD_STATE
#define REASON_BAD_SCROLL SEGA_GEN_REASON_BAD_SCROLL
#define REASON_MISMATCH SEGA_GEN_REASON_MISMATCH

/* The verified scope: every ordinary stage of the disc (7 zones x acts 1-2 x past / present / good future / bad future, and act 3 x good / bad future = 70 stage files). Per entry: zone
 * (0..6), act (0..2), period (0 past, 1 present, 2 future), good-future flag (futures only; ignored for past and present), the fingerprint of the foreground layout that stage file loads, and
 * the frame's scene token (<zone><act>-<period>; the leading three letters are the zone's declared scene). The fingerprints were computed from the user's own disc at development time
 * (FNV-1a 32 of the 8 x 64 foreground bytes the game's layout loader builds); a few stage files load the same foreground layout (then the period state and the identity check of the
 * picture tell them apart). No layout byte is stored here.
 * SCD_TEST_FP / SCD_TEST_ENTRY may be defined ONLY by the synthetic test: entry SCD_TEST_ENTRY then has the fingerprint of its fabricated layout. */
#ifdef SCD_TEST_FP
#define FP(i, v) ((i) == (SCD_TEST_ENTRY) ? (uint32_t)(SCD_TEST_FP) : (uint32_t)(v))
#else
#define FP(i, v) (v)
#endif
typedef struct ScopeEntry { uint8_t zone, act, period, good; uint32_t fingerprint; const char *token; } ScopeEntry;
static const ScopeEntry k_scope[] = {
    {0U, 0U, 0U, 0U, FP(0, 0x58A75BB5U), "ppz1-past"},
    {0U, 0U, 1U, 0U, FP(1, 0x0BA736C9U), "ppz1-present"},
    {0U, 0U, 2U, 1U, FP(2, 0x91E2A1AAU), "ppz1-good-future"},
    {0U, 0U, 2U, 0U, FP(3, 0x91E2A1AAU), "ppz1-bad-future"},
    {0U, 1U, 0U, 0U, FP(4, 0xAE99BF34U), "ppz2-past"},
    {0U, 1U, 1U, 0U, FP(5, 0xD0167412U), "ppz2-present"},
    {0U, 1U, 2U, 1U, FP(6, 0x8F3B2B55U), "ppz2-good-future"},
    {0U, 1U, 2U, 0U, FP(7, 0x8F3B2B55U), "ppz2-bad-future"},
    {0U, 2U, 2U, 1U, FP(8, 0xB6FA2F4EU), "ppz3-good-future"},
    {0U, 2U, 2U, 0U, FP(9, 0x53ED8D53U), "ppz3-bad-future"},
    {1U, 0U, 0U, 0U, FP(10, 0xDFBB4269U), "ccz1-past"},
    {1U, 0U, 1U, 0U, FP(11, 0x20880760U), "ccz1-present"},
    {1U, 0U, 2U, 1U, FP(12, 0xEBD40B15U), "ccz1-good-future"},
    {1U, 0U, 2U, 0U, FP(13, 0x7891651FU), "ccz1-bad-future"},
    {1U, 1U, 0U, 0U, FP(14, 0x8CE39976U), "ccz2-past"},
    {1U, 1U, 1U, 0U, FP(15, 0xA07D0149U), "ccz2-present"},
    {1U, 1U, 2U, 1U, FP(16, 0xEE508C01U), "ccz2-good-future"},
    {1U, 1U, 2U, 0U, FP(17, 0xA49574C1U), "ccz2-bad-future"},
    {1U, 2U, 2U, 1U, FP(18, 0x226C1A43U), "ccz3-good-future"},
    {1U, 2U, 2U, 0U, FP(19, 0x226C1A43U), "ccz3-bad-future"},
    {2U, 0U, 0U, 0U, FP(20, 0xCA15C7B8U), "ttz1-past"},
    {2U, 0U, 1U, 0U, FP(21, 0xCA15C7B8U), "ttz1-present"},
    {2U, 0U, 2U, 1U, FP(22, 0x5CCF222CU), "ttz1-good-future"},
    {2U, 0U, 2U, 0U, FP(23, 0xCA15C7B8U), "ttz1-bad-future"},
    {2U, 1U, 0U, 0U, FP(24, 0x8767FBCAU), "ttz2-past"},
    {2U, 1U, 1U, 0U, FP(25, 0x8767FBCAU), "ttz2-present"},
    {2U, 1U, 2U, 1U, FP(26, 0x8767FBCAU), "ttz2-good-future"},
    {2U, 1U, 2U, 0U, FP(27, 0x8767FBCAU), "ttz2-bad-future"},
    {2U, 2U, 2U, 1U, FP(28, 0xB74957D6U), "ttz3-good-future"},
    {2U, 2U, 2U, 0U, FP(29, 0xB74957D6U), "ttz3-bad-future"},
    {3U, 0U, 0U, 0U, FP(30, 0x1AEAB61BU), "qqz1-past"},
    {3U, 0U, 1U, 0U, FP(31, 0x0C9E0FB7U), "qqz1-present"},
    {3U, 0U, 2U, 1U, FP(32, 0x5FC1BD4CU), "qqz1-good-future"},
    {3U, 0U, 2U, 0U, FP(33, 0x5FC1BD4CU), "qqz1-bad-future"},
    {3U, 1U, 0U, 0U, FP(34, 0x91F8255BU), "qqz2-past"},
    {3U, 1U, 1U, 0U, FP(35, 0xB7CFB993U), "qqz2-present"},
    {3U, 1U, 2U, 1U, FP(36, 0x59C9F365U), "qqz2-good-future"},
    {3U, 1U, 2U, 0U, FP(37, 0x0448BCBAU), "qqz2-bad-future"},
    {3U, 2U, 2U, 1U, FP(38, 0xE0F55E3AU), "qqz3-good-future"},
    {3U, 2U, 2U, 0U, FP(39, 0x050216B5U), "qqz3-bad-future"},
    {4U, 0U, 0U, 0U, FP(40, 0x9D5A16D8U), "wwz1-past"},
    {4U, 0U, 1U, 0U, FP(41, 0xCCF5A67EU), "wwz1-present"},
    {4U, 0U, 2U, 1U, FP(42, 0x380F7357U), "wwz1-good-future"},
    {4U, 0U, 2U, 0U, FP(43, 0x6FC1DA43U), "wwz1-bad-future"},
    {4U, 1U, 0U, 0U, FP(44, 0xC3E9F778U), "wwz2-past"},
    {4U, 1U, 1U, 0U, FP(45, 0xC807605DU), "wwz2-present"},
    {4U, 1U, 2U, 1U, FP(46, 0xC1A8A91CU), "wwz2-good-future"},
    {4U, 1U, 2U, 0U, FP(47, 0xC1A8A91CU), "wwz2-bad-future"},
    {4U, 2U, 2U, 1U, FP(48, 0x08C84301U), "wwz3-good-future"},
    {4U, 2U, 2U, 0U, FP(49, 0x971290EFU), "wwz3-bad-future"},
    {5U, 0U, 0U, 0U, FP(50, 0x7FDE86BAU), "ssz1-past"},
    {5U, 0U, 1U, 0U, FP(51, 0x89B62CB5U), "ssz1-present"},
    {5U, 0U, 2U, 1U, FP(52, 0xB92090EFU), "ssz1-good-future"},
    {5U, 0U, 2U, 0U, FP(53, 0xF5EED123U), "ssz1-bad-future"},
    {5U, 1U, 0U, 0U, FP(54, 0x543A2137U), "ssz2-past"},
    {5U, 1U, 1U, 0U, FP(55, 0x396FCA9AU), "ssz2-present"},
    {5U, 1U, 2U, 1U, FP(56, 0x94CD7113U), "ssz2-good-future"},
    {5U, 1U, 2U, 0U, FP(57, 0x1FA5891FU), "ssz2-bad-future"},
    {5U, 2U, 2U, 1U, FP(58, 0x8D3A2684U), "ssz3-good-future"},
    {5U, 2U, 2U, 0U, FP(59, 0x12EFC51EU), "ssz3-bad-future"},
    {6U, 0U, 0U, 0U, FP(60, 0xDAF73157U), "mmz1-past"},
    {6U, 0U, 1U, 0U, FP(61, 0xAEE46989U), "mmz1-present"},
    {6U, 0U, 2U, 1U, FP(62, 0x641381AFU), "mmz1-good-future"},
    {6U, 0U, 2U, 0U, FP(63, 0x641381AFU), "mmz1-bad-future"},
    {6U, 1U, 0U, 0U, FP(64, 0x21523399U), "mmz2-past"},
    {6U, 1U, 1U, 0U, FP(65, 0xAA85B67FU), "mmz2-present"},
    {6U, 1U, 2U, 1U, FP(66, 0x860BE6C3U), "mmz2-good-future"},
    {6U, 1U, 2U, 0U, FP(67, 0x860BE6C3U), "mmz2-bad-future"},
    {6U, 2U, 2U, 1U, FP(68, 0x1317E78BU), "mmz3-good-future"},
    {6U, 2U, 2U, 0U, FP(69, 0x1317E78BU), "mmz3-bad-future"},
};
#define SCOPE_ENTRIES (sizeof k_scope / sizeof k_scope[0])

typedef struct Frame {
  const SegaModHost *host;
  const uint8_t *ram;
  int off[LINES];     /* world x of screen column 0, per line (the displayed foreground camera) */
  int hs[LINES];      /* the plane A horizontal scroll the VDP applies to the line, as the host reads it */
  int vs;             /* the plane A vertical scroll (full screen), as the host reads it */
  int camy;           /* the displayed foreground camera y (vs unwrapped near the work-RAM camera) */
  int blank_ok;       /* block 0 is four times one blank pattern: a blank chunk renders transparent whatever the game's flip */
  unsigned blank_word; /* that word without its flip bits (its priority and palette bits differ per stage) */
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

/* The name-table word of world cell (cx, cy) of one layout half (0 = foreground, LAYOUT_BG = background), exactly as the game's block drawing builds it: -1 when it cannot be derived (outside the level's 64 chunks, a Word RAM word main did
 * not own at the frame's end, a blank chunk whose block-0 art is not blank). A blank chunk (id 0) makes the game draw block 0 with the flip bits of the previous block it drew, so its
 * cells are answered only when block 0 is blank art (then every flip renders the same transparent cell). */
static int world_cell(const Frame *f, unsigned half, int cx, int cy, int *blank) {
  unsigned x, y, id, block_word, block, col, row, word;
  uint32_t v = 0U;
  *blank = 0;
  if (cx < 0 || cx >= WORLD_W / 8) return -1;
  x = (unsigned)cx * 8U;
  y = ((unsigned)cy * 8U) & WORLD_H_MASK;
  id = f->ram[WK_LAYOUT + half + (y >> 8) * 0x80U + (x >> 8)] & 0x7FU;
  if (id == 0U) {
    *blank = 1;
    return f->blank_ok ? (int)f->blank_word : -1;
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

static unsigned scope_check(const SegaModHost *host, const uint8_t *ram, const ScopeEntry **entry) {
  static const uint32_t header[5] = {0x00000000U, 0x00000000U, 0x00200100U, 0x0020010CU, 0x00200112U}; /* flags, origin, size: 0; entry, H-INT, V-INT in Word RAM */
  const unsigned period = ram[WK_TIME_ZONE] & 0x7FU;
  for (unsigned i = 0U; i < 5U; ++i) {
    uint32_t w = 0U;
    if (host->read(SEGA_SCD_SPACE_MAIN_WORD_RAM, WR_HEADER + i * 4U, 4U, &w) != SEGA_MOD_OK || w != header[i]) return REASON_UNSUPPORTED_SCENE;
  }
  if (ram[WK_GAME_MODE] != 0U || ram[WK_LEVEL_STARTED] != 1U || (ram[WK_TIME_ZONE] & 0x80U) != 0U) return REASON_BAD_STATE;
  if (u16(ram, WK_DEMO) != 0U) return REASON_UNSUPPORTED_SCENE;
  if (ram[WK_ZONE] > 6U || ram[WK_ACT] > 2U || period > 2U || ram[WK_GOOD_FUTURE] > 1U) return REASON_BAD_STATE;
  for (unsigned i = 0U; i < SCOPE_ENTRIES; ++i)
    if (k_scope[i].zone == ram[WK_ZONE] && k_scope[i].act == ram[WK_ACT] && k_scope[i].period == period && (period != 2U || k_scope[i].good == ram[WK_GOOD_FUTURE])) {
      *entry = &k_scope[i];
      return layout_fingerprint(ram) == k_scope[i].fingerprint ? 0U : REASON_BAD_STATE;
    }
  return REASON_BAD_STATE; /* a period an act does not have (act 3 is played in a future only): not a state of an ordinary stage */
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
      w = world_cell(f, 0U, wcx, wcy, &blank);
      if (w < 0) return REASON_MISMATCH;
      if (blank ? (vw & ~0x1800U) == (unsigned)w : (unsigned)w == vw) continue; /* a blank chunk: block 0 drawn with the game's stale flip bits */
      if (floor_div(wcx, 2) == col_left || floor_div(wcx, 2) == col_right || floor_div(wcy, 2) == row_top || floor_div(wcy, 2) == row_bottom) continue; /* a boundary block: drawn late */
      return REASON_MISMATCH;
    }
  }
  return 0U;
}

/* The columns shown left of the picture for this frame: `side` (centred) unless the level ends closer than that, then what the level has there, the rest of the 2 * side going to the
 * other end. -1 when the level cannot fill the view at all. The host applies one placement to all lines: the line nearest to each end bounds it. */
static int place_view(const Frame *f, int side) {
  int lo = f->off[0], hi = f->off[0], left = side, room_right;
  for (unsigned l = 1U; l < LINES; ++l) {
    if (f->off[l] < lo) lo = f->off[l];
    if (f->off[l] > hi) hi = f->off[l];
  }
  room_right = WORLD_W - (hi + WIDTH);
  if (lo < left) left = lo;
  else if (room_right < side) left = 2 * side - room_right;
  if (lo < 0 || room_right < 0 || left < 0 || left > 2 * side || left > lo || 2 * side - left > room_right) return -1;
  return left;
}

/* One window per side (left, right) over the world columns the host asks there, keyed by world column through the per-row origin delta. Returns 0 or a decline reason; `*served` is set
 * once the whole answer was accepted by the host. */
static unsigned build_windows(const Frame *f, const SegaGenesisRenderApi *api, const ScopeEntry *entry, unsigned left_px, unsigned right_px, int *served) {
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
        w = world_cell(f, 0U, c, rmin + r + wshift, &blank);
        if (w < 0) return REASON_BAD_STATE; /* a cell that cannot be derived unambiguously: no scenery this frame */
        g_words[s][idx] = (uint16_t)w;
        g_asked[s][idx] = 1U;
      }
    }
  }
  {
    uint32_t n = 0U;
    while (entry->token[n] != '\0') ++n;
    if (api->scene(entry->token, n) != SEGA_MOD_OK) return 0U;
  }
  for (unsigned s = 0U; s < 2U; ++s)
    if (c1[s] >= c0[s] && api->scenery_window(0U, c0[s], rmin, (uint32_t)(c1[s] - c0[s] + 1), (uint32_t)rows, g_words[s]) != SEGA_MOD_OK) return 0U;
  if (api->scenery_row_origin(0U, g_delta, LINES, LINES * 2U) != SEGA_MOD_OK) return 0U;
  *served = 1;
  return 0U;
}

/* ---- the background (plane B), per picture line. The game draws every 16-pixel background row either for one of its three background cameras (a line of it then scrolls with that camera) or
 * once, as a static 512-pixel band that loops when its lines scroll (clouds). Which lines are which, and the per-line scroll, differ per stage; nothing of that is assumed here, the frame proves it:
 *   static row:     all 64 cells of the line's plane row equal the layout's first 512 pixels: the band IS the plane, the host's own wrapped word is the game's (generic row);
 *   following line: its scroll is within BG_SLACK of exactly one background camera's x and every visible cell, except the picture's first and last 16-pixel block column (drawn late, as for the
 *                   foreground), equals the layout at that position, and so does the plane beside the picture, as far as it can (margin_cell_b): the cells beside the picture are the
 *                   layout's next ones (authored);
 *   anything else (not proven, outside the layout, a background blank chunk that is not derivable): generic row.
 * The frame cannot prove a cell the game has not drawn, and a stage can draw a background row from other data than the layout beside the picture (seen in Quartz Quadrant: the layout holds
 * a pillar the game never draws, where the plane a width away is blank too). Background lines are therefore authored only in the zones where that authoring was verified against the game's
 * own later frames (BG_ZONES); elsewhere plane B stays the host's generic extension.
 * Lines of one plane cell row can have different origins, but the host applies ONE cell delta per line to both sides: the words are therefore laid out in slots of `w` columns, every line's delta
 * moves it to the slot holding its world columns. The foreground answer never depends on this. */
static uint8_t g_generic[LINES / 8U];
static int16_t g_delta_b[LINES];
static uint16_t g_words_b[2][MAX_COLS * 32U];

static int same_cell(const SegaGenesisFrameView *v, int pcol, int prow, int w, int blank) {
  const unsigned vw = u16(v->vram, PLANE_B_BASE + ((((unsigned)prow & (PLANE_H - 1U)) * PLANE_W) + ((unsigned)pcol & (PLANE_W - 1U))) * 2U);
  return w >= 0 && (blank ? (vw & ~0x1800U) == (unsigned)w : (unsigned)w == vw);
}

/* The word of background cell (col, wcy) beside the picture, or -1 when it is not derivable or the plane contradicts the layout there: the picture and both extensions are narrower than the plane,
 * so its column holds either this very cell or the one a plane width away. Anything else is a picture the game did not draw from this layout (a backdrop it replaces column by column). */
static int margin_cell_b(const Frame *f, const SegaGenesisFrameView *v, int col, int prow, int wcy) {
  int blank, held = 0;
  const int w = world_cell(f, LAYOUT_BG, col, wcy, &blank);
  if (w < 0) return -1;
  held = same_cell(v, col, prow, w, blank);
  for (int d = -(int)PLANE_W; d <= (int)PLANE_W && !held; d += 2 * (int)PLANE_W) {
    const int o = world_cell(f, LAYOUT_BG, col + d, wcy, &blank);
    held = same_cell(v, col, prow, o, blank);
  }
  return held ? w : -1;
}

static void build_background(const Frame *f, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const SegaGenesisRenderApi *api, int left_px, int right_px) {
  /* the right side's first cell is k0 or k0 + 1 cells after the left side's; need_l / need_r: the cells a side can ask at any alignment; w: the cells per line that hold either side */
  const int k0 = (WIDTH + left_px) / 8, need_l = left_px != 0 ? (left_px + 6) / 8 + 1 : 0, need_r = right_px != 0 ? (WIDTH + left_px + right_px + 6) / 8 - k0 + 1 : 0;
  const int w = need_l > need_r ? need_l : need_r;
  int slot_col[32][BG_SLOTS_MAX];
  uint8_t slot_used[32], row_static[32];
  int vs = 0, rmin, rows, wshift, slots, authored = 0, last_row = 1 << 30, last_hs = 1 << 30;
  for (unsigned l = 0U; l < LINES; ++l) {
    int32_t va = 0;
    if ((v->lines[l].registers[4] & 0x07U) != (PLANE_B_BASE >> 13) || vdp->read_vscroll(v->lines[l].vsram, v->lines[l].registers, 1U, 0U, &va) != 0) return;
    if (l == 0U) vs = (int)va;
    else if ((int)va != vs) return;
  }
  wshift = unwrap(vs, (int)u16(f->ram, WK_BGCAMS + 4U), 1024) - vs; /* a multiple of 1024 */
  rmin = floor_div(vs, 8);
  rows = floor_div((int)LINES - 1 + vs, 8) - rmin + 1;
  if (rows < 1 || rows > 32 || w > k0) return;
  slots = k0 / w;
  if (slots > ((int)MAX_COLS - 1) / w) slots = ((int)MAX_COLS - 1) / w;
  if (slots > (int)BG_SLOTS_MAX) slots = (int)BG_SLOTS_MAX;
  for (unsigned i = 0U; i < sizeof g_generic; ++i) g_generic[i] = 0xFFU;
  for (unsigned s = 0U; s < 2U; ++s)
    for (unsigned i = 0U; i < MAX_COLS * 32U; ++i) g_words_b[s][i] = 0U;
  for (int r = 0; r < rows; ++r) {
    const int prow = rmin + r, wcy = prow + wshift / 8;
    slot_used[r] = 0U;
    row_static[r] = 1U;
    for (int c = 0; c < (int)PLANE_W && row_static[r] != 0U; ++c) {
      int blank, word = world_cell(f, LAYOUT_BG, c, wcy, &blank);
      row_static[r] = (uint8_t)same_cell(v, c, prow, word, blank);
    }
  }
  for (unsigned l = 0U; l < LINES; ++l) {
    const int prow = floor_div((int)l + vs, 8), r = prow - rmin, wcy = prow + wshift / 8;
    int32_t hb = 0;
    int off = -1, ambiguous = 0, c0, left, slot;
    g_delta_b[l] = 0;
    if (vdp->read_hscroll(v->vram, v->lines[l].registers, 1U, l, &hb) != 0) return;
    if (prow == last_row && (int)hb == last_hs) { /* the same cells as the previous line */
      g_delta_b[l] = g_delta_b[l - 1U];
      if ((g_generic[(l - 1U) >> 3] & (1U << ((l - 1U) & 7U))) == 0U) g_generic[l >> 3] = (uint8_t)(g_generic[l >> 3] & ~(1U << (l & 7U)));
      continue;
    }
    last_row = prow;
    last_hs = (int)hb;
    if (row_static[r] != 0U) continue;
    for (unsigned k = 0U; k < BG_CAMERAS; ++k) {
      const int cam = (int)u16(f->ram, WK_BGCAMS + 8U * k), o = unwrap(-(int)hb, cam, 1024);
      if (o - cam > BG_SLACK || cam - o > BG_SLACK || o < 0) continue;
      if (off >= 0 && off != o) ambiguous = 1;
      off = o;
    }
    if (off < 0 || ambiguous) continue;
    {
      int ok = 1;
      for (int c = floor_div(off, 8); c <= floor_div(off + WIDTH - 1, 8) && ok; ++c) {
        int blank, word;
        if (floor_div(c, 2) == floor_div(off, 16) || floor_div(c, 2) == floor_div(off + WIDTH - 1, 16)) continue;
        word = world_cell(f, LAYOUT_BG, c, wcy, &blank);
        ok = same_cell(v, c, prow, word, blank);
      }
      if (!ok) continue;
    }
    left = floor_div(off - left_px, 8); /* the world column of the line's first asked cell */
    for (slot = 0; slot < (int)slot_used[r] && slot_col[r][slot] != left; ++slot) {}
    if (slot == (int)slot_used[r]) {
      int ok = slot < slots;
      for (int i = 0; i < w && ok; ++i) { /* the left side's cells */
        const int a = margin_cell_b(f, v, left + i, prow, wcy);
        ok = a >= 0 || i >= need_l; /* every cell any line of this slot (any sub-cell scroll) can ask */
        g_words_b[0][(unsigned)(r * slots * w + slot * w + i)] = (uint16_t)(a >= 0 ? a : 0);
      }
      for (int i = 0; i < w && ok; ++i) {
        const int a = margin_cell_b(f, v, left + k0 + i, prow, wcy);
        ok = a >= 0 || i >= need_r;
        g_words_b[1][(unsigned)(r * (slots * w) + slot * w + i)] = (uint16_t)(a >= 0 ? a : 0);
      }
      if (!ok) continue;
      slot_col[r][slot] = left;
      ++slot_used[r];
    }
    c0 = floor_div(-left_px - (int)hb, 8); /* the plane column the host asks first */
    g_delta_b[l] = (int16_t)(slot * w - c0);
    g_generic[l >> 3] = (uint8_t)(g_generic[l >> 3] & ~(1U << (l & 7U)));
    authored = 1;
  }
  if (!authored) return; /* every line is the plane's own: the host's generic extension needs no provider */
  (void)api->scenery_window(1U, 0, rmin, (uint32_t)(slots * w), (uint32_t)rows, g_words_b[0]);
  (void)api->scenery_window(1U, k0, rmin, (uint32_t)(slots * w), (uint32_t)rows, g_words_b[1]);
  (void)api->scenery_row_origin(1U, g_delta_b, LINES, LINES * 2U);
  (void)api->scenery_generic_rows(1U, g_generic, LINES, (uint32_t)sizeof g_generic);
}

static void render(const SegaModHost *host, const SegaCdFeatures *feat) {
  const SegaGenesisRenderApi *api = feat->render;
  const SegaGenesisFrameView *v = feat->frame;
  const SegaGenesisVdpHelpers *vdp = feat->vdp;
  Frame *f = &g_f;
  const ScopeEntry *entry = NULL;
  unsigned reason;
  if ((v->requested & SEGA_GEN_COMPONENT_SCENERY) == 0U || v->side == 0U) return; /* nothing beside the picture is shown: nothing to answer */
  if (v->work_ram == NULL || v->vram == NULL || v->lines == NULL) {
    (void)api->decline(SEGA_GEN_COMPONENT_SCENERY, REASON_BAD_STATE);
    return;
  }
  f->host = host;
  f->ram = v->work_ram;
  reason = scope_check(host, f->ram, &entry);
  if (reason == 0U) reason = vdp_check(f, v, vdp);
  if (reason == 0U) {
    f->blank_word = u16(f->ram, WK_BLOCKS) & ~0x1800U;
    f->blank_ok = 1;
    for (unsigned i = 1U; i < 4U; ++i) f->blank_ok &= (u16(f->ram, WK_BLOCKS + 2U * i) & ~0x1800U) == f->blank_word;
    for (unsigned i = 0U; i < 32U && f->blank_ok; ++i) f->blank_ok = v->vram[(f->blank_word & 0x7FFU) * 32U + i] == 0U;
    reason = identity_check(f, v);
  }
  if (reason == 0U) {
    const int side = (int)v->side, left = place_view(f, side);
    int served = 0;
    reason = left < 0 ? REASON_BAD_STATE : build_windows(f, api, entry, (unsigned)left, (unsigned)(2 * side - left), &served);
    if (reason == 0U && served) {
      if (left != side && api->view_left((uint32_t)left, v->side) != SEGA_MOD_OK) return;
      if (((BG_ZONES >> entry->zone) & 1U) != 0U) build_background(f, v, vdp, api, left, 2 * side - left);
    }
  }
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
