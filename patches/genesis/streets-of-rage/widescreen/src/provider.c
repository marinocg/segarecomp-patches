/* Streets of Rage (Genesis, World): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11) and three typed ROM edits (edits/sprites.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the street itself: the game keeps both name tables right for at least 96 pixels on each side of the picture, so the VDP's own words are the scenery; the ROM edits keep the fighters and things that stand there;
 * (2) the status bar over the whole width of the view: player 1 at the left, the time in the middle, player 2 at the right;
 * (3) a drawn NIGHT WALL (this package's own procedural art) where there is nothing beside the picture: past the ends of a round, beside Round 7's lift, on the title, the menus and the story. It follows the brightness
 *     of the game's palette;
 * (4) a pause menu over the game's own pause, and a round choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xFF00 the state, 0xFF02 the round, 0xFF04 its section, 0xE002 the camera's x, 0xFA46 the pause flag, 0xFB58 the ticks of the clock's second, 0xFF18 who plays (a bit per
 * player), 0xFF20 the lives and 0xFF21 the special attacks of player 1 (player 2: three bytes on), 0xFF2A an attract demo, 0xB800 the fighters (0x80 bytes each, the players first): +0x32 energy.
 * With the default options the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define STATE 0xFF00U
#define ROUND 0xFF02U
#define CAMERA 0xE002U
#define PAUSE_FLAG 0xFA46U     /* its high byte */
#define CLOCK_TICKS 0xFB58U
#define CLOCK_SECOND 0x5AU
#define PLAYERS 0xFF18U
#define COUNTS 0xFF20U
#define DEMO 0xFF2AU
#define FIGHTERS 0xB800U
#define ENERGY_AT 0x32U
#define ENERGY_SIZE 2U
#define ENERGY_FULL 0x50U
#define LIVES_SIZE 1U
#define LIVES_MAX 99U
#define FOES 16U
#define STATE_TITLE 0x0AU
#define STATE_ROUND 0x28U      /* a round is set up: ROUND 1 START */
#define LETTERS_Y 80           /* ROUND 1 START flies between lines 80 and 112 */
#define STATE_CLEAR 0x18U      /* ROUND 1 CLEAR */
#define STATE_LOAD 0x14U
#define STATE_PLAY 0x16U
#define STATE_PICK 0x10U       /* the fighter is chosen */
#define BAR_ROWS 5             /* four, and a fifth while a boss shows its energy */
#define BAR_H (BAR_ROWS * 8)

#define ROUND_WORD "ROUND"
#define SPECIAL_WORD "ENDLESS SPECIALS"
#define MENU_TITLE "STREETS OF RAGE"
#define MOD_ID "streets-of-rage-widescreen"
#define ROUNDS 8U
#define PICK_UP 31             /* the title's chooser stands between PRESS START and the copyright */
#define LIFT 6U                /* Round 7: a lift, one screen wide */
static const char *const k_round_name[ROUNDS] = {"1", "2", "3", "4", "5", "6", "7", "8"};

enum { ITEM_RESUME, ITEM_STAGE, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_SPECIAL, ITEM_CLOCK, ITEM_REFILL, MENU_ITEMS };

/* The panel: the yellow frame of the game's status bar, in the dark. */
#define BRIGHT 0xFFF070FFU
#define WHITE 0xF0F0F0FFU
#define DIM 0x98A8B8FFU
#define SHADE 0x080808FFU
#define RULE 0x806820FFU
#define CURSOR 0xD0301860U
#define PANEL_TOP 0x2C2C34U
#define PANEL_END 0x0C0C10U
#define PANEL_LINE 0xFFE020FFU
#define PANEL_INNER 0x605010FFU

