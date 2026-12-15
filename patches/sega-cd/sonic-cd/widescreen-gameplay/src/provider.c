/*
 * Sonic CD (USA) authored widescreen, presentation only: a native ABI 2 minor 7 provider for the Sega CD (segarecomp_mod_scd.h, product ADR 0358).
 * Disc identity (segarecomp.disc.v1) f616ea18f5d37aa24be84aeb48635f1fc1d6890f23347612ce0fab0bb2239b92.
 *
 * What it does. In the exact-frame `render` callback (capability frame.vdp: once per presented frame, against copies of that frame) it answers the plane A (foreground) cells of the
 * widescreen extension columns with the name-table words the game itself would have drawn there: level layout (main work RAM) -> 256 x 256 chunk (main Word RAM, the live copy the game
 * plays from, read through frame.word_ram) -> 16 x 16 block (main work RAM) -> four name-table words, with the game's own priority, palette and flip rules; the plane B (background) cells
 * beside the picture the same way where the frame proves it, and otherwise APPROXIMATELY from the row's own on-screen cells, which it tells the host line by line (scenery_approximate, ADR 0362; see
 * build_background);
 * and it draws the game's HUD sprites at the left edge of the view and asks the host not to draw the originals (see hud_sprites / draw_hud; suppress_sprites, ADR 0360). Presentation only: it writes nothing of
 * the guest, and nothing is remembered between frames. Both need the frame-start picture (SEGA_GEN_FRAME_VRAM_FRAME_START) and a verified scene (1-3 below): the frame names that declared scene
 * whenever it submits either, so that the host can count it, and submits neither otherwise.
 *
 * When it answers the scenery. Only when the frame provably shows a running stage of the verified scope, from the game's own state cross-checked against the frame's own VDP state:
 *   1. main Word RAM is the main processor's at the frame's end and starts with the stage-program header every ordinary stage program carries (else UNSUPPORTED_SCENE: title, special stage,
 *      D.A. Garden, cut scenes and any load in progress, where Word RAM belongs to the other processor or holds another program);
 *   2. the stage is running (game-mode byte 0, not initialising; level-started flag set; no time warp pending; not a demo) and zone / act / time period are a verified entry of k_scope
 *      (else BAD_STATE or UNSUPPORTED_SCENE);
 *   3. LOAD GENERATION: the foreground layout in work RAM has the fingerprint of the verified stage file of that entry (FNV-1a 32 of its 512 foreground bytes). A layout of another
 *      stage file, period or load does not match and the frame is declined (BAD_STATE); the fingerprint is a property of the user's own disc, no layout byte is stored here;
 *   4. the frame's VDP state is the stage's configuration on every line (H40, 224 lines, 64 x 32 planes, plane A at 0xC000, per-line horizontal and full-screen vertical scroll, no window,
 *      display on) (else BAD_SCROLL); the scroll the VDP applied is the game's camera within one frame of movement (the work-RAM camera is already the NEXT frame's) (else BAD_SCROLL);
 *   5. IDENTITY: every plane A cell of the visible picture, read from the frame's own name table, equals the reconstruction exactly; only in the boundary 16-pixel block columns and
 *      rows of the picture, which the game can still be drawing while the frame is displayed, may a cell instead still hold what an undrawn cell holds (nothing, or the level's cell
 *      one plane period away; see identity_check). Layout, blocks and chunks are therefore the ones the game drew this very picture from; a snapshot that disagrees otherwise (a stale
 *      load, a block the game replaced during the active display, another scene) is declined as MISMATCH.
 * A cell of the extension that cannot be derived unambiguously (a blank chunk whose block-0 art is not blank, a Word RAM word main did not own) declines the scenery of the frame
 * (BAD_STATE). So does a plane B that is shown beside the picture and cannot be answered (another name table, a scroll with more variants than the windows hold, a window the host refused;
 * BAD_SCROLL): an authored foreground beside an unproven wrapped plane B would be credited as an authored row. A declined frame is a refusal, never a fault: nothing of its scenery is presented
 * or claimed as authored (neither plane), and the host presents it with its
 * generic extension under the user's side style (the default style replaces the sides with its own fill, so no never-written or left-over plane cell is shown).
 *
 * Placement (as the Genesis widescreen packages, SEG-152-T014): a pure function of the camera and the act's camera range, no state. The picture is at the left edge of the view at the level's first
 * camera position (the extension all on its right), centred in the middle and at the right edge at the last one, with slow ramps at both ends, so no column outside the level is ever shown. A
 * declined frame declares no placement and is shown centred. In the variant for the package that patches the game to draw objects in the margins (SCD_OBJECT_COLUMNS), the provider also draws, as
 * virtual sprites, the sprite pieces that lie beyond the sprite X field (which the patched game keeps off screen with their exact position; see draw_beyond). A native provider is trusted code
 * compiled into the program; it is not sandboxed. Strict C11, SDK headers only.
 */
#include <segarecomp_mod_scd.h>
#include <stddef.h>

/* The ONE difference between the two packages that ship this source. 0: the game is not patched (presentation-only package, ../widescreen). Above 0: the columns beside the picture, on one side,
 * within which the patched game draws objects (../widescreen-gameplay, whose copy of this file scripts/gen_sonic_cd_widescreen_gameplay.py writes from this one by changing this line only; do not edit
 * that copy): a view that needs more on one side is refused, and the pieces the patched game kept beyond the sprite X field are drawn (draw_beyond). */
#define SCD_OBJECT_COLUMNS 106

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
#define WK_CAM_RIGHT 0xF72AU       /* word: the camera's right limit (the act's last camera x; the left limit of every act starts at 0) */
#define RAMP_DEN 6                 /* placement: the ramp at each end of the level is over RAMP_DEN margins of camera travel (the Genesis packages' value) */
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
#define BG_ZONES ((1U << 0) | (1U << 4) | (1U << 5) | (1U << 6)) /* PPZ, WWZ, SSZ, MMZ: the layout beside the picture is verified there; see build_background */

#define MAX_COLS 128U
#define MAX_ROWS 64U

#define REASON_UNSUPPORTED_SCENE SEGA_GEN_REASON_UNSUPPORTED_SCENE
#define REASON_BAD_STATE SEGA_GEN_REASON_BAD_STATE
#define REASON_BAD_SCROLL SEGA_GEN_REASON_BAD_SCROLL
#define REASON_MISMATCH SEGA_GEN_REASON_MISMATCH

