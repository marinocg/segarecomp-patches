/* Earthworm Jim 2 (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), typed ROM edits (edits/earthworm-jim-2.edits) and the short guest routines they call (src/streaming.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the level itself: the ROM edits make the game fill its whole 512-pixel planes, so the columns beside the picture are the game's own; the view stays inside the level;
 * (2) backdrops that are one screen wide, carried on by their own mirrored edge;
 * (3) the lives, the energy, the ammunition and the counters at the two ends of the view;
 * (4) a drawn THEATRE CURTAIN (this package's own procedural art) past the ends of a level and beside the picture with the cows. It follows the brightness of the game's palette;
 * (5) a pause menu over the game's own pause, and a level choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xA16A the level's width in blocks of 16 pixels, 0xA172 the camera, 0xA1A6 the level, 0xA1EA the lives (a digit), 0xA20E Jim (0: not there), 0xFAD9 the
 * weapon, 0xFADE its ammunition and 0xFAFC the energy (four digits each), 0xFBCF leave the level, 0xFC98 leave it without the walk to the exit, 0xFEFF the pause flag, 0xFF30 where the order of the levels is read from.
 * With the default options the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define LEVEL_WIDTH 0xA16AU
#define CAMERA 0xA172U
#define LEVEL 0xA1A6U
#define LIVES 0xA1EAU
#define JIM 0xA20EU
#define JIM_FRAME 0xA222U
#define THINGS 0xA2EAU         /* what stands on the screen, 0x6E bytes each; the title has nothing in the first and its two lines of text in the next two */
#define THING_SIZE 0x6EU
#define WEAPON 0xFAD9U
#define AMMO 0xFADEU
#define ENERGY 0xFAFCU
#define LEAVE 0xFBCFU
#define LEAVE_NOW 0xFC98U
#define PAUSE_FLAG 0xFEFFU
#define ORDER 0xFF30U
#define ORDER_LIST 0x27346EU   /* the order of the levels in the image: {0 = play, 1 = skip; level} */

#define BLIND 0xA68CU          /* the sprite word of the black strip */
#define ENERGY_FULL 100U
#define LIVES_MAX 9U
#define AMMO_FULL 1000U
#define KEPT_MAX 2560000U      /* weapon x 10000 + ammunition + 1 */
#define HURT_LIGHT 5U
#define EXTRA_MS 45U
#define FRESH_FRAMES 100U      /* how long a new game is set up after Start on the title */
#define PICK_UP 1              /* the title's chooser stands at the foot of the picture */

#define MENU_TITLE "EARTHWORM JIM 2"
#define MOD_ID "earthworm-jim-2-widescreen"
#define STAGE_WORD ""
#define SPECIAL_WORD "ENDLESS AMMO"
#define REFILL_WORD "REFILL ENERGY AND AMMO"
#define PICK_HINT "C  CHOOSE A LEVEL"
#define MENU_W 224
#define STAGES 17U
/* In the order of the game. `level`: the game's own number; `enter`: an address in the image that holds the bytes {0, level}; `next`: the entry of the order list that follows it. */
static const char *const k_stage_name[STAGES] = {"TANGERINES", "GRANNY CHAIR", "LORENZEN'S SOIL", "PUPPY LOVE 1", "CAVE SALAMANDER", "THE FLYIN' KING", "PUPPY LOVE 2", "UDDERLY ABDUCTED", "INFLATED HEAD",
                                                 "HAMMER HEAD", "ISO 9000", "DOOR CHASE", "PUPPY LOVE 3", "LEVEL ATE", "FORKED", "FLAMIN' YAWN", "SEE JIM RUN"};
typedef struct Stage { uint8_t level, next; uint32_t enter; } Stage;
static const Stage k_stage[STAGES] = {{0U, 0U, 0x273400U}, {1U, 1U, 0x273D0EU}, {10U, 2U, 0x273470U}, {2U, 3U, 0x273472U}, {9U, 4U, 0x273474U}, {5U, 5U, 0x273476U}, {3U, 6U, 0x273478U}, {6U, 7U, 0x27347AU}, {7U, 8U, 0x27347CU},
                                      {8U, 9U, 0x27448DU}, {14U, 10U, 0x273480U}, {15U, 11U, 0x27340AU}, {4U, 12U, 0x273484U}, {11U, 13U, 0x273486U}, {13U, 14U, 0x273428U}, {12U, 15U, 0x27343CU}, {16U, 16U, 0x27348CU}};

/* The panel: the green of the title over the dark of space. */
#define BRIGHT 0xFFE070FFU
#define WHITE 0xF0F0E8FFU
#define DIM 0x9CC4B0FFU
#define SHADE 0x04100CFFU
#define RULE 0x3C7C60FFU
#define CURSOR 0xE8702870U
#define PANEL_TOP 0x145040U
#define PANEL_END 0x081820U
#define PANEL_LINE 0xF0B830FFU
#define PANEL_INNER 0x3C8C70FFU

enum { ITEM_RESUME, ITEM_STAGE, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_SPECIAL, ITEM_REFILL, MENU_ITEMS };

#define PICTURE_W 320
#define PICTURE_H 224
#define SIDE_MAX 64           /* the margin of a 2:1 view */

#define COVER_MAX 128

#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define BTN_START 0x80U

#define HUD_WIDE 0U
#define HUD_CLASSIC 1U
#define PENDING_FRAMES 8U     /* a Start press opens the menu only if the game's pause flag is set within this many frames */
#define RESUME_FRAMES 30U
#define GO_FRAMES 240U        /* how long GO TO waits for a game that runs again */

