/* Streets of Rage 2 (Genesis, USA): native widescreen for ONE exact image, ONE native ABI 2 provider (strict C11).
 *
 * The picture stays the game's native 320 pixels. The package's typed edits (edits/stream.edits, src/stream.asm) make the game itself keep a wider band of both planes
 * current: its column streamer writes the column 0x1A0 pixels right of each plane's scroll (instead of 0x150) and its row streamer writes the 512-pixel row from 88 pixels
 * left of it, so each 512-pixel plane holds the world from about 95 pixels left of the picture to 96 pixels right of it. The sprite-piece clip of the game's three sprite
 * builders is widened to the hardware's usable range, so the game itself submits the sprites beside the picture (64 pixels at most on the right: the sprite x is 9 bits).
 * The host presents both planes and those sprites beyond the picture. This provider (1) declares the scene, (2) tells the host where the picture sits in the wider view
 * (product ADR 0315) and (3) continues the one 320-pixel sky cut-out (stage 6 area 5) with scenery windows, all as pure functions of the game's own state. It writes no guest memory.
 *
 * Work-RAM facts of this one image (read-only): game mode word 0xFC02 (0x8014 while a stage runs); stage 0xFC42 and area 0xFC44 (index * 2); the horizontal scroll of
 * plane A 0xFC1A and of plane B 0xFC22 (= -scroll x, words), plane A's vertical scroll 0xFC1E. Outside a running stage no scene is declared. */
#include <segarecomp_mod_genesis.h>

#define MODE 0xFC02U
#define MODE_STAGE 0x8014U
#define STAGE 0xFC42U
#define AREA 0xFC44U
#define SCROLL_A 0xFC1AU
#define SCROLL_B 0xFC22U
#define STAGES 8U
#define AREAS_MAX 12U
#define BAND_LEFT 95    /* plane pixels left of the picture the edited streamers keep current */
#define BAND_RIGHT 96   /* plane pixels right of the picture */
#define SPRITE_RIGHT 64 /* sprites can reach at most 64 pixels right of the picture (9-bit sprite x, x = 0 masks) */

#define SCROLL_Y_A 0xFC1EU  /* plane A's vertical scroll (the VSRAM value: plane y = line + it) */
#define SKY 0x7000U         /* stage 6 area 5: the game's 32-cell-wide copy of the boss arena's sky, one 64-byte row per plane row (rows 5..12 hold the band) */
#define SKY_ROW0 5U
#define SKY_ROWS 8U
#define SKY_WAVE 8U         /* the band's two wave rows (10, 11) repeat every 4 cells from column 8 */
#define SIDE_COLS 17        /* off-picture cells per side the sky windows cover (2:1 at most: 128 extra pixels, one side, plus a partial cell) */
#define WIN_ROWS 29U        /* 224 lines plus a partial cell */

/* Verified areas per stage: bit n = area n (README, "Coverage"): every area of every stage. */
static const uint32_t verified[STAGES] = {0x7FU, 0x7FU, 0x1FFU, 0xFFFU, 0x3FU, 0x3FU, 0x3FFU, 0x3FU};
/* Fixed arenas whose planes do not scroll and whose surroundings the game draws on both sides: the picture stays centred there. Everywhere else the view is anchored to the
 * scrolling plane's camera (see placement). Stage 2 areas 5, 6; stage 3 area 6; stage 4 areas 2, 6..10; stage 6 area 2; stage 7 areas 3, 4. */
static const uint32_t centred[STAGES] = {0x0U, 0x60U, 0x40U, 0x7C4U, 0x0U, 0x4U, 0x18U, 0x0U};
static const char *const scene_names[STAGES] = {"stage-1", "stage-2", "stage-3", "stage-4", "stage-5", "stage-6", "stage-7", "stage-8"};

typedef struct ModState { uint32_t unused; } ModState;   /* the view is a pure function of guest state: nothing to save */
static ModState st;
static uint32_t scene_stage;   /* 0 = no verified scene this frame, else 1 + stage index */
static uint32_t scene_area;
static int32_t cam;            /* the scrolling plane's camera x at the latest frame end: plane A's, or plane B's where A stays at 0 (B carries the world there) */
static int32_t cam_a;          /* plane A's camera x */
static int32_t scroll_y_a;     /* plane A's vertical scroll */
static uint32_t sky_ok;        /* stage 6 area 5 with its sky band resident: the words below are current */
static uint16_t sky_edge[SKY_ROWS];      /* per band row, the word the band repeats at its ends (column 0) */
static uint16_t sky_wave[2][4];          /* the two wave rows' 4-cell period (columns 8..11) */
static uint16_t win[2][WIN_ROWS * SIDE_COLS];

static int rd(const SegaModHost *h, uint32_t offset, uint32_t *value) { *value = 0U; return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, 2U, value); }

