/* Streets of Rage 2 (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11) and six typed ROM edits (edits/sprites.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the street itself: the game's own map of 256 x 256 blocks and its own copy of the blocks in work RAM (serve_plane below); the ROM edits keep the fighters and things that stand there;
 * (2) the status bar at the two ends of the view: player 1 at the left, player 2 at the right, the clock in the middle;
 * (3) a drawn NIGHT WALL (this package's own procedural art) where there is nothing beside the picture: past the ends of an area, on the title, the menus and the story. It follows the brightness of the game's palette;
 * (4) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xFC00 the wanted and 0xFC02 the running state (bit 15: set up), 0xFC42 the stage x 2, 0xFC44 the area x 2, 0xFC1A/0xFC1E and 0xFC22/0xFC26 the two cameras (x negated),
 * 0xFC2C the width of the area's map in blocks (0: one row), 0xFC78 and 0xFC7C the VDP command that starts each camera's name table, 0xFC3C the clock, 0xFC3F the pause flag, 0xFD0E the stage a new game starts in, 0xEF00 the fighters
 * (0x100 bytes each, the players first): +0x80 energy, +0x82 lives.
 * With the default options the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define WANTED 0xFC00U
#define STATE 0xFC02U
#define STAGE 0xFC42U
#define AREA 0xFC44U
#define MAP_WIDTH 0xFC2CU
#define CAMERA_1 0xFC1AU
#define CAMERA_2 0xFC22U       /* the camera of the fighters' plane */
#define TABLE_2 0xFC7CU
#define CLOCK 0xFC3CU
#define PAUSE_FLAG 0xFC3EU     /* its low byte */
#define FIRST_STAGE 0xFD0EU
#define FIGHTERS 0xEF00U
#define ENERGY_AT 0x80U
#define ENERGY_SIZE 2U
#define ENERGY_FULL 0x68U
#define LIVES_SIZE 2U
#define LIVES_MAX 99U
#define FOES 6U
#define STATE_TITLE 0x04U
#define STATE_DEMO 0x08U
#define STATE_PLAY 0x14U
#define STATE_SELECT 0x18U
#define STATE_CREDITS 0x1CU
#define MAPS_1 0x3DF6U         /* ROM: the maps of the first camera, by stage and area */
#define MAPS_2 0x3DE4U         /* ROM: the maps of the second camera */
#define MAPS_END 0x4092U
#define STILL_STAGE 5U         /* the far view at the end of Stage 6: a still picture in the first 40 columns of plane A */
#define STILL_AREA 5U
#define TRUCK_STAGE 1U
#define LIMITS 0x3996U         /* ROM: how far the second camera goes, by stage and area */
#define BLOCKS 20U             /* blocks kept in work RAM, 0x800 bytes each; the next number is the empty block */
#define EMPTY_WORD 0x0780U
#define BAR_ROWS 5
#define BAR_H (BAR_ROWS * 8)
#define NEAR 16                /* how far a scroll may be from its camera (a shaking screen) */

#define ROUND_WORD "STAGE"
#define MENU_TITLE "STREETS OF RAGE 2"
#define MOD_ID "streets-of-rage-2-native-widescreen"
#define ROUNDS 8U
#define PICK_UP 38             /* the title's chooser stands between PRESS START and the copyright */
static const char *const k_round_name[ROUNDS] = {"1", "2", "3", "4", "5", "6", "7", "8"};
static const uint8_t k_areas[ROUNDS] = {7U, 7U, 9U, 12U, 6U, 6U, 10U, 6U};

enum { ITEM_RESUME, ITEM_STAGE, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_CLOCK, ITEM_REFILL, MENU_ITEMS };