/* The mod state (saved with save states, rewind and replay; reset with the game). */
typedef struct ModState {
  uint32_t hud;          /* HUD_WIDE, HUD_CLASSIC */
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;       /* 0..MENU_ITEMS-1 */
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in play waits for the game's pause flag */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
  uint32_t fire;         /* 1: refill at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t lives;        /* 0/1: infinite lives */
  uint32_t hold;         /* the lives kept + 1, 0 = none yet */
  uint32_t invincible;   /* 0/1: the energy is held full */
  uint32_t special;      /* 0/1: the game's own extra option */
  uint32_t kept;         /* what that option keeps + 1, 0 = nothing yet */
  uint32_t rumble;       /* 0/1: rumble the gamepad (on by default) */
  uint32_t stage;        /* the stage shown by the menu or the title's chooser, 0..STAGES-1 */
  uint32_t go;           /* 1..GO_FRAMES: go to that stage as soon as the game runs, 0 = no */
  uint32_t pick;         /* 1 while the title's chooser is open */
  uint32_t start;        /* the stage + 1 the next new game starts in, 0 = the game's own start */
  uint32_t fresh;        /* 1..FRESH_FRAMES while a new game is being set up */
  uint32_t in_play;      /* 1 while a stage is in play (paused or not) */
} ModState;
#define STATE_WORDS 21U
static ModState st;

static void state_reset(void) {
  uint8_t *p = (uint8_t *)&st;
  uint32_t i;
  for (i = 0U; i < (uint32_t)sizeof st; ++i) p[i] = 0U;
  st.hud = HUD_WIDE;
  st.rumble = 1U;
}

/* The game's memory, and the words of the frame being shown. */
static int rd(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }
static int wr(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }
static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t byte_at(const SegaModHost *h, uint32_t at) { uint32_t v = 0U; return rd(h, at, 1U, &v) == 0 ? v : 0U; }
static uint32_t digits_get(const SegaModHost *h, uint32_t at, uint32_t *value) {   /* a number the game keeps as four digits */
  uint32_t v = 0U, n = 0U, i;
  if (rd(h, at, 4U, &v) != 0) return 0U;
  for (i = 0U; i < 4U; ++i) { const uint32_t d = (v >> (24U - 8U * i)) & 0xFFU; if (d < 0x30U || d > 0x39U) return 0U; n = n * 10U + (d - 0x30U); }
  *value = n;
  return 1U;
}
static int digits_set(const SegaModHost *h, uint32_t at, uint32_t n) { return wr(h, at, 4U, ((n / 1000U % 10U) << 24U | (n / 100U % 10U) << 16U | (n / 10U % 10U) << 8U | n % 10U) + 0x30303030U); }
static uint32_t title_shown(const SegaModHost *h) {
  uint32_t a = 0U, b = 0U;
  return byte_at(h, JIM) == 0U && byte_at(h, THINGS) == 0U && rd(h, THINGS + THING_SIZE, 4U, &a) == 0 && rd(h, THINGS + 2U * THING_SIZE, 4U, &b) == 0 && a >> 24U == 0x85U && b >> 24U == 0x85U && (a & 0xFFF0U) == 0x1040U && (b & 0xFFF0U) == 0x1050U ? 1U : 0U;
}
static uint32_t game_paused(const SegaModHost *h) { return byte_at(h, PAUSE_FLAG) != 0U ? 1U : 0U; }
static uint32_t stage_in_play(const SegaModHost *h) { uint32_t f = 0U; return byte_at(h, JIM) != 0U && rd(h, JIM_FRAME, 4U, &f) == 0 && f != 0U && title_shown(h) == 0U ? 1U : 0U; }
static uint32_t stage_now(const SegaModHost *h) { const uint32_t l = byte_at(h, LEVEL); uint32_t i; for (i = 0U; i < STAGES; ++i) if (k_stage[i].level == l) return i; return 0U; }
static uint32_t lives_get(const SegaModHost *h, uint32_t *v) { const uint32_t d = byte_at(h, LIVES); *v = d - 0x30U; return d >= 0x30U && d <= 0x30U + LIVES_MAX ? 1U : 0U; }
static int lives_set(const SegaModHost *h, uint32_t v) { return wr(h, LIVES, 1U, 0x30U + v); }
static uint32_t energy_get(const SegaModHost *h, uint32_t *v) { return digits_get(h, ENERGY, v); }
static int energy_set(const SegaModHost *h, uint32_t v) { return digits_set(h, ENERGY, v); }

/* ENDLESS AMMO: what a shot used is written back, weapon by weapon. `fill`: at least the 1000 rounds a game starts with. */
static void special_keep(const SegaModHost *h, uint32_t fill_up) {
  const uint32_t weapon = byte_at(h, WEAPON) * 10000U;
  uint32_t v = 0U;
  if (digits_get(h, AMMO, &v) == 0U) return;
  if (fill_up != 0U && v < AMMO_FULL && digits_set(h, AMMO, AMMO_FULL) == 0) v = AMMO_FULL;
  if (st.special == 0U) return;
  if (st.kept > weapon && st.kept <= weapon + 10000U && v < st.kept - 1U - weapon) (void)digits_set(h, AMMO, st.kept - 1U - weapon);
  else st.kept = weapon + v + 1U;
}

/* The gun's kick: a light tap while the ammunition of the same weapon goes down. */
static uint32_t g_shot = 0xFFFFFFFFU, g_shot_wait;
static void extra_forget(void) { g_shot = 0xFFFFFFFFU; g_shot_wait = 0U; }
static uint32_t extra_event(const SegaModHost *h) {
  uint32_t v = 0U, tap = 0U;
  if (digits_get(h, AMMO, &v) == 0U) return 0U;
  v += byte_at(h, WEAPON) * 10000U;
  if (g_shot_wait != 0U) --g_shot_wait;
  else if (g_shot != 0xFFFFFFFFU && v < g_shot && g_shot - v < 200U) { tap = 7000U << 16U | 17000U; g_shot_wait = 5U; }
  g_shot = v;
  return tap;
}

