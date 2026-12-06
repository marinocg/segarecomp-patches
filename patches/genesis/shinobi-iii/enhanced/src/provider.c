/* Shinobi III: Return of the Ninja Master (Genesis, USA): genuine widescreen for ONE exact image, ONE native ABI 2 provider (strict C11).
 *
 * The picture stays the game's native 320 pixels; the host presents the VDP planes and the sprites the game already submitted beyond it. This provider only (1) declares the scene it has verified and (2) tells the host
 * where the picture sits in the wider view (product ADR 0315), as a pure function of the game's own camera and the camera clamp record the game's follow code uses. It writes no guest memory and creates no object: enemy
 * creation, collision, timing and progression are the game's own.
 *
 * Work-RAM facts of this one image (read-only; nothing is read from the cartridge): the camera is a pair of longs, x at 0xE000 and y at 0xE004 (the integer part is the high word); the clamp record at 0x0148 holds
 * min x, max x, min y, max y (words) and the code at ROM 0x1C38 clamps the camera to it. The scene is declared only while the record equals the verified Round 1 record (x 0..3776, y -24..288) and the camera lies inside it;
 * every other record (other rounds, menus, round cards, cutscenes, transitions) is left to the host's original presentation.
 *
 * Options (the only code that changes the game; every one is OFF in every session and after every reset and is switched only while a stage runs, verified for widescreen or not). They are chosen with the chord A+B+C of pad 1 held for HOLD_FRAMES guest
 * frames together with ONE direction, evaluated when the hold completes (an edge, once per hold): Left = auto-repeat attack (B held is delivered as B pressed every other guest frame), Right = B and C swapped, Down = reduced damage
 * (half of the life segments lost are kept, with the odd one carried: single-segment hits alternate between costing one and nothing), Up = Practice restore (once: life to its maximum, shuriken to at least 50, ninjutsu to at least 1; the game's own HUD redraw shows it). While the chord is held the game sees neither the
 * chord nor the direction. Facts (work RAM of this image, found by a state difference and one confirmed write): the player's resources are bytes at 0x37CF (shuriken), 0x37D0 (ninjutsu), 0x37E9 (life segments, the byte the game's damage code reads and writes), 0x37E8 (their maximum) and 0x37D2 (the HUD block's copy of the life).
 * The selected options live in the mod state (save states, rewind and replay carry them). The only guest writes are the declared ranges of mod.toml, made by the reduced-damage option and the restore. */
#include <segarecomp_mod_genesis.h>

#define CAM_X 0xE000U
#define CAM_Y 0xE004U
#define REC_MINX 0x0148U
#define REC_MAXX 0x014AU
#define REC_MINY 0x014CU
#define REC_MAXY 0x014EU
#define CAM_SLACK 16
#define STAGE_ROUND 0x37A6U
#define STAGE_ACT 0x37A8U
#define STAGE_SUB 0x37AAU
#define PICTURE_W 320
#define RAMP_DEN 6
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define CHORD (BTN_A | BTN_B | BTN_C)
#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define DPAD (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)
#define HOLD_FRAMES 8U
#define OPT_REPEAT 1U
#define OPT_SWAP 2U
#define OPT_DAMAGE 4U
#define SHURIKEN 0x37CFU
#define NINJUTSU 0x37D0U
#define LIFE 0x37E9U        /* the life segments the game's own code reads and writes */
#define LIFE_MAX 0x37E8U
#define LIFE_SHOWN 0x37D2U  /* the copy the HUD block keeps (kept consistent so the bar redraws at once) */
#define SHURIKEN_FLOOR 50U
#define TOAST_FRAMES 120U
static const char *const toast_text[8] = {"", "AUTO-REPEAT ON", "AUTO-REPEAT OFF", "B/C SWAP ON", "B/C SWAP OFF", "HALF DAMAGE ON", "HALF DAMAGE OFF", "RESTORED"};

