/* Beyond Oasis (Genesis, USA): widescreen for the verified beach class and chord-selected control options, ONE native ABI 2 provider (strict C11).
 *
 * Widescreen: the picture stays the game's native 320 pixels; the host presents the VDP plane columns and the sprites the game already submitted beyond it (the generic extension). This provider only declares the scene
 * class it has verified, so every other class (menus, name entry, cutscenes, the village, caves, any map not verified) is left to the host's original presentation. The beach is recognised by three work-RAM words that
 * hold a constant, area-specific value while the beach is loaded and zero in every menu, cutscene and screen without a map: 0x0E40 = 27, 0x173C = 3 and 0x1D1A = 20 (the village, the other area that was reached, holds
 * 1, 1 and 10). No camera, map edge or placement is read: the host centres the view. Nothing is authored: plane data of the beach margins was compared with the same columns when they became visible and equalled them
 * (see README); the same comparison failed in the village (stale rows after vertical scrolling), which is therefore declined.
 *
 * Options (the only code that changes the game's input; every one is OFF in every session and after every reset): the chord A+B+C of pad 1 held for HOLD_FRAMES guest frames together with ONE direction, evaluated when the
 * hold completes (an edge, once per hold): Left = auto-repeat B (B held is delivered as B pressed every other guest frame), Right = B and C swapped. They apply while a map is loaded (any area, not only the beach). While the chord is held the game sees neither the chord nor the direction. The options live in the mod state (save states, rewind and replay carry them).
 *
 * This package writes NO guest memory and requests no write capability, and it has no access to the cartridge SRAM: the game's own save routine is the only writer of the battery save. */
#include <segarecomp_mod_genesis.h>

#define AREA_W0 0x0E40U
#define AREA_W1 0x173CU
#define AREA_W2 0x1D1AU
#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define CHORD (BTN_A | BTN_B | BTN_C)
#define DPAD (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)
#define HOLD_FRAMES 8U
#define OPT_REPEAT 1U
#define OPT_SWAP 2U

typedef struct ModState {
  uint32_t options;   /* OPT_* bits; 0 = original */
  uint32_t hold;      /* consecutive frames the chord has been held (saturates at HOLD_FRAMES + 1: the action fires once) */
} ModState;
static ModState st;
static uint32_t beach;   /* the beach class was recognised at the latest frame end */

static int rd(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }

static uint32_t area_words(const SegaModHost *h, uint32_t *a, uint32_t *b, uint32_t *c) {
  return rd(h, AREA_W0, 2U, a) == 0 && rd(h, AREA_W1, 2U, b) == 0 && rd(h, AREA_W2, 2U, c) == 0 ? 1U : 0U;
}

static uint32_t map_loaded(const SegaModHost *h) {
  uint32_t a = 0U, b = 0U, c = 0U;
  return area_words(h, &a, &b, &c) != 0U && a != 0U && c != 0U ? 1U : 0U;
}

static uint32_t is_beach(const SegaModHost *h) {
  uint32_t a = 0U, b = 0U, c = 0U;
  return area_words(h, &a, &b, &c) != 0U && a == 27U && b == 3U && c == 20U ? 1U : 0U;
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, out;
  if (h->input_get(1U, &pad) != 0) return;
  if (map_loaded(h) == 0U) { st.hold = 0U; return; }
  if ((pad & CHORD) == CHORD) {
    if (st.hold <= HOLD_FRAMES) ++st.hold;
    if (st.hold == HOLD_FRAMES) {
      const uint32_t d = pad & DPAD;
      if (d == BTN_LEFT) st.options ^= OPT_REPEAT;
      else if (d == BTN_RIGHT) st.options ^= OPT_SWAP;
    }
    (void)h->input_set(1U, pad & ~(CHORD | DPAD));
    return;
  }
  st.hold = 0U;
  out = pad;
  if ((st.options & OPT_SWAP) != 0U) {
    out &= ~(BTN_B | BTN_C);
    if ((pad & BTN_B) != 0U) out |= BTN_C;
    if ((pad & BTN_C) != 0U) out |= BTN_B;
  }
  if ((st.options & OPT_REPEAT) != 0U && (h->frame & 1U) != 0U) out &= ~BTN_B;   /* auto-repeat: B is released on every odd guest frame while it is held */
  if (out != pad) (void)h->input_set(1U, out);
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  if (features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL || beach == 0U) return;
  (void)features->render->scene("beach", 5U);
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { beach = 0U; st.options = 0U; st.hold = 0U; }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) beach = is_beach(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  (void)state;
  if (cap < 8U) return 1;
  out[0] = out[1] = out[2] = 0U; out[3] = (uint8_t)st.options;
  out[4] = out[5] = out[6] = 0U; out[7] = (uint8_t)st.hold;
  *len = 8U;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  (void)state;
  if (len != 8U || in[0] != 0U || in[1] != 0U || in[2] != 0U || in[3] > 3U || in[4] != 0U || in[5] != 0U || in[6] != 0U || in[7] > HOLD_FRAMES + 1U) return 1;
  st.options = in[3];
  st.hold = in[7];
  beach = 0U;   /* recognised again at the next frame end */
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 0U, SEGA_MOD_PLATFORM, "beyond-oasis-enhanced", 1U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