/* GO TO: the game's own way out of a level, without the walk to the exit; it then reads the next level from the address in ORDER. */
static void stage_go(const SegaModHost *h, uint32_t s) {
  if (wr(h, ORDER, 4U, k_stage[s].enter) == 0 && wr(h, LEAVE_NOW, 1U, 1U) == 0) (void)wr(h, LEAVE, 1U, 1U);
}

/* A new game starts in the level that is set while the title goes away. 1 when it is set up. */
static uint32_t stage_start(const SegaModHost *h, uint32_t s) {
  if (byte_at(h, JIM) != 0U) return 1U;
  return wr(h, LEVEL, 1U, k_stage[s].level) != 0 || wr(h, ORDER, 4U, ORDER_LIST + 2U * k_stage[s].next) != 0 ? 1U : 0U;
}

/* After GO TO the game reads on behind the address it was sent to: it is put back into the order of the levels. */
static void stage_upkeep(const SegaModHost *h) {
  uint32_t at = 0U, s;
  if (st.in_play == 0U || rd(h, ORDER, 4U, &at) != 0) return;
  s = stage_now(h);
  if (at == k_stage[s].enter + 2U && at != ORDER_LIST + 2U * k_stage[s].next) (void)wr(h, ORDER, 4U, ORDER_LIST + 2U * k_stage[s].next);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). */
#define UNKNOWN 0xFFFFFFFFUL
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_prev_energy = UNKNOWN, g_prev_lives = UNKNOWN;
static uint32_t g_rumbling;       /* 1 while a non-zero request may still be running */
static uint32_t g_strong;         /* frames a strong event still lasts: a light one does not cut it short */

static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}

/* A reset or a loaded state: the remembered words belong to another moment (nothing is replayed from them). */
static void rumble_forget(void) {
  g_prev_energy = UNKNOWN; g_prev_lives = UNKNOWN; g_strong = 0U; g_rumble_cue = 0U;
  extra_forget();
}