/* The verified scope: every ordinary stage of the disc (7 zones x acts 1-2 x past / present / good future / bad future, and act 3 x good / bad future = 70 stage files). Per entry: zone
 * (0..6), act (0..2), period (0 past, 1 present, 2 future), good-future flag (futures only; ignored for past and present), the fingerprint of the foreground layout that stage file loads, and
 * the entry's token (<zone><act>-<period>; the leading three letters are the zone's declared scene, and are what the frame names, see name_scene). The fingerprints were computed from the user's own disc at development time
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
/* The camera's last x per zone and act, as each stage file's own bounds table initialises the right limit (the four periods of an act agree). Boss arenas lower the limit for a while (act 3): the level
 * does not end there, so the larger of this and the live limit is the end the view is placed against. */
static const uint16_t k_camera_end[7][3] = {{10391U, 10391U, 3479U}, {11927U, 9879U, 1175U}, {7319U, 7319U, 3479U}, {10903U, 10903U, 3735U}, {8855U, 9111U, 3479U}, {11927U, 11927U, 16023U}, {7831U, 7831U, 3735U}};

typedef struct Frame {
  const SegaModHost *host;
  const uint8_t *ram;
  int off[LINES];     /* world x of screen column 0, per line (the displayed foreground camera) */
  int hs[LINES];      /* the plane A horizontal scroll the VDP applies to the line, as the host reads it */
  int vs;             /* the plane A vertical scroll (full screen), as the host reads it */
  int camy;           /* the displayed foreground camera y (vs unwrapped near the work-RAM camera) */
  int end;            /* the camera's last x in this act */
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

static int stage_program(const SegaModHost *host) {
  static const uint32_t header[5] = {0x00000000U, 0x00000000U, 0x00200100U, 0x0020010CU, 0x00200112U}; /* flags, origin, size: 0; entry, H-INT, V-INT in Word RAM */
  for (unsigned i = 0U; i < 5U; ++i) {
    uint32_t w = 0U;
    if (host->read(SEGA_SCD_SPACE_MAIN_WORD_RAM, WR_HEADER + i * 4U, 4U, &w) != SEGA_MOD_OK || w != header[i]) return 0;
  }
  return 1;
}

static unsigned scope_check(const SegaModHost *host, const uint8_t *ram, const ScopeEntry **entry) {
  const unsigned period = ram[WK_TIME_ZONE] & 0x7FU;
  if (!stage_program(host)) return REASON_UNSUPPORTED_SCENE;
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

static int word_fits(int w, int blank, unsigned vw) { return w >= 0 && (blank ? (vw & ~0x1800U) == (unsigned)w : (unsigned)w == vw); } /* a blank chunk: block 0 drawn with stale flip bits */

/* What an undrawn plane A cell can hold: nothing yet (word 0) or the level's cell one plane period away (64 cells across, 32 down), which is where the camera was before this cell was exposed. */
static int stale_cell(const Frame *f, unsigned vw, int wcx, int wcy) {
  if (vw == 0U) return 1;
  for (int dy = -(int)PLANE_H; dy <= (int)PLANE_H; dy += (int)PLANE_H)
    for (int dx = -(int)PLANE_W; dx <= (int)PLANE_W; dx += (int)PLANE_W) {
      int blank, w;
      if (dx == 0 && dy == 0) continue;
      w = world_cell(f, 0U, wcx + dx, wcy + dy, &blank);
      if (word_fits(w, blank, vw)) return 1;
    }
  return 0;
}

/* Every visible plane A cell of the frame's own name table must equal the reconstruction. The one exemption: in the boundary block columns and rows of the picture (the 16-pixel block containing
 * screen column 0, the one containing column 319, and likewise lines 0 and 223) a cell may still be UNDRAWN (stale_cell). The game draws the block column/row a camera move exposes in its
 * vertical-blank routine, which on this machine can still be running when the active display starts (the product's VRAM journal records those writes during the frame), so the frame-start name
 * table shown here can still hold the plane's previous content there. Which edge was exposed depends on the PREVIOUS frame's camera, which a stateless provider does not have, so any boundary
 * block may be late; any other content there (another stage's cells, a modified block) is a mismatch like everywhere else. */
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
      if (word_fits(w, blank, vw)) continue;
      if ((floor_div(wcx, 2) == col_left || floor_div(wcx, 2) == col_right || floor_div(wcy, 2) == row_top || floor_div(wcy, 2) == row_bottom) && stale_cell(f, vw, wcx, wcy)) continue; /* drawn late */
      return REASON_MISMATCH;
    }
  }
  return 0U;
}

/* Where the picture sits in the 2 * margin extension columns: `left` of them left of it. The placement of the Genesis widescreen packages (patches/genesis/sonic-1/native-widescreen-abi2): aligned left
 * at the first camera position (0), centred in the middle, aligned right at the last (`range`), ramping over RAMP_DEN margins of camera travel at each end (slope at most 1/RAMP_DEN, so the background
 * layers drift slowly against the foreground) and constant elsewhere; a range narrower than 2 * margin keeps the picture at the left until the camera is `margin` in. A pure function: no state. */
static int placement(int cam, int range, int margin) {
  int zone, lo, hi;
  if (cam < 0) cam = 0;
  if (range < 2 * margin) return cam < margin ? cam : margin;
  if (cam > range) cam = range;
  zone = range / 2 < RAMP_DEN * margin ? range / 2 : RAMP_DEN * margin;
  lo = cam < zone ? cam : zone;
  hi = range - cam < zone ? range - cam : zone;
  return margin * lo / zone + margin - margin * hi / zone;
}

/* The columns shown left of the picture for this frame, from the displayed camera (the leftmost line: the host applies one placement to all lines) and the act's camera end. The view never passes
 * column 0 or the last column the camera can show; -1 when the level cannot fill the view. A camera already beyond the end shows nothing right of the picture. In the gameplay variant a view that
 * needs more columns on one side than the patched game draws objects in is refused. */
static int place_view(const Frame *f, int side) {
  int lo = f->off[0], hi = f->off[0], left, room;
  for (unsigned l = 1U; l < LINES; ++l) {
    if (f->off[l] < lo) lo = f->off[l];
    if (f->off[l] > hi) hi = f->off[l];
  }
  room = f->end > hi ? f->end - hi : 0; /* columns of level right of the picture on every line */
  left = placement(lo, f->end, side);
  if (2 * side - left > room) left = 2 * side - room;
  if (left > lo) left = lo;
  if (lo < 0 || left < 0 || left > 2 * side || 2 * side - left > room) return -1;
#if SCD_OBJECT_COLUMNS > 0
  if (2 * side > SCD_OBJECT_COLUMNS) return -1;
#endif
  return left;
}

