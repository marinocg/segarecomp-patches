/* Beyond Oasis (Genesis, USA): widescreen for the verified maps, drawn arcades everywhere else, the health gauge in the view's corner, an options menu and rumble, ONE native ABI 2 provider (strict C11).
 *
 * Widescreen (authored scenery): the picture stays the game's native 320 pixels. The game draws only the cells around the picture, so the plane columns beside it hold another map's leftovers; this provider
 * rebuilds them from the map the game decompressed into work RAM (see "Authored scenery" below) and hands them to the host as scenery windows, and the host composites the sprites the game already
 * submitted. Nothing is copied into the package: every word comes from the running game's own RAM. A map is declared only when it is in the verified list, the player has hit points (work RAM 0x1A72 > 0:
 * zero on the game-over, title and slot screens) and the produced frame passes the self-check. Every other screen gets this package's own drawn ARCADES beside the picture (procedural art, following the brightness
 * of the game's palette). The current map is the word at work RAM 0x0E40 (region in the high byte, map in the low byte; the game's own map-entry routine stores it). The scene id is the map's region.
 *
 * Health gauge: the game draws it as six sprites at one edge of the picture, the one farther from the hero, and a boss's gauge at the other. WIDE (the default) leaves those out and draws the same pixels at the same edges of the view; CLASSIC keeps them where the game puts them.
 *
 * Options menu: START opens the game's own item ring and stops the game; START held (or held again in the ring) opens this package's menu over it. RESUME closes both. The older chords remain: A+B+C of pad 1 held
 * for HOLD_FRAMES guest frames together with ONE direction, evaluated when the hold completes (an edge, once per hold): Left = auto-repeat B (B held is delivered as B pressed every other guest frame), Right = B and C
 * swapped, Down = half damage (half of the hit points lost are kept, the odd one carried), Up = restore (once: hit points to their maximum; a player at 0 is never revived). A short notice shows a change for two
 * seconds, and the option list while the chord is held. The options live in the mod state (save states, rewind and replay carry them) and every option that changes the game is OFF in every session and after every reset.
 *
 * Rumble: a hit, a defeat and a recovery, read from the hit points at the frame end. Requests only: nothing in the game depends on them.
 *
 * Guest writes: ONLY the restore and the damage options, all OFF by default, write one declared word (the player's hit points, 0x1A72). The package has no access to the cartridge SRAM: the game's own save
 * routine is the only writer of the battery save. */
#include <segarecomp_mod_genesis.h>
#include <stddef.h>

#define AREA_W0 0x0E40U   /* the current map: region << 8 | map */
#define AREA_W1 0x173CU
#define AREA_W2 0x1D1AU
#define PLAYER_HP 0x1A72U
#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define BTN_START 0x80U
#define CHORD (BTN_A | BTN_B | BTN_C)
#define DPAD (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)
#define HOLD_FRAMES 8U
#define OPT_REPEAT 1U
#define OPT_SWAP 2U
#define OPT_DAMAGE 4U
#define OPT_NODMG 8U
#define PLAYER_HP_MAX 0x1A70U   /* the maximum, the word before the hit points (the status screen shows hp / max) */
#define TOAST_FRAMES 120U
#define RING_OPEN 0x185DU       /* not zero while the item ring has the game stopped */
#define HUD_WIDE 0U
#define HUD_CLASSIC 1U
#define START_HOLD 24U          /* START held this long opens the options menu */
#define RING_IDLE (START_HOLD + 1U)   /* the ring is open and START is up */
#define RING_WAIT 12U           /* frames the ring may take to open after the press */
#define RESUME_FRAMES 30U       /* after the menu sends START, a ring still open this many frames later reopens the menu */

typedef struct ModState {
  uint32_t options;   /* OPT_* bits; 0 = original */
  uint32_t hold;      /* consecutive frames the chord has been held (saturates at HOLD_FRAMES + 1: the action fires once) */
  uint32_t prev_hp;   /* hit points at the previous frame end with a map loaded, 0xFFFF = unknown */
  uint32_t carry;     /* reduced damage: hit points lost but not yet charged (0 or the odd remainder) */
  uint32_t fire;      /* the restore chord completed at `input`; the write happens at `post-input` */
  uint32_t toast;     /* frames left of the option notice */
  uint32_t toast_msg; /* which notice: 1..7 */
  uint32_t hud;       /* HUD_WIDE / HUD_CLASSIC */
  uint32_t rumble;    /* 0/1 */
  uint32_t menu;      /* 1: the options menu is open */
  uint32_t cursor;
  uint32_t prev;      /* the pad at the previous input */
  uint32_t suppress;  /* buttons withheld until they are released */
  uint32_t held;      /* START: 0 nothing, 1..START_HOLD counting from play, RING_IDLE in the ring, above: counting in the ring */
  uint32_t resume_wait;
} ModState;
static ModState st;
#define STATE_WORDS 15U
static void state_reset(void) {
  st.options = 0U; st.hold = 0U; st.prev_hp = 0xFFFFU; st.carry = 0U; st.fire = 0U; st.toast = 0U; st.toast_msg = 0U;
  st.hud = HUD_WIDE; st.rumble = 1U; st.menu = 0U; st.cursor = 0U; st.prev = 0U; st.suppress = 0U; st.held = 0U; st.resume_wait = 0U;
}
static const char *const toast_text[8] = {"", "AUTO-REPEAT ON", "AUTO-REPEAT OFF", "B/C SWAP ON", "B/C SWAP OFF", "HALF DAMAGE ON", "HALF DAMAGE OFF", "RESTORED"};
static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | p[1]; }
static void notify(uint32_t opt_bit, uint32_t base) { st.toast = TOAST_FRAMES; st.toast_msg = (st.options & opt_bit) != 0U ? base : base + 1U; }

static int rd(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }

static uint32_t area_words(const SegaModHost *h, uint32_t *a, uint32_t *b, uint32_t *c) {
  return rd(h, AREA_W0, 2U, a) == 0 && rd(h, AREA_W1, 2U, b) == 0 && rd(h, AREA_W2, 2U, c) == 0 ? 1U : 0U;
}

static uint32_t map_loaded(const SegaModHost *h) {
  uint32_t a = 0U, b = 0U, c = 0U;
  return area_words(h, &a, &b, &c) != 0U && a != 0U && c != 0U ? 1U : 0U;
}