/* The panel: a neon sign over a night street. */
#define BRIGHT 0xFFE060FFU
#define WHITE 0xE8ECFFFFU
#define DIM 0x8C9CD8FFU
#define SHADE 0x080818FFU
#define RULE 0x3850A8FFU
#define CURSOR 0xD0307860U
#define PANEL_TOP 0x14183CU
#define PANEL_END 0x06070FU
#define PANEL_LINE 0xF04890FFU
#define PANEL_INNER 0x40B8F0FFU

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
  uint32_t clock;        /* 0/1: the clock stands still */
  uint32_t rumble;       /* 0/1: rumble the gamepads (on by default) */
  uint32_t stage;        /* the round shown by the menu or the title's chooser, 0..ROUNDS-1 */
  uint32_t go;           /* 1..GO_FRAMES: go to that round as soon as the game runs, 0 = no */
  uint32_t pick;         /* 1 while the title's chooser is open */
  uint32_t start;        /* the round + 1 the next new game starts in, 0 = the game's own start */
  uint32_t fresh;        /* 1 while a new game is being chosen: its first round is not set up yet */
  uint32_t in_play;      /* 1 while a round is in play (paused or not) and a player plays it */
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
static uint32_t player_at(uint32_t p) { return FIGHTERS + p * 0x100U; }
static uint32_t lives_at(uint32_t p) { return player_at(p) + 0x82U; }
static uint32_t state_of(const SegaModHost *h) { uint32_t s = 0U; return rd(h, STATE, 2U, &s) == 0 && (s & 0x8000U) != 0U ? s & 0x7FFFU : 0U; }
static uint32_t title_shown(const SegaModHost *h) { return state_of(h) == STATE_TITLE ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { uint32_t p = 0U; return rd(h, PAUSE_FLAG, 2U, &p) == 0 && (p & 0xFFU) != 0U ? 1U : 0U; }
static uint32_t player_lives(const SegaModHost *h, uint32_t p, uint32_t *v) { return rd(h, lives_at(p), 2U, v) == 0 && *v <= LIVES_MAX ? 1U : 0U; }
static uint32_t player_energy(const SegaModHost *h, uint32_t p, uint32_t *v) { return rd(h, player_at(p) + ENERGY_AT, 2U, v) == 0 && *v <= ENERGY_FULL ? 1U : 0U; }
static uint32_t player_plays(const SegaModHost *h, uint32_t p) {   /* in the game, with a fighter on the street */
  uint32_t v = 0U, kind = 0U;
  return player_lives(h, p, &v) != 0U && rd(h, player_at(p), 2U, &kind) == 0 && kind != 0U ? 1U : 0U;
}
static uint32_t round_in_play(const SegaModHost *h) { return state_of(h) == STATE_PLAY && (player_plays(h, 0U) != 0U || player_plays(h, 1U) != 0U) ? 1U : 0U; }
static uint32_t round_now(const SegaModHost *h) { uint32_t s = 0U; return rd(h, STAGE, 2U, &s) == 0 && s / 2U < ROUNDS ? s / 2U : 0U; }
static uint32_t foe_energy(const SegaModHost *h, uint32_t i) {   /* 0: nobody there */
  uint32_t kind = 0U, v = 0U;
  return rd(h, player_at(2U + i), 2U, &kind) == 0 && kind != 0U && rd(h, player_at(2U + i) + ENERGY_AT, 2U, &v) == 0 && v < 0x4000U ? v : 0U;
}
static void keep_clock(const SegaModHost *h) { uint32_t v = 0U; if (rd(h, CLOCK, 2U, &v) == 0 && (v & 0xFFU) != 0x30U) (void)wr(h, CLOCK, 2U, (v & 0xFF00U) | 0x30U); }   /* the hundredths stand still */

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). Each player's own gamepad feels that player's own events. */
#define UNKNOWN 0xFFFFFFFFUL
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_prev_energy[2] = {UNKNOWN, UNKNOWN}, g_prev_lives[2] = {UNKNOWN, UNKNOWN};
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
    const uint32_t ok = player_plays(h, p) != 0U && player_energy(h, p, &energy) != 0U && player_lives(h, p, &lives) != 0U ? 1U : 0U;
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
      else if (lives == g_prev_lives[p] + 1U && st.lives == 0U) { rumble(h, p, 12000U, 40000U, 160U); g_strong[p] = 10U; }     /* a new life */
      else if (energy > g_prev_energy[p] && g_prev_energy[p] != 0U && st.invincible == 0U && g_strong[p] == 0U) rumble(h, p, 6000U, 24000U, 90U);   /* a meal */
      else if (landed != 0U && g_strong[p] == 0U) rumble(h, p, 9000U, 20000U, 60U);                                            /* a blow lands */
    }
    g_prev_energy[p] = ok != 0U ? energy : UNKNOWN;
    g_prev_lives[p] = ok != 0U ? lives : UNKNOWN;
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
  }
  if (st.clock != 0U) keep_clock(h);
}

