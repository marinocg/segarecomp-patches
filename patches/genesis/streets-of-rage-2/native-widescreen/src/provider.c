/* Streets of Rage 2 (Genesis, USA): native widescreen for ONE exact image, ONE native ABI 2 provider (strict C11).
 *
 * The picture stays the game's native 320 pixels. The package's typed edits (edits/stream.edits, src/stream.asm) make the game itself keep a wider band of both planes
 * current: its column streamer writes the column 0x1A0 pixels right of each plane's scroll (instead of 0x150) and its row streamer writes the 512-pixel row from 88 pixels
 * left of it, so each 512-pixel plane holds the world from about 95 pixels left of the picture to 96 pixels right of it. The sprite-piece clip of the game's three sprite
 * builders is widened to the hardware's usable range, so the game itself submits the sprites beside the picture (64 pixels at most on the right: the sprite x is 9 bits).
 * The host presents both planes and those sprites beyond the picture. This provider only (1) declares the scene it has verified and (2) tells the host where the picture
 * sits in the wider view (product ADR 0315), as a pure function of the game's own state. It writes no guest memory.
 *
 * Work-RAM facts of this one image (read-only): game mode word 0xFC02 (0x8014 while a stage runs); stage 0xFC42 and area 0xFC44 (index * 2); the horizontal scroll of
 * plane A 0xFC1A and of plane B 0xFC22 (= -scroll x, words). Outside a running stage, or in a stage/area not verified (README, "Coverage"), no scene is declared and the
 * host keeps the original presentation. */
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

/* Verified areas per stage: bit n = area n (README, "Coverage"). Left out: stage 3 area 1 (the staircase: nothing is drawn beside the stairs) and stage 6 area 5 (the boss
 * arena's sky is a 320-pixel cut-out), and the area numbers the survey never reached (stage 4 areas 6..9, stage 7 areas 4..7, stage 8 areas 3 and 4). */
static const uint32_t verified[STAGES] = {0x7FU, 0x7FU, 0x1FDU, 0xC3FU, 0x3FU, 0x1FU, 0x30FU, 0x27U};
static const char *const scene_names[STAGES] = {"stage-1", "stage-2", "stage-3", "stage-4", "stage-5", "stage-6", "stage-7", "stage-8"};

typedef struct ModState { uint32_t unused; } ModState;   /* the view is a pure function of guest state: nothing to save */
static ModState st;
static uint32_t scene_stage;   /* 0 = no verified scene this frame, else 1 + stage index */
static uint32_t scene_area;
static int32_t cam_a;          /* plane A's scroll x (the camera the game's sprite builders subtract for ordinary objects) at the latest frame end */

static int rd(const SegaModHost *h, uint32_t offset, uint32_t *value) { *value = 0U; return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, 2U, value); }

static void provider_frame_end(const SegaModHost *h) {
  uint32_t mode, stage, area, scroll;
  scene_stage = 0U;
  if (rd(h, MODE, &mode) || rd(h, STAGE, &stage) || rd(h, AREA, &area) || rd(h, SCROLL_A, &scroll)) return;
  if (mode != MODE_STAGE || (stage & 1U) != 0U || (area & 1U) != 0U) return;
  stage /= 2U; area /= 2U;
  if (stage >= STAGES || area >= AREAS_MAX || ((verified[stage] >> area) & 1U) == 0U) return;
  scene_stage = stage + 1U;
  scene_area = area;
  cam_a = -(int32_t)(int16_t)(uint16_t)scroll;
}

/* The picture's columns left of it in a view of 2 * margin extra columns: centred where both sides fit the band and the sprites, otherwise shifted toward the side
 * that fits (the band holds BAND_LEFT pixels left and BAND_RIGHT right; sprites reach SPRITE_RIGHT right). Never left of the area's world x 0: at an area's start the
 * game draws the plane from x 0, so the columns left of it are the plane's wrapped right end; the view then stays at x 0 until the camera has moved by the margin. */
static uint32_t placement(uint32_t margin, int32_t cam) {
  const int32_t total = 2 * (int32_t)margin;
  int32_t left = (int32_t)margin;
  int32_t right_limit = BAND_RIGHT < SPRITE_RIGHT ? BAND_RIGHT : SPRITE_RIGHT;
  if (total - left > right_limit) left = total - right_limit;
  if (left > BAND_LEFT) left = BAND_LEFT;
  if (left > cam) left = cam;
  if (left > total) left = total;
  if (left < 0) left = 0;
  return (uint32_t)left;
}

static void provider_render(const SegaModHost *h) {
  uint32_t m = 0U;
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  if (scene_stage == 0U || features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  { const char *n = scene_names[scene_stage - 1U]; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
  if (render->view_margin != NULL && render->view_left != NULL && render->view_margin(&m) == 0 && m != 0U) (void)render->view_left(placement(m, cam_a), m);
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