static const uint16_t verified_maps[] = {0x0001U, 0x0002U, 0x0003U, 0x0004U, 0x0005U, 0x0006U, 0x0008U, 0x0009U, 0x000AU, 0x000BU, 0x000CU, 0x000DU, 0x000EU, 0x000FU, 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0014U, 0x0015U, 0x0016U, 0x0017U, 0x0018U, 0x001AU, 0x001BU, 0x001CU, 0x0101U, 0x0102U, 0x0108U, 0x0109U, 0x0200U, 0x0201U, 0x0202U, 0x0203U, 0x0204U, 0x0205U, 0x0206U, 0x0207U, 0x0208U, 0x0300U, 0x0301U, 0x0302U, 0x0303U, 0x0304U, 0x0305U, 0x0306U, 0x0400U, 0x0500U, 0x0501U, 0x0502U, 0x0503U, 0x0504U, 0x0505U, 0x0506U, 0x0507U, 0x0508U, 0x0509U, 0x050AU, 0x050BU, 0x050CU, 0x050DU, 0x050EU, 0x0600U, 0x0601U, 0x0602U, 0x0603U, 0x0604U, 0x0605U, 0x0606U, 0x0607U, 0x0608U, 0x0609U, 0x060AU, 0x060BU, 0x060CU, 0x060DU, 0x060EU, 0x060FU, 0x0610U, 0x0700U, 0x0701U, 0x0702U, 0x0703U, 0x0704U, 0x0705U, 0x0800U, 0x0801U, 0x0802U, 0x0803U, 0x0804U, 0x0805U, 0x0806U, 0x0900U, 0x0901U, 0x0902U, 0x0903U, 0x0904U, 0x0905U, 0x0906U, 0x0907U, 0x0908U, 0x0909U, 0x090AU, 0x090BU, 0x090CU, 0x0A00U, 0x0A01U, 0x0A02U, 0x0A03U, 0x0A04U, 0x0A05U, 0x0A06U, 0x0A07U, 0x0A08U, 0x0A09U, 0x0A0AU, 0x0A0BU, 0x0A0CU, 0x0A0DU, 0x0A0EU, 0x0A0FU, 0x0A10U, 0x0A11U, 0x0A12U, 0x0B00U, 0x0B01U, 0x0B03U, 0x0B04U, 0x0B05U, 0x0B06U, 0x0B07U, 0x0B08U, 0x0B09U, 0x0B0AU, 0x0B0BU, 0x0B0CU, 0x0B0DU, 0x0B0EU, 0x0C00U, 0x0C01U, 0x0C02U, 0x0C03U, 0x0C04U, 0x0C05U, 0x0C06U, 0x0C07U, 0x0C08U, 0x0C09U, 0x0C0AU, 0x0C0BU, 0x0C0CU, 0x0C0DU, 0x0C0EU, 0x0C0FU, 0x0C10U, 0x0C11U, 0x0C12U, 0x0C13U, 0x0C14U, 0x0C15U, 0x0C16U, 0x0C17U, 0x0E00U, 0x0E01U, 0x0E02U, 0x0E03U, 0x0E04U, 0x0F00U, 0x0F01U, 0x1000U, 0x1100U, 0x1101U, 0x1300U, 0x1400U};
#define VERIFIED_COUNT ((uint32_t)(sizeof verified_maps / sizeof verified_maps[0]))

static uint32_t alive(const SegaModHost *h) { uint32_t hp = 0U; return rd(h, PLAYER_HP, 2U, &hp) == 0 && hp != 0U ? 1U : 0U; }


/* ---- Rumble: presentation only; the requests change nothing in the game and are not part of the mod state (the option is) ---- */
#define UNKNOWN 0xFFFFFFFFUL
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_seen_hp = UNKNOWN;
static uint32_t g_rumbling;       /* 1 while a non-zero request may still be running */

static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}

/* A reset or a loaded state: the remembered word belongs to another moment (nothing is replayed from it). */
static void rumble_forget(void) { g_seen_hp = UNKNOWN; g_rumble_cue = 0U; }

static void rumble_events(const SegaModHost *h, uint32_t stopped) {
  uint32_t hp = 0U;
  const uint32_t ok = map_loaded(h) != 0U && rd(h, PLAYER_HP, 2U, &hp) == 0 && hp <= 999U ? 1U : 0U;
  if (st.rumble == 0U || st.menu != 0U || stopped != 0U) {   /* silence; the events seen meanwhile are not replayed */
    if (g_rumbling != 0U) rumble(h, 0U, 0U, 0U);
    if (g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }
  } else if (ok != 0U && g_seen_hp != UNKNOWN && g_seen_hp != 0U) {
    if (hp == 0U) rumble(h, 65535U, 32000U, 600U);                              /* a defeat */
    else if (hp < g_seen_hp) rumble(h, 42000U, 60000U, 200U);                   /* a hit */
    else if (hp > g_seen_hp + 1U) rumble(h, 6000U, 26000U, 90U);                /* a recovery (the slow one point at a time stays silent) */
  }
  g_rumble_cue = 0U;
  g_seen_hp = ok != 0U ? hp : UNKNOWN;
}

/* ---- The options menu ---- */
enum { ITEM_RESUME, ITEM_HUD, ITEM_RUMBLE, ITEM_REPEAT, ITEM_SWAP, ITEM_DAMAGE, ITEM_RESTORE, MENU_ITEMS };

static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.held = 0U; st.suppress = pad; st.resume_wait = 1U;
  return BTN_START;   /* the game's own way out of its ring: one START press after the zero pad the menu delivered */
}

static void step_damage(uint32_t back) {   /* NORMAL, HALF, NONE */
  const uint32_t now = (st.options & OPT_NODMG) != 0U ? 2U : (st.options & OPT_DAMAGE) != 0U ? 1U : 0U, next = (now + (back != 0U ? 2U : 1U)) % 3U;
  st.options &= ~(OPT_DAMAGE | OPT_NODMG);
  if (next == 1U) st.options |= OPT_DAMAGE; else if (next == 2U) st.options |= OPT_NODMG;
  st.carry = 0U;
}

static uint32_t menu_input(uint32_t pad, uint32_t edge) {
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) != 0U) {
    const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U;
    switch (st.cursor) {
      case ITEM_RESUME: if (confirm != 0U) return menu_resume(pad); break;
      case ITEM_HUD: st.hud ^= 1U; break;
      case ITEM_RUMBLE: st.rumble ^= 1U; if (st.rumble != 0U) g_rumble_cue = 1U; break;
      case ITEM_REPEAT: st.options ^= OPT_REPEAT; break;
      case ITEM_SWAP: st.options ^= OPT_SWAP; break;
      case ITEM_DAMAGE: step_damage((edge & BTN_LEFT) != 0U ? 1U : 0U); break;
      default: if (confirm != 0U) st.fire = 1U; break;
    }
  }
  return 0U;   /* the stopped game sees no button while the menu is open */
}

/* START opens the game's ring at once; held on, it opens the menu. In the open ring a tap still closes it (delivered on release) and a hold opens the menu. Returns the pad to deliver. */
static uint32_t start_button(const SegaModHost *h, uint32_t pad, uint32_t edge) {
  uint32_t ring = 0U;
  if (rd(h, RING_OPEN, 1U, &ring) != 0) return pad;
  if (st.held == 0U) { if ((edge & BTN_START) != 0U && ring == 0U && st.resume_wait == 0U) st.held = 1U; return pad; }
  if (ring == 0U && (st.held > RING_WAIT)) { st.held = 0U; return pad; }   /* the ring did not open, or the game closed it */
  if (st.held < RING_IDLE) {
    if ((pad & BTN_START) == 0U) { st.held = ring != 0U ? RING_IDLE : st.held + 1U; return pad; }
    if (++st.held < START_HOLD || ring == 0U) return pad;
  } else {
    if (st.held == RING_IDLE) { if ((edge & BTN_START) == 0U) return pad; ++st.held; return pad & ~BTN_START; }
    if ((pad & BTN_START) == 0U) { st.held = 0U; return pad | BTN_START; }   /* a tap: the game closes its ring */
    if (++st.held < RING_IDLE + START_HOLD) return pad & ~BTN_START;
  }
  st.held = 0U; st.menu = 1U; st.cursor = 0U;
  return 0U;
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, out, edge;
  if (st.toast != 0U) --st.toast;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  if (st.menu != 0U) { (void)h->input_set(1U, menu_input(pad, edge)); return; }
  out = pad;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if (map_loaded(h) == 0U || alive(h) == 0U) { st.hold = 0U; st.held = 0U; if (out != pad) (void)h->input_set(1U, out); return; }
  if ((out & CHORD) == CHORD) {
    if (st.hold <= HOLD_FRAMES) ++st.hold;
    if (st.hold == HOLD_FRAMES) {
      const uint32_t d = pad & DPAD;
      if (d == BTN_LEFT) { st.options ^= OPT_REPEAT; notify(OPT_REPEAT, 1U); }
      else if (d == BTN_RIGHT) { st.options ^= OPT_SWAP; notify(OPT_SWAP, 3U); }
      else if (d == BTN_DOWN) { st.options = (st.options ^ OPT_DAMAGE) & ~OPT_NODMG; notify(OPT_DAMAGE, 5U); }
      else if (d == BTN_UP) st.fire = 1U;
    }
    (void)h->input_set(1U, out & ~(CHORD | DPAD));
    return;
  }
  st.hold = 0U;
  out = start_button(h, out, edge & out);
  if (st.menu == 0U) {
    const uint32_t from = out;
    if ((st.options & OPT_SWAP) != 0U) {
      out &= ~(BTN_B | BTN_C);
      if ((from & BTN_B) != 0U) out |= BTN_C;
      if ((from & BTN_C) != 0U) out |= BTN_B;
    }
    if ((st.options & OPT_REPEAT) != 0U && (h->frame & 1U) != 0U) out &= ~BTN_B;   /* auto-repeat: B is released on every odd guest frame while it is held */
  }
  if (out != pad) (void)h->input_set(1U, out);
}