#define PICTURE_W 320
#define PICTURE_H 224
#define SIDE_MAX 64           /* the margin of a 2:1 view */
#define SIDE_256 96           /* the same view around a 256-pixel picture */
#define REACH 78              /* columns beside the picture where the game's sprites can stand: the whole width of a 16:9 view on one side */
#define COVER_MAX 96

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
  uint32_t fire;         /* 1: refill the energy at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t lives;        /* 0/1: infinite lives */
  uint32_t hold[2];      /* the lives kept for each player + 1, 0 = none yet */
  uint32_t invincible;   /* 0/1: the energy is held full */
  uint32_t special;      /* 0/1: the special attack is always ready */
  uint32_t clock;        /* 0/1: the clock stands still */
  uint32_t rumble;       /* 0/1: rumble the gamepads (on by default) */
  uint32_t stage;        /* the round shown by the menu or the title's chooser, 0..ROUNDS-1 */
  uint32_t go;           /* 1..GO_FRAMES: go to that round as soon as the game runs, 0 = no */
  uint32_t pick;         /* 1 while the title's chooser is open */
  uint32_t start;        /* the round + 1 the next new game starts in, 0 = the game's own start */
  uint32_t fresh;        /* 1 while a new game is being chosen: its first round is not set up yet */
  uint32_t in_play;      /* 1 while a round is in play (paused or not) and a player plays it */
} ModState;
#define STATE_WORDS 22U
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
static uint32_t player_at(uint32_t p) { return FIGHTERS + p * 0x80U; }
static uint32_t lives_at(uint32_t p) { return COUNTS + p * 3U; }
static uint32_t state_of(const SegaModHost *h) { uint32_t s = 0U; return rd(h, STATE, 2U, &s) == 0 ? s : 0U; }
static uint32_t demo_runs(const SegaModHost *h) { uint32_t d = 0U; return rd(h, DEMO, 1U, &d) != 0 || d != 0U ? 1U : 0U; }
static uint32_t title_shown(const SegaModHost *h) { return state_of(h) == STATE_TITLE ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { uint32_t p = 0U; return rd(h, PAUSE_FLAG, 1U, &p) == 0 && p != 0U ? 1U : 0U; }
static uint32_t player_lives(const SegaModHost *h, uint32_t p, uint32_t *v) { return rd(h, lives_at(p), 1U, v) == 0 && *v <= LIVES_MAX ? 1U : 0U; }
static uint32_t player_energy(const SegaModHost *h, uint32_t p, uint32_t *v) { return rd(h, player_at(p) + ENERGY_AT, 2U, v) == 0 && *v <= ENERGY_FULL ? 1U : 0U; }
static uint32_t player_special(const SegaModHost *h, uint32_t p, uint32_t *v) { return rd(h, lives_at(p) + 1U, 1U, v) == 0 ? 1U : 0U; }
static uint32_t special_used(uint32_t before, uint32_t now) { return now + 1U == before ? 1U : 0U; }
static void keep_special(const SegaModHost *h, uint32_t p) { uint32_t v = 0U; if (player_special(h, p, &v) != 0U && v == 0U) (void)wr(h, lives_at(p) + 1U, 1U, 1U); }   /* one is always left */
static uint32_t player_plays(const SegaModHost *h, uint32_t p) { uint32_t who = 0U; return rd(h, PLAYERS, 1U, &who) == 0 ? (who >> p) & 1U : 0U; }
static uint32_t round_in_play(const SegaModHost *h) { return state_of(h) == STATE_PLAY && demo_runs(h) == 0U && (player_plays(h, 0U) != 0U || player_plays(h, 1U) != 0U) ? 1U : 0U; }
static uint32_t round_now(const SegaModHost *h) { uint32_t s = 0U; return rd(h, ROUND, 2U, &s) == 0 && s < ROUNDS ? s : 0U; }
static uint32_t foe_energy(const SegaModHost *h, uint32_t i) {   /* 0: nobody there */
  uint32_t kind = 0U, v = 0U;
  return rd(h, player_at(2U + i), 1U, &kind) == 0 && kind != 0U && rd(h, player_at(2U + i) + ENERGY_AT, 2U, &v) == 0 && v < 0x4000U ? v : 0U;
}
static void keep_clock(const SegaModHost *h) { (void)wr(h, CLOCK_TICKS, 2U, CLOCK_SECOND); }   /* the second never ends */

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). Each player's own gamepad feels that player's own events. */
#define UNKNOWN 0xFFFFFFFFUL
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_prev_energy[2] = {UNKNOWN, UNKNOWN}, g_prev_lives[2] = {UNKNOWN, UNKNOWN};
static uint32_t g_prev_special[2] = {UNKNOWN, UNKNOWN};
static uint32_t g_foe[FOES];      /* the foes' energy at the previous frame end */
static uint32_t g_rumbling[2];    /* 1 while a non-zero request may still be running */
static uint32_t g_strong[2];      /* frames a strong event still lasts: a light one does not cut it short */

static void rumble(const SegaModHost *h, uint32_t who, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(who + 1U, low, high, ms) == SEGA_MOD_OK) g_rumbling[who] = low != 0U || high != 0U ? 1U : 0U;
}