/* The game's events, read at the frame end from the words the package already reads: a hit taken, a lost life, a new life, energy found, and the game's own light events (extra_event). */
static void rumble_events(const SegaModHost *h, uint32_t paused) {
  const uint32_t quiet = st.rumble == 0U || st.menu != 0U || paused != 0U || st.in_play == 0U ? 1U : 0U;
  const uint32_t extra = extra_event(h);
  uint32_t energy = 0U, lives = 0U;
  const uint32_t ok = st.in_play != 0U && energy_get(h, &energy) != 0U && lives_get(h, &lives) != 0U ? 1U : 0U;
  if (g_strong != 0U) --g_strong;
  if (quiet != 0U) {   /* silence; the events seen meanwhile are not replayed */
    if (g_rumbling != 0U && g_strong == 0U) rumble(h, 0U, 0U, 0U);
    if (g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }
  } else if (ok != 0U && g_prev_energy != UNKNOWN) {
    if (energy == 0U && g_prev_energy != 0U) { rumble(h, 65535U, 32000U, 600U); g_strong = 36U; }                       /* a life is lost */
    else if (energy < g_prev_energy) {                                                                                 /* a hit: the harder it is, the stronger */
      const uint32_t hurt = (g_prev_energy - energy) * 100U / ENERGY_FULL, k = hurt > 25U ? 25U : hurt;
      if (hurt >= HURT_LIGHT || g_strong == 0U) { rumble(h, 26000U + k * 1400U, 38000U + k * 1000U, 140U + k * 6U); g_strong = 10U; }
    }
    else if (g_prev_lives != UNKNOWN && lives == g_prev_lives + 1U && st.lives == 0U) { rumble(h, 12000U, 40000U, 160U); g_strong = 10U; }   /* a new life */
    else if (energy > g_prev_energy && g_prev_energy != 0U && st.invincible == 0U && g_strong == 0U) rumble(h, 6000U, 24000U, 90U);          /* energy found */
    else if (extra != 0U && g_strong == 0U) rumble(h, extra >> 16U, extra & 0xFFFFU, EXTRA_MS);
  }
  if (ok != 0U) { g_prev_energy = energy; g_prev_lives = lives; } else if (st.in_play == 0U) { g_prev_energy = UNKNOWN; }
  g_rumble_cue = 0U;
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

static void step_stage(uint32_t back) { st.stage = back != 0U ? (st.stage + STAGES - 1U) % STAGES : (st.stage + 1U) % STAGES; }

static uint32_t menu_input(uint32_t pad, uint32_t edge) {
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) != 0U) {
    const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U, back = (edge & BTN_LEFT) != 0U ? 1U : 0U;
    switch (st.cursor) {
      case ITEM_RESUME: if (confirm != 0U) return menu_resume(pad); break;
      case ITEM_STAGE:
        if (confirm == 0U) step_stage(back);
        else { st.go = 1U; return menu_resume(pad); }
        break;
      case ITEM_HUD: st.hud ^= 1U; break;
      case ITEM_RUMBLE: st.rumble ^= 1U; if (st.rumble != 0U) g_rumble_cue = 1U; break;
      case ITEM_LIVES: st.lives ^= 1U; st.hold = 0U; break;
      case ITEM_INVINCIBLE: st.invincible ^= 1U; break;
      case ITEM_SPECIAL: st.special ^= 1U; st.kept = 0U; break;
      default: if (confirm != 0U) st.fire = 1U; break;
    }
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The title's chooser: C opens it, Left and Right change the stage, A, C or Start takes it, B leaves everything as it was. */
static uint32_t pick_input(uint32_t edge) {
  if ((edge & (BTN_LEFT | BTN_RIGHT)) != 0U) step_stage((edge & BTN_LEFT) != 0U ? 1U : 0U);
  if ((edge & (BTN_A | BTN_C | BTN_START)) != 0U) { st.pick = 0U; st.start = st.stage + 1U; }
  else if ((edge & BTN_B) != 0U) st.pick = 0U;
  return 0U;
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  if (st.menu != 0U) { (void)h->input_set(1U, menu_input(pad, edge)); return; }
  if (st.pick != 0U) { st.suppress = pad; (void)h->input_set(1U, pick_input(edge)); return; }
  out = pad;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if (title_shown(h) != 0U) {
    if ((edge & BTN_C) != 0U) { st.stage = st.start != 0U ? st.start - 1U : 0U; st.pick = 1U; st.suppress |= BTN_C; out &= ~BTN_C; }
    else if ((edge & BTN_START) != 0U && st.start != 0U) st.fresh = 1U;
  }
  if ((edge & BTN_START) != 0U && st.in_play != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

/* Infinite lives, invincible, refill and the game's own extra: each writes only its own word, only while a stage is in play. */
static void keep_options(const SegaModHost *h) {
  uint32_t v = 0U;
  /* the highest count seen is kept (two at least, so that a loss is never the last); a loss is written back */
  if (st.lives != 0U && lives_get(h, &v) != 0U) {
    if (v + 1U > st.hold) st.hold = v + 1U;
    if (st.hold < 3U) st.hold = 3U;
    if (v + 1U < st.hold) (void)lives_set(h, st.hold - 1U);
  }
  /* an energy that a hit lowered (and did not empty) is full again: never revives */
  if ((st.invincible != 0U || st.fire != 0U) && energy_get(h, &v) != 0U && v != 0U && (v >= ENERGY_FULL || energy_set(h, ENERGY_FULL) == 0) && st.fire != 0U) st.refilled = 1U;
  if (st.special != 0U || st.fire != 0U) special_keep(h, st.fire);
}

static void post_input(const SegaModHost *h) {
  if (st.fresh != 0U && (stage_start(h, st.start - 1U) != 0U || ++st.fresh > FRESH_FRAMES)) st.fresh = 0U;
  stage_upkeep(h);
  if (st.in_play != 0U) keep_options(h);
  st.fire = 0U;
  if (st.go == 0U) return;
  if (st.menu == 0U && st.resume_wait == 0U && game_paused(h) == 0U) {
    if (st.in_play != 0U) stage_go(h, st.stage);
    st.go = 0U;
  } else if (++st.go > GO_FRAMES) st.go = 0U;
}

static void frame_end(const SegaModHost *h) {
  const uint32_t paused = game_paused(h);
  st.in_play = stage_in_play(h);
  if (title_shown(h) == 0U) st.pick = 0U;
  rumble_events(h, paused);
  if (st.menu != 0U) { if (paused == 0U || st.in_play == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (paused != 0U && st.in_play != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; st.stage = stage_now(h); }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (paused == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ layers and text */
static uint32_t g_layers, g_layer_px;   /* at most four layers a frame, sharing 65536 pixels: the menu or the chooser first, then the status bar and the walls */

static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (g_layers >= 4U || g_layer_px + w * h > 65536U) return 0U;
  if (r->overlay_layer_bitmap(g_layers + 1U, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(g_layers + 1U) != 0) return 0U;
  g_layer_px += w * h;
  return ++g_layers;
}

#define MENU_DOWN 12   /* below the middle of the picture */
#define MENU_H (59 + 13 * MENU_ITEMS)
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

/* Draws `s`; `shadow` (0 = none) falls one pixel down and right. */
static void text(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) {
  int32_t pass;
  for (pass = shadow != 0U ? 1 : 0; pass >= 0; --pass) {
    int32_t cx = x + pass * scale;
    const char *t;
    for (t = s; *t != 0; ++t, cx += 6 * scale) {
      uint32_t gi = 0U;
      int32_t r, c;
      while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *t) ++gi;
      if (k_glyph_chars[gi] == 0) continue;   /* a space, and anything else: blank */
      for (r = 0; r < 7; ++r)
        for (c = 0; c < 5; ++c)
          if (((k_glyphs[gi][r] >> (4 - c)) & 1U) != 0U) fill(cx + c * scale, y + (r + pass) * scale, scale, scale, pass != 0 ? shadow : rgba);
    }
  }
}

static void text_center(int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text((g_bw - text_w(s, scale)) / 2, y, s, scale, rgba, shadow); }

/* The panel behind a text: darker towards the bottom, cut corners, two lines of light. */
static void board(void) {
  int32_t x, y, k;
  for (y = 0; y < g_bh; ++y)
    for (x = 0; x < g_bw; ++x) {
      const int32_t ex = x < g_bw - 1 - x ? x : g_bw - 1 - x, ey = y < g_bh - 1 - y ? y : g_bh - 1 - y;
      uint32_t c = 0xF2U;
      for (k = 0; k < 3; ++k) { const int32_t a = (int32_t)(PANEL_TOP >> (16 - 8 * k)) & 255, b = (int32_t)(PANEL_END >> (16 - 8 * k)) & 255; c |= (uint32_t)(a + (b - a) * y / g_bh) << (24 - 8 * k); }
      if (ex + ey < 4) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 4) c = 0x000004FFU;
      else if (ex == 1 || ey == 1 || ex + ey == 5) c = PANEL_LINE;
      else if (ex == 3 || ey == 3 || ex + ey == 7) c = PANEL_INNER;
      put(x, y, c);
    }
}

static uint32_t append(char *line, uint32_t n, uint32_t cap, const char *t) { while (*t != 0 && n + 1U < cap) line[n++] = *t++; line[n] = 0; return n; }

static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r, uint32_t now) {
  static const char *const labels[MENU_ITEMS] = {"RESUME", ("GO TO" STAGE_WORD), "STATUS BAR", "RUMBLE", "INFINITE LIVES", "INVINCIBLE", SPECIAL_WORD, REFILL_WORD};
  char line[40];
  uint32_t i, n;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  board();
  text_center(9, MENU_TITLE, 1, BRIGHT, SHADE);
  text_center(20, k_stage_name[now], 1, DIM, 0U);
  fill(16, 31, MENU_W - 32, 1, RULE);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 38 + (int32_t)i * 13;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? BRIGHT : WHITE;
    const uint32_t on = i == ITEM_RUMBLE ? st.rumble : i == ITEM_LIVES ? st.lives : i == ITEM_INVINCIBLE ? st.invincible : st.special;
    const char *value = "";
    if (i == ITEM_STAGE) { n = append(line, 0U, sizeof line, "< "); n = append(line, n, sizeof line, k_stage_name[st.stage]); (void)append(line, n, sizeof line, " >"); value = line; }
    else if (i == ITEM_HUD) value = st.hud == HUD_WIDE ? "< WIDE >" : "< CLASSIC >";
    else if (i == ITEM_REFILL) value = st.refilled != 0U ? "FULL" : "";
    else if (i != ITEM_RESUME) value = on != 0U ? "< ON >" : "< OFF >";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, CURSOR); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, BRIGHT, SHADE); }
    text(24, iy, labels[i], 1, col, SHADE);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, SHADE);
  }
  fill(16, MENU_H - 17, MENU_W - 32, 1, RULE);
  text_center(MENU_H - 12, st.cursor == ITEM_STAGE ? "A GO THERE   B RESUME" : "A SELECT   B RESUME", 1, DIM, 0U);
  if (layer_open(r, 4U, 0U, 0, MENU_DOWN, MENU_W, MENU_H, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* The title's chooser: a hint while it is closed. */
#define PICK_W 256
#define PICK_H 15
static uint8_t g_pick[PICK_W * PICK_H * 4];

static void draw_pick(const SegaGenesisRenderApi *r) {
  char line[44];
  uint32_t n = 0U;
  if (st.pick != 0U) { n = append(line, 0U, sizeof line, "< "); n = append(line, n, sizeof line, k_stage_name[st.stage]); (void)append(line, n, sizeof line, " >  A OK  B NO"); }
  else if (st.start != 0U) { n = append(line, 0U, sizeof line, "START AT "); n = append(line, n, sizeof line, k_stage_name[st.start - 1U]); (void)append(line, n, sizeof line, "  C CHANGE"); }
  else (void)append(line, 0U, sizeof line, PICK_HINT);
  g_buf = g_pick; g_bw = text_w(line, 1) + 14; g_bh = PICK_H;
  if (g_bw > PICK_W) g_bw = PICK_W;
  board();
  text_center(4, line, 1, st.pick != 0U ? BRIGHT : WHITE, SHADE);
  if (layer_open(r, 7U, 0U, 0, -PICK_UP, (uint32_t)g_bw, PICK_H, 2U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, (uint32_t)g_bw, PICK_H, g_pick, (uint32_t)g_bw * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the frame's pixels */
static int32_t wrap(int32_t v, int32_t size) { return ((v % size) + size + size / 2) % size - size / 2; }
static int32_t clamp0(int32_t v, int32_t top) { return v < 0 ? 0 : v > top ? top : v; }
static uint32_t base_of(const uint16_t *reg, uint32_t plane) { return plane == 0U ? ((uint32_t)reg[2] & 0x38U) << 10U : ((uint32_t)reg[4] & 7U) << 13U; }

static uint32_t tile_pixel(const uint8_t *vram, uint32_t word, uint32_t px, uint32_t py) {   /* the colour (palette line x 16 + index) of one pixel of a cell, 0 = transparent */
  const uint32_t x = (word & 0x0800U) != 0U ? 7U - px : px, y = (word & 0x1000U) != 0U ? 7U - py : py;
  const uint8_t two = vram[(word & 0x7FFU) * 32U + y * 4U + x / 2U];
  const uint32_t ci = (x & 1U) != 0U ? two & 15U : (uint32_t)two >> 4U;
  return ci == 0U ? 0U : ((word >> 13U) & 3U) * 16U + ci;
}

/* The pixel of a plane at (x, y) of the picture; bit 8: it has priority. */
static uint32_t plane_pixel(const SegaGenesisFrameView *v, uint32_t base, int32_t hs, int32_t vs, int32_t x, int32_t y) {
  const uint32_t px = (uint32_t)(x - hs) & 511U, py = (uint32_t)(y + vs) & 255U, word = rd16(v->vram + base + (py >> 3U) * 128U + (px >> 3U) * 2U), c = tile_pixel(v->vram, word, px & 7U, py & 7U);
  return c == 0U ? 0U : c | ((word & 0x8000U) != 0U ? 0x100U : 0U);
}

/* ------------------------------------------------------------------------------------------------------------ the curtain */
/* A theatre curtain of red velvet, procedural: `u` columns away from the picture, line `y`. Its gold cord hangs next to the picture; the folds fall into the dark. */
static uint32_t wall_rgba(int32_t u, int32_t y) {
  static const uint8_t fold[16] = {30, 44, 62, 82, 100, 112, 118, 112, 98, 80, 62, 46, 34, 26, 22, 24};
  int32_t k = 100 - u * 5 / 8, t, r, g, b;
  if (u == 0) return 0x080206FFU;
  if (k < 40) k = 40;
  if (u < 5) {   /* the cord, twisted */
    t = ((y + u * 2) & 7) < 4 ? 210 - (u == 1 || u == 4 ? 70 : 0) : 130 - (u == 1 || u == 4 ? 40 : 0);
    return ((uint32_t)t << 24) | ((uint32_t)(t * 3 / 4) << 16) | ((uint32_t)(t / 4) << 8) | 0xFFU;
  }
  t = fold[(u + (y * y) / 9000) & 15];
  if (y < 14) t = t * (y + 6) / 20;                                /* the shadow of the rail */
  if (y >= 196 && y < 204) { r = 90 + t; g = r * 3 / 4; b = r / 4; }   /* the hem */
  else if (y >= 204 && y < 214) { t = ((u * 5 + y) & 3) == 0 ? 40 : 80 + t; r = t; g = t * 7 / 10; b = t / 5; }   /* its fringe */
  else if (y >= 214) { r = t / 8; g = t / 12; b = t / 10; }
  else { r = 24 + t * 7 / 5; g = t / 7; b = 8 + t / 5; }
  return ((uint32_t)(r * k / 100) << 24) | ((uint32_t)(g * k / 100) << 16) | ((uint32_t)(b * k / 100) << 8) | 0xFFU;
}

static uint8_t g_side[2][COVER_MAX * PICTURE_H * 4];
static uint32_t g_wall[COVER_MAX * PICTURE_H];   /* the wall, drawn once */
static uint32_t g_wall_ready;

/* The brightness of the frame, 0 .. 255: that of its palette while the planes show a scene, 0 while they are (nearly) black, as between two areas. */
static uint32_t brightness(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  const uint16_t *reg = v->lines[PICTURE_H / 2].registers;
  uint32_t best = 0U, seen = 0U, i, c;
  uint8_t shines[64];
  int32_t x, y;
  if ((reg[1] & 0x40U) == 0U) return 0U;   /* the display is off */
  for (i = 0U; i < 64U; ++i) {
    uint8_t rgb[3] = {0U, 0U, 0U};
    shines[i] = 0U;
    if (vdp->cram_rgb(v->lines[PICTURE_H / 2].cram, i, rgb) != 0) continue;
    for (c = 0U; c < 3U; ++c) { if (rgb[c] > best) best = rgb[c]; if (rgb[c] > 24U) shines[i] = 1U; }
  }
  for (i = 0U; i < 2U; ++i)
    for (y = 4; y < PICTURE_H; y += 8) {   /* a pixel of every cell */
      int32_t hs = 0, vs = 0;
      if (vdp->read_hscroll(v->vram, reg, i, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, reg, i, 0U, &vs) != 0) return 0U;
      for (x = 4; x < PICTURE_W; x += 8) seen += shines[plane_pixel(v, base_of(reg, i), hs, vs, x, y) & 63U];
    }
  return seen >= 100U ? best : 0U;
}

/* The wall over `cover` columns at one end of the view, at brightness `lit` (0 = black). */
static void draw_wall(const SegaGenesisRenderApi *r, uint32_t right, int32_t cover, uint32_t lit) {
  uint8_t *d = g_side[right];
  int32_t u, y;
  if (cover <= 0) return;
  if (cover > COVER_MAX) cover = COVER_MAX;
  if (g_wall_ready == 0U) { for (y = 0; y < PICTURE_H; ++y) for (u = 0; u < COVER_MAX; ++u) g_wall[y * COVER_MAX + u] = wall_rgba(u, y); g_wall_ready = 1U; }
  for (y = 0; y < PICTURE_H; ++y)
    for (u = 0; u < cover; ++u, d += 4) {
      const uint32_t c = g_wall[y * COVER_MAX + (right == 0U ? cover - 1 - u : u)];
      d[0] = (uint8_t)((c >> 24) * lit / 255U); d[1] = (uint8_t)(((c >> 16) & 255U) * lit / 255U); d[2] = (uint8_t)(((c >> 8) & 255U) * lit / 255U); d[3] = 0xFFU;
    }
  if (layer_open(r, right != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)cover, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)cover, PICTURE_H, g_side[right], (uint32_t)cover * 4U);
}

static int32_t cell_of(int32_t v) { return v >= 0 ? v / 8 : -((7 - v) / 8); }
/* ------------------------------------------------------------------------------------------------------------ the scenery */
static const uint8_t k_all_rows[PICTURE_H / 8] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                  0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};

/* Some backdrops are a picture of 40 cells that never moves, with nothing beside it: how many of its columns at each edge are mirrored back and forth to carry it on, 0 = the backdrop fills its plane. */
static int32_t edge_of(uint32_t level) { return level == 6U ? 6 : level <= 1U || level == 7U || level == 8U ? 14 : 0; }

#define WIN_X0 (-16)
#define WIN_COLS 72
#define WIN_ROWS 32
static uint32_t carry_backdrop(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t edge) {
  static uint16_t words[WIN_COLS * WIN_ROWS];
  static const uint8_t none[PICTURE_H / 8] = {0U};
  int32_t hs = 0, vs = 0, y, row, c;
  if (edge == 0 || vdp->read_vscroll(v->lines[0].vsram, v->lines[0].registers, 1U, 0U, &vs) != 0) return 0U;
  for (y = 0; y < PICTURE_H; y += 8) if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &hs) != 0 || wrap(hs, 512) < -7 || wrap(hs, 512) > 7) return 0U;
  for (row = 0; row < WIN_ROWS; ++row)
    for (c = 0; c < WIN_COLS; ++c) {
      const int32_t col = WIN_X0 + c, away = col < 0 ? -1 - col : col - 40, k = away % (2 * edge), in = k < edge ? k : 2 * edge - 1 - k;
      const int32_t from = away < 0 ? col : col < 0 ? in : 39 - in;
      words[row * WIN_COLS + c] = (uint16_t)(rd16(v->vram + base_of(v->lines[0].registers, 1U) + (uint32_t)(((cell_of(vs) + row) & 31) * 64 + from) * 2U) ^ (away >= 0 && k < edge ? 0x800U : 0U));
    }
  if (r->scenery_window(1U, WIN_X0, cell_of(vs), WIN_COLS, WIN_ROWS, words) != 0) return 0U;
  (void)r->scenery_generic_rows(1U, none, PICTURE_H, PICTURE_H / 8U);
  return 1U;
}

/* The Flyin' King: the map is empty off the flight's diagonal, where the original picture never looks. An empty cell goes on with the ground two blocks nearer to the middle. */
static uint32_t carry_ground(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static uint16_t words[WIN_COLS * WIN_ROWS];
  static const uint8_t none[PICTURE_H / 8] = {0U};
  int32_t hs = 0, vs = 0, row, c, x0;
  if (vdp->read_vscroll(v->lines[0].vsram, v->lines[0].registers, 0U, 0U, &vs) != 0 || vdp->read_hscroll(v->vram, v->lines[0].registers, 0U, 0U, &hs) != 0) return 0U;
  x0 = cell_of(-hs) - 16;
  for (row = 0; row < WIN_ROWS; ++row) {
    uint16_t *w = words + row * WIN_COLS;
    for (c = 0; c < WIN_COLS; ++c) w[c] = (uint16_t)rd16(v->vram + base_of(v->lines[0].registers, 0U) + (uint32_t)(((cell_of(vs) + row) & 31) * 64 + ((x0 + c) & 63)) * 2U);
    for (c = WIN_COLS / 2; c < WIN_COLS; ++c) if (w[c] == 0U) w[c] = w[c - 4];
    for (c = WIN_COLS / 2; c >= 0; --c) if (w[c] == 0U) w[c] = w[c + 4];
  }
  if (r->scenery_window(0U, x0, cell_of(vs), WIN_COLS, WIN_ROWS, words) != 0) return 0U;
  (void)r->scenery_generic_rows(0U, none, PICTURE_H, PICTURE_H / 8U);
  return 1U;
}

/* How many of the 2 x margin extra columns lie left of the picture: centred, moved so that the view stays inside the level. A level narrower than the view stands in its middle. */
static int32_t placement(int32_t margin, int32_t room_left, int32_t room_right) {
  if (room_left + room_right <= 2 * margin) return room_left + (2 * margin - room_left - room_right) / 2;
  if (room_left < margin) return room_left;
  return room_right < margin ? 2 * margin - room_right : margin;
}

/* ------------------------------------------------------------------------------------------------------------ the lives, the energy and the counters */
/* They are the first sprites of the game's table, then the pieces of Jim's face; some levels have a counter at the right. Some levels also cover the first 16 columns of the picture with a black strip, behind which the original loads its columns: the wide view goes past it, so it is left out. For the wide view they are left out of the picture and drawn again at the ends of the view. */
static GenesisVirtualSpriteSet g_set;
static void hud_piece(const SegaGenesisFrameView *v, uint32_t w, uint32_t h, uint32_t word, int32_t x, int32_t y) {
  GenesisVirtualSprite *s;
  uint32_t i;
  if (g_set.count >= GENESIS_VSPRITE_MAX || (word & 0x7FFU) + w * h > 0x800U) return;
  for (i = (word & 0x7FFU) * 32U; i < ((word & 0x7FFU) + w * h) * 32U; ++i) g_set.authored_vram[i] = v->vram[i];
  s = &g_set.sprites[g_set.count++];
  s->provenance = GENESIS_VSPRITE_MOD_AUTHORED; s->layer = GENESIS_VSPRITE_LAYER_ABOVE_ALL;
  s->width_cells = (uint8_t)w; s->height_cells = (uint8_t)h; s->palette = (uint8_t)((word >> 13U) & 3U);
  s->h_flip = (uint8_t)((word >> 11U) & 1U); s->v_flip = (uint8_t)((word >> 12U) & 1U);
  s->has_clip = 0U; s->flags = 0U; s->tile_index = (uint16_t)(word & 0x7FFU);
  s->x = (int16_t)x; s->y = (int16_t)y; s->clip_x = 0; s->clip_y = 0; s->clip_w = 0U; s->clip_h = 0U;
}

/* `dl`, `dr`: how far the left and the right group move (columns). */
static void draw_hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, uint32_t level, int32_t dl, int32_t dr) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint8_t gone[80];
  uint32_t i, n = 0U, idx = 0U, part = 0U;   /* part 0: the figures, 1: Jim's face, 2: the rest */
  g_set.budget_mode = GENESIS_VSPRITE_BUDGET_EXTENDED; g_set.space = GENESIS_VSPRITE_SPACE_PRESENTATION; g_set.count = 0U;
  for (i = 0U; i < 128U; ++i) g_set.authored_cram[i] = v->lines[0].cram[i];
  for (i = 0U; i < 80U; ++i) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const int32_t x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128, y = (int32_t)(rd16(e) & 0x3FFU) - 128;
    const uint32_t w = ((e[2] >> 2) & 3U) + 1U, high = (e[2] & 3U) + 1U, word = rd16(e + 4), tile = word & 0x7FFU;
    uint32_t mine = 0U;
    if (word == BLIND) { gone[n++] = (uint8_t)idx; idx = e[3] & 0x7FU; if (idx == 0U || idx >= 80U) break; continue; }
    if (part == 0U) {
      if ((word & 0xE000U) == 0xA000U && ((tile >= 0x680U && tile < 0x6A0U && x > 0) || (x == 16 && y == 192))) mine = 1U; else part = 1U;
    }
    if (part == 1U) {
      if ((word & 0xE000U) == 0xA000U && x >= 0 && x + (int32_t)w * 8 <= 56 && y >= 0 && y + (int32_t)high * 8 <= 64) mine = 1U; else part = 2U;
    }
    if (part == 2U && y > 0 && y < 56 && x >= 264) {
      if (level == 10U && high == 3U && y == 10 && (word & 0xE000U) == 0xA000U) mine = 1U;             /* the clock of Lorenzen's Soil */
      if (level >= 2U && level <= 4U && (word & 0xE000U) == 0x8000U && x + (int32_t)w * 8 <= 320) mine = 1U;   /* the puppies left */
    }
    if (mine != 0U) { hud_piece(v, w, high, word, x + (x < 160 ? dl : dr), y); gone[n++] = (uint8_t)idx; }
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= 80U) break;
  }
  if (n == 0U || g_set.count == 0U || r->virtual_sprites(&g_set) != 0) return;
  (void)r->suppress_sprites(gone, n);
  (void)r->view_bound(SEGA_GEN_COMPONENT_SPRITES);
}

