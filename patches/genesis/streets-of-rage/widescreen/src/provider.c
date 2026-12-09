/* Streets of Rage (Genesis, World): genuine widescreen for ONE exact image, ONE native ABI 2 provider (strict C11), together with the sprite-window ROM edits of edits/sprites.edits.
 *
 * The picture stays the game's native 320 pixels; the host presents the VDP planes and the sprites the game already submitted beyond it. This provider writes no guest memory, reads no input and creates no object:
 * enemy creation, collision and progression are the game's own (guest execution is not cycle-identical: the sprite-window edits make the game's builder also emit the margin pieces). It only (1) declares the
 * current round while the game is in play, (2) marks the HUD band (screen rows 0..31, which the game covers
 * with the VDP window plane inside the picture) as answered by the planes' own name-table words beside the picture, and (3) in Round 8, which starts at its right end and runs leftward, places the picture at the
 * right of the wider view while the camera is near that end (product ADR 0315), so that the view never shows columns beyond the level.
 *
 * Work-RAM facts of this one image (read-only; nothing is read from the cartridge): the main state word at 0xFF00 is 20 or 22 while a round is in play (other values: logo, title, menus, player select, story,
 * round card, round clear); the round index word at 0xFF02 (0..7 = Rounds 1..8) and the section word at 0xFF04; the camera x word at 0xE002 (Round 1 starts at 768 and the camera never scrolls back). */
#include <segarecomp_mod_genesis.h>

#define MAIN_STATE 0xFF00U
#define ROUND 0xFF02U
#define SECTION 0xFF04U
#define CAM_X 0xE002U
#define STATE_PLAY_ENTER 20U
#define STATE_PLAY 22U
#define ROUND_COUNT 8U
#define HUD_ROWS 32U            /* screen rows 0..31: the VDP window (register 18 = 4 cell rows) */
#define FRAME_ROWS 224U
#define ROUND8 7U
#define ROUND8_RIGHT_END 4800  /* Round 8's first (and largest) camera x: the level's right end */
#define ROUND8_LOADED_LEFT 96  /* the plane columns the game keeps loaded left of the camera (12 cells; measured at the round start) */
#define RAMP_DEN 6             /* the placement moves at most 1/RAMP_DEN pixel per camera pixel */

/* The rounds declared at 16:9 (README, "Widescreen coverage"). Rounds 1..5 and 8 were verified to their ends: both planes' margin cells equal the same world cells where they became visible after the
 * camera moved, and the composed frames were inspected. Round 6 was verified in sections 0..3 up to camera x 3407; its remainder (later camera positions, later sections, the round's end) is declared
 * as experimental coverage, not verified. Round 7 is a fixed-camera round whose planes are empty beside the picture: it is declared for the sprites only (`actors`), and its margins stay the planes' own empty cells. */
static const char *const scene_name[ROUND_COUNT] = {"round-1", "round-2", "round-3", "round-4", "round-5", "round-6", "round-7", "round-8"};
static const uint8_t scene_scenery[ROUND_COUNT] = {1U, 1U, 1U, 1U, 1U, 1U, 0U, 1U};

static uint32_t scene_idx;   /* 0 = nothing declared this frame, else 1 + the round index */
static int32_t cam_x;        /* the camera x at the latest frame end */

static int rd(const SegaModHost *h, uint32_t offset, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, 2U, value); }

static uint32_t classify(const SegaModHost *h) {
  uint32_t state = 0U, round = 0U, section = 0U, cam = 0U;
  if (rd(h, MAIN_STATE, &state) || rd(h, ROUND, &round) || rd(h, SECTION, &section) || rd(h, CAM_X, &cam)) return 0U;
  if (state != STATE_PLAY && state != STATE_PLAY_ENTER) return 0U;
  if (round >= ROUND_COUNT || section > 15U) return 0U;
  cam_x = (int32_t)(int16_t)cam;
  return round + 1U;
}

/* Round 8 placement, a pure function of the camera (replay, rewind and load see the same value for the same camera): the planned columns go right of the picture while the camera is at the level's right end,
 * then a slow ramp to the centred layout over RAMP_DEN * margin camera pixels, so the right margin is at most 1/RAMP_DEN of the camera's distance from the end. The left margin never exceeds the
 * ROUND8_LOADED_LEFT columns the game keeps loaded (beyond them the 512-pixel plane holds the fill it wraps to): at 16:9, the widest declared view (39 + 39 = 78 <= 96),
 * no column beyond the level is shown; a wider margin would be clamped to the same 96 loaded columns. */
static uint32_t round8_left(int32_t cam, int32_t margin) {
  int32_t d = ROUND8_RIGHT_END - cam;
  const int32_t zone = RAMP_DEN * margin;
  if (d < 0) d = 0;
  if (d > zone) d = zone;
  {
    const int32_t ramp = 2 * margin - (margin * d) / zone;
    return (uint32_t)(ramp < ROUND8_LOADED_LEFT ? ramp : (ROUND8_LOADED_LEFT > margin ? ROUND8_LOADED_LEFT : margin));
  }
}

static void provider_render(const SegaModHost *h) {
  static const uint8_t hud_mask[FRAME_ROWS / 8U] = {0xFFU, 0xFFU, 0xFFU, 0xFFU};   /* rows 0..31 set, the rest 0 */
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  if (scene_idx == 0U || features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  { const char *n = scene_name[scene_idx - 1U]; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
  if (scene_scenery[scene_idx - 1U] != 0U && render->scenery_generic_rows != NULL) {
    (void)render->scenery_generic_rows(0U, hud_mask, FRAME_ROWS, FRAME_ROWS / 8U);
    (void)render->scenery_generic_rows(1U, hud_mask, FRAME_ROWS, FRAME_ROWS / 8U);
  }
  if (scene_idx - 1U == ROUND8 && render->view_margin != NULL && render->view_left != NULL) {
    uint32_t m = 0U;
    if (render->view_margin(&m) == 0 && m != 0U && m <= 672U) (void)render->view_left(round8_left(cam_x, (int32_t)m), m);
  }
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { scene_idx = 0U; cam_x = 0; }
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) scene_idx = classify(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

/* No mod state: the view is a pure function of the guest's RAM, rebuilt at the next frame end after a load. */
static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) { (void)state; (void)out; (void)cap; *len = 0U; return 0; }
static int provider_load(void *state, const uint8_t *in, uint32_t len) { (void)state; (void)in; scene_idx = 0U; return len == 0U ? 0 : 1; }

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 2U, SEGA_MOD_PLATFORM, "streets-of-rage-widescreen", 1U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = NULL;
  return &provider;
}