/* A reset or a loaded state: the remembered words belong to another moment (nothing is replayed from them). */
static void rumble_forget(void) {
  uint32_t p;
  for (p = 0U; p < 2U; ++p) { g_prev_energy[p] = UNKNOWN; g_prev_lives[p] = UNKNOWN; g_strong[p] = 0U; }
  g_prev_special[0] = UNKNOWN; g_prev_special[1] = UNKNOWN;
  for (p = 0U; p < FOES; ++p) g_foe[p] = 0U;
  g_rumble_cue = 0U;
}

/* 1 when a foe lost energy since the previous frame: a blow landed. */
static uint32_t blow_landed(const SegaModHost *h) {
  uint32_t i, landed = 0U;
  for (i = 0U; i < FOES; ++i) {
    const uint32_t now = foe_energy(h, i);
    if (now < g_foe[i] && g_foe[i] - now < ENERGY_FULL) landed = 1U;
    g_foe[i] = now;
  }
  return landed;
}

/* The game's events, read at the frame end from the words the package already reads: a hit taken, a lost life, a new life, a meal, the special attack, and a light tap for every blow that lands. */
static void rumble_events(const SegaModHost *h, uint32_t paused) {
  uint32_t p;
  const uint32_t quiet = st.rumble == 0U || st.menu != 0U || paused != 0U || st.in_play == 0U ? 1U : 0U;
  const uint32_t landed = blow_landed(h) != 0U && player_plays(h, 0U) + player_plays(h, 1U) == 1U ? 1U : 0U;   /* with two players a blow has no name on it */
  for (p = 0U; p < 2U; ++p) {
    uint32_t energy = 0U, lives = 0U;
    uint32_t special = UNKNOWN;
    const uint32_t ok = player_plays(h, p) != 0U && player_energy(h, p, &energy) != 0U && player_lives(h, p, &lives) != 0U ? 1U : 0U;
    if (ok != 0U && player_special(h, p, &special) == 0U) special = UNKNOWN;
    if (g_strong[p] != 0U) --g_strong[p];
    if (quiet != 0U) {   /* silence; the events seen meanwhile are not replayed */
      if (g_rumbling[p] != 0U) rumble(h, p, 0U, 0U, 0U);
      if (p == 0U && g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 0U, 22000U, 30000U, 90U); g_rumbling[0] = 0U; }
      g_strong[p] = 0U;
    } else if (ok != 0U && g_prev_energy[p] != UNKNOWN) {
      if (energy == 0U && g_prev_energy[p] != 0U) { rumble(h, p, 65535U, 32000U, 600U); g_strong[p] = 36U; }                    /* knocked out */
      else if (energy < g_prev_energy[p]) {                                                                                  /* a hit: the harder it is, the stronger */
        const uint32_t hurt = (g_prev_energy[p] - energy) * 100U / ENERGY_FULL, k = hurt > 25U ? 25U : hurt;
        rumble(h, p, 26000U + k * 1400U, 38000U + k * 1000U, 140U + k * 6U); g_strong[p] = 10U;
      }
      else if (g_prev_special[p] != UNKNOWN && special_used(g_prev_special[p], special) != 0U) { rumble(h, p, 60000U, 45000U, 700U); g_strong[p] = 42U; }   /* the special attack */
      else if (lives == g_prev_lives[p] + 1U && st.lives == 0U) { rumble(h, p, 12000U, 40000U, 160U); g_strong[p] = 10U; }     /* a new life */
      else if (energy > g_prev_energy[p] && g_prev_energy[p] != 0U && st.invincible == 0U && g_strong[p] == 0U) rumble(h, p, 6000U, 24000U, 90U);   /* a meal */
      else if (landed != 0U && g_strong[p] == 0U) rumble(h, p, 9000U, 20000U, 60U);                                            /* a blow lands */
    }
    g_prev_energy[p] = ok != 0U ? energy : UNKNOWN;
    g_prev_lives[p] = ok != 0U ? lives : UNKNOWN;
    g_prev_special[p] = ok != 0U ? special : UNKNOWN;
  }
  g_rumble_cue = 0U;
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