static uint32_t frame_title(const SegaGenesisFrameView *v) {
  const uint8_t *t = v->work_ram + THINGS;
  return v->work_ram[JIM] == 0U && t[0] == 0U && t[THING_SIZE] == 0x85U && t[2U * THING_SIZE] == 0x85U && (rd16(t + THING_SIZE + 2) & 0xFFF0U) == 0x1040U && (rd16(t + 2U * THING_SIZE + 2) & 0xFFF0U) == 0x1050U ? 1U : 0U;
}

/* 1 when the picture reaches its own left or right edge with something else than one colour (the cows): there it ends, and the curtain begins. */
static uint32_t framed(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  uint32_t side, p, first, other;
  int32_t y;
  for (side = 0U; side < 2U; ++side) {
    first = 0U; other = 0U;
    for (y = 1; y < PICTURE_H; y += 4) {
      uint32_t c = 0U;
      for (p = 0U; p < 2U; ++p) {
        int32_t hs = 0, vs = 0;
        if (vdp->read_hscroll(v->vram, v->lines[y].registers, p, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, p, 0U, &vs) != 0) return 0U;
        if (c == 0U) c = plane_pixel(v, base_of(v->lines[y].registers, p), hs, vs, side == 0U ? 1 : PICTURE_W - 2, y) & 63U;
      }
      if (y == 1) first = c; else if (c != first) ++other;
    }
    if (other >= 20U) return 1U;
  }
  return 0U;
}