/* ---- Practice and reduced damage: the only guest writes (one declared word, the player's hit points at 0x1A72; the game copies it to its gauge) ---- */
static int hp_read(const SegaModHost *h, uint32_t *hp, uint32_t *max) { return rd(h, PLAYER_HP, 2U, hp) == 0 && rd(h, PLAYER_HP_MAX, 2U, max) == 0 && *max != 0U && *max <= 999U && *hp <= *max ? 1 : 0; }

static void post_input(const SegaModHost *h) {
  uint32_t hp = 0U, max = 0U;
  if (st.fire == 0U) return;
  st.fire = 0U;
  if (map_loaded(h) == 0U || !hp_read(h, &hp, &max) || hp == 0U) return;   /* a player at 0 is never revived */
  if (hp == max || h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, PLAYER_HP, 2U, max) == 0) { st.prev_hp = max; st.toast = TOAST_FRAMES; st.toast_msg = 7U; }
}

static void assist(const SegaModHost *h) {
  uint32_t hp = 0U, max = 0U;
  if (map_loaded(h) == 0U || !hp_read(h, &hp, &max)) { st.prev_hp = 0xFFFFU; return; }
  if ((st.options & OPT_NODMG) != 0U && st.prev_hp <= max && hp < st.prev_hp && hp != 0U) {
    if (h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, PLAYER_HP, 2U, st.prev_hp) == 0) hp = st.prev_hp;
  } else if ((st.options & OPT_DAMAGE) != 0U && st.prev_hp <= max && hp < st.prev_hp && hp != 0U) {
    const uint32_t d = st.prev_hp - hp, charged = (st.carry + d) / 2U, kept = st.prev_hp - charged;
    if (kept == hp || h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, PLAYER_HP, 2U, kept) == 0) { hp = kept; st.carry = (st.carry + d) % 2U; }
  }
  st.prev_hp = hp;
}

