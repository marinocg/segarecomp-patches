/* Aladdin (Genesis, USA): widescreen for ONE exact image, ONE native ABI 2 provider (strict C11), together with the injected streaming hooks of src/streaming.asm and the typed edits of
 * edits/aladdin.edits.
 *
 * The picture stays the game's native 320 pixels. The injected hooks make the game stream its level map into the WHOLE 512-pixel plane instead of its own 368-pixel window, so the VDP plane holds the real
 * level beside the picture; the sprite-window edit makes the game's sprite builder also emit the object pieces beside it. This provider writes no guest memory, reads no input and creates no object. It only
 * (1) declares the current level while one is in play, (2) marks every produced row of both planes as answered by the VDP's own name-table words beside the picture, and (3) keeps the view inside the level:
 * the view's world window is the picture's window widened by the margin on each side and clamped to the level's horizontal extent, and the picture is placed inside it (product ADR 0315), so the view never
 * shows a column beyond the level's ends (the streamed 32-column window is clamped to the same extent).
 *
 * A level is in play while the game's per-frame plane-streaming dispatcher runs (a `before` function hook on it observes only; it is called from the level loop and the level's scroll-in, never from the title,
 * story, transition or level-complete screens). The play state is latched while the screen's palette set stays the same, so a paused level (the loop stops, the picture does not) keeps its view.
 * Work-RAM facts of this one image (read-only; nothing is read from the cartridge): the long at 0xFF7DF2 points at the running screen's palette set; the byte at 0xFF7E26 is the level code; the word at
 * 0xFF7DF6 is the camera x (the picture's left column is world x camera + 16); the word at 0xFF7DB6 is the level's width in 16-pixel blocks. */
#include <segarecomp_mod_genesis.h>

#define RAM_BASE 0x7DB0U      /* the one read range: 0xFF7DB0 .. 0xFF7E2F */
#define RAM_LEN 0x80U
#define WIDTH_BLOCKS 0x7DB6U
#define PALETTE_SET 0x7DF2U
#define CAM_X 0x7DF6U
#define LEVEL 0x7E26U
#define LEVEL_CODES 13U
#define FRAME_ROWS 224U
#define PICTURE_W 320

/* Scene ids follow the game's own level order (its level script plays the codes 1, 3, 0, 4, 5, 7, 8, 9, 10, 12, 11); codes 2 and 6 are never played and declare nothing. */
static const uint8_t stage_of_code[LEVEL_CODES] = {3U, 1U, 0U, 2U, 4U, 5U, 0U, 6U, 7U, 8U, 9U, 11U, 10U};
static const char *const scene_name[11] = {"stage-01", "stage-02", "stage-03", "stage-04", "stage-05", "stage-06", "stage-07", "stage-08", "stage-09", "stage-10", "stage-11"};

static uint32_t scene_idx;  /* 0 = nothing declared this frame, else the stage number (1..11) */
static int32_t cam_x;       /* the camera x at the latest frame end */
static int32_t level_w;     /* the level width in pixels at the latest frame end */
static uint32_t dispatched;  /* the streaming dispatcher ran since the latest frame end */
static uint32_t play_palette = 0xFFFFFFFFUL;   /* the palette set latched while the level is in play (all ones: no level) */

static int rd(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static uint32_t classify(const SegaModHost *h) {
  uint32_t palette = 0U, level = 0U, cam = 0U, width = 0U;
  const uint32_t ran = dispatched;
  dispatched = 0U;
  if (rd(h, PALETTE_SET, 4U, &palette) || rd(h, LEVEL, 1U, &level) || rd(h, CAM_X, 2U, &cam) || rd(h, WIDTH_BLOCKS, 2U, &width)) { play_palette = 0xFFFFFFFFUL; return 0U; }
  if (ran != 0U) play_palette = palette;
  else if (palette != play_palette) play_palette = 0xFFFFFFFFUL;
  if (play_palette == 0xFFFFFFFFUL || level >= LEVEL_CODES || width == 0U || width > 0x400U) return 0U;
  cam_x = (int32_t)(int16_t)cam;
  if (stage_of_code[level] == 0U) return 0U;
  level_w = (int32_t)width * 16;
  return stage_of_code[level];
}

/* The placement, a pure function of the camera and the level width (replay, rewind and load see the same value for the same state): the view's left world x is the centred one clamped to [0, width - view]. */
static uint32_t placement_left(int32_t margin) {
  const int32_t pic_left = cam_x + 16, view_w = PICTURE_W + 2 * margin;
  int32_t view_left = pic_left - margin, left;
  if (level_w <= view_w) return (uint32_t)margin;   /* a level narrower than the view: centred */
  if (view_left > level_w - view_w) view_left = level_w - view_w;
  if (view_left < 0) view_left = 0;
  left = pic_left - view_left;
  if (left < 0) left = 0;
  if (left > 2 * margin) left = 2 * margin;
  return (uint32_t)left;
}

static void provider_render(const SegaModHost *h) {
  static const uint8_t all_rows[FRAME_ROWS / 8U] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                     0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  if (scene_idx == 0U || features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  { const char *n = scene_name[scene_idx - 1U]; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
  if (render->scenery_generic_rows != NULL) {
    (void)render->scenery_generic_rows(0U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    (void)render->scenery_generic_rows(1U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
  }
  if (render->view_margin != NULL && render->view_left != NULL) {
    uint32_t m = 0U;
    if (render->view_margin(&m) == 0 && m != 0U && m <= 96U) (void)render->view_left(placement_left((int32_t)m), m);
  }
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { scene_idx = 0U; cam_x = 0; level_w = 0; dispatched = 0U; play_palette = 0xFFFFFFFFUL; }
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) scene_idx = classify(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

/* The streaming dispatcher's `before` hook: only records that a level frame ran. */
static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) {
  (void)state; (void)h; (void)hook_id;
  dispatched = 1U;
  return 0;
}

/* No mod state: after a load the view is rebuilt from the guest's RAM once the level loop runs again (one frame later; a level loaded while paused is shown centred until it is resumed). */
static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) { (void)state; (void)out; (void)cap; *len = 0U; return 0; }
static int provider_load(void *state, const uint8_t *in, uint32_t len) { (void)state; (void)in; scene_idx = 0U; dispatched = 0U; play_palette = 0xFFFFFFFFUL; return len == 0U ? 0 : 1; }

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 2U, SEGA_MOD_PLATFORM, "aladdin-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = NULL;
  return &provider;
}