typedef struct VerifiedScene { uint32_t round, act, sub, min_x, max_x, min_y, max_y; const char *name; } VerifiedScene;
/* The stage classes verified at 16:9 (README, "Widescreen coverage"): both planes' margin cells equal the same world cells where they became visible after the camera moved (horizontal and vertical motion), and the composed frames were inspected. */
static const VerifiedScene scenes[] = {
  {0U, 0U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-0-0-0"},
  {0U, 0U, 1U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-0-0-1"},
  {0U, 1U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-0-1-0"},
  {0U, 1U, 1U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-0-1-1"},
  {0U, 2U, 0U, 0x0000U, 0x00C0U, 0x0120U, 0x0120U, "stage-0-2-0"},
  {1U, 0U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-1-0-0"},
  {1U, 1U, 0U, 0x0000U, 0x08C0U, 0xFFE8U, 0x0120U, "stage-1-1-0"},
  {2U, 0U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-2-0-0"},
  {2U, 0U, 1U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-2-0-1"},
  {2U, 1U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-2-1-0"},
  {3U, 0U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-3-0-0"},
  {3U, 1U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-3-1-0"},
  {3U, 1U, 1U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-3-1-1"},
  {3U, 2U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-3-2-0"},
  {4U, 0U, 0U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-4-0-0"},
  {4U, 0U, 1U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-4-0-1"},
  {4U, 1U, 0U, 0x0000U, 0x06C0U, 0xFFE8U, 0x0120U, "stage-4-1-0"},
  {4U, 1U, 1U, 0x0000U, 0x06C0U, 0xFFE8U, 0x0120U, "stage-4-1-1"},
  {5U, 1U, 0U, 0x0000U, 0x00C0U, 0xFFE8U, 0x0120U, "stage-5-1-0"},
  {5U, 1U, 1U, 0x0000U, 0x02C0U, 0xFFE8U, 0x0120U, "stage-5-1-1"},
  {6U, 0U, 0U, 0x0000U, 0x0AC0U, 0xFFE8U, 0x0120U, "stage-6-0-0"},
  {6U, 1U, 1U, 0x0000U, 0x0EC0U, 0xFFE8U, 0x0120U, "stage-6-1-1"},
};
#define SCENE_COUNT ((uint32_t)(sizeof scenes / sizeof scenes[0]))

typedef struct ModState {
  uint32_t options;     /* OPT_* bits; 0 = original */
  uint32_t hold;        /* consecutive frames the chord has been held (saturates at HOLD_FRAMES + 1: the action fires once, when it reaches HOLD_FRAMES) */
  uint32_t prev_life;   /* life segments at the previous frame end of a verified scene, 0xFF = unknown (a frame outside a verified scene resets it) */
  uint32_t restores;    /* completed practice restores since reset (kept in the save state) */
  uint32_t toast;       /* frames left of the option notice (presentation; saved so that rewind and replay show the same) */
  uint32_t toast_msg;   /* which notice: 1..7 */
  uint32_t carry;       /* reduced damage: 0 or 1 lost segment not yet charged (kept in the save state) */
  uint32_t fire;        /* the restore chord completed at `input`; the write happens at `post-input` (guest memory is not writable at `input`) */
} ModState;   /* the view itself has no state: it is a pure function of the guest's camera */
static ModState st;
static void notify(uint32_t opt_bit, uint32_t base) { st.toast = TOAST_FRAMES; st.toast_msg = (st.options & opt_bit) != 0U ? base : base + 1U; }
static uint32_t scene_idx;        /* 0 = nothing verified this frame, else 1 + the index in `scenes` */
static int32_t range_x, cam_x;    /* the clamp record's x span and the camera at the latest frame end */
static uint32_t margin_learnt;    /* per-side margin of the host's latest produced frame (0 = none / no extension) */

static int rd(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }

/* A stage is running when the clamp record is a real one (a positive x span) and the camera lies inside it: the title, menus and the first round card leave the record zeroed. */
static uint32_t read_record(const SegaModHost *h, uint32_t *minx, uint32_t *maxx, uint32_t *miny, uint32_t *maxy, uint32_t *cx) {
  uint32_t cy;
  if (rd(h, REC_MINX, 2U, minx) || rd(h, REC_MAXX, 2U, maxx) || rd(h, REC_MINY, 2U, miny) || rd(h, REC_MAXY, 2U, maxy) || rd(h, CAM_X, 2U, cx) || rd(h, CAM_Y, 2U, &cy)) return 0U;
  if (!(*maxx > *minx && *maxx <= 0x2000U)) return 0U;
  {   /* the camera may sit a few pixels outside its record while the follow code catches up (seen at a stage start): up to CAM_SLACK is tolerated and clamped, anything further is not a running stage */
    const int32_t c = (int32_t)(int16_t)*cx, lo = (int32_t)*minx, hi = (int32_t)*maxx;
    if (c < lo - CAM_SLACK || c > hi + CAM_SLACK) return 0U;
    *cx = (uint32_t)(c < lo ? lo : (c > hi ? hi : c));
  }
  return 1U;
}

static uint32_t playing(const SegaModHost *h) { uint32_t a, b, c, d, e; return read_record(h, &a, &b, &c, &d, &e); }

static uint32_t classify(const SegaModHost *h, int32_t *range, int32_t *cam) {
  uint32_t minx, maxx, miny, maxy, cx, r, a, sub, i;
  if (!read_record(h, &minx, &maxx, &miny, &maxy, &cx) || rd(h, STAGE_ROUND, 1U, &r) || rd(h, STAGE_ACT, 1U, &a) || rd(h, STAGE_SUB, 1U, &sub)) return 0U;
  for (i = 0U; i < SCENE_COUNT; ++i) {
    const VerifiedScene *s = &scenes[i];
    if (r == s->round && a == s->act && sub == s->sub && minx == s->min_x && maxx == s->max_x && miny == s->min_y && maxy == s->max_y) {
      *range = (int32_t)(maxx - minx);
      *cam = (int32_t)(cx - minx);
      return i + 1U;
    }
  }
  return 0U;
}

/* The columns of the planned total (2 * margin) left of the picture, a pure function of the camera (replay, rewind and load see the same value for the same camera): aligned left at the level's first column, centred in
 * the middle, aligned right at the last one, with a slow ramp (at most 1/RAMP_DEN pixel per camera pixel) so the guest's parallax layers do not drift visibly. */
static int32_t placement(int32_t cam, int32_t range, int32_t margin) {
  int64_t zone, lo, hi;
  if (cam < 0) cam = 0;
  if (range < 2 * margin) return cam < margin ? cam : margin;
  if (cam > range) cam = range;
  zone = range / 2 < (int64_t)RAMP_DEN * margin ? range / 2 : (int64_t)RAMP_DEN * margin;
  lo = cam < zone ? cam : zone;
  hi = range - cam < zone ? range - cam : zone;
  return (int32_t)(((int64_t)margin * lo) / zone + (int64_t)margin - ((int64_t)margin * hi) / zone);
}

static int wr(const SegaModHost *h, uint32_t offset, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, 1U, value); }

/* Practice restore: only while the resources read as a running player's (maximum 16 or less, life within it). */
static void restore(const SegaModHost *h) {
  uint32_t life = 0U, max = 0U, shuriken = 0U, ninjutsu = 0U;
  if (rd(h, LIFE, 1U, &life) || rd(h, LIFE_MAX, 1U, &max) || rd(h, SHURIKEN, 1U, &shuriken) || rd(h, NINJUTSU, 1U, &ninjutsu)) return;
  if (max == 0U || max > 16U || life > max || life == 0U) return;   /* a dead player (0 segments) is not revived: that would change progression */
  if (wr(h, LIFE, max) != 0) return;
  (void)wr(h, LIFE_SHOWN, max);
  if (shuriken < SHURIKEN_FLOOR) (void)wr(h, SHURIKEN, SHURIKEN_FLOOR);
  if (ninjutsu < 1U) (void)wr(h, NINJUTSU, 1U);
  st.prev_life = max;
  ++st.restores;
  st.toast = TOAST_FRAMES; st.toast_msg = 7U;
}

/* `input`: sample of player 1. Only inside a verified scene is anything changed. */
static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, out;
  if (st.toast != 0U) --st.toast;
  const uint32_t valid = playing(h);
  if (h->input_get(1U, &pad) != 0) return;
  if (valid == 0U) { st.hold = 0U; return; }
  if ((pad & CHORD) == CHORD) {
    if (st.hold <= HOLD_FRAMES) ++st.hold;
    if (st.hold == HOLD_FRAMES) {
      const uint32_t d = pad & DPAD;
      if (d == BTN_LEFT) { st.options ^= OPT_REPEAT; notify(OPT_REPEAT, 1U); }
      else if (d == BTN_RIGHT) { st.options ^= OPT_SWAP; notify(OPT_SWAP, 3U); }
      else if (d == BTN_DOWN) { st.options ^= OPT_DAMAGE; notify(OPT_DAMAGE, 5U); }
      else if (d == BTN_UP) st.fire = 1U;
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
  if ((st.options & OPT_REPEAT) != 0U && (h->frame & 1U) != 0U) out &= ~BTN_B;   /* auto-repeat: the attack button is released on every odd guest frame while it is held */
  if (out != pad) (void)h->input_set(1U, out);
}

static void post_input(const SegaModHost *h) {
  if (st.fire != 0U) { st.fire = 0U; restore(h); }
}

/* Reduced damage: a drop of d segments between two frame ends of a verified scene is written back as a drop of (carry + d) / 2, the remainder (0 or 1) is carried to the next drop. */
static void assist(const SegaModHost *h) {
  uint32_t life = 0U, max = 0U;
  if (rd(h, LIFE, 1U, &life) || rd(h, LIFE_MAX, 1U, &max) || max == 0U || max > 16U || life > max) { st.prev_life = 0xFFU; return; }
  if ((st.options & OPT_DAMAGE) != 0U && st.prev_life <= 16U && life < st.prev_life && life != 0U) {   /* a drop to 0 (a lethal hit, a fall, the game's own death sequence) is never touched */
    const uint32_t d = st.prev_life - life, charged = (st.carry + d) / 2U, kept = st.prev_life - charged;
    if (kept == life || (wr(h, LIFE, kept) == 0 && wr(h, LIFE_SHOWN, kept) == 0)) { life = kept; st.carry = (st.carry + d) % 2U; }
  }
  st.prev_life = life;
}

static void provider_frame_end(const SegaModHost *h) {
  scene_idx = classify(h, &range_x, &cam_x);
  if (playing(h) != 0U) assist(h); else st.prev_life = 0xFFU;
}

/* The option notice, drawn into the host's fixed HUD overlay: 128 x 256 pixels from the picture's top-left corner, and nothing outside it is shown, so every box and line stays within x 0..127
 * (a notice centred across the 320-pixel picture was clipped to its first characters). Bottom-left of the picture: one line for two seconds after a change, and the option list while the chord is held.
 * Nothing is drawn otherwise; the game's HUD is never covered. */
static void draw_notice(const SegaModHost *h, const SegaGenesisRenderApi *render) {
  (void)h;
  if (render->overlay_rect == NULL || render->overlay_text == NULL) return;
  if (st.hold != 0U && st.hold < HOLD_FRAMES + 1U) {   /* the option list: four lines, at most 13 characters (112 pixels with the box) */
    const char *rows[4];
    uint32_t i;
    rows[0] = (st.options & OPT_REPEAT) ? "<REPEAT ON" : "<REPEAT OFF";
    rows[1] = (st.options & OPT_SWAP) ? ">B/C SWAP ON" : ">B/C SWAP OFF";
    rows[2] = (st.options & OPT_DAMAGE) ? "vHALF DMG ON" : "vHALF DMG OFF";
    rows[3] = "^RESTORE";
    (void)render->overlay_rect(0, 166, 112, 52, 0x000000B0U);
    for (i = 0U; i < 4U; ++i) { uint32_t n = 0U; while (rows[i][n] != 0) ++n; (void)render->overlay_text(4, 168 + 12 * (int32_t)i, rows[i], n, 0xFFFFFFFFU); }
  } else if (st.toast != 0U && st.toast_msg >= 1U && st.toast_msg <= 7U) {   /* one line, at most 15 characters (128 pixels with the box) */
    const char *t = toast_text[st.toast_msg];
    uint32_t n = 0U;
    while (t[n] != 0 && n < 15U) ++n;
    (void)render->overlay_rect(0, 206, (int32_t)n * 8 + 8, 12, 0x000000B0U);
    (void)render->overlay_text(4, 208, t, n, 0xFFFFFFFFU);
  }
}

static void provider_render(const SegaModHost *h) {
  uint32_t m = 0U;
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  if (features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  draw_notice(h, render);
  if (scene_idx == 0U) return;
  { const char *n = scenes[scene_idx - 1U].name; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
  if (render->view_margin != NULL && render->view_left != NULL && render->view_margin(&m) == 0) {
    margin_learnt = m;
    if (m != 0U) (void)render->view_left((uint32_t)placement(cam_x, range_x, (int32_t)m), m);
  }
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { scene_idx = 0U; margin_learnt = 0U; st.options = 0U; st.hold = 0U; st.prev_life = 0xFFU; st.restores = 0U; st.fire = 0U; st.carry = 0U; st.toast = 0U; st.toast_msg = 0U; }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) provider_frame_end(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  const uint32_t v[8] = {st.options, st.hold, st.prev_life, st.restores, st.fire, st.carry, st.toast, st.toast_msg};
  uint32_t i;
  (void)state;
  if (cap < 32U) return 1;
  for (i = 0U; i < 32U; ++i) out[i] = (uint8_t)(v[i / 4U] >> (24U - 8U * (i % 4U)));
  *len = 32U;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  uint32_t v[8], i;
  (void)state;
  if (len != 32U) return 1;
  for (i = 0U; i < 8U; ++i) v[i] = ((uint32_t)in[4U * i] << 24U) | ((uint32_t)in[4U * i + 1U] << 16U) | ((uint32_t)in[4U * i + 2U] << 8U) | (uint32_t)in[4U * i + 3U];
  if (v[0] > 7U || v[1] > HOLD_FRAMES + 1U || (v[2] > 16U && v[2] != 0xFFU) || v[4] > 1U || v[5] > 1U || v[6] > TOAST_FRAMES || v[7] > 7U) return 1;
  st.options = v[0];
  st.hold = v[1];
  st.prev_life = v[2];
  st.restores = v[3];
  st.fire = v[4];
  st.carry = v[5];
  st.toast = v[6];
  st.toast_msg = v[7];
  scene_idx = 0U;   /* rebuilt from guest RAM at the next frame end */
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 0U, SEGA_MOD_PLATFORM, "shinobi-iii-enhanced", 1U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