static void read_sky(const SegaModHost *h) {
  uint32_t r, k, v;
  sky_ok = 0U;
  for (r = 0; r < SKY_ROWS; ++r) {
    if (rd(h, SKY + (SKY_ROW0 + r) * 64U, &v) || v == 0U) return;   /* the band is not (yet) built */
    sky_edge[r] = (uint16_t)v;
  }
  for (r = 0; r < 2U; ++r)
    for (k = 0; k < 4U; ++k) {
      if (rd(h, SKY + (10U + r) * 64U + (SKY_WAVE + k) * 2U, &v)) return;
      sky_wave[r][k] = (uint16_t)v;
    }
  sky_ok = 1U;
}

static void provider_frame_end(const SegaModHost *h) {
  uint32_t mode, stage, area, scroll, scroll_b, scroll_y;
  scene_stage = 0U;
  sky_ok = 0U;
  if (rd(h, MODE, &mode) || rd(h, STAGE, &stage) || rd(h, AREA, &area) || rd(h, SCROLL_A, &scroll) || rd(h, SCROLL_B, &scroll_b) || rd(h, SCROLL_Y_A, &scroll_y)) return;
  if (mode != MODE_STAGE || (stage & 1U) != 0U || (area & 1U) != 0U) return;
  stage /= 2U; area /= 2U;
  if (stage >= STAGES || area >= AREAS_MAX || ((verified[stage] >> area) & 1U) == 0U) return;
  scene_stage = stage + 1U;
  scene_area = area;
  cam_a = -(int32_t)(int16_t)(uint16_t)scroll;
  cam = cam_a != 0 ? cam_a : -(int32_t)(int16_t)(uint16_t)scroll_b;
  scroll_y_a = (int32_t)(int16_t)(uint16_t)scroll_y;
  if (stage == 5U && area == 5U && cam_a == 0) read_sky(h);
}

/* The picture's columns left of it in a view of 2 * margin extra columns: centred where both sides fit the band and the sprites, otherwise shifted toward the side
 * that fits (the band holds BAND_LEFT pixels left and BAND_RIGHT right; sprites reach SPRITE_RIGHT right). Never left of the area's world x 0: at an area's start the
 * game draws the plane from x 0, so the columns left of it are the plane's wrapped right end; the view then stays at x 0 until the camera has moved by the margin. */
static uint32_t placement(uint32_t margin, int32_t cam, int centre) {
  const int32_t total = 2 * (int32_t)margin;
  int32_t left = (int32_t)margin;
  int32_t right_limit = BAND_RIGHT < SPRITE_RIGHT ? BAND_RIGHT : SPRITE_RIGHT;
  if (total - left > right_limit) left = total - right_limit;
  if (left > BAND_LEFT) left = BAND_LEFT;
  if (!centre && left > cam) left = cam;
  if (left > total) left = total;
  if (left < 0) left = 0;
  return (uint32_t)left;
}

/* Stage 6 area 5: plane A holds the boss arena's night sky as a band 40 cells wide (plane rows 5..12), with nothing beside it, so the generic extension would show the
 * jungle of plane B on both sides of the sky. Two windows (left and right of the picture) continue the band with its own words: its end column for the plain rows and
 * the 4-cell period of its two wave rows; every other plane-A cell beside the picture is the empty word 0, as the plane itself holds there. */
static uint16_t sky_word(int32_t c, uint32_t row) {
  if (row < SKY_ROW0 || row >= SKY_ROW0 + SKY_ROWS) return 0U;
  if (row == 10U || row == 11U) return sky_wave[row - 10U][(uint32_t)(c < 0 ? c : c - 40 + 2) & 3U];
  return sky_edge[row - SKY_ROW0];
}

static void submit_sky(const SegaGenesisRenderApi *render) {
  const int32_t y0 = scroll_y_a >= 0 ? scroll_y_a / 8 : -((7 - scroll_y_a) / 8);   /* floor */
  uint32_t r, k;
  int32_t c;
  for (r = 0; r < WIN_ROWS; ++r)
    for (c = 0; c < SIDE_COLS; ++c) {
      const uint32_t row = (uint32_t)(y0 + (int32_t)r) & 31U;
      win[0][r * SIDE_COLS + (uint32_t)c] = sky_word(c - SIDE_COLS, row);
      win[1][r * SIDE_COLS + (uint32_t)c] = sky_word(40 + c, row);
    }
  for (k = 0; k < 2U; ++k) (void)render->scenery_window(0U, k == 0U ? -SIDE_COLS : 40, y0, (uint32_t)SIDE_COLS, WIN_ROWS, win[k]);
}

static void provider_render(const SegaModHost *h) {
  uint32_t m = 0U;
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  if (scene_stage == 0U || features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  { const char *n = scene_names[scene_stage - 1U]; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
  if (render->view_margin != NULL && render->view_left != NULL && render->view_margin(&m) == 0 && m != 0U) {
    (void)render->view_left(placement(m, cam, (int)((centred[scene_stage - 1U] >> scene_area) & 1U)), m);
    if (sky_ok && render->scenery_window != NULL) submit_sky(render);
  }
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) scene_stage = 0U;
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) provider_frame_end(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 0U, SEGA_MOD_PLATFORM, "streets-of-rage-2-native-widescreen", 1U, provider_init, provider_phase, NULL, NULL, NULL,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