/* One window per side (left, right) over the world columns the host asks there, keyed by world column through the per-row origin delta. Returns 0 or a decline reason; `*served` is set
 * once the whole answer was accepted by the host. */
static unsigned build_windows(const Frame *f, const SegaGenesisRenderApi *api, unsigned left_px, unsigned right_px, int *served) {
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
  for (unsigned s = 0U; s < 2U; ++s)
    if (c1[s] >= c0[s] && api->scenery_window(0U, c0[s], rmin, (uint32_t)(c1[s] - c0[s] + 1), (uint32_t)rows, g_words[s]) != SEGA_MOD_OK) return 0U;
  if (api->scenery_row_origin(0U, g_delta, LINES, LINES * 2U) != SEGA_MOD_OK) return 0U;
  *served = 1;
  return 0U;
}

/* ---- the background (plane B), per picture line. THE RULE: no line shows, beside the picture, a plane cell the frame cannot prove the game drew for that place, without saying so. The game keeps only the
 * screen and a little more of plane B drawn (every 16-pixel background row either for one of its three background cameras, or once as a static 512-pixel band that loops); the rest of the 64-cell plane
 * row is never written yet (stage start) or left over from where the camera was before. Per line, in this order:
 *   static row:    all 64 cells of the line's plane row equal the layout's first 512 pixels: the band IS the plane, the host's own wrapped word is the game's (generic row);
 *   authored:      the line's scroll is within BG_SLACK of one background camera's x, every visible cell (but the picture's first and last 16-pixel block column, drawn late as for the
 *                  foreground) equals the layout there, and every cell beside the picture is accepted by margin_cell_b: the layout's next cells;
 *   APPROXIMATE:   every other line: the cells beside the picture are filled ONLY from cells of the same plane row that are on screen: repeated with the row's own horizontal period when the
 *                  visible cells show one, else mirrored about the picture's edge cell (a mirrored cell has its horizontal flip toggled, so the picture continues seamlessly). This is NOT the
 *                  level's content: those lines, and only those, are marked approximate for plane B (scenery_approximate, ADR 0362), so the host presents them and never counts them as authored,
 *                  while the line's exact foreground keeps its credit. A host whose table has no such entry (built before ADR 0362) cannot be told: there the frame's scene name gets "-approx" (name_scene).
 * A stage can draw a background row from other data than the layout beside the picture (seen in Quartz Quadrant: the layout holds a pillar the game never draws), so the layout is taken for a
 * cell the plane does not currently hold only in the zones where that was verified against the game's own later frames (BG_ZONES). The foreground answer never depends on this.
 * Lines of one plane cell row can have different origins, but the host applies ONE cell delta per line to both sides: each distinct answer of a cell row gets its own placement in a 256-column
 * space (two 128-column windows) and the line's delta moves it there; lines with identical words share one. A cell row is shown by at most 8 lines, and the space holds at least 8 placements,
 * so no line ever takes another's words; if it could not be placed the frame is refused. */
#define BG_ROWS_MAX 32U
#define BG_COLS 256           /* two windows of 128 columns */
#define BG_PLACES 8U          /* lines of one 8-pixel cell row */
#define BG_PERIOD_MIN_PAIRS 8 /* equal visible pairs needed before the row's content is taken to repeat */
#define BG_NEED_MAX 64
static uint8_t g_generic[LINES / 8U];
static uint8_t g_approx[LINES / 8U]; /* the lines filled from their own row */
static int16_t g_delta_b[LINES];
static uint16_t g_words_b[2][128U * BG_ROWS_MAX];

static unsigned plane_b_word(const SegaGenesisFrameView *v, int pcol, int prow) {
  return u16(v->vram, PLANE_B_BASE + ((((unsigned)prow & (PLANE_H - 1U)) * PLANE_W) + ((unsigned)pcol & (PLANE_W - 1U))) * 2U);
}

static int same_cell(const SegaGenesisFrameView *v, int pcol, int prow, int w, int blank) {
  const unsigned vw = plane_b_word(v, pcol, prow);
  return w >= 0 && (blank ? (vw & ~0x1800U) == (unsigned)w : (unsigned)w == vw);
}

static int tile_drawn(const SegaGenesisFrameView *v, unsigned word) {
  for (unsigned i = 0U; i < 32U; ++i)
    if (v->vram[((word & 0x7FFU) * 32U + i) & 0xFFFFU] != 0U) return 1;
  return 0;
}

/* The word of background cell (col, wcy) beside the picture, or -1 when the frame does not support it: the layout cell when the plane column holds it (current), or, in a verified zone, when the
 * visible part of the row shows drawn art and is the layout's (`evidence`: the game draws this row from the layout at this camera, whatever the ring still holds beside the picture: never written
 * or left over from anywhere), or when the plane column holds the layout cell a plane width away. */
static int margin_cell_b(const Frame *f, const SegaGenesisFrameView *v, int col, int prow, int wcy, int verified_zone, int evidence) {
  int blank, held = 0;
  int w;
  if (col < 0) return -1; /* left of the background's start (it scrolls slower than the foreground): there is no level there */
  w = world_cell(f, LAYOUT_BG, col, wcy, &blank);
  if (w < 0) return -1;
  if (same_cell(v, col, prow, w, blank)) return w;
  if (!verified_zone) return -1;
  if (evidence) return w;
  for (int d = -(int)PLANE_W; d <= (int)PLANE_W && !held; d += 2 * (int)PLANE_W) {
    const int o = world_cell(f, LAYOUT_BG, col + d, wcy, &blank);
    held = same_cell(v, col, prow, o, blank);
  }
  return held ? w : -1;
}

/* The horizontal period (in cells) of the on-screen part [cl, cr] of a plane row, 0 when it shows none. */
static int row_period(const SegaGenesisFrameView *v, int prow, int cl, int cr) {
  for (int p = 1; p <= cr - cl + 1 - BG_PERIOD_MIN_PAIRS; ++p) {
    int c = cl;
    while (c + p <= cr && plane_b_word(v, c, prow) == plane_b_word(v, c + p, prow)) ++c;
    if (c + p > cr) return p;
  }
  return 0;
}