static void draw_level(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const uint32_t level = v->work_ram[LEVEL], lit = brightness(v, vdp);
  int32_t cam = (int32_t)rd16(v->work_ram + CAMERA), hs = 0, from, to, left, right, cover_l, cover_r;
  if (vdp->read_hscroll(v->vram, v->lines[112].registers, 0U, 112U, &hs) == 0) { const int32_t d = wrap(-hs - cam, 512); if (d > -32 && d < 32) cam += d; }   /* where this very picture was taken */
  from = level == 10U ? 32 : 16;                                 /* the first column of blocks is never drawn; Lorenzen's Soil leaves the second one empty */
  if (from > cam) from = cam;
  to = (int32_t)rd16(v->work_ram + LEVEL_WIDTH) * 16 - 16;
  if (to < cam + PICTURE_W) to = cam + PICTURE_W;
  left = placement(m, cam - from, to - cam - PICTURE_W);
  right = 2 * m - left;
  cover_l = clamp0(left - (cam - from), left);
  cover_r = clamp0(right - (to - cam - PICTURE_W), right);
  { char scene[9] = "level-00"; scene[6] = (char)('0' + level / 10U); scene[7] = (char)('0' + level % 10U); (void)r->scene(scene, 8U); }
  if (level != 5U || carry_ground(r, v, vdp) == 0U) (void)r->scenery_generic_rows(0U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
  if (carry_backdrop(r, v, vdp, edge_of(level)) == 0U) (void)r->scenery_generic_rows(1U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
  (void)r->view_left((uint32_t)left, (uint32_t)m);
  draw_wall(r, 0U, cover_l, lit);
  draw_wall(r, 1U, cover_r, lit);
  draw_hud(r, v, level, st.hud == HUD_WIDE ? cover_l - left : 0, st.hud == HUD_WIDE ? right - cover_r : 0);
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  int32_t m;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->vdp == NULL || (v = f->frame) == NULL) return;
  if (v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count < (uint32_t)PICTURE_H) return;
  r = f->render;
  g_layers = 0U; g_layer_px = 0U;
  m = v->width == (uint32_t)PICTURE_W && v->side <= SIDE_MAX ? (int32_t)v->side : 0;   /* the margin this very frame is produced with; 0 at the original aspect */
  if (st.menu != 0U) { uint32_t i, now = 0U; for (i = 0U; i < STAGES; ++i) if (k_stage[i].level == v->work_ram[LEVEL]) now = i; draw_menu(h, r, now); }
  else if (frame_title(v) != 0U && brightness(v, f->vdp) > 128U) draw_pick(r);   /* the title is there */
  if (m == 0) return;
  if (v->work_ram[JIM] != 0U && rd16(v->work_ram + LEVEL_WIDTH) >= 20U && v->work_ram[LEVEL] < STAGES) draw_level(r, v, f->vdp, m);
  else if (framed(v, f->vdp) != 0U) {
    const uint32_t lit = brightness(v, f->vdp);
    draw_wall(r, 0U, m, lit);
    draw_wall(r, 1U, m, lit);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the provider */
static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  if (host->platform != SEGA_MOD_PLATFORM || host->platform_features == NULL) return 1;
  state_reset();
  return 0;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  switch (host->phase) {
    case SEGA_MOD_PHASE_RESET: state_reset(); rumble_forget(); break;
    case SEGA_MOD_PHASE_INPUT: intercept(host); break;
    case SEGA_MOD_PHASE_POST_INPUT: post_input(host); break;
    case SEGA_MOD_PHASE_FRAME_END: frame_end(host); break;
    case SEGA_MOD_PHASE_RENDER: provider_render(host); break;
    default: break;
  }
}

/* The mod state as big-endian words, each checked against its largest value on load. */
static void state_words(uint32_t w[STATE_WORDS], int out) {
  uint32_t *const f[STATE_WORDS] = {&st.hud, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.resume_wait, &st.fire, &st.refilled, &st.lives, &st.hold,
                                    &st.invincible, &st.special, &st.kept, &st.rumble, &st.stage, &st.go, &st.pick, &st.start, &st.fresh, &st.in_play};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}
static const uint32_t k_state_max[STATE_WORDS] = {HUD_CLASSIC, 1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, 1U, 1U, 1U, LIVES_MAX + 1U,
                                                  1U, 1U, KEPT_MAX, 1U, STAGES - 1U, GO_FRAMES, 1U, STAGES, FRESH_FRAMES, 1U};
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
  state_words(v, 0);
  rumble_forget();
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, MOD_ID, 1U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