static void post_input(const SegaModHost *h) {
  const uint32_t state = state_of(h);
  /* the chooser: a new game starts in the stage of the game's own options word */
  if (st.start != 0U && state == STATE_SELECT) { if (st.fresh == 0U) (void)wr(h, FIRST_STAGE, 2U, st.start - 1U); st.fresh = 1U; } else st.fresh = 0U;
  if (st.in_play != 0U && state == STATE_PLAY) keep_options(h);
  st.fire = 0U;
  if (st.go == 0U) return;
  if (st.menu == 0U && st.resume_wait == 0U && game_paused(h) == 0U) {   /* the game's own way into a stage: its options word, then the state that sets a game up */
    uint32_t first = 0U;
    if (state == STATE_PLAY && rd(h, FIRST_STAGE, 2U, &first) == 0 && wr(h, FIRST_STAGE, 2U, st.stage) == 0) (void)wr(h, WANTED, 2U, STATE_PLAY);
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

/* The maps are ROM bytes: one byte per block, read again only when the area changes. */
#define MAP_ROWS 8
#define MAP_COLS 12
static uint8_t g_map[2][MAP_ROWS][MAP_COLS];
static uint32_t g_map_key;   /* the area g_map holds + 1, 0 = none */
static int32_t g_map_width, g_map_end, g_camera_end;   /* blocks; where the map ends; where the picture stops */

static uint32_t rom(const SegaModHost *h, uint32_t at, uint32_t width) { uint32_t v = 0U; return h->read(SEGA_GEN_SPACE_M68K_ROM, at, width, &v) == 0 ? v : 0U; }
static uint32_t map_at(const SegaModHost *h, uint32_t table, uint32_t stage, uint32_t area) { const uint32_t t = table + stage * 2U, s = t + rom(h, t, 2U); return s + rom(h, s + area * 2U, 2U); }

static void load_map(const SegaModHost *h, uint32_t stage, uint32_t area, uint32_t width) {
  const uint32_t key = 1U + stage * 0x10000U + area * 0x100U + width, limits = LIMITS + stage * 2U, limit = limits + rom(h, limits, 2U);
  const uint32_t from = map_at(h, MAPS_2, stage, area);
  uint32_t a, p, r, c;
  if (key == g_map_key) return;
  g_map_key = key;
  g_map_end = 0;
  for (a = 0U; a < k_areas[stage]; ++a)   /* the areas of one street share its map: the street ends where the last of them does */
    if (map_at(h, MAPS_2, stage, a) == from) { const int32_t end = (int32_t)((0x10000U - rom(h, limit + a * 8U, 2U)) & 0xFFFFU) + PICTURE_W; if (end > g_map_end) g_map_end = end; }
  g_camera_end = g_map_end;
  g_map_width = width != 0U && width <= MAP_COLS ? (int32_t)width : (g_map_end + 255) / 256;
  if (g_map_end != PICTURE_W) g_map_end = g_map_width * 256;   /* a single screen (the lifts of Stages 4 and 7) ends with the picture */
  for (p = 0U; p < 2U; ++p) {
    const uint32_t at = map_at(h, p == 0U ? MAPS_1 : MAPS_2, stage, area);
    for (r = 0U; r < MAP_ROWS; ++r) for (c = 0U; c < MAP_COLS; ++c) g_map[p][r][c] = (r == 0U || width != 0U) && c < (uint32_t)g_map_width && at + r * width + c < MAPS_END ? (uint8_t)(rom(h, at + r * width + c, 1U) & 0x3FU) : 0xFFU;
  }
}

/* ------------------------------------------------------------------------------------------------------------ the scenery */
/* Each plane is a map of 256 x 256 blocks, and the game's copy of every block's cells stays in its work RAM. A 512-pixel plane holds the picture and only a few columns more, so the cells beside the picture are read
 * from the map itself. A row of cells is taken from the map only when the picture's own cells of that row agree with it: a row that shows something else (a backdrop of its own speed, the status bar) keeps the VDP's
 * own words, which repeat every 512 pixels. */
#define WIN_COLS 64
#define WIN_ROWS 32
#define BLANK 0x10000U
#define NO_BLOCK 0x10001U
static uint16_t g_words[2][2][WIN_COLS * WIN_ROWS];

typedef struct Plane {
  uint32_t base;           /* its name table */
  int32_t cam_x, cam_y;    /* the map position of the picture's upper left corner */
  int32_t cols, rows;      /* the map's blocks, 0 = no map */
} Plane;

static int32_t wrap(int32_t v, int32_t size) { return ((v % size) + size + size / 2) % size - size / 2; }
static int32_t cell_of(int32_t v) { return v >= 0 ? v / 8 : -((7 - v) / 8); }

static uint32_t g_map_of[2];   /* which of the two maps each plane shows */

/* The work-RAM offset of the block at (c, r) of a plane's map; BLANK for the empty block, NO_BLOCK for none. */
static uint32_t block_at(const SegaGenesisFrameView *v, uint32_t plane, uint32_t c, uint32_t r) {
  const uint32_t n = g_map[g_map_of[plane]][r][c];
  (void)v;
  return n < BLOCKS ? n * 0x800U : n == BLOCKS ? BLANK : NO_BLOCK;
}

/* The map's word at cell (c, r) of the plane's world; `fall` beyond the map. */
static uint32_t map_word(const SegaGenesisFrameView *v, const Plane *p, uint32_t plane, int32_t c, int32_t r, uint32_t fall) {
  uint32_t block;
  if (c < 0 && p->cam_x == 0 && rd16(v->work_ram + STAGE) == 2U * TRUCK_STAGE) return EMPTY_WORD;   /* beside the truck of Stage 2 its door waits in the plane */
  if (c < 0 || r < 0 || c >= p->cols * 32 || r >= p->rows * 32) return fall;
  block = block_at(v, plane, (uint32_t)c / 32U, (uint32_t)r / 32U);
  if (block == BLANK) return EMPTY_WORD;
  if (block >= BLANK) return fall;
  return rd16(v->work_ram + block + ((uint32_t)r & 31U) * 64U + ((uint32_t)c & 31U) * 2U);
}

/* Serves one plane: `left` and `right` are the columns shown beside the picture. */
static void serve_plane(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, const Plane *p, int32_t left, int32_t right) {
  uint8_t generic[PICTURE_H / 8];
  int32_t hs[PICTURE_H], y, i, vs = 0, dy, wy0, k[2] = {0, 0}, x0[2] = {0, 0}, windows = 0;
  for (y = 0; y < PICTURE_H / 8; ++y) generic[y] = 0xFFU;
  if (p->cols != 0 && vdp->read_vscroll(v->lines[112].vsram, v->lines[112].registers, plane, 0U, &vs) == 0) {
    dy = wrap(vs - p->cam_y, 256);
    wy0 = p->cam_y + dy;   /* the world line of the picture's first line */
    if (dy >= -NEAR && dy <= NEAR) {
      for (y = 0; y < PICTURE_H; ++y) if (vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &hs[y]) != 0) return;
      for (y = 0; y < PICTURE_H;) {   /* the lines of one row of cells */
        const int32_t row = cell_of(y + wy0), end = (row + 1) * 8 - wy0 < PICTURE_H ? (row + 1) * 8 - wy0 : PICTURE_H;
        int32_t same = 0, c, l, fits = 1;
        for (l = y; l < end; ++l) { const int32_t d = wrap(-hs[l] - p->cam_x, 512); if (d < -NEAR || d > NEAR) fits = 0; }
        if (fits != 0) {
          const int32_t wx = p->cam_x + wrap(-hs[y] - p->cam_x, 512);
          for (c = 1; c < 40; ++c) {
            const int32_t at = cell_of(wx) + c;
            const uint32_t shown = rd16(v->vram + p->base + (uint32_t)(row & 31) * 128U + (uint32_t)(at & 63) * 2U);
            if (map_word(v, p, plane, at, row, 0x10000U) == shown) ++same;
          }
        }
        if (same >= 24) {
          const int32_t shift = (p->cam_x + wrap(-hs[y] - p->cam_x, 512) + hs[y]) / 8;   /* world cells - plane cells: a multiple of 64 */
          for (i = 0; i < windows && k[i] != shift; ++i) { }
          if (i == windows && windows < 2) { k[i] = shift; x0[i] = cell_of(p->cam_x - left - NEAR) - shift; ++windows; }
          if (i < windows) for (l = y; l < end; ++l) generic[l / 8] = (uint8_t)(generic[l / 8] & ~(1U << (l % 8)));
        }
        y = end;
      }
      for (i = 0; i < windows; ++i) {
        const int32_t cols = (left + right + PICTURE_W + 2 * NEAR) / 8 + 2, top = cell_of(vs), down = cell_of(wy0) - top;
        int32_t c, row;
        for (row = 0; row < WIN_ROWS; ++row)
          for (c = 0; c < cols && c < WIN_COLS; ++c) {
            const uint32_t own = rd16(v->vram + p->base + (uint32_t)((top + row) & 31) * 128U + (uint32_t)((x0[i] + c) & 63) * 2U);
            g_words[plane][i][row * WIN_COLS + c] = (uint16_t)map_word(v, p, plane, x0[i] + c + k[i], top + row + down, own);
          }
        (void)r->scenery_window(plane, x0[i], top, WIN_COLS, WIN_ROWS, g_words[plane][i]);
      }
    }
  }
  (void)r->scenery_generic_rows(plane, generic, PICTURE_H, PICTURE_H / 8U);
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
/* The bar's cells lie over the scenery with transparent colours around them. For the wide bar every pixel of it is taken out of the picture (what stands behind it is composed from the frame's own planes and sprites) and
 * drawn again nearer to the end of the view it belongs to. Nothing else of the picture is touched. */
#define BAR_W (PICTURE_W + 2 * SIDE_MAX)
#define BAR_DX 0
#define BAR_DY 0
static uint8_t g_bar[BAR_W * BAR_H * 4];

/* The bar stands in the window plane: its cell at (row, c), 0 = nothing. */
static uint32_t bar_cell(const SegaGenesisFrameView *v, int32_t row, int32_t c) { return rd16(v->vram + (((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U) + (uint32_t)row * 128U + (uint32_t)c * 2U); }
static uint32_t bar_shown(const SegaGenesisFrameView *v) { return (v->lines[0].registers[18] & 0x9FU) == BAR_ROWS ? 1U : 0U; }

/* Player 1 to the left end of the view, the clock in its middle, player 2 to the right end. */
static int32_t bar_place(int32_t c, int32_t w) { return c < 18 ? c * 8 : c < 22 ? (w - PICTURE_W) / 2 + c * 8 : w - PICTURE_W + c * 8; }

/* The colour a sprite shows at (x, y), 0 = none; bit 8: it has priority. The first sprite of the list wins. */
static uint8_t g_near[80];
static uint32_t g_nears;
static void sprites_near(const SegaGenesisFrameView *v) {   /* the sprites that reach into the bar's lines, in their order */
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint32_t i, idx = 0U;
  g_nears = 0U;
  for (i = 0U; i < 80U; ++i) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const int32_t y = (int32_t)(rd16(e) & 0x3FFU) - 128, h = (int32_t)((e[2] & 3U) + 1U) * 8;
    if (y < BAR_H && y + h > 0) g_near[g_nears++] = (uint8_t)idx;
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= 80U) break;
  }
}
static uint32_t sprite_pixel(const SegaGenesisFrameView *v, int32_t x, int32_t y) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint32_t i;
  for (i = 0U; i < g_nears; ++i) {
    const uint8_t *e = v->vram + ((sat + (uint32_t)g_near[i] * 8U) & 0xFFF8U);
    const int32_t w = (int32_t)(((e[2] >> 2) & 3U) + 1U) * 8, h = (int32_t)((e[2] & 3U) + 1U) * 8;
    int32_t px = x - ((int32_t)(rd16(e + 6) & 0x1FFU) - 128), py = y - ((int32_t)(rd16(e) & 0x3FFU) - 128);
    const uint32_t word = rd16(e + 4);
    uint32_t c;
    if (px < 0 || py < 0 || px >= w || py >= h) continue;
    if ((word & 0x0800U) != 0U) px = w - 1 - px;
    if ((word & 0x1000U) != 0U) py = h - 1 - py;
    c = tile_pixel(v->vram, (word & 0xE000U) | ((word + (uint32_t)(px / 8 * (h / 8) + py / 8)) & 0x7FFU), (uint32_t)px & 7U, (uint32_t)py & 7U);
    if (c != 0U) return c | ((word & 0x8000U) != 0U ? 0x100U : 0U);
  }
  return 0U;
}

/* What the picture shows behind the bar at (x, y): the window takes plane A's place there, so plane B, the sprites and the backdrop are left. */
static uint32_t behind_bar(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t x, int32_t y) {
  const uint16_t *reg = v->lines[y].registers;
  const uint32_t s = sprite_pixel(v, x, y);
  uint32_t b = 0U;
  int32_t hs = 0, vs = 0;
  if (vdp->read_hscroll(v->vram, reg, 1U, (uint32_t)y, &hs) == 0 && vdp->read_vscroll(v->lines[y].vsram, reg, 1U, (uint32_t)x, &vs) == 0) b = plane_pixel(v, ((uint32_t)reg[4] & 7U) << 13U, hs, vs, x, y);
  if ((s & 0x100U) != 0U) return s;
  if ((b & 0x100U) != 0U) return b;
  return s != 0U ? s : b != 0U ? b : (uint32_t)reg[7] & 0x3FU;
}

static void bar_put(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w, int32_t x, int32_t y, uint32_t colour) {
  uint8_t *d = g_bar + ((size_t)y * (size_t)w + (size_t)x) * 4U;
  if (x < 0 || x >= w || y < 0 || y >= BAR_H || vdp->cram_rgb(v->lines[y].cram, colour & 63U, d) != 0) return;
  d[3] = 0xFFU;
}

/* `w`: the view's width; `left`: the picture's place in it. */
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w, int32_t left) {
  int32_t row, c, px, py;
  uint32_t i;
  for (i = 0U; i < (uint32_t)(w * BAR_H) * 4U; ++i) g_bar[i] = 0U;
  sprites_near(v);
  for (row = 0; row < BAR_ROWS; ++row)   /* out of the picture */
    for (c = 0; c < 40; ++c) {
      const uint32_t word = bar_cell(v, row, c);
      if (word == 0U) continue;
      for (py = 0; py < 8; ++py)
        for (px = 0; px < 8; ++px)
          if (tile_pixel(v->vram, word, (uint32_t)px, (uint32_t)py) != 0U) { const int32_t x = c * 8 + px + BAR_DX, y = row * 8 + py + BAR_DY; if (x >= 0 && x < PICTURE_W && y >= 0) bar_put(v, vdp, w, left + x, y, behind_bar(v, vdp, x, y)); }
    }
  for (row = 0; row < BAR_ROWS; ++row)   /* and to the ends of the view */
    for (c = 0; c < 40; ++c) {
      const uint32_t word = bar_cell(v, row, c);
      const int32_t to = bar_place(c, w);
      if (word == 0U) continue;
      for (py = 0; py < 8; ++py)
        for (px = 0; px < 8; ++px) { const uint32_t colour = tile_pixel(v->vram, word, (uint32_t)px, (uint32_t)py); if (colour != 0U) bar_put(v, vdp, w, to + px + BAR_DX, row * 8 + py + BAR_DY, colour); }
    }
  if (layer_open(r, 0U, 1U, 0, 0, (uint32_t)w / 2U, BAR_H, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w / 2U, BAR_H, g_bar, (uint32_t)w * 4U);
  if (layer_open(r, 2U, 1U, 0, 0, (uint32_t)(w - w / 2), BAR_H, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)(w - w / 2), BAR_H, g_bar + (size_t)(w / 2) * 4U, (uint32_t)w * 4U);
}

static uint32_t frame_state(const SegaGenesisFrameView *v) { const uint32_t s = rd16(v->work_ram + STATE); return (s & 0x8000U) != 0U ? s & 0x7FFFU : 0U; }
static uint32_t frame_title(const SegaGenesisFrameView *v) { return frame_state(v) == STATE_TITLE ? 1U : 0U; }
static uint32_t frame_round(const SegaGenesisFrameView *v) {
  const uint32_t s = frame_state(v), stage = rd16(v->work_ram + STAGE) / 2U;
  return (s == STATE_PLAY || s == STATE_DEMO) && stage < ROUNDS && rd16(v->work_ram + AREA) / 2U < k_areas[stage] ? 1U : 0U;
}

static int32_t camera(const SegaGenesisFrameView *v, uint32_t at) { const int32_t c = (int32_t)rd16(v->work_ram + at); return c >= 0x8000 ? 0x10000 - c : -c; }
static uint32_t name_table(const SegaGenesisFrameView *v, uint32_t at) { return ((rd16(v->work_ram + at + 2U) & 3U) << 14U) | (rd16(v->work_ram + at) & 0x3FFFU); }   /* of a VDP write command */

/* A still picture of 40 columns in front of a street that goes on: its ends are mirrored beside the picture. */
static uint32_t serve_still(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t base, int32_t left) {
  static const uint8_t mapped[PICTURE_H / 8] = {0U};
  const int32_t from = -(left / 8) - 1;
  int32_t hs = 1, vs = 0, row, c;
  if (vdp->read_hscroll(v->vram, v->lines[112].registers, 0U, 112U, &hs) != 0 || vdp->read_vscroll(v->lines[112].vsram, v->lines[112].registers, 0U, 0U, &vs) != 0 || hs != 0) return 0U;
  for (row = 0; row < WIN_ROWS; ++row)
    for (c = 0; c < WIN_COLS; ++c) {
      const int32_t at = from + c, in = at < 0 ? -1 - at : at >= 40 ? 79 - at : at;
      g_words[0][0][row * WIN_COLS + c] = in < 0 ? (uint16_t)EMPTY_WORD : (uint16_t)(rd16(v->vram + base + (uint32_t)((cell_of(vs) + row) & 31) * 128U + (uint32_t)in * 2U) ^ (in != at ? 0x800U : 0U));
    }
  (void)r->scenery_window(0U, from, cell_of(vs), WIN_COLS, WIN_ROWS, g_words[0][0]);
  (void)r->scenery_generic_rows(0U, mapped, PICTURE_H, PICTURE_H / 8U);
  return 1U;
}

/* Where the street really ends: the last block of a map may be drawn only in part (the opening at the end of Stage 6), and its other columns hold the word 0 from top to bottom. */
static int32_t street_end(const SegaGenesisFrameView *v, uint32_t tall) {
  const int32_t top = cell_of((int32_t)((rd16(v->work_ram + CAMERA_2 + 4U) ^ 0x8000U)) - 0x8000);
  int32_t end = g_map_end;
  while (end > g_camera_end) {
    const uint32_t c = (uint32_t)end / 8U - 1U;
    int32_t row;
    for (row = top; row < top + PICTURE_H / 8; ++row) {
      const uint32_t block = row >= 0 && row < (tall != 0U ? MAP_ROWS * 32 : 32) ? g_map[1][row / 32][c / 32U] : 0xFFU;
      if (block >= BLOCKS || rd16(v->work_ram + block * 0x800U + ((uint32_t)row & 31U) * 64U + (c & 31U) * 2U) != 0U) return end;
    }
    end -= 8;
  }
  return end;
}

static void draw_round(const SegaModHost *h, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const uint32_t stage = rd16(v->work_ram + STAGE) / 2U, lit = brightness(v, vdp);
  const int32_t cam = camera(v, CAMERA_2);
  uint32_t i;
  int32_t left, right, cover_l, cover_r, end;
  load_map(h, stage, rd16(v->work_ram + AREA) / 2U, rd16(v->work_ram + MAP_WIDTH));
  end = street_end(v, rd16(v->work_ram + MAP_WIDTH));
  left = placement(m, cam, 0, end);
  right = 2 * m - left;
  cover_l = clamp0(left - cam, left);
  cover_r = clamp0(cam + PICTURE_W + right - end, right);
  { char scene[8] = "stage-"; scene[6] = k_round_name[stage][0]; (void)r->scene(scene, 7U); }
  for (i = 0U; i < 2U; ++i) {
    Plane p;
    p.base = i == 0U ? ((uint32_t)v->lines[112].registers[2] & 0x38U) << 10U : ((uint32_t)v->lines[112].registers[4] & 7U) << 13U;
    g_map_of[i] = name_table(v, TABLE_2) == p.base ? 1U : 0U;
    p.cam_x = camera(v, g_map_of[i] == 0U ? CAMERA_1 : CAMERA_2);
    p.cam_y = (int32_t)((rd16(v->work_ram + (g_map_of[i] == 0U ? CAMERA_1 : CAMERA_2) + 4U) ^ 0x8000U)) - 0x8000;
    p.cols = g_map_width;
    p.rows = rd16(v->work_ram + MAP_WIDTH) != 0U ? MAP_ROWS : 1;
    if (i == 0U && stage == STILL_STAGE && rd16(v->work_ram + AREA) / 2U == STILL_AREA && serve_still(r, v, vdp, p.base, left) != 0U) continue;
    serve_plane(r, v, vdp, i, &p, left, right);
  }
  (void)r->view_left((uint32_t)left, (uint32_t)m);
  draw_wall(r, 0U, cover_l, lit);
  draw_wall(r, 1U, cover_r, lit);
  if (st.hud == HUD_WIDE && bar_shown(v) != 0U && g_layers <= 2U) draw_bar(r, v, vdp, PICTURE_W + 2 * m, left);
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
    const uint32_t lit = frame_state(v) == STATE_CREDITS ? 0U : brightness(v, f->vdp);   /* the credits change between pictures and text on black: the sides stay black */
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
                                    &st.clock,
                                    &st.rumble, &st.stage, &st.go, &st.pick, &st.start, &st.fresh, &st.in_play};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}
static const uint32_t k_state_max[STATE_WORDS] = {HUD_CLASSIC, 1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, 1U, 1U, 1U, LIVES_MAX + 1U, LIVES_MAX + 1U, 1U,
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