/* The word of plane column c of a line that is filled from its own row. [cl, cr] are the cells the line shows, [fl, fr] those it shows in full. A shown cell is itself (a never-written part cell at an
 * edge aside: it lies left of the background's start); any other is a copy of a fully shown cell, repeated with the row's period or mirrored, without priority: a guessed cell must
 * never cover the foreground or a sprite. */
static unsigned fill_cell(const SegaGenesisFrameView *v, int c, int prow, int cl, int cr, int fl, int fr, int period) {
  if (c >= cl && c <= cr && ((c >= fl && c <= fr) || plane_b_word(v, c, prow) != 0U)) return plane_b_word(v, c, prow);
  if (period != 0) {
    if (c > fr) c -= ((c - fr + period - 1) / period) * period;
    else if (c < fl) c += ((fl - c + period - 1) / period) * period;
    return plane_b_word(v, c, prow) & 0x7FFFU;
  }
  c = c > fr ? 2 * fr + 1 - c : 2 * fl - 1 - c;
  if (c < fl) c = fl;
  if (c > fr) c = fr;
  return (plane_b_word(v, c, prow) ^ 0x0800U) & 0x7FFFU;
}

/* Places the `n_l` left and `n_r` right words of a line in cell row `r`: an existing placement with the same words, else the first free one. Returns its first column, -1 when none is free. */
static int place_b(uint8_t *used, int *places, unsigned *count, unsigned r, int k0, const uint16_t *lw, int n_l, const uint16_t *rw, int n_r) {
#define BG_AT(c) g_words_b[(c) >> 7][r * 128U + ((unsigned)(c) & 127U)]
  for (unsigned p = 0U; p < *count; ++p) {
    const int b = places[p];
    int same = 1;
    for (int i = 0; i < n_l && same; ++i) same = BG_AT(b + i) == lw[i];
    for (int i = 0; i < n_r && same; ++i) same = BG_AT(b + k0 + i) == rw[i];
    if (same) return b;
  }
  if (*count >= BG_PLACES) return -1;
  for (int b = 0; b + (n_r != 0 ? k0 + n_r : n_l) <= BG_COLS; ++b) {
    int free_ = 1;
    for (int i = 0; i < n_l && free_; ++i) free_ = used[b + i] == 0U;
    for (int i = 0; i < n_r && free_; ++i) free_ = used[b + k0 + i] == 0U;
    if (!free_) continue;
    for (int i = 0; i < n_l; ++i) { used[b + i] = 1U; BG_AT(b + i) = lw[i]; }
    for (int i = 0; i < n_r; ++i) { used[b + k0 + i] = 1U; BG_AT(b + k0 + i) = rw[i]; }
    places[(*count)++] = b;
    return b;
  }
  return -1;
#undef BG_AT
}

#define BG_NONE 0     /* nothing submitted: every line is a proven static band, so the host's own wrapped plane B is the game's */
#define BG_ANSWERED 1
#define BG_UNMARKED 2 /* answered, with at least one line filled from its own row that the host could not be told about (the scene token says so) */
#define BG_REFUSED 3  /* plane B is shown beside the picture and cannot be answered: the frame's scenery is declined, or the host would credit its foreground beside an unproven plane */

#define API_HAS(api, member) ((api)->size >= offsetof(SegaGenesisRenderApi, member) + sizeof (api)->member)