static void frame_end(const SegaModHost *h) {
  uint32_t ring = 0U;
  assist(h);
  if (rd(h, RING_OPEN, 1U, &ring) != 0) return;
  rumble_events(h, ring);
  if (st.menu != 0U) { if (ring == 0U || map_loaded(h) == 0U) st.menu = 0U; }   /* the ring closed another way: so does the menu */
  else if (st.resume_wait != 0U) {
    if (ring == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ---- Layers and text ---- */

static uint32_t g_layers, g_layer_px;   /* at most four layers a frame, sharing 65536 pixels: the arcades, the gauge, then the menu or a notice */

static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (g_layers >= 4U || g_layer_px + w * h > 65536U) return 0U;
  if (r->overlay_layer_bitmap(g_layers + 1U, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(g_layers + 1U) != 0) return 0U;
  g_layer_px += w * h;
  return ++g_layers;
}
#define MENU_W 196
#define MENU_H 138
static uint8_t g_menu[MENU_W * MENU_H * 4];
static uint8_t *g_buf = g_menu;
static int32_t g_bw = MENU_W, g_bh = MENU_H;
/* A 5 x 7 pixel font (this package's own), one byte per row, bit 4 = the left column. */
static const char k_glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789<>/-:.+'";
static const uint8_t k_glyphs[][7] = {
  {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
  {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 2, 18, 12}, {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
  {17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
  {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4}, {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4}, {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
  {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}, {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14}, {14, 17, 1, 2, 4, 8, 31}, {31, 2, 4, 2, 1, 17, 14},
  {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14}, {6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8}, {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
  {2, 4, 8, 16, 8, 4, 2}, {8, 4, 2, 1, 2, 4, 8}, {1, 2, 2, 4, 8, 8, 16}, {0, 0, 0, 31, 0, 0, 0}, {0, 12, 12, 0, 12, 12, 0}, {0, 0, 0, 0, 0, 12, 12}, {0, 4, 4, 31, 4, 4, 0}, {4, 4, 8, 0, 0, 0, 0}};

static void put(int32_t x, int32_t y, uint32_t rgba) {
  uint8_t *d;
  if (x < 0 || y < 0 || x >= g_bw || y >= g_bh) return;
  d = g_buf + ((size_t)y * (size_t)g_bw + (size_t)x) * 4U;
  d[0] = (uint8_t)(rgba >> 24); d[1] = (uint8_t)(rgba >> 16); d[2] = (uint8_t)(rgba >> 8); d[3] = (uint8_t)rgba;
}

static void fill(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) { int32_t i, j; for (j = 0; j < h; ++j) for (i = 0; i < w; ++i) put(x + i, y + j, rgba); }

/* Blends `rgba` (straight alpha) over the buffer's own pixels (they stay as opaque as they were). */
static void tint(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) {
  const uint32_t a = rgba & 0xFFU;
  int32_t i, j, k;
  for (j = y; j < y + h; ++j)
    for (i = x; i < x + w; ++i) {
      uint8_t *d;
      if (i < 0 || j < 0 || i >= g_bw || j >= g_bh) continue;
      d = g_buf + ((size_t)j * (size_t)g_bw + (size_t)i) * 4U;
      for (k = 0; k < 3; ++k) d[k] = (uint8_t)((d[k] * (255U - a) + ((rgba >> (24 - 8 * k)) & 0xFFU) * a + 127U) / 255U);
    }
}

static int32_t text_w(const char *s, int32_t scale) { int32_t n = 0; while (s[n] != 0) ++n; return n == 0 ? 0 : (n * 6 - 1) * scale; }

/* Draws `s`; `outline` (0 = none) is drawn around every glyph pixel first, `shadow` (0 = none) one pixel down-right. */
static void text_fx(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow, uint32_t outline) {
  int32_t pass;
  for (pass = 0; pass < 3; ++pass) {
    int32_t cx = x;
    const char *t;
    if ((pass == 0 && outline == 0U) || (pass == 1 && shadow == 0U)) continue;
    for (t = s; *t != 0; ++t, cx += 6 * scale) {
      uint32_t gi = 0U;
      int32_t r, c;
      while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *t) ++gi;
      if (k_glyph_chars[gi] == 0) continue;   /* space and anything else: blank */
      for (r = 0; r < 7; ++r)
        for (c = 0; c < 5; ++c)
          if ((k_glyphs[gi][r] >> (4 - c)) & 1U) {
            if (pass == 0) fill(cx + c * scale - 1, y + r * scale - 1, scale + 2, scale + 2, outline);
            else if (pass == 1) fill(cx + c * scale + 1, y + r * scale + 1, scale, scale, shadow);
            else fill(cx + c * scale, y + r * scale, scale, scale, rgba);
          }
    }
  }
}

static void text(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text_fx(x, y, s, scale, rgba, shadow, 0U); }

static void text_center(int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text((g_bw - text_w(s, scale)) / 2, y, s, scale, rgba, shadow); }

/* A lacquered lid: deep teal, cut corners, a brass and a turquoise line. */
static void board(void) {
  int32_t x, y;
  for (y = 0; y < g_bh; ++y)
    for (x = 0; x < g_bw; ++x) {
      const int32_t ex = x < g_bw - 1 - x ? x : g_bw - 1 - x, ey = y < g_bh - 1 - y ? y : g_bh - 1 - y;
      const uint32_t rr = (uint32_t)(10 + 10 * y / g_bh), gg = (uint32_t)(40 - 18 * y / g_bh), bb = (uint32_t)(56 - 18 * y / g_bh);
      uint32_t c = (rr << 24) | (gg << 16) | (bb << 8) | 0xF0U;
      if (ex + ey < 5) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 5) c = 0x04101CFFU;
      else if (ex == 1 || ey == 1 || ex + ey == 6) c = 0xE0B050FFU;
      else if (ex == 2 || ey == 2 || ex + ey == 7) c = 0x8A5E20FFU;
      else if (ex == 4 || ey == 4) c = 0x2C98A0FFU;
      put(x, y, c);
    }
}

#define GOLD 0xFFD878FFU
#define SHADE 0x041018FFU
#define WHITE 0xF4F0E0FFU
#define DIM 0x88C8C8FFU

static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const labels[MENU_ITEMS] = {"RESUME", "HEALTH GAUGE", "RUMBLE", "AUTO-REPEAT B", "SWAP B AND C", "DAMAGE", "RESTORE HEALTH"};
  uint32_t i;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  board();
  text_center(11, "THE GOLD ARMLET", 1, GOLD, SHADE);
  fill(16, 23, MENU_W - 32, 1, 0x2C98A0FFU);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 30 + (int32_t)i * 13;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? GOLD : WHITE;
    const uint32_t on = i == ITEM_RUMBLE ? st.rumble : i == ITEM_REPEAT ? st.options & OPT_REPEAT : st.options & OPT_SWAP;
    const char *value = "";
    if (i == ITEM_HUD) value = st.hud == HUD_WIDE ? "< WIDE >" : "< CLASSIC >";
    else if (i == ITEM_DAMAGE) value = (st.options & OPT_NODMG) != 0U ? "< NONE >" : (st.options & OPT_DAMAGE) != 0U ? "< HALF >" : "< NORMAL >";
    else if (i == ITEM_RESTORE) value = st.toast != 0U && st.toast_msg == 7U ? "FULL" : "";
    else if (i != ITEM_RESUME) value = on != 0U ? "< ON >" : "< OFF >";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, 0x2C98A070U); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, GOLD, SHADE); }
    text(24, iy, labels[i], 1, col, SHADE);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, SHADE);
  }
  fill(16, MENU_H - 19, MENU_W - 32, 1, 0x2C98A0FFU);
  text_center(MENU_H - 14, "A SELECT   B RESUME", 1, DIM, 0U);
  if (layer_open(r, 4U, 0U, 0, 0, MENU_W, MENU_H, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* The notices, in the view's bottom-left corner: the option list while the chord is held, one line for two seconds after a change; the ring's hint, below it in the middle. */
#define NOTE_W 116
#define NOTE_H 58
static uint8_t g_note[NOTE_W * NOTE_H * 4];

static void draw_notice(const SegaGenesisRenderApi *r) {
  int32_t height = 15;
  uint32_t anchor = 6U;
  g_buf = g_note; g_bw = NOTE_W;
  if (st.hold != 0U && st.hold < HOLD_FRAMES + 1U) {
    const char *rows[4];
    int32_t i;
    height = NOTE_H; g_bh = height; board();
    rows[0] = (st.options & OPT_REPEAT) != 0U ? "LEFT  REPEAT ON" : "LEFT  REPEAT OFF";
    rows[1] = (st.options & OPT_SWAP) != 0U ? "RIGHT SWAP ON" : "RIGHT SWAP OFF";
    rows[2] = (st.options & OPT_DAMAGE) != 0U ? "DOWN  HALF DMG ON" : "DOWN  HALF DMG OFF";
    rows[3] = "UP    RESTORE";
    for (i = 0; i < 4; ++i) text(8, 8 + 11 * i, rows[i], 1, WHITE, SHADE);
  } else if (st.toast != 0U && st.toast_msg >= 1U && st.toast_msg <= 7U) {
    g_bh = height; board(); text_center(4, toast_text[st.toast_msg], 1, GOLD, SHADE);
  } else if (st.held >= RING_IDLE) {
    anchor = 7U; g_bh = height; board(); text_center(4, "HOLD START-OPTIONS", 1, GOLD, SHADE);
  } else return;
  if (layer_open(r, anchor, anchor == 7U ? 0U : 1U, anchor == 7U ? 0 : 4, -4, NOTE_W, (uint32_t)height, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, NOTE_W, (uint32_t)height, g_note, NOTE_W * 4U);
}

/* ---- Authored scenery (exact-frame render: presentation only, reads the frame's own copies, writes nothing) ----
 * The game decompresses the current map into work RAM when it enters a map (loader at ROM 0xD406) and keeps, for each plane, a scroll record (plane A at 0x1716, plane B at 0x173E):
 *   +0 camera x, +4 camera y (pixels)   +14 the VDP horizontal scroll value, +16 the vertical one   +22 map address (long)   +32 map width, +34 height (cells)   +36 row stride (1 << value bytes)
 *   +39 flags: bit 0 the plane is drawn from its map (otherwise the game fills it with the blank tile 0x0780).
 * The game copies map words to the plane verbatim and wraps around the map, but it fills only the 41 x 29 cells around the picture, so the cells beside the picture keep the previous map's leftovers.
 * This provider rebuilds those cells from the same map and hands them to the host as two scenery windows per plane (left and right of the picture). The camera is clamped by the game to
 * [0, (width - 40) * 8], so every map column is world the game itself can show; the view is placed inside the map (aligned left at its first column, right at its last).
 * Everything is read from the frame view of the exact frame being produced (its work-RAM copy and VRAM). Before anything is declared, the provider checks its own model against that frame:
 * every visible cell of both planes, the partially visible edge cells of an unaligned scroll included, must equal what the model predicts; the scroll must be one value for the whole picture
 * (no per-line or per-column scroll, horizontal or vertical) and the plane layout the same on every line (no raster change of the registers this model reads); the view must stay inside the map; and the
 * two windows built for the placement must hold every cell the host will look up beside the picture (left and right of an asymmetric view alike). A frame that fails any check (a transition, a fade, the
 * game-over screen, a raster effect this model does not describe) declares nothing and keeps the original presentation. */
#define REC_A 0x1716U
#define REC_B 0x173EU
#define BLANK_TILE 0x0780U
#define WC 20U          /* columns per side window (one of slack before the first needed column): every placement of a 2:1 view (at most 2 x 64 pixels on one side) fits */
#define WR 30U          /* 28 visible rows, one of slack on each side */
#define RAMP_DEN 6
typedef struct Plane { int32_t x, y, hs, vs, kx, ky, vhs, vvs; uint32_t ptr, w, h, stride, drawn, full; } Plane;   /* kx, ky: world cell - plane cell; vhs, vvs: the scroll the produced frame shows */
static uint16_t win[2][2][WC * WR];   /* [plane][side] */
static int32_t win_x0[2][2], win_y0[2];

static uint32_t ru16(const uint8_t *m, uint32_t o) { return ((uint32_t)m[o & 0xFFFFU] << 8) | m[(o + 1U) & 0xFFFFU]; }
static int32_t fdiv8(int32_t v) { return v >= 0 ? v / 8 : -((-v + 7) / 8); }
static int32_t wrap10(int32_t v) { return ((v + 512) & 1023) - 512; }
static int32_t imod(int32_t v, int32_t m) { const int32_t r = v % m; return r < 0 ? r + m : r; }

static int read_plane(const uint8_t *ram, uint32_t base, Plane *p) {
  const uint32_t w = ru16(ram, base + 32U), hh = ru16(ram, base + 34U), sh = ru16(ram, base + 36U), fl = ram[base + 39U];
  const uint32_t ptr = (ru16(ram, base + 22U) << 16) | ru16(ram, base + 24U);
  p->x = (int32_t)(int16_t)ru16(ram, base); p->y = (int32_t)(int16_t)ru16(ram, base + 4U);
  p->hs = wrap10((int32_t)ru16(ram, base + 14U)); p->vs = wrap10((int32_t)ru16(ram, base + 16U));
  p->drawn = fl & 1U; p->full = (fl >> 1) & 1U;
  /* the plane's origin in the world: the game keeps its scroll value and its camera in step (the work-RAM copy may already hold the next frame's pair; the offset between them does not change) */
  if (((p->x + p->hs) & 7) != 0 || ((p->y - p->vs) & 7) != 0) return 0;
  p->kx = fdiv8(p->x + p->hs); p->ky = fdiv8(p->y - p->vs);
  if (!p->drawn) return 1;   /* a cleared plane: every cell is the blank tile */
  if ((w != 32U && w != 64U && w != 128U && w != 256U) || hh < 8U || hh > 256U || sh > 15U || (1U << sh) < 2U * w || (ptr >> 16) != 0xFFU) return 0;
  p->ptr = ptr & 0xFFFFU; p->w = w; p->h = hh; p->stride = 1U << sh;
  return p->ptr >= 0x2000U && p->ptr + p->h * p->stride <= 0x10000U;
}

/* the model: the word the game puts at the plane cell that shows world cell (wx, wy) */
static uint32_t model_word(const uint8_t *ram, const Plane *p, int32_t wx, int32_t wy) {
  if (!p->drawn) return BLANK_TILE;
  return ru16(ram, p->ptr + (uint32_t)imod(wy, (int32_t)p->h) * p->stride + 2U * (uint32_t)imod(wx, (int32_t)p->w));
}

/* the scenery [-left, 320 + right) must lie inside the plane's world (a plane the game draws whole, with its own wrap, is exempt) */
static int view_inside(const Plane *p, int32_t left, int32_t right) {
  int32_t cam;
  if (!p->drawn || p->full) return 1;
  cam = (p->kx + fdiv8(-p->vhs)) * 8 + imod(-p->vhs, 8);   /* the world x of the picture's left edge in the produced frame */
  return cam - left >= 0 && cam + 320 + right <= (int32_t)p->w * 8;
}

/* does the produced frame show the map at world offset (kx, ky) in every visible cell? The plane cells under screen pixels 0..319 and lines 0..223: 40 x 28 when the scroll is cell-aligned, up to 41 x 29 with the
 * partially visible edge cells when it is not (every one of them is checked). */
static int agrees_at(const SegaGenesisFrameView *v, const uint8_t *ram, const Plane *p, uint32_t base, uint32_t pw, uint32_t ph, int32_t kx, int32_t ky) {
  const int32_t cx0 = fdiv8(-p->vhs), cx1 = fdiv8(319 - p->vhs), cy0 = fdiv8(p->vvs), cy1 = fdiv8(223 + p->vvs);
  int32_t pcx, pcy;
  for (pcy = cy0; pcy <= cy1; ++pcy)
    for (pcx = cx0; pcx <= cx1; ++pcx) {
      const uint32_t at = base + 2U * ((uint32_t)imod(pcy, (int32_t)ph) * pw + (uint32_t)imod(pcx, (int32_t)pw));
      const uint32_t got = ((uint32_t)v->vram[at & 0xFFFFU] << 8) | v->vram[(at + 1U) & 0xFFFFU];
      if (got != model_word(ram, p, pcx + kx, pcy + ky)) return 0;
    }
  return 1;
}

/* The registers this model reads (plane A and B name tables, scroll modes, display width and interlace, horizontal scroll table, plane size, window) must hold one value for the whole picture: the layout is
 * read once (line 112) and a raster change of any of them is not described by this model. */
static int layout_steady(const SegaGenesisFrameView *v) {
  static const struct { uint8_t reg, mask; } used[] = {{2U, 0x38U}, {4U, 0x07U}, {11U, 0x07U}, {12U, 0x87U}, {13U, 0x3FU}, {16U, 0x33U}, {17U, 0x9FU}, {18U, 0x9FU}};
  const uint16_t *ref = v->lines[112].registers;
  uint32_t line, i;
  for (line = 0U; line < 224U; ++line)
    for (i = 0U; i < sizeof used / sizeof used[0]; ++i)
      if (((v->lines[line].registers[used[i].reg] ^ ref[used[i].reg]) & used[i].mask) != 0U) return 0;
  return 1;
}

/* The self-check against the produced frame: one horizontal scroll for the whole picture, and every visible cell equal to the map at one world offset. The offset comes from the scroll record; the
 * work-RAM copy can be one camera step ahead of the frame's VRAM, so the eight neighbouring cell offsets are tried too and the frame itself decides (the map's content is what is matched, in every visible cell). */
static int frame_agrees(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const uint8_t *ram, Plane *p, unsigned plane) {
  static const int32_t order[9][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
  const uint16_t *reg = v->lines[112].registers;
  const uint32_t base = plane == 0U ? ((uint32_t)(reg[2] & 0x38U) << 10) : ((uint32_t)(reg[4] & 0x07U) << 13);
  static const uint32_t sizes[4] = {32U, 64U, 0U, 128U};
  const uint32_t pw = sizes[reg[16] & 3U], ph = sizes[(reg[16] >> 4) & 3U];
  int32_t hs = 0, vs = 0, h2 = 0;
  uint32_t line, k;
  if (pw == 0U || ph == 0U || vdp->vscroll_is_per_column(reg) != 0 || !layout_steady(v)) return 0;
  if (vdp->read_hscroll(v->vram, reg, plane, 0U, &hs) != 0 || vdp->read_vscroll(v->lines[112].vsram, reg, plane, 0U, &vs) != 0) return 0;
  for (line = 0U; line < 224U && line < v->line_count; ++line) {   /* per-line scroll, horizontal or vertical (a raster write to VSRAM): not described by this model */
    if (vdp->read_hscroll(v->vram, v->lines[line].registers, plane, line, &h2) != 0 || h2 != hs) return 0;
    if (vdp->read_vscroll(v->lines[line].vsram, v->lines[line].registers, plane, 0U, &h2) != 0 || h2 != vs) return 0;
  }
  p->vhs = wrap10(hs); p->vvs = wrap10(vs);
  if (!p->drawn) return agrees_at(v, ram, p, base, pw, ph, 0, 0);
  for (k = 0U; k < 9U; ++k)
    if (agrees_at(v, ram, p, base, pw, ph, p->kx + order[k][0], p->ky + order[k][1])) { p->kx += order[k][0]; p->ky += order[k][1]; return 1; }
  return 0;
}

/* the windows, in the host's plane coordinates of the produced frame (screen x = 8 * column + its horizontal scroll) */
static void build(const uint8_t *ram, const Plane *p, uint32_t k, int32_t left) {
  uint32_t side, c, r;
  win_y0[k] = fdiv8(p->vvs) - 1;
  win_x0[k][0] = fdiv8(-left - p->vhs) - 1;
  win_x0[k][1] = fdiv8(320 - p->vhs) - 1;
  for (side = 0U; side < 2U; ++side)
    for (r = 0U; r < WR; ++r)
      for (c = 0U; c < WC; ++c) win[k][side][r * WC + c] = (uint16_t)model_word(ram, p, win_x0[k][side] + (int32_t)c + p->kx, win_y0[k] + (int32_t)r + p->ky);
}

/* do the two windows of plane k hold every cell the host looks up beside the picture for this placement? (screen x in [-left, 0) and [320, 320 + 2 * side - left) on lines 0..223, at plane x = x - hscroll,
 * plane y = line + vscroll; the scroll is one value for the picture, checked above) */
static int windows_cover(const Plane *p, uint32_t k, int32_t left, int32_t side) {
  const int32_t right = 2 * side - left, y0 = fdiv8(p->vvs), y1 = fdiv8(223 + p->vvs);
  if (left < 0 || right < 0 || y0 < win_y0[k] || y1 >= win_y0[k] + (int32_t)WR) return 0;
  if (left > 0 && (fdiv8(-left - p->vhs) < win_x0[k][0] || fdiv8(-1 - p->vhs) >= win_x0[k][0] + (int32_t)WC)) return 0;
  if (right > 0 && (fdiv8(320 - p->vhs) < win_x0[k][1] || fdiv8(320 + right - 1 - p->vhs) >= win_x0[k][1] + (int32_t)WC)) return 0;
  return 1;
}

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

/* 0, or 1 + the region of a verified map in the frame's own RAM copy, with a living player */
static uint32_t frame_scene(const uint8_t *ram) {
  const uint32_t map = ru16(ram, AREA_W0), hp = ru16(ram, PLAYER_HP);
  uint32_t i;
  if (map == 0U || hp == 0U) return 0U;
  for (i = 0U; i < VERIFIED_COUNT; ++i) if (verified_maps[i] == map) return (map >> 8) + 1U;
  return 0U;
}

/* ---- The arcade beside every picture that has no scenery of its own: this package's own procedural art ---- */
static uint32_t hash2(int32_t a, int32_t b) { uint32_t h = (uint32_t)a * 0x9E3779B1U ^ (uint32_t)b * 0x85EBCA77U; h ^= h >> 15; h *= 0x2C1B3C6DU; return h ^ (h >> 13); }

#define SIDE_MAX 64            /* the margin of a 2:1 view */
#define SIDE_256 96            /* the same view around a 256-pixel picture */
#define PICTURE_H 224

/* The wall's colour `u` pixels from its inner edge on line `y`: a sandstone pier with a mosaic band, then keyhole arches open to a desert night. */
static uint32_t wall_rgba(int32_t u, int32_t y) {
  const int32_t n = (int32_t)(hash2(u, y) & 7U) - 3;
  int32_t k = 0, red, green, blue;
  if (u < 2) return u == 0 ? 0x181008FFU : 0xB88838FFU;                          /* the brass edge beside the picture */
  if (y >= 14 && y < 30) {                                                      /* the mosaic frieze */
    const int32_t cx = (u + 4) % 16 - 8, cy = y - 22, d = (cx < 0 ? -cx : cx) + (cy < 0 ? -cy : cy);
    if (y == 14 || y == 29) return 0xB88838FFU;
    return d < 3 ? 0xD8A848FFU : d == 3 ? 0x103038FFU : d < 7 ? ((hash2(u / 2, y / 2) & 1U) != 0U ? 0x1C8088FFU : 0x187078FFU) : (hash2(u / 2, y / 2) & 1U) != 0U ? 0x223C70FFU : 0x1C3260FFU;
  }
  if (y >= 40 && y < 196 && u >= 10) {                                           /* the arches, one every 58 pixels */
    const int32_t v = (u - 10) % 58, ax = v < 29 ? 28 - v : v - 29, cy = y - 80;
    const int32_t in = ax * ax + cy * cy < 23 * 23 || (cy > 0 && ax < 17) || (cy < 0 && ax * 2 < 26 + cy && cy > -32);
    const int32_t rim = ax * ax + cy * cy < 27 * 27 || (cy > 0 && ax < 21) || (cy < 0 && ax * 2 < 36 + cy && cy > -40);
    if (in) {
      const int32_t dune = 160 + (int32_t)(((u * 7) % 90) > 45 ? ((u * 7) % 90) - 45 : 45 - ((u * 7) % 90)) / 5;
      if (ax < 1 && y < 92) return 0x80602CFFU;                                  /* a brass lamp on its chain */
      if (y >= 92 && y < 106 && ax < (y < 95 ? y - 90 : y < 102 ? 6 : 108 - y)) return ax < 3 && y > 95 && y < 102 ? 0xFFE090FFU : 0xC08830FFU;
      if (y >= dune) { k = 62 - (y - dune); if (k < 34) k = 34; return ((uint32_t)(k + 8 + n / 2) << 24) | ((uint32_t)(k * 3 / 4) << 16) | ((uint32_t)(k * 3 / 4 + 10) << 8) | 0xFFU; }
      if ((hash2(u, y) & 127U) == 5U && y < 140) return 0xC8D0E8FFU;                /* stars */
      { const int32_t gx = ax * ax + (y - 99) * (y - 99), glow = gx < 900 ? (900 - gx) / 22 : 0;
        return ((uint32_t)(12 + y / 4 + glow) << 24) | ((uint32_t)(14 + y / 6 + glow * 2 / 3) << 16) | ((uint32_t)(48 + y / 5) << 8) | 0xFFU; }
    }
    if (rim) k = (ax + cy + 100) / 5 % 2 != 0 ? 150 : 104;                          /* banded voussoirs */
  }
  if (k == 0) {
    const int32_t row = y / 16, bx = (u + (row & 1) * 13) % 26, by = y % 16;
    k = 116 + (int32_t)(hash2(row, (u + (row & 1) * 13) / 26) & 15U) + n;
    if (by == 0 || bx == 0) k -= 40; else if (by == 1 || bx == 1) k += 12;
    if (y >= 196) k = (y - 196) % 9 == 0 ? 150 : 100 - (y - 196) + n;               /* steps */
  }
  if (u < 10) k = k * (u + 8) / 18;                                              /* the picture's shadow */
  k = k * (300 - y) / 300;
  red = k; green = k * 78 / 100; blue = k * 50 / 100;
  return ((uint32_t)red << 24) | ((uint32_t)green << 16) | ((uint32_t)blue << 8) | 0xFFU;
}

static uint8_t g_side[2][SIDE_256 * PICTURE_H * 4];
static uint32_t g_wall[SIDE_256 * PICTURE_H];   /* the wall, drawn once */
static uint32_t g_wall_ready;

/* The brightness of the frame's palette, 0 (a black screen) .. 255. */
static uint32_t brightness(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  uint32_t best = 0U, i, c;
  if ((v->lines[v->line_count / 2U].registers[1] & 0x40U) == 0U) return 0U;   /* the display is off */
  for (i = 0U; i < 64U; ++i) {
    uint8_t rgb[3];
    if (vdp->cram_rgb(v->lines[v->line_count / 2U].cram, i, rgb) != 0) continue;
    for (c = 0U; c < 3U; ++c) if (rgb[c] > best) best = rgb[c];
  }
  return best;
}

/* The arcades over the outer `cover` columns of each end of the view, at brightness `lit` (0 = black). */
static void draw_arcades(const SegaGenesisRenderApi *r, const int32_t cover[2], uint32_t lit) {
  uint32_t side;
  int32_t u, y;
  if (g_wall_ready == 0U) { for (y = 0; y < PICTURE_H; ++y) for (u = 0; u < SIDE_256; ++u) g_wall[y * SIDE_256 + u] = wall_rgba(u, y); g_wall_ready = 1U; }
  for (side = 0U; side < 2U; ++side) {
    uint8_t *d = g_side[side];
    const int32_t m = cover[side] < SIDE_256 ? cover[side] : SIDE_256;
    if (m <= 0) continue;
    for (y = 0; y < PICTURE_H; ++y)
      for (u = 0; u < m; ++u, d += 4) {
        const uint32_t c = g_wall[y * SIDE_256 + (side == 0U ? m - 1 - u : u)];
        d[0] = (uint8_t)((c >> 24) * lit / 255U); d[1] = (uint8_t)(((c >> 16) & 255U) * lit / 255U); d[2] = (uint8_t)(((c >> 8) & 255U) * lit / 255U); d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)m, (uint32_t)PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, (uint32_t)PICTURE_H, g_side[side], (uint32_t)m * 4U);
  }
}

/* ---- The gauges: the hero's, on the side of the picture he is farther from, and a boss's on the other one. The game draws each as five or six sprites; they are drawn at the view's edge on the same side ---- */
#define GAUGE_W 48
#define GAUGE_REACH 32              /* the game slides a gauge out of its picture and in on the other side when the hero crosses it */
#define GAUGE_SHAKE 16
#define GAUGE_CUT 8                 /* with two gauges the game puts them so near its picture's edges that their emblems are cut by this much; beside a wide view they are whole */
#define GAUGE_H 160
#define GAUGE_TILE_FIRST 0x781U     /* the hero's gauge, 26 tiles, and the boss's, 26 more */
#define GAUGE_TILE_LAST 0x7B4U
#define GAUGE_PIECES 12U
static uint8_t g_gauge[2][GAUGE_W * GAUGE_H * 4];

static void move_gauges(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint8_t entries[2][GAUGE_PIECES], gone[2U * GAUGE_PIECES];
  uint32_t idx = 0U, n, k, side, count[2] = {0U, 0U}, total = 0U;
  int32_t over[2] = {0, 0};   /* how far the emblems reach past the picture's edge */
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e = v->vram + sat + idx * 8U;
    const uint32_t attr = rd16(e + 4), tile = attr & 0x7FFU, link = e[3] & 0x7FU;
    const int32_t x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128, y = (int32_t)(rd16(e) & 0x3FFU) - 128, w = (int32_t)(((e[2] >> 2) & 3U) + 1U) * 8, hh = (int32_t)((e[2] & 3U) + 1U) * 8;
    side = x >= 160 ? 1U : 0U;
    if (tile >= GAUGE_TILE_FIRST && tile <= GAUGE_TILE_LAST && (attr & 0x9800U) == 0x8000U && y >= -GAUGE_SHAKE && y + hh <= GAUGE_H && count[side] < GAUGE_PIECES &&
        (side == 0U ? x >= -GAUGE_REACH && x + w <= GAUGE_W - GAUGE_CUT : x >= 320 - GAUGE_W + GAUGE_CUT && x + w <= 320 + GAUGE_REACH)) {
      const int32_t past = side == 0U ? -x : x + w - 320;
      if (past > over[side]) over[side] = past < GAUGE_CUT ? past : GAUGE_CUT;
      entries[side][count[side]++] = (uint8_t)idx;
    }
    if (link == 0U || link >= 80U) break;
    idx = link;
  }
  for (side = 0U; side < 2U; ++side) {
    uint8_t *const out = g_gauge[side];
    if (count[side] == 0U) continue;
    for (k = 0U; k < (uint32_t)sizeof g_gauge[0]; ++k) out[k] = 0U;
    for (k = 0U; k < count[side]; ++k) {
      const uint8_t *e = v->vram + sat + (uint32_t)entries[side][k] * 8U;
      const uint32_t attr = rd16(e + 4), tile = attr & 0x7FFU;
      const int32_t x0 = (int32_t)(rd16(e + 6) & 0x1FFU) - 128 + (side == 0U ? over[0] : GAUGE_W - 320 - over[1]), y0 = (int32_t)(rd16(e) & 0x3FFU) - 128, w = (int32_t)(((e[2] >> 2) & 3U) + 1U) * 8, hh = (int32_t)((e[2] & 3U) + 1U) * 8;
      int32_t x, y;
      for (y = 0; y < hh; ++y)
        for (x = 0; x < w; ++x) {
          const uint32_t t = (tile + (uint32_t)(x / 8 * (hh / 8) + y / 8)) & 0x7FFU;
          const uint8_t b = v->vram[t * 32U + (uint32_t)(y & 7) * 4U + (uint32_t)(x & 7) / 2U];
          const uint32_t ci = (x & 1) != 0 ? (uint32_t)(b & 0x0FU) : (uint32_t)(b >> 4);
          uint8_t rgb[3], *d;
          if (ci == 0U || x0 + x < 0 || x0 + x >= GAUGE_W || y0 + y < 0) continue;
          d = out + ((size_t)(y0 + y) * GAUGE_W + (size_t)(x0 + x)) * 4U;
          if (d[3] != 0U || vdp->cram_rgb(v->lines[y0 + y].cram, ((attr >> 13) & 3U) * 16U + ci, rgb) != 0) continue;
          d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
        }
    }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, GAUGE_W, GAUGE_H, 2U) == 0U || r->overlay_bitmap(0, 0, GAUGE_W, GAUGE_H, out, GAUGE_W * 4U) != 0) continue;
    for (k = 0U; k < count[side]; ++k) gone[total++] = entries[side][k];
  }
  if (total != 0U) (void)r->suppress_sprites(gone, total);
}

/* The picture of the last declared frame: the cells of both planes under it and their scroll. The game changes its map word before it fades the old map out, and its records with it: as long as the picture itself is
 * the one that was declared, the scenery beside it is too. Presentation only; the comparison is against the frame's own VRAM, so nothing stale can ever stand beside another picture. */
#define SEEN_COLS 41
#define SEEN_ROWS 29
typedef struct Seen { int32_t hs, vs; uint32_t base, size; uint16_t cell[SEEN_COLS * SEEN_ROWS]; } Seen;
static Seen g_seen[2][2];           /* [0 the declared frame, 1 this one][plane] */
static uint32_t g_seen_ok;
static int32_t g_seen_left, g_seen_side;
static int32_t g_cover[2];          /* columns at each end of the declared view that lie past the map's drawn part: the arcades cover them */
static char g_seen_name[10];

static uint32_t look(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, Seen *out) {
  static const uint32_t sizes[4] = {32U, 64U, 0U, 128U};
  const uint16_t *reg = v->lines[112].registers;
  const uint32_t pw = sizes[reg[16] & 3U], ph = sizes[(reg[16] >> 4) & 3U];
  int32_t c, r;
  if (pw == 0U || ph == 0U || vdp->vscroll_is_per_column(reg) != 0 || !layout_steady(v)) return 0U;
  if (vdp->read_hscroll(v->vram, reg, plane, 112U, &out->hs) != 0 || vdp->read_vscroll(v->lines[112].vsram, reg, plane, 0U, &out->vs) != 0) return 0U;
  out->base = plane == 0U ? ((uint32_t)(reg[2] & 0x38U) << 10) : ((uint32_t)(reg[4] & 0x07U) << 13);
  out->size = reg[16];
  for (r = 0; r < SEEN_ROWS; ++r)
    for (c = 0; c < SEEN_COLS; ++c)
      out->cell[r * SEEN_COLS + c] = (uint16_t)ru16(v->vram, out->base + 2U * ((uint32_t)imod(fdiv8(out->vs) + r, (int32_t)ph) * pw + (uint32_t)imod(fdiv8(-out->hs) + c, (int32_t)pw)));
  return 1U;
}

static uint32_t same_picture(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  uint32_t k, i;
  for (k = 0U; k < 2U; ++k) {
    const Seen *a = &g_seen[0][k];
    Seen *b = &g_seen[1][k];
    if (look(v, vdp, k, b) == 0U || a->hs != b->hs || a->vs != b->vs || a->base != b->base || a->size != b->size) return 0U;
    for (i = 0U; i < (uint32_t)(SEEN_COLS * SEEN_ROWS); ++i) if (a->cell[i] != b->cell[i]) return 0U;
  }
  return 1U;
}

static uint32_t declare_windows(const SegaGenesisRenderApi *render, const char *name, int32_t left, int32_t side) {
  uint32_t k, s2;
  (void)render->scene(name, 9U);
  (void)render->view_left((uint32_t)left, (uint32_t)side);
  for (k = 0U; k < 2U; ++k)
    for (s2 = 0U; s2 < 2U; ++s2) (void)render->scenery_window(k, win_x0[k][s2], win_y0[k], WC, WR, win[k][s2]);
  return 1U;
}

/* Declares the view of a verified map; 0 when this frame has no scenery of its own (every caller then draws the arcades). */
/* The columns [first, end) of the map that are drawn. Several maps are stored wider than they are: every column past their end is one and the same cell in both planes, and the game's camera never goes there.
 * The priority bit does not count: over one flat cell it shows nothing.
 * A side is left whole when the picture itself shows some of it (then it is scenery), and so is a map whose planes differ in size or stand at different places.
 * A map of one screen (the camera at its corner, nothing but that cell from the picture's right edge on) ends with its screen. */
static int32_t flat_column(const uint8_t *ram, const Plane *p, int32_t x, uint32_t word) {
  uint32_t y;
  for (y = 0U; y < p->h; ++y) if (((model_word(ram, p, x, (int32_t)y) ^ word) & 0x7FFFU) != 0U) return 0;
  return 1;
}

static void drawn_part(const uint8_t *ram, const Plane *a, const Plane *b, int32_t cam, int32_t *first, int32_t *end) {
  const Plane *lead = a->drawn ? a : b, *other = a->drawn ? b : a;
  const uint32_t second = other->drawn;
  const int32_t w = (int32_t)lead->w, shown = fdiv8(cam), last = fdiv8(cam + 319);
  int32_t n = w;
  uint32_t la, lb;
  if (second != 0U && (other->w != lead->w || other->kx != lead->kx || other->vhs != lead->vhs)) return;
  la = model_word(ram, lead, w - 1, 0); lb = model_word(ram, other, w - 1, 0);
  while (n > last + 1 && flat_column(ram, lead, n - 1, la) != 0 && (second == 0U || flat_column(ram, other, n - 1, lb) != 0)) --n;
  if (n > last + 1) *end = n < w - 1 ? n : w;
  else if (n < w - 1 && cam == 0) *end = n;
  else if (n < w - 1 && (flat_column(ram, lead, last, la) == 0 || (second != 0U && flat_column(ram, other, last, lb) == 0))) *end = n;
  la = model_word(ram, lead, 0, 0); lb = model_word(ram, other, 0, 0);
  for (n = 0; n < shown && flat_column(ram, lead, n, la) != 0 && (second == 0U || flat_column(ram, other, n, lb) != 0);) ++n;
  if (n > 1 && (n < shown || flat_column(ram, lead, shown, la) == 0)) *first = n;
}

static uint32_t declare_new(const SegaGenesisFeatures *f, int32_t side) {
  static const char hx[] = "0123456789abcdef";
  char name[10] = {'r', 'e', 'g', 'i', 'o', 'n', '-', '0', '0', 0};
  const SegaGenesisRenderApi *render = f->render;
  const SegaGenesisFrameView *v = f->frame;
  Plane pa, pb;
  int32_t left, cover[2] = {0, 0};
  const uint32_t scene = frame_scene(v->work_ram);
  uint32_t k;
  if (v->width != 320U || side > SIDE_MAX || scene == 0U || !read_plane(v->work_ram, REC_A, &pa) || !read_plane(v->work_ram, REC_B, &pb) || (!pa.drawn && !pb.drawn)) return 0U;
  if (!frame_agrees(v, f->vdp, v->work_ram, &pa, 0U) || !frame_agrees(v, f->vdp, v->work_ram, &pb, 1U)) return 0U;
  {
    const Plane *lead = pa.drawn ? &pa : &pb;
    int32_t cam = (lead->kx + fdiv8(-lead->vhs)) * 8 + imod(-lead->vhs, 8), first = 0, end = (int32_t)lead->w, range;
    drawn_part(v->work_ram, &pa, &pb, cam, &first, &end);
    cam -= first * 8;
    range = (end - first - 40) * 8;
    if (range >= 2 * side || range < 0 || cam < 0 || cam > range) left = placement(cam, range, side);
    else {   /* a map narrower than the view stands still in its middle, between the arcades */
      left = side + cam - range / 2;
      cover[0] = left - cam;
      cover[1] = 2 * side - left - (range - cam);
    }
  }
  if (!view_inside(&pa, left - cover[0], 2 * side - left - cover[1]) || !view_inside(&pb, left - cover[0], 2 * side - left - cover[1])) return 0U;
  g_seen_ok = 0U;   /* the windows of the last declared frame are overwritten */
  build(v->work_ram, &pa, 0U, left);
  build(v->work_ram, &pb, 1U, left);
  if (!windows_cover(&pa, 0U, left, side) || !windows_cover(&pb, 1U, left, side)) return 0U;
  name[7] = hx[((scene - 1U) >> 4) & 15U];
  name[8] = hx[(scene - 1U) & 15U];
  for (k = 0U; k < sizeof name; ++k) g_seen_name[k] = name[k];
  g_seen_left = left; g_seen_side = side;
  g_cover[0] = cover[0]; g_cover[1] = cover[1];
  g_seen_ok = look(v, f->vdp, 0U, &g_seen[0][0]) != 0U && look(v, f->vdp, 1U, &g_seen[0][1]) != 0U ? 1U : 0U;
  return declare_windows(render, name, left, side);
}

static uint32_t declare_map(const SegaGenesisFeatures *f, int32_t side) {
  if (declare_new(f, side) != 0U) return 1U;
  if (g_seen_ok == 0U || g_seen_side != side || f->frame->width != 320U || same_picture(f->frame, f->vdp) == 0U) { g_seen_ok = 0U; return 0U; }
  return declare_windows(f->render, g_seen_name, g_seen_left, side);
}

/* How long the picture has been without scenery, in frames shown: the arcades come up from black over 16 of them, so that a map change or a single frame the self-check declines never flashes. Presentation only. */
static uint32_t g_without = 16U;

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  int32_t side;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL) return;
  r = f->render;
  v = f->frame;
  g_layers = 0U; g_layer_px = 0U;
  if (v != NULL && f->vdp != NULL && v->work_ram != NULL && v->vram != NULL && v->lines != NULL && v->height == 224U && v->line_count >= 224U && r->view_left != NULL) {
    side = v->side <= (v->width == 256U ? (uint32_t)SIDE_256 : (uint32_t)SIDE_MAX) ? (int32_t)v->side : 0;   /* 0: Original, exact 4:3, or wider than this package declares: the original presentation */
    if (side > 0) {
      if (declare_map(f, side) != 0U) {
        g_without = 0U;
        draw_arcades(r, g_cover, brightness(v, f->vdp));
        if (st.hud == HUD_WIDE && (st.menu == 0U || (g_cover[0] == 0 && g_cover[1] == 0)) && r->size >= offsetof(SegaGenesisRenderApi, suppress_sprites) + sizeof r->suppress_sprites && r->suppress_sprites != NULL) move_gauges(r, v, f->vdp);
      } else {
        if (g_without < 16U) ++g_without;
        g_cover[0] = side; g_cover[1] = side;
        draw_arcades(r, g_cover, brightness(v, f->vdp) * g_without / 16U);
      }
    }
  }
  if (st.menu != 0U) draw_menu(h, r);
  else draw_notice(r);
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { state_reset(); rumble_forget(); }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) frame_end(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

/* The mod state as STATE_WORDS big-endian words, each with the largest value it can have. */
static void state_words(uint32_t *w, int out) {
  uint32_t *f[STATE_WORDS] = {&st.options, &st.hold, &st.prev_hp, &st.carry, &st.fire, &st.toast, &st.toast_msg, &st.hud, &st.rumble, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.held, &st.resume_wait};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}
static const uint32_t k_state_max[STATE_WORDS] = {15U, HOLD_FRAMES + 1U, 0xFFFFU, 1U, 1U, TOAST_FRAMES, 7U, HUD_CLASSIC, 1U, 1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, RING_IDLE + START_HOLD, RESUME_FRAMES};

static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  uint32_t v[STATE_WORDS], i;
  (void)state;
  if (cap < STATE_WORDS * 4U) return 1;
  state_words(v, 1);
  for (i = 0U; i < STATE_WORDS * 4U; ++i) out[i] = (uint8_t)(v[i / 4U] >> (24U - 8U * (i % 4U)));
  *len = STATE_WORDS * 4U;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  uint32_t v[STATE_WORDS], i;
  (void)state;
  if (len != STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS; ++i) {
    v[i] = (rd16(in + 4U * i) << 16U) | rd16(in + 4U * i + 2U);
    if (v[i] > k_state_max[i]) return 1;
  }
  if ((v[2] > 999U && v[2] != 0xFFFFU) || (v[0] & (OPT_DAMAGE | OPT_NODMG)) == (OPT_DAMAGE | OPT_NODMG)) return 1;
  state_words(v, 0);
  rumble_forget();
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "beyond-oasis-enhanced", 2U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