static void step_stage(uint32_t back) { st.stage = back != 0U ? (st.stage + ROUNDS - 1U) % ROUNDS : (st.stage + 1U) % ROUNDS; }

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
      case ITEM_LIVES: st.lives ^= 1U; st.hold[0] = 0U; st.hold[1] = 0U; break;
      case ITEM_INVINCIBLE: st.invincible ^= 1U; break;
      case ITEM_SPECIAL: st.special ^= 1U; break;
      case ITEM_CLOCK: st.clock ^= 1U; break;
      default: if (confirm != 0U) st.fire = 1U; break;
    }
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The title's chooser: C opens it, Left and Right change the round, A or C takes it, B leaves everything as it was. */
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
  if ((edge & BTN_C) != 0U && title_shown(h) != 0U) { st.stage = st.start != 0U ? st.start - 1U : 0U; st.pick = 1U; st.suppress |= BTN_C; out &= ~BTN_C; }
  if ((edge & BTN_START) != 0U && st.in_play != 0U && st.resume_wait == 0U && player_plays(h, 0U) != 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

/* Infinite lives, invincible, refill, the special and the clock: each writes only its own word, only while a round is in play. */
static void keep_options(const SegaModHost *h) {
  uint32_t p, v;
  for (p = 0U; p < 2U; ++p) {
    if (player_plays(h, p) == 0U) { st.hold[p] = 0U; continue; }
    /* the highest count seen is kept (two at least, so that a loss is never the last); a loss is written back */
    if (st.lives != 0U && player_lives(h, p, &v) != 0U) {
      if (v + 1U > st.hold[p]) st.hold[p] = v + 1U;
      if (st.hold[p] < 3U) st.hold[p] = 3U;
      if (v + 1U < st.hold[p]) (void)wr(h, lives_at(p), LIVES_SIZE, st.hold[p] - 1U);
    }
    /* an energy that a hit lowered (and did not empty) is full again: never revives */
    if ((st.invincible != 0U || st.fire != 0U) && player_energy(h, p, &v) != 0U && v != 0U && (v >= ENERGY_FULL || wr(h, player_at(p) + ENERGY_AT, ENERGY_SIZE, ENERGY_FULL) == 0) && st.fire != 0U) st.refilled = 1U;
    if (st.special != 0U) keep_special(h, p);
  }
  if (st.clock != 0U) keep_clock(h);
}

static void post_input(const SegaModHost *h) {
  const uint32_t state = state_of(h);
  if (st.start != 0U && (state == STATE_PICK || state == STATE_PICK + 2U)) st.fresh = 1U;   /* a new game: its fighter is being chosen */
  else if (st.fresh != 0U && state == STATE_ROUND) { (void)wr(h, ROUND, 2U, st.start - 1U); st.fresh = 0U; }
  else if (state == STATE_TITLE || state == STATE_PLAY) st.fresh = 0U;
  if (st.in_play != 0U && state == STATE_PLAY && demo_runs(h) == 0U) keep_options(h);
  st.fire = 0U;
  if (st.go == 0U) return;
  if (st.menu == 0U && st.resume_wait == 0U && game_paused(h) == 0U) {   /* the game's own way into a round: its number, then the state that sets it up */
    if (st.in_play != 0U && state == STATE_PLAY && wr(h, ROUND, 4U, st.stage << 16U) == 0) (void)wr(h, STATE, 2U, STATE_ROUND);
    st.go = 0U;
  } else if (++st.go > GO_FRAMES) st.go = 0U;
}

static void frame_end(const SegaModHost *h) {
  const uint32_t paused = game_paused(h);
  st.in_play = round_in_play(h);
  if (title_shown(h) == 0U) st.pick = 0U;
  rumble_events(h, paused);
  if (st.menu != 0U) { if (paused == 0U || st.in_play == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (paused != 0U && st.in_play != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; st.stage = round_now(h); }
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

#define MENU_W 200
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

static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const labels[MENU_ITEMS] = {"RESUME", ("GO TO " ROUND_WORD), "STATUS BAR", "RUMBLE", "INFINITE LIVES", "INVINCIBLE",
                                                 SPECIAL_WORD,
                                                 "STOP THE CLOCK",
                                                 "REFILL ENERGY"};
  char line[24];
  uint32_t i, n;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  board();
  text_center(9, MENU_TITLE, 1, BRIGHT, SHADE);
  n = append(line, 0U, sizeof line, ROUND_WORD " "); (void)append(line, n, sizeof line, k_round_name[round_now(h)]); text_center(20, line, 1, DIM, 0U);
  fill(16, 31, MENU_W - 32, 1, RULE);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 38 + (int32_t)i * 13;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? BRIGHT : WHITE;
    const uint32_t on = i == ITEM_RUMBLE ? st.rumble : i == ITEM_LIVES ? st.lives
                        : i == ITEM_SPECIAL ? st.special
                        : i == ITEM_CLOCK ? st.clock
                        : st.invincible;
    const char *value = "";
    if (i == ITEM_STAGE) { n = append(line, 0U, sizeof line, "< "); n = append(line, n, sizeof line, k_round_name[st.stage]); (void)append(line, n, sizeof line, " >"); value = line; }
    else if (i == ITEM_HUD) value = st.hud == HUD_WIDE ? "< WIDE >" : "< CLASSIC >";
    else if (i == ITEM_REFILL) value = st.refilled != 0U ? "FULL" : "";
    else if (i != ITEM_RESUME) value = on != 0U ? "< ON >" : "< OFF >";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, CURSOR); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, BRIGHT, SHADE); }
    text(24, iy, labels[i], 1, col, SHADE);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, SHADE);
  }
  fill(16, MENU_H - 17, MENU_W - 32, 1, RULE);
  text_center(MENU_H - 12, st.cursor == ITEM_STAGE ? "A GO THERE   B RESUME" : "A SELECT   B RESUME", 1, DIM, 0U);
  if (layer_open(r, 4U, 0U, 0, 12, MENU_W, MENU_H, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* The title's chooser: a hint while it is closed. */
#define PICK_W 176
#define PICK_H 15
static uint8_t g_pick[PICK_W * PICK_H * 4];

static void draw_pick(const SegaGenesisRenderApi *r) {
  char line[32];
  uint32_t n = 0U;
  if (st.pick != 0U) { n = append(line, 0U, sizeof line, "< " ROUND_WORD " "); n = append(line, n, sizeof line, k_round_name[st.stage]); (void)append(line, n, sizeof line, " >  A OK  B NO"); }
  else if (st.start != 0U) { n = append(line, 0U, sizeof line, "START AT "); n = append(line, n, sizeof line, k_round_name[st.start - 1U]); (void)append(line, n, sizeof line, "  C CHANGE"); }
  else (void)append(line, 0U, sizeof line, "C  CHOOSE A " ROUND_WORD);
  g_buf = g_pick; g_bw = text_w(line, 1) + 14; g_bh = PICK_H;
  board();
  text_center(4, line, 1, st.pick != 0U ? BRIGHT : WHITE, SHADE);
  if (layer_open(r, 7U, 0U, 0, -PICK_UP, (uint32_t)g_bw, PICK_H, 2U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, (uint32_t)g_bw, PICK_H, g_pick, (uint32_t)g_bw * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the frame's pixels */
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

/* ------------------------------------------------------------------------------------------------------------ the night wall */
/* A brick wall at night, procedural: `u` columns away from the picture, line `y`. A stone pier stands next to the picture, lit from it; the bricks behind it fall into the dark. */
static uint32_t wall_rgba(int32_t u, int32_t y) {
  const int32_t row = y / 8, x = u + (row & 1) * 8, joint = y % 8 == 7 || x % 16 == 15, grain = ((x / 16) * 37 + row * 101 + (x / 16) * row * 13) % 7;
  int32_t k = 0, red, green, blue;
  if (u == 0) return 0x04050CFFU;
  if (u < 14) {   /* the pier: courses of cut stone */
    const int32_t course = y % 28;
    k = 46 - (u < 7 ? 7 - u : u - 7) * 4 - (course == 27 ? 20 : 0) + (course == 0 ? 10 : 0);
    if (u == 13) k = 8;
    return ((uint32_t)k << 24) | ((uint32_t)(k + 6) << 16) | ((uint32_t)(k + 26) << 8) | 0xFFU;
  }
  k = 100 - (u - 14) * 3 / 4;   /* the light of the street */
  if (k < 34) k = 34;
  red = joint ? 14 : 46 + grain * 3; green = joint ? 12 : 26 + grain * 2; blue = joint ? 26 : 50 + grain * 3;
  if (!joint && y % 8 == 0) { red += 12; green += 8; blue += 14; }
  return ((uint32_t)(red * k / 100) << 24) | ((uint32_t)(green * k / 100) << 16) | ((uint32_t)(blue * k / 100) << 8) | 0xFFU;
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
    for (y = 44; y < PICTURE_H; y += 8) {   /* a pixel of every cell below the status bar */
      int32_t hs = 0, vs = 0;
      if (vdp->read_hscroll(v->vram, reg, i, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, reg, i, 0U, &vs) != 0) return 0U;
      for (x = 4; x < PICTURE_W; x += 8) seen += shines[plane_pixel(v, i == 0U ? ((uint32_t)reg[2] & 0x38U) << 10U : ((uint32_t)reg[4] & 7U) << 13U, hs, vs, x, y) & 63U];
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

/* How many of the 2 x margin extra columns lie left of the picture: centred, moved so that the view stays inside the room, and never more than REACH on either side. */
static int32_t placement(int32_t margin, int32_t cam, int32_t room_from, int32_t room_to) {
  int32_t left = margin;
  const int32_t room_left = cam - room_from, room_right = room_to - (cam + PICTURE_W), low = 2 * margin > REACH ? 2 * margin - REACH : 0, high = 2 * margin < REACH ? 2 * margin : REACH;
  if (room_left + room_right < 2 * margin) return margin;   /* a room narrower than the view stands in its middle */
  if (left < 2 * margin - room_right) left = 2 * margin - room_right;
  if (left > room_left) left = room_left;
  if (left < low) left = low;
  if (left > high) left = high;
  return left;
}

static int32_t clamp0(int32_t v, int32_t top) { return v < 0 ? 0 : v > top ? top : v; }

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The bar is the VDP's window: a framed board that covers what stands behind it. Its cells are drawn again over the whole width of the view: player 1 at the left, the time in the middle, player 2 at the right, and the
 * board's own empty cells between them. */
#define BAR_W (PICTURE_W + 2 * SIDE_MAX)
#define GROUND_COL 23          /* a column of the board without anything on it */
static uint8_t g_bar[BAR_W * BAR_H * 4];

static uint32_t bar_cell(const SegaGenesisFrameView *v, int32_t row, int32_t c) { return rd16(v->vram + (((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U) + (uint32_t)row * 128U + (uint32_t)c * 2U); }
/* The board's rows, 0 while it is not there with its frame. */
static int32_t bar_shown(const SegaGenesisFrameView *v) {
  const int32_t rows = (int32_t)(v->lines[0].registers[18] & 0x9FU);
  return rows >= BAR_ROWS - 1 && rows <= BAR_ROWS && (bar_cell(v, 0, 0) & 0x7FFU) == (bar_cell(v, rows - 1, 39) & 0x7FFU) && (bar_cell(v, 0, GROUND_COL) & 0x7FFU) == (bar_cell(v, rows - 1, 1) & 0x7FFU) &&
         bar_cell(v, 0, 0) != bar_cell(v, 0, 1) ? rows : 0;
}

/* `w`: the view's width. The two ends keep their cells; the time and the word below it stand in the middle. */
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w) {
  const int32_t middle = (w - PICTURE_W) / 2, high = bar_shown(v) * 8;
  int32_t x, y;
  for (y = 0; y < high; ++y) {
    const int32_t split = y < 24 ? 18 * 8 : 17 * 8;   /* the word below the time is wider than the time */
    uint8_t *d = g_bar + (size_t)y * (size_t)w * 4U;
    for (x = 0; x < w; ++x, d += 4) {
      const int32_t from = x < split ? x : x >= middle + split && x < middle + GROUND_COL * 8 ? x - middle : x >= w - 17 * 8 ? x - (w - PICTURE_W) : GROUND_COL * 8 + (x & 7);
      const uint32_t c = tile_pixel(v->vram, bar_cell(v, y / 8, from / 8), (uint32_t)from & 7U, (uint32_t)y & 7U);
      d[3] = 0xFFU;
      if (vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 0x3FU, d) != 0) { d[0] = 0U; d[1] = 0U; d[2] = 0U; }
    }
  }
  if (layer_open(r, 0U, 1U, 0, 0, (uint32_t)w / 2U, (uint32_t)high, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w / 2U, (uint32_t)high, g_bar, (uint32_t)w * 4U);
  if (layer_open(r, 2U, 1U, 0, 0, (uint32_t)(w - w / 2), (uint32_t)high, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)(w - w / 2), (uint32_t)high, g_bar + (size_t)(w / 2) * 4U, (uint32_t)w * 4U);
}

static uint32_t frame_title(const SegaGenesisFrameView *v) { return rd16(v->work_ram + STATE) == STATE_TITLE ? 1U : 0U; }
static uint32_t frame_round(const SegaGenesisFrameView *v) { const uint32_t s = rd16(v->work_ram + STATE); return (s == STATE_PLAY || s == STATE_LOAD || s == STATE_ROUND || s == STATE_ROUND + 2U || s == STATE_CLEAR || s == STATE_CLEAR + 2U) && rd16(v->work_ram + ROUND) < ROUNDS ? 1U : 0U; }

/* ROUND 1 START flies over a black screen while the round's first things stand ready beside the picture: those (all but the letters' lines) are left out until the street is there. */
static void hide_waiting(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint8_t gone[80];
  uint32_t i, idx = 0U, n = 0U;
  for (i = 0U; i < 80U; ++i) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const int32_t x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128, w = (int32_t)(((e[2] >> 2) & 3U) + 1U) * 8, y = (int32_t)(rd16(e) & 0x3FFU) - 128;
    if (((e[4] & 0x80U) == 0U || y < LETTERS_Y || y >= LETTERS_Y + 32) && x > -127 && (x >= PICTURE_W || x + w <= 0)) gone[n++] = (uint8_t)idx;
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= 80U) break;
  }
  if (n != 0U && r->suppress_sprites != NULL) (void)r->suppress_sprites(gone, n);
}

/* The shower of Round 3. The game lets its drops fall in groups that start over its own 320 columns and drift to the left, with all the sprites the VDP has: beside the picture they reach the right end of a wide view, but
 * hardly the left one. There the drops of this very frame are shown once more, RAIN_STEP columns further left: the game's own cells, colours and flicker, behind the scenery that has priority. */
#define RAIN_ROUND 2U
#define RAIN_WORD 0x010DU      /* a drop: 2 x 3 cells, palette line 0, no flip, no priority */
#define RAIN_SIZE 6U
#define RAIN_STEP 256
#define RAIN_W 16
#define RAIN_H 24
#define RAIN_TOP 32            /* the status bar stands above */
static void draw_rain(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  const int32_t w = left + RAIN_W, room = (int32_t)(65536U - g_layer_px) / w;
  int32_t drop[80][2], n = 0, i, x, y, from = PICTURE_H, to = RAIN_TOP;
  uint32_t k, idx = 0U;
  if (left <= 0 || w > COVER_MAX || g_layers >= 4U) return;
  for (k = 0U; k < 80U; ++k) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128 - RAIN_STEP; y = (int32_t)(rd16(e) & 0x3FFU) - 128;
    if (rd16(e + 4) == RAIN_WORD && (e[2] & 15U) == RAIN_SIZE && x < 0 && x + RAIN_W > -left && y < PICTURE_H && y + RAIN_H > RAIN_TOP) {
      drop[n][0] = x; drop[n++][1] = y;
      if (y < from) from = y;
      if (y + RAIN_H > to) to = y + RAIN_H;
    }
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= 80U) break;
  }
  if (n == 0) return;
  if (from < RAIN_TOP) from = RAIN_TOP;
  if (to > PICTURE_H) to = PICTURE_H;
  if (to - from > room) to = from + room;   /* the open menu shares the frame's layer pixels: the lowest drops of the standing picture may be missing */
  if (to <= from) return;
  for (i = 0; i < w * (to - from) * 4; ++i) g_side[0][i] = 0U;
  for (y = from; y < to; ++y) {
    const uint16_t *reg = v->lines[y].registers;
    int32_t hs[2] = {0, 0}, vs[2] = {0, 0};
    if (vdp->read_hscroll(v->vram, reg, 0U, (uint32_t)y, &hs[0]) != 0 || vdp->read_hscroll(v->vram, reg, 1U, (uint32_t)y, &hs[1]) != 0 || vdp->read_vscroll(v->lines[y].vsram, reg, 0U, 0U, &vs[0]) != 0 ||
        vdp->read_vscroll(v->lines[y].vsram, reg, 1U, 0U, &vs[1]) != 0) continue;
    for (i = 0; i < n; ++i) {
      const int32_t dy = y - drop[i][1];
      if (dy < 0 || dy >= RAIN_H) continue;
      for (x = 0; x < RAIN_W; ++x) {
        const int32_t at = drop[i][0] + x;
        const uint32_t c = tile_pixel(v->vram, RAIN_WORD + (uint32_t)(x / 8) * 3U + (uint32_t)(dy / 8), (uint32_t)x & 7U, (uint32_t)dy & 7U);
        uint8_t *d;
        if (c == 0U || at < -left) continue;
        if (((plane_pixel(v, ((uint32_t)reg[2] & 0x38U) << 10U, hs[0], vs[0], at, y) | plane_pixel(v, ((uint32_t)reg[4] & 7U) << 13U, hs[1], vs[1], at, y)) & 0x100U) != 0U) continue;
        d = g_side[0] + ((size_t)(y - from) * (size_t)w + (size_t)(at + left)) * 4U;
        if (vdp->cram_rgb(v->lines[y].cram, c, d) == 0) d[3] = 0xFFU;
      }
    }
  }
  if (layer_open(r, 0U, 1U, 0, from, (uint32_t)w, (uint32_t)(to - from), 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, (uint32_t)(to - from), g_side[0], (uint32_t)w * 4U);
}

/* The rounds, in the camera's own pixels: a street of 5376 (Round 8, walked the other way, 5120), and the lift of Round 7. */
static void draw_round(const SegaModHost *h, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  static const uint8_t all_rows[PICTURE_H / 8] = {255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U};
  const uint32_t round = rd16(v->work_ram + ROUND), lit = brightness(v, vdp);
  const uint32_t announced = rd16(v->work_ram + STATE) >= STATE_CLEAR ? 1U : 0U;   /* ROUND 1 START and ROUND 1 CLEAR, on black: the status bar only */
  const int32_t cam = announced != 0U ? 1024 : (int32_t)rd16(v->work_ram + CAMERA), from = round == LIFT && announced == 0U ? cam : 0;
  const int32_t to = round == LIFT && announced == 0U ? cam + PICTURE_W : round == ROUNDS - 1U ? 5120 : 5376;
  const int32_t left = placement(m, cam, from, to), right = 2 * m - left;
  const int32_t cover_l = clamp0(from - (cam - left), left), cover_r = clamp0(cam + PICTURE_W + right - to, right);
  (void)h;
  { char scene[8] = "round-"; scene[6] = k_round_name[round][0]; (void)r->scene(scene, 7U); }
  (void)r->scenery_generic_rows(0U, all_rows, PICTURE_H, PICTURE_H / 8U);
  (void)r->scenery_generic_rows(1U, all_rows, PICTURE_H, PICTURE_H / 8U);
  (void)r->view_left((uint32_t)left, (uint32_t)m);
  if (rd16(v->work_ram + STATE) >= STATE_ROUND) hide_waiting(r, v);
  draw_wall(r, 0U, cover_l, lit);
  draw_wall(r, 1U, cover_r, lit);
  if (st.hud == HUD_WIDE && bar_shown(v) != 0 && g_layers <= 2U) draw_bar(r, v, vdp, PICTURE_W + 2 * m);
  if (round == RAIN_ROUND && announced == 0U && cover_l == 0) draw_rain(r, v, vdp, left);
  if (g_layers == 0U && rd16(v->work_ram + STATE) >= STATE_ROUND) {   /* sprites are left out only of a frame that has an overlay: one clear pixel is enough */
    static const uint8_t clear[4] = {0U, 0U, 0U, 0U};
    if (layer_open(r, 0U, 1U, 0, 0, 1U, 1U, 1U) != 0U) (void)r->overlay_bitmap(0, 0, 1U, 1U, clear, 4U);
  }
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
  m = (v->width == (uint32_t)PICTURE_W && v->side <= SIDE_MAX) || (v->width == 256U && v->side <= SIDE_256) ? (int32_t)v->side : 0;   /* the margin this very frame is produced with; 0 at the original aspect */
  if (st.menu != 0U) draw_menu(h, r);
  else if (frame_title(v) != 0U && brightness(v, f->vdp) > 128U) draw_pick(r);   /* the title is there */
  if (m == 0) return;
  if (v->width == (uint32_t)PICTURE_W && frame_round(v) != 0U) draw_round(h, r, v, f->vdp, m);
  else {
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
  uint32_t *const f[STATE_WORDS] = {&st.hud, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.resume_wait, &st.fire, &st.refilled, &st.lives, &st.hold[0], &st.hold[1], &st.invincible,
                                    &st.special,
                                    &st.clock,
                                    &st.rumble, &st.stage, &st.go, &st.pick, &st.start, &st.fresh, &st.in_play};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}
static const uint32_t k_state_max[STATE_WORDS] = {HUD_CLASSIC, 1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, 1U, 1U, 1U, LIVES_MAX + 1U, LIVES_MAX + 1U, 1U,
                                                  1U,
                                                  1U,
                                                  1U, ROUNDS - 1U, GO_FRAMES, 1U, ROUNDS, 1U, 1U};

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