static int build_background(const Frame *f, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const SegaGenesisRenderApi *api, int verified_zone, int left_px, int right_px) {
  /* the right side's first cell is k0 or k0 + 1 cells after the left side's; need_l / need_r: the cells a side can ask at any alignment */
  const int k0 = (WIDTH + left_px) / 8, need_l = left_px != 0 ? (left_px + 6) / 8 + 1 : 0, need_r = right_px != 0 ? (WIDTH + left_px + right_px + 6) / 8 - k0 + 1 : 0;
  static uint8_t used[BG_ROWS_MAX][BG_COLS];
  static int places[BG_ROWS_MAX][BG_PLACES];
  static int vsl[LINES];
  unsigned count[BG_ROWS_MAX];
  uint8_t row_static[BG_ROWS_MAX];
  int rmin = 1 << 30, rmax = -(1 << 30), rows, answered = BG_NONE, approximate = 0, last_row = 1 << 30, last_hs = 1 << 30, high[2] = {0, 0};
  const int camyb = (int)u16(f->ram, WK_BGCAMS + 4U);
  if (need_l == 0 && need_r == 0) return BG_NONE;
  if (need_l > BG_NEED_MAX || need_r > BG_NEED_MAX) return BG_REFUSED;
  for (unsigned l = 0U; l < LINES; ++l) {
    int32_t va = 0;
    int prow;
    if ((v->lines[l].registers[4] & 0x07U) != (PLANE_B_BASE >> 13) || vdp->read_vscroll(v->lines[l].vsram, v->lines[l].registers, 1U, 0U, &va) != 0) return BG_REFUSED;
    vsl[l] = (int)va;
    prow = floor_div((int)l + vsl[l], 8);
    if (prow < rmin) rmin = prow;
    if (prow > rmax) rmax = prow;
  }
  rows = rmax - rmin + 1;
  if (rows < 1 || rows > (int)BG_ROWS_MAX) return BG_REFUSED;
  for (unsigned i = 0U; i < sizeof g_generic; ++i) { g_generic[i] = 0xFFU; g_approx[i] = 0U; }
  for (unsigned s = 0U; s < 2U; ++s)
    for (unsigned i = 0U; i < 128U * BG_ROWS_MAX; ++i) g_words_b[s][i] = 0U;
  for (unsigned i = 0U; i < BG_ROWS_MAX; ++i) {
    count[i] = 0U;
    row_static[i] = 2U; /* not examined */
    for (int c = 0; c < BG_COLS; ++c) used[i][c] = 0U;
  }
  for (unsigned l = 0U; l < LINES; ++l) {
    const int prow = floor_div((int)l + vsl[l], 8), r = prow - rmin;
    const int wcy = prow + (unwrap(vsl[l], camyb, 1024) - vsl[l]) / 8; /* the difference is a multiple of 1024 */
    int32_t hb = 0;
    int off = -1, ambiguous = 0, evidence = 0, proven = 0, c0, left = 0, base;
    uint16_t lw[BG_NEED_MAX], rw[BG_NEED_MAX];
    g_delta_b[l] = 0;
    if (vdp->read_hscroll(v->vram, v->lines[l].registers, 1U, l, &hb) != 0) return BG_REFUSED;
    if (prow == last_row && (int)hb == last_hs) { /* the same cells as the previous line */
      g_delta_b[l] = g_delta_b[l - 1U];
      if ((g_generic[(l - 1U) >> 3] & (1U << ((l - 1U) & 7U))) == 0U) g_generic[l >> 3] = (uint8_t)(g_generic[l >> 3] & ~(1U << (l & 7U)));
      if ((g_approx[(l - 1U) >> 3] & (1U << ((l - 1U) & 7U))) != 0U) g_approx[l >> 3] = (uint8_t)(g_approx[l >> 3] | (1U << (l & 7U)));
      continue;
    }
    last_row = prow;
    last_hs = (int)hb;
    if (row_static[r] == 2U) {
      row_static[r] = 1U;
      for (int c = 0; c < (int)PLANE_W && row_static[r] != 0U; ++c) {
        int blank, word = world_cell(f, LAYOUT_BG, c, wcy, &blank);
        row_static[r] = (uint8_t)same_cell(v, c, prow, word, blank);
      }
    }
    if (row_static[r] != 0U) continue;
    for (unsigned k = 0U; k < BG_CAMERAS; ++k) {
      const int cam = (int)u16(f->ram, WK_BGCAMS + 8U * k), o = unwrap(-(int)hb, cam, 1024);
      if (o - cam > BG_SLACK || cam - o > BG_SLACK || o < 0) continue;
      if (off >= 0 && off != o) ambiguous = 1;
      off = o;
    }
    if (off >= 0 && !ambiguous) {
      proven = 1;
      for (int c = floor_div(off, 8); c <= floor_div(off + WIDTH - 1, 8) && proven; ++c) {
        int blank, word;
        if (floor_div(c, 2) == floor_div(off, 16) || floor_div(c, 2) == floor_div(off + WIDTH - 1, 16)) continue;
        word = world_cell(f, LAYOUT_BG, c, wcy, &blank);
        proven = same_cell(v, c, prow, word, blank);
        if (proven && !evidence) evidence = tile_drawn(v, (unsigned)word);
      }
    }
    c0 = floor_div(-left_px - (int)hb, 8); /* the plane column the host asks first */
    if (proven) {
      left = floor_div(off - left_px, 8); /* the world column of the line's first asked cell */
      for (int i = 0; i < need_l && proven; ++i) { /* every cell any sub-cell scroll can ask */
        const int word = margin_cell_b(f, v, left + i, prow, wcy, verified_zone, evidence);
        proven = word >= 0;
        lw[i] = (uint16_t)word;
      }
      for (int i = 0; i < need_r && proven; ++i) {
        const int word = margin_cell_b(f, v, left + k0 + i, prow, wcy, verified_zone, evidence);
        proven = word >= 0;
        rw[i] = (uint16_t)word;
      }
    }
    if (!proven) {
      const int cl = floor_div(-(int)hb, 8), cr = floor_div(WIDTH - 1 - (int)hb, 8);
      const int fl = floor_div(7 - (int)hb, 8), fr = floor_div(WIDTH - (int)hb, 8) - 1; /* shown in full */
      const int period = row_period(v, prow, fl, fr);
      for (int i = 0; i < need_l; ++i) lw[i] = (uint16_t)fill_cell(v, c0 + i, prow, cl, cr, fl, fr, period);
      for (int i = 0; i < need_r; ++i) rw[i] = (uint16_t)fill_cell(v, c0 + k0 + i, prow, cl, cr, fl, fr, period);
      g_approx[l >> 3] = (uint8_t)(g_approx[l >> 3] | (1U << (l & 7U)));
      approximate = 1;
    }
    base = place_b(used[r], places[r], &count[r], (unsigned)r, k0, lw, need_l, rw, need_r);
    if (base < 0) return BG_REFUSED; /* no room: the frame is refused, never another line's words */
    if (base + need_l > 128 || (need_r != 0 && base + k0 > 127)) high[1] = 1;
    if (base < 128 || (need_r != 0 && base + k0 < 128)) high[0] = 1;
    g_delta_b[l] = (int16_t)(base - c0);
    g_generic[l >> 3] = (uint8_t)(g_generic[l >> 3] & ~(1U << (l & 7U)));
    answered = BG_ANSWERED;
  }
  if (answered == BG_NONE) return BG_NONE; /* every line is a proven static band: the host's generic extension needs no provider */
  for (unsigned s = 0U; s < 2U; ++s)
    if (high[s] != 0 && api->scenery_window(1U, (int32_t)(128U * s), rmin, 128U, (uint32_t)rows, g_words_b[s]) != SEGA_MOD_OK) return BG_REFUSED;
  (void)api->scenery_row_origin(1U, g_delta_b, LINES, LINES * 2U);
  (void)api->scenery_generic_rows(1U, g_generic, LINES, (uint32_t)sizeof g_generic);
  if (approximate != 0 && (!API_HAS(api, scenery_approximate) || api->scenery_approximate(1U, g_approx, LINES, (uint32_t)sizeof g_approx) != SEGA_MOD_OK)) return BG_UNMARKED;
  return BG_ANSWERED;
}

/* ---- the HUD (sprites). Presentation only: the provider draws the game's own HUD sprites again at the LEFT EDGE OF THE VIEW (at their original columns measured 8 px from it; at their original place when
 * there is no widescreen view), from the frame's own sprite table, tiles and per-line palettes, and asks the host not to draw those table entries in the presented picture (suppress_sprites, ADR 0360). The
 * guest is untouched: the game builds, animates, blinks and links its HUD as always. The host applies the suppression only while it shows the whole replacement, otherwise the game's own HUD is shown.
 * A HUD sprite is a high-priority sprite of the stage programs' HUD art (VRAM tiles HUD_TILE_FIRST .. HUD_TILE_END - 1) lying wholly inside one of the two HUD areas: columns 16..127 and lines 8..55
 * (score, time, rings, the time-travel Past / Future sign) or lines 192..223 (lives). Title cards, the score tally, pause and game over are other objects and are not part of it. The HUD does not depend on
 * the scenery: a frame of a verified scene (scope_check) whose scenery is declined, and a view the host rejects, still show it (no view_bound). It is replaced only when every HUD sprite of the frame was
 * shown whole and in front by the console (hud_sprites); otherwise the game's own HUD stays. */
#define HUD_TILE_FIRST 0x568U
#define HUD_TILE_END 0x5E8U
#define HUD_PAD 8U   /* the overlay's left edge is picture column 8: at the view's left edge the HUD (column 16) sits 8 px in, as the Genesis packages place it */
#define HUD_W 120U   /* picture columns 8..127: every HUD sprite */
#define HUD_H 224U
#define SAT_MAX 80U
#define HUD_COL_FIRST 16  /* the HUD areas of the picture: columns, the upper lines and the lower lines */
#define HUD_COL_END 128
#define HUD_TOP_FIRST 8
#define HUD_TOP_END 56
#define HUD_BOTTOM_FIRST 192
static uint8_t g_hud[HUD_W * HUD_H * 4U];

/* The HUD sprites of the frame the overlay may replace: their table entry numbers and addresses, front to back; 0 when there are none or ANY of them cannot be replaced faithfully. The overlay is
 * drawn in front of everything and its originals are suppressed, so it is admitted only when the console showed each HUD sprite whole and in front: no display-affecting register change, no
 * shadow/highlight; no earlier (frontmost) sprite of the list other than the HUD's own overlapping it; on every line it covers, itself and the sprites before it within the VDP's limits (20 sprites,
 * 320 pixels) and no masking sprite (x = 0) before it. A HUD-art sprite partly inside a HUD area refuses the whole HUD too. Refusal keeps the game's own HUD, untouched. */
static unsigned hud_sprites(const SegaGenesisFrameView *v, uint8_t entries[SAT_MAX], unsigned list[SAT_MAX]) {
  const uint16_t *reg = v->lines[0].registers;
  const unsigned base = (unsigned)(reg[5] & 0x7EU) << 9; /* H40: a 1 KiB aligned table */
  int bx[SAT_MAX], by[SAT_MAX], bw[SAT_MAX], bh[SAT_MAX], raw[SAT_MAX];
  uint8_t seen[SAT_MAX], hud[SAT_MAX];
  unsigned link = 0U, n = 0U, count = 0U;
  if (v->width != (uint32_t)WIDTH || v->height != LINES || v->line_count < LINES) return 0U;
  for (unsigned l = 0U; l < LINES; ++l) {
    const uint16_t *r = v->lines[l].registers;
    if ((r[1] & 0x40U) == 0U || (r[12] & 0x8FU) != 0x81U || r[5] != reg[5]) return 0U;
  }
  for (unsigned i = 0U; i < SAT_MAX; ++i) seen[i] = 0U;
  while (n < SAT_MAX && seen[link] == 0U) { /* the display list, first = frontmost */
    const unsigned at = base + link * 8U, size = v->vram[(at + 2U) & 0xFFFFU];
    const unsigned attr = u16(v->vram, at + 4U), tile = attr & 0x7FFU;
    seen[link] = 1U;
    raw[n] = (int)(u16(v->vram, at + 6U) & 0x1FFU);
    bx[n] = raw[n] - 128;
    by[n] = (int)(u16(v->vram, at) & 0x3FFU) - 128;
    bw[n] = 8 * (int)(((size >> 2) & 3U) + 1U);
    bh[n] = 8 * (int)((size & 3U) + 1U);
    hud[n] = 0U;
    if ((attr & 0x8000U) != 0U && tile >= HUD_TILE_FIRST && tile < HUD_TILE_END) {
      const int y_end = by[n] + bh[n], x_end = bx[n] + bw[n];
      const int inside = x_end <= HUD_COL_END && bx[n] >= HUD_COL_FIRST && ((by[n] >= HUD_TOP_FIRST && y_end <= HUD_TOP_END) || (by[n] >= HUD_BOTTOM_FIRST && y_end <= (int)LINES));
      const int touches = bx[n] < HUD_COL_END && x_end > HUD_COL_FIRST && ((by[n] < HUD_TOP_END && y_end > HUD_TOP_FIRST) || (by[n] < (int)LINES && y_end > HUD_BOTTOM_FIRST));
      if (inside) {
        hud[n] = 1U;
        entries[count] = (uint8_t)link;
        list[count++] = at;
      } else if (touches) {
        return 0U;
      }
    }
    ++n;
    link = v->vram[(at + 3U) & 0xFFFFU] & 0x7FU;
    if (link == 0U || link >= SAT_MAX) break;
  }
  for (unsigned i = 0U; i < n; ++i) {
    if (hud[i] == 0U) continue;
    for (unsigned j = 0U; j < i; ++j)
      if (hud[j] == 0U && bx[j] < bx[i] + bw[i] && bx[i] < bx[j] + bw[j] && by[j] < by[i] + bh[i] && by[i] < by[j] + bh[j]) return 0U;
    for (int y = by[i]; y < by[i] + bh[i]; ++y) {
      unsigned sprites = 0U, pixels = 0U;
      for (unsigned j = 0U; j <= i; ++j) {
        if (y < by[j] || y >= by[j] + bh[j]) continue;
        if (j < i && raw[j] == 0) return 0U;
        ++sprites;
        pixels += (unsigned)bw[j];
      }
      if (sprites > 20U || pixels > 320U) return 0U;
    }
  }
  return count;
}

/* Composes the HUD overlay; returns the number of sprite-table entries drawn into it (their numbers in `entries`), 0 when the frame has none, refuses them or nothing of them is visible. */
static unsigned draw_hud(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint8_t entries[SAT_MAX]) {
  unsigned list[SAT_MAX], count = hud_sprites(v, entries, list), drew = 0U, total;
  if (count == 0U) return 0U;
  total = count;
  for (unsigned i = 0U; i < (unsigned)sizeof g_hud; ++i) g_hud[i] = 0U;
  while (count-- != 0U) { /* back to front */
    const unsigned at = list[count], size = v->vram[(at + 2U) & 0xFFFFU], attr = u16(v->vram, at + 4U);
    const int y0 = (int)(u16(v->vram, at) & 0x3FFU) - 128;
    const int x0 = (int)(u16(v->vram, at + 6U) & 0x1FFU) - 128 - (int)HUD_PAD;
    const unsigned cw = ((size >> 2) & 3U) + 1U, ch = (size & 3U) + 1U, pal = (attr >> 13) & 3U;
    for (unsigned py = 0U; py < ch * 8U; ++py) {
      const int y = y0 + (int)py;
      const unsigned sy = (attr & 0x1000U) != 0U ? ch * 8U - 1U - py : py;
      if (y < 0 || y >= (int)HUD_H) continue;
      for (unsigned px = 0U; px < cw * 8U; ++px) {
        const int x = x0 + (int)px;
        const unsigned sx = (attr & 0x0800U) != 0U ? cw * 8U - 1U - px : px;
        const unsigned tile = (attr & 0x7FFU) + (sx >> 3) * ch + (sy >> 3); /* a sprite's cells are numbered down each column */
        const uint8_t byte = v->vram[(tile * 32U + (sy & 7U) * 4U + (sx & 7U) / 2U) & 0xFFFFU];
        const unsigned index = (sx & 1U) == 0U ? (unsigned)(byte >> 4) : (unsigned)(byte & 0x0FU);
        uint8_t rgb[3];
        uint8_t *d;
        if (index == 0U || x < 0 || x >= (int)HUD_W || vdp->cram_rgb(v->lines[y].cram, pal * 16U + index, rgb) != 0) continue;
        d = g_hud + ((size_t)y * HUD_W + (size_t)x) * 4U;
        d[0] = rgb[0];
        d[1] = rgb[1];
        d[2] = rgb[2];
        d[3] = 255U;
        drew = 1U;
      }
    }
  }
  return drew != 0U ? total : 0U;
}

#if SCD_OBJECT_COLUMNS > 0
/* ---- sprite pieces beyond the sprite X field. The patched sprite builder stores a piece whose screen x does not fit the 9-bit X field with its FULL x word and its Y word rotated right by three bits:
 * the VDP then sees a Y above or below the picture (never a wrapped piece), and both coordinates are exact. An entry whose x word is 0x200 or more is such a piece (every other write of the builder
 * is below 0x200). Those that reach into the columns shown are drawn here as virtual sprites from the frame's own sprite table (the game's link order), tiles and per-line palettes: nothing else is
 * ever drawn, and an entry that does not decode to a position the builder can produce is left alone. */
static GenesisVirtualSpriteSet g_vset;

/* The authored palette line holding the 16 colours at `colours` (32 CRAM bytes), taking a free one when needed; -1 when all four hold other colours. */
static int palette_slot(const uint8_t *colours, unsigned *used) {
  for (unsigned s = 0U; s < *used; ++s) {
    unsigned i = 0U;
    while (i < 32U && g_vset.authored_cram[s * 32U + i] == colours[i]) ++i;
    if (i == 32U) return (int)s;
  }
  if (*used >= 4U) return -1;
  for (unsigned i = 0U; i < 32U; ++i) g_vset.authored_cram[*used * 32U + i] = colours[i];
  return (int)(*used)++;
}

static void draw_beyond(const SegaGenesisFrameView *v, const SegaGenesisRenderApi *api, int left_px, int right_px) {
  const uint16_t *reg = v->lines[0].registers;
  const unsigned base = (unsigned)(reg[5] & 0x7EU) << 9;
  uint8_t seen[SAT_MAX], masked[LINES];
  unsigned link = 0U, n = 0U, count = 0U, palettes = 0U;
  if (v->line_count < LINES || api->virtual_sprites == NULL) return;
  for (unsigned l = 0U; l < LINES; ++l) {
    const uint16_t *r = v->lines[l].registers;
    if ((r[1] & 0x40U) == 0U || (r[12] & 0x8FU) != 0x81U || r[5] != reg[5]) return;
    masked[l] = 0U;
  }
  for (unsigned i = 0U; i < SAT_MAX; ++i) seen[i] = 0U;
  while (n < SAT_MAX && seen[link] == 0U) { /* the display list, first = frontmost */
    const unsigned at = base + link * 8U, size = v->vram[(at + 2U) & 0xFFFFU], yw = u16(v->vram, at), attr = u16(v->vram, at + 4U), xw = u16(v->vram, at + 6U);
    const int w = 8 * (int)(((size >> 2) & 3U) + 1U), h = 8 * (int)((size & 3U) + 1U);
    seen[link] = 1U;
    ++n;
    link = v->vram[(at + 3U) & 0xFFFFU] & 0x7FU;
    if (xw < 0x200U) {
      if ((xw & 0x1FFU) == 0U) /* a masking sprite hides the later sprites of its lines */
        for (int y = (int)(yw & 0x1FFU) - 128; y < (int)(yw & 0x1FFU) - 128 + h; ++y)
          if (y >= 0 && y < (int)LINES) masked[y] = 1U;
    } else {
      const unsigned r = ((yw << 3) | (yw >> 13)) & 0xFFFFU; /* the Y word before the builder rotated it */
      const int yf = r >= 0x8000U ? (int)r - 0x10000 : (int)r, x = (xw >= 0x8000U ? (int)xw - 0x10000 : (int)xw) - 128, y = yf - 128;
      const unsigned tile = attr & 0x7FFU;
      int first = y > 0 ? y : 0, end = y + h < (int)LINES ? y + h : (int)LINES, hidden = 0;
      if (yf >= -512 && yf < 768 && x < WIDTH + right_px && x + w > -left_px && tile + (unsigned)((w / 8) * (h / 8)) <= 2048U) {
        for (int l = first; l < end; ++l) hidden |= masked[l];
        /* one command per run of lines with the same colours: a palette the game changes during the display (water) is followed */
        while (!hidden && first < end && count < GENESIS_VSPRITE_MAX) {
          const uint8_t *colours = v->lines[first].cram + ((attr >> 13) & 3U) * 32U;
          int stop = first + 1, slot;
          for (; stop < end; ++stop) {
            unsigned i = 0U;
            while (i < 32U && v->lines[stop].cram[((attr >> 13) & 3U) * 32U + i] == colours[i]) ++i;
            if (i != 32U) break;
          }
          slot = palette_slot(colours, &palettes);
          if (slot >= 0) {
            GenesisVirtualSprite *s = &g_vset.sprites[count++];
            s->provenance = GENESIS_VSPRITE_MOD_AUTHORED;
            s->layer = (attr & 0x8000U) != 0U ? GENESIS_VSPRITE_LAYER_ABOVE_ALL : GENESIS_VSPRITE_LAYER_BETWEEN;
            s->width_cells = (uint8_t)(w / 8);
            s->height_cells = (uint8_t)(h / 8);
            s->palette = (uint8_t)slot;
            s->h_flip = (uint8_t)((attr >> 11) & 1U);
            s->v_flip = (uint8_t)((attr >> 12) & 1U);
            s->has_clip = 1U;
            s->flags = 0U;
            s->tile_index = (uint16_t)tile;
            s->x = (int16_t)x;
            s->y = (int16_t)y;
            s->clip_x = (int16_t)-left_px;
            s->clip_y = (int16_t)first;
            s->clip_w = (uint16_t)(WIDTH + left_px + right_px);
            s->clip_h = (uint16_t)(stop - first);
          }
          first = stop;
        }
      }
    }
    if (link == 0U || link >= SAT_MAX) break;
  }
  if (count == 0U) return;
  for (unsigned i = 0U; i < GENESIS_VSPRITE_VRAM_BYTES; ++i) g_vset.authored_vram[i] = v->vram[i];
  g_vset.count = count;
  g_vset.budget_mode = GENESIS_VSPRITE_BUDGET_EXTENDED; /* on the console these pieces would be ordinary sprites; the patched game keeps them out of the hardware's line budget */
  g_vset.space = GENESIS_VSPRITE_SPACE_PRESENTATION;
  if (api->virtual_sprites(&g_vset) == SEGA_MOD_OK && API_HAS(api, view_bound) && api->view_bound != NULL) (void)api->view_bound(SEGA_GEN_COMPONENT_SPRITES);
}
#endif

/* The chunk 0 / block 0 word the game draws for a blank chunk, and whether that block is wholly blank. */
static void blank_block(Frame *f, const SegaGenesisFrameView *v) {
  f->blank_word = u16(f->ram, WK_BLOCKS) & ~0x1800U;
  f->blank_ok = 1;
  for (unsigned i = 1U; i < 4U; ++i) f->blank_ok &= (u16(f->ram, WK_BLOCKS + 2U * i) & ~0x1800U) == f->blank_word;
  for (unsigned i = 0U; i < 32U && f->blank_ok; ++i) f->blank_ok = v->vram[(f->blank_word & 0x7FFU) * 32U + i] == 0U;
}

/* The frame's declared scene: the zone's id, the leading three letters of the entry's token. The host matches scene ids exactly, so nothing may follow them. The one exception is a frame with approximate
 * background lines on a host that cannot be told which (BG_UNMARKED): its name ends in "-approx", which is deliberately no declared scene, so the host does not count the frame as supported. */
static void name_scene(const SegaGenesisRenderApi *api, const ScopeEntry *entry, int unmarked) {
  static char scene[] = "zzz-approx";
  for (unsigned i = 0U; i < 3U; ++i) scene[i] = entry->token[i];
  (void)api->scene(scene, unmarked ? 10U : 3U);
}

static void render(const SegaModHost *host, const SegaCdFeatures *feat) {
  const SegaGenesisRenderApi *api = feat->render;
  const SegaGenesisFrameView *v = feat->frame;
  const SegaGenesisVdpHelpers *vdp = feat->vdp;
  Frame *f = &g_f;
  const ScopeEntry *entry = NULL;
  unsigned reason, scope = REASON_BAD_STATE;
  int verified = 0; /* the loaded layout is that of a verified stage file */
  int hud = 0;      /* the HUD replacement was submitted */
  const int frame_start = (v->flags & SEGA_GEN_FRAME_VRAM_FRAME_START) != 0U; /* without it the VRAM is the onset's: not the state this picture was drawn from */
  /* Which declared scene the frame is, proven or not at all: nothing of the provider is shown on a frame that cannot name one (the host would not count it). */
  if (frame_start && v->work_ram != NULL && v->vram != NULL && v->lines != NULL) scope = scope_check(host, v->work_ram, &entry);
  if ((v->requested & SEGA_GEN_COMPONENT_HUD) != 0U && scope == 0U && API_HAS(api, suppress_sprites) && api->suppress_sprites != NULL) {
    uint8_t entries[SAT_MAX];
    const unsigned count = draw_hud(v, vdp, entries);
    /* the originals are suppressed only together with their replacement */
    if (count != 0U && api->overlay_fallback(HUD_PAD, 0U) == SEGA_MOD_OK && /* without a view (Original, 4:3): the sprites' original columns */
        api->overlay_bitmap(0, 0, HUD_W, HUD_H, g_hud, HUD_W * 4U) == SEGA_MOD_OK) {
      hud = 1;
      (void)api->suppress_sprites(entries, count);
    }
  }
  if ((v->requested & SEGA_GEN_COMPONENT_SCENERY) == 0U || v->side == 0U) { /* nothing beside the picture is shown: nothing to answer */
    if (hud) name_scene(api, entry, 0);
    return;
  }
  if (!frame_start || v->work_ram == NULL || v->vram == NULL || v->lines == NULL) {
    (void)api->decline(SEGA_GEN_COMPONENT_SCENERY, REASON_BAD_STATE);
    return;
  }
  f->host = host;
  f->ram = v->work_ram;
  reason = scope;
  if (reason == 0U) {
    verified = (int)((BG_ZONES >> entry->zone) & 1U);
    reason = vdp_check(f, v, vdp);
  }
  if (reason == 0U) {
    const int table = (int)k_camera_end[entry->zone][entry->act], live = (int)u16(f->ram, WK_CAM_RIGHT);
    f->end = live > table ? live : table;
    if (f->end > WORLD_W - WIDTH) f->end = WORLD_W - WIDTH;
    blank_block(f, v);
    reason = identity_check(f, v);
  }
  int served = 0, unmarked = 0;
  if (reason == 0U) {
    const int side = (int)v->side, left = place_view(f, side);
    reason = left < 0 ? REASON_BAD_STATE : build_windows(f, api, (unsigned)left, (unsigned)(2 * side - left), &served);
    if (reason == 0U && served) {
      if (left != side && api->view_left((uint32_t)left, v->side) != SEGA_MOD_OK) served = 0;
      else {
        const int background = build_background(f, v, vdp, api, verified, left, 2 * side - left);
        if (background == BG_REFUSED) reason = REASON_BAD_SCROLL; /* declined below: the host drops the foreground windows submitted above */
        else unmarked = background == BG_UNMARKED;
#if SCD_OBJECT_COLUMNS > 0
        if (background != BG_REFUSED && (v->requested & SEGA_GEN_COMPONENT_SPRITES) != 0U) draw_beyond(v, api, left, 2 * side - left);
#endif
      }
    }
  }
  /* A refused frame presents no scenery of the provider: the host shows both planes generically and claims nothing authored (its default side style then fills the sides itself, showing no never-written or stale cell). */
  if (reason != 0U) (void)api->decline(SEGA_GEN_COMPONENT_SCENERY, reason);
  if (hud || (reason == 0U && served)) name_scene(api, entry, unmarked);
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
