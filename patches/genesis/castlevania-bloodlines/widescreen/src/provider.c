/* Castlevania: Bloodlines (Genesis, USA): widescreen for ONE exact image, ONE native ABI 2 exact-frame provider (strict C11), no ROM edit and no guest code.
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the room itself: the game keeps both name tables right for at least 80 pixels on each side of the picture, so the VDP's own words are the scenery. A backdrop that fills one screen only is continued by its
 *     mirror image, which has no seam;
 * (2) the status bar over the whole width of the view: its frame at the two ends, the score and the energy at the left, the weapon in the middle, the stage and the gems at the right (or where the game has it);
 * (3) drawn CRYPT WALLS (this package's own procedural art) where there is nothing beside the picture: past the end of a room, on the maps, the title and the menus. They follow the brightness of the game's own palette;
 * (4) a pause menu over the game's own pause, and a stage choice on the title's menu.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian). 0x9002 is the game mode (4 the title, 8 a room is set up, 9 the game runs), 0x9004 its step, 0x90D0 the game's own state (4 the room is in play), 0x9008 an
 * attract demo, 0x9010 the row of the title's menu and 0x900E its countdown, 0x9014 the pause flag, 0x9222 minus the camera's x, 0x9C10 the player's energy (0..0x50), 0xFB2A the room, 0xFB2E the lives.
 * The objects stand from 0xB200 to 0xEE7F, 0x80 bytes each: +0x18 x and +0x1C y on the screen, +0x28 the picture, +0x2B a palette of its own (bit 7), +0x2E hidden.
 * With the default options the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define MODE 0x9002U
#define STEP 0x9004U
#define DEMO 0x9008U
#define TITLE_TIMER 0x900EU
#define PAUSE_FLAG 0x9014U
#define PLAY 0x90D0U
#define CAM_X 0x9222U
#define ENERGY 0x9C10U
#define GEMS 0x9C1AU
#define LIVES 0xFB2EU
#define ROOM 0xFB2AU
#define BLOCK 0xFB2CU           /* the block the room is taken from; 0xFFFF: the room word itself counts */
#define MODE_TITLE 4U
#define TITLE_MENU 6U
#define MODE_SETUP 8U
#define MODE_PLAY 9U
#define PLAY_FADE 3U            /* the room is set up and fades in */
#define PLAY_OVER 9U            /* GAME OVER, the score and CONTINUE, on a screen of their own */
#define PLAY_ROOM 4U
#define ENERGY_FULL 0x50U
#define LIVES_MAX 99U
#define GEMS_MAX 99U
#define ROOM_COUNT 0x4CU
#define PICTURE_W 320
#define PICTURE_H 224
#define SIDE_MAX 64           /* the margin of a 2:1 view */
#define REACH 78              /* columns beside the picture that the game keeps right on either side: the whole width of a 16:9 view on one side */
#define COVER_MAX (2 * SIDE_MAX)
#define SIDE_256 96           /* the same view around the 256-pixel pictures: the title, the maps */
#define FAR_END 0x7000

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
#define PENDING_FRAMES 8U   /* a Start press opens the menu only if the game's pause flag is set within this many frames */
#define RESUME_FRAMES 12U   /* after the menu sends Start, a pause flag still set this many frames later reopens the menu */
#define GO_FRAMES 60U       /* a chosen stage waits at most this long for the game to run again */

/* Every room of the game: the world columns it has scenery for (OPEN: a room of one screen whose planes repeat, right at any width), the cells of plane B its backdrop fills (0: it repeats over the whole plane),
 * and the stage the status bar names in it. */
#define OPEN -FAR_END, FAR_END
typedef struct Room { int32_t left, right; uint8_t backdrop, stage; } Room;
static const Room k_room[ROOM_COUNT] = {
  {0, 1024, 40U, 0U},   /* 00 */
  {0, 3056, 0U, 1U},   /* 01 */
  {0, 3056, 0U, 2U},   /* 02 */
  {0, 704, 0U, 3U},   /* 03 */
  {0, 3056, 0U, 2U},   /* 04 */
  {0, 3056, 0U, 2U},   /* 05 */
  {0, 704, 0U, 3U},   /* 06 */
  {0, 3056, 0U, 4U},   /* 07 */
  {0, 320, 0U, 5U},   /* 08 */
  {0, 992, 0U, 6U},   /* 09 */
  {0, 832, 0U, 7U},   /* 0A */
  {0, 816, 0U, 8U},   /* 0B */
  {0, 512, 48U, 9U},   /* 0C */
  {0, 1136, 48U, 10U},   /* 0D */
  {0, 992, 0U, 6U},   /* 0E */
  {0, 320, 0U, 5U},   /* 0F */
  {0, 1136, 48U, 10U},   /* 10 */
  {0, 2048, 0U, 11U},   /* 11 */
  {0, 480, 60U, 12U},   /* 12 */
  {0, 1536, 40U, 13U},   /* 13 */
  {0, 3584, 0U, 15U},   /* 14 */
  {0, 480, 40U, 14U},   /* 15 */
  {0, 832, 60U, 50U},   /* 16 */
  {0, 3584, 0U, 15U},   /* 17 */
  {0, 320, 0U, 17U},   /* 18 */
  {0, 512, 40U, 16U},   /* 19 */
  {0, 2048, 40U, 18U},   /* 1A */
  {0, 640, 0U, 19U},   /* 1B */
  {OPEN, 0U, 22U},   /* 1C */
  {OPEN, 0U, 26U},   /* 1D */
  {OPEN, 0U, 24U},   /* 1E */
  {0, 512, 0U, 20U},   /* 1F */
  {0, 1792, 40U, 27U},   /* 20 */
  {0, 2032, 0U, 28U},   /* 21 */
  {0, 2032, 0U, 29U},   /* 22 */
  {0, 512, 0U, 30U},   /* 23 */
  {OPEN, 0U, 25U},   /* 24 */
  {0, 832, 60U, 52U},   /* 25 */
  {0, 512, 60U, 49U},   /* 26 */
  {0, 512, 60U, 49U},   /* 27 */
  {0, 512, 60U, 51U},   /* 28 */
  {0, 448, 56U, 31U},   /* 29 */
  {0, 1088, 0U, 32U},   /* 2A */
  {0, 1088, 0U, 32U},   /* 2B */
  {0, 2016, 40U, 35U},   /* 2C */
  {16, 336, 40U, 36U},   /* 2D */
  {16, 336, 40U, 36U},   /* 2E */
  {0, 512, 0U, 21U},   /* 2F */
  {0, 1136, 60U, 53U},   /* 30 */
  {0, 864, 0U, 21U},   /* 31 */
  {0, 736, 0U, 23U},   /* 32 */
  {0, 1056, 0U, 5U},   /* 33 */
  {0, 1056, 0U, 5U},   /* 34 */
  {1088, 2272, 0U, 34U},   /* 35 */
  {32, 3744, 0U, 37U},   /* 36 */
  {48, 2528, 0U, 38U},   /* 37 */
  {0, 320, 0U, 39U},   /* 38 */
  {32, 2272, 0U, 40U},   /* 39 */
  {0, 1344, 0U, 40U},   /* 3A */
  {0, 320, 0U, 40U},   /* 3B */
  {0, 320, 40U, 41U},   /* 3C */
  {0, 320, 40U, 41U},   /* 3D */
  {0, 2016, 0U, 43U},   /* 3E */
  {0, 2048, 0U, 44U},   /* 3F */
  {0, 512, 0U, 21U},   /* 40 */
  {0, 512, 60U, 52U},   /* 41 */
  {0, 1536, 48U, 45U},   /* 42 */
  {48, 2528, 0U, 46U},   /* 43 */
  {0, 3584, 0U, 48U},   /* 44 */
  {0, 1280, 0U, 47U},   /* 45 */
  {96, 416, 0U, 38U},   /* 46 */
  {96, 416, 0U, 42U},   /* 47 */
  {0, 320, 0U, 33U},   /* 48 */
  {0, 320, 0U, 50U},   /* 49 */
  {OPEN, 0U, 50U},   /* 4A */
  {16, 336, 40U, 50U},   /* 4B */
};

typedef struct Stage { uint8_t room; const char *name; } Stage;
static const Stage k_stage[] = {
  {0x00U, "1-1"},
  {0x01U, "1-2"},
  {0x02U, "1-3"},
  {0x03U, "1-4"},
  {0x07U, "1-5"},
  {0x08U, "1-6"},
  {0x09U, "1-7"},
  {0x0AU, "1-8"},
  {0x0BU, "1-9"},
  {0x0CU, "1-10"},
  {0x0DU, "1-11"},
  {0x11U, "2-1"},
  {0x12U, "2-2"},
  {0x13U, "2-3"},
  {0x15U, "2-4"},
  {0x14U, "2-5"},
  {0x19U, "2-6"},
  {0x18U, "2-7"},
  {0x1AU, "3-1"},
  {0x1BU, "3-2"},
  {0x1FU, "3-3"},
  {0x2FU, "3-4"},
  {0x1CU, "3-5"},
  {0x32U, "3-6"},
  {0x1EU, "3-7"},
  {0x24U, "3-8"},
  {0x1DU, "3-9"},
  {0x20U, "4-1"},
  {0x21U, "4-2"},
  {0x22U, "4-3"},
  {0x23U, "4-4"},
  {0x29U, "4-5"},
  {0x2AU, "4-6"},
  {0x48U, "4-7"},
  {0x35U, "4-8"},
  {0x2CU, "4-9"},
  {0x2EU, "4-11"},
  {0x36U, "5-1"},
  {0x37U, "5-2"},
  {0x38U, "5-3"},
  {0x39U, "5-4"},
  {0x3CU, "5-5"},
  {0x47U, "5-6"},
  {0x3EU, "5-7"},
  {0x3FU, "5-8"},
  {0x42U, "6-1"},
  {0x43U, "6-2"},
  {0x45U, "6-3"},
  {0x44U, "6-4"},
  {0x27U, "6-5"},
  {0x16U, "6-6"},
  {0x28U, "6-7"},
  {0x25U, "6-8"},
  {0x30U, "6-11"},
};
#define STAGES ((uint32_t)(sizeof k_stage / sizeof k_stage[0]))

/* The mod state (saved with save states, rewind and replay; reset with the game). */
typedef struct CryptModState {
  uint32_t hud;          /* HUD_WIDE, HUD_CLASSIC */
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;       /* 0..MENU_ITEMS-1 */
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in a room waits for the game's pause flag */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
  uint32_t fire;         /* 1: refill the energy at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t lives;        /* 0/1: infinite lives */
  uint32_t lives_hold;   /* the lives kept + 1, 0 = none yet */
  uint32_t invincible;   /* 0/1: the energy is held full */
  uint32_t rumble;       /* 0/1: rumble the gamepad (on by default) */
  uint32_t stage;        /* the stage shown by the menu or the title's chooser, 0..STAGES-1 */
  uint32_t go;           /* 1..GO_FRAMES: go to that stage as soon as the game runs, 0 = no */
  uint32_t pick;         /* 1 while the title's chooser is open */
  uint32_t start;        /* the stage + 1 the next new game starts in, 0 = the game's own start */
  uint32_t in_play;      /* the room + 1 while a room is in play (paused or not) and the player plays it, 0 otherwise */
} CryptModState;
#define STATE_WORDS 18U
static CryptModState st;

static void state_reset(void) {
  uint8_t *p = (uint8_t *)&st;
  uint32_t i;
  for (i = 0U; i < (uint32_t)sizeof st; ++i) p[i] = 0U;
  st.hud = HUD_WIDE;
  st.rumble = 1U;
}

static int rd(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }
static int wr(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }
static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }

/* The stage of the list that a room belongs to. */
static uint32_t stage_of(uint32_t room) { return k_room[room].stage; }

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). */
#define UNKNOWN 0xFFFFFFFFUL
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_prev_energy = UNKNOWN, g_prev_lives = UNKNOWN;
static uint32_t g_rumbling;       /* 1 while a non-zero request may still be running */

static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}

/* A reset or a loaded state: the remembered words belong to another moment (nothing is replayed from them). */
static void rumble_forget(void) { g_prev_energy = UNKNOWN; g_prev_lives = UNKNOWN; g_rumble_cue = 0U; }

/* The game's events, read at the frame end from the words the package already reads: a hit, a lost life, a new life, a meal. */
static void rumble_events(const SegaModHost *h, uint32_t paused) {
  uint32_t energy = 0U, lives = 0U;
  const uint32_t ok = st.in_play != 0U && rd(h, ENERGY, 2U, &energy) == 0 && rd(h, LIVES, 2U, &lives) == 0 && energy <= ENERGY_FULL && lives <= LIVES_MAX ? 1U : 0U;
  if (st.rumble == 0U || st.menu != 0U || paused != 0U) {   /* silence; the events seen meanwhile are not replayed */
    if (g_rumbling != 0U) rumble(h, 0U, 0U, 0U);
    if (g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }
  } else if (ok != 0U && g_prev_energy != UNKNOWN) {
    if (energy == 0U && g_prev_energy != 0U) rumble(h, 65535U, 32000U, 600U);                              /* a lost life */
    else if (lives == g_prev_lives + 1U && st.lives == 0U) rumble(h, 12000U, 40000U, 160U);                  /* a new life */
    else if (energy < g_prev_energy) rumble(h, 42000U, 60000U, 200U);                                      /* a hit */
    else if (energy > g_prev_energy && g_prev_energy != 0U && st.invincible == 0U) rumble(h, 6000U, 26000U, 90U);   /* energy back */
  }
  g_rumble_cue = 0U;
  if (ok != 0U) { g_prev_energy = energy; g_prev_lives = lives; }
  else rumble_forget();
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
enum { ITEM_RESUME, ITEM_STAGE, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_REFILL, MENU_ITEMS };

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
      case ITEM_LIVES: st.lives ^= 1U; st.lives_hold = 0U; break;
      case ITEM_INVINCIBLE: st.invincible ^= 1U; break;
      default: if (confirm != 0U) st.fire = 1U; break;
    }
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

static uint32_t title_menu(const SegaModHost *h) {
  uint32_t mode = 0U, step = 0U;
  return rd(h, MODE, 2U, &mode) == 0 && rd(h, STEP, 2U, &step) == 0 && mode == MODE_TITLE && step == TITLE_MENU ? 1U : 0U;
}

/* The title's chooser: C opens it, Left and Right change the stage, A or C takes it, B leaves it with the game's own start. */
static uint32_t pick_input(uint32_t edge) {
  if ((edge & (BTN_LEFT | BTN_RIGHT)) != 0U) step_stage((edge & BTN_LEFT) != 0U ? 1U : 0U);
  if ((edge & (BTN_A | BTN_C | BTN_START)) != 0U) { st.pick = 0U; st.start = st.stage + 1U; }
  else if ((edge & BTN_B) != 0U) { st.pick = 0U; st.start = 0U; }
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
  if ((edge & BTN_C) != 0U && title_menu(h) != 0U) { st.stage = st.start != 0U ? st.start - 1U : 0U; st.pick = 1U; st.suppress |= BTN_C; out &= ~BTN_C; }
  if ((edge & BTN_START) != 0U && st.in_play != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

/* The room the game sets up next: the room word, and no block (a block would name its own first room). */
static uint32_t set_room(const SegaModHost *h, uint32_t stage) { return wr(h, ROOM, 2U, k_stage[stage].room) == 0 && wr(h, BLOCK, 2U, 0xFFFFU) == 0 ? 1U : 0U; }

static void post_input(const SegaModHost *h) {
  uint32_t v = 0U, mode = 0U, step = 0U, play = 0U, paused = 0U, demo = 0U;
  if (rd(h, MODE, 2U, &mode) != 0 || rd(h, STEP, 2U, &step) != 0 || rd(h, PLAY, 2U, &play) != 0 || rd(h, PAUSE_FLAG, 2U, &paused) != 0 || rd(h, DEMO, 2U, &demo) != 0) return;
  if (st.pick != 0U && mode == MODE_TITLE) (void)wr(h, TITLE_TIMER, 2U, 0x100U);   /* the title waits while its chooser is open */
  if (demo != 0U) { st.fire = 0U; st.go = 0U; return; }
  if (mode == MODE_TITLE) st.lives_hold = 0U;   /* a new game starts: its own lives */
  if (mode == MODE_SETUP && step == 0U && st.start != 0U) { (void)set_room(h, st.start - 1U); (void)wr(h, LIVES, 2U, 0xFFFFU); st.start = 0U; }   /* -1: the game deals the lives of its options */
  /* infinite lives: the highest count seen is kept (two at least, so that a loss is never the last); a loss is written back */
  if (st.lives != 0U && mode == MODE_PLAY && rd(h, LIVES, 2U, &v) == 0 && v <= LIVES_MAX) {
    if (v + 1U > st.lives_hold) st.lives_hold = v + 1U;
    if (st.lives_hold < 3U) st.lives_hold = 3U;
    if (v + 1U < st.lives_hold) (void)wr(h, LIVES, 2U, st.lives_hold - 1U);
  }
  /* invincible / refill: an energy that a hit lowered (and did not empty) is full again: never revives */
  if ((st.invincible != 0U || st.fire != 0U) && mode == MODE_PLAY && play == PLAY_ROOM && rd(h, ENERGY, 2U, &v) == 0 && v != 0U && v <= ENERGY_FULL)
    if ((v == ENERGY_FULL || wr(h, ENERGY, 2U, ENERGY_FULL) == 0) && st.fire != 0U) st.refilled = 1U;
  st.fire = 0U;
  if (st.go != 0U && st.menu == 0U && st.resume_wait == 0U && paused == 0U) {   /* the game's own way into a stage: the room, then the mode that sets it up */
    if (mode == MODE_PLAY && play == PLAY_ROOM && set_room(h, st.stage) != 0U && wr(h, STEP, 4U, 0U) == 0) (void)wr(h, MODE, 2U, MODE_SETUP);
    st.go = 0U;
  } else if (st.go != 0U && ++st.go > GO_FRAMES) st.go = 0U;
}

static void frame_end(const SegaModHost *h) {
  uint32_t mode = 0U, play = 0U, p = 0U, demo = 0U, room = 0U;
  if (rd(h, MODE, 2U, &mode) != 0 || rd(h, PLAY, 2U, &play) != 0 || rd(h, PAUSE_FLAG, 2U, &p) != 0 || rd(h, DEMO, 2U, &demo) != 0 || rd(h, ROOM, 2U, &room) != 0) return;
  st.in_play = mode == MODE_PLAY && play == PLAY_ROOM && demo == 0U && room < ROOM_COUNT ? room + 1U : 0U;
  if (mode != MODE_TITLE) st.pick = 0U;
  rumble_events(h, p);
  if (st.menu != 0U) { if (p == 0U || st.in_play == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (p != 0U && st.in_play != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; st.stage = stage_of(room); }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (p == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ layers and text */
static uint32_t g_layers, g_layer_px;   /* at most four layers a frame, sharing 65536 pixels: the walls or the status bar, then the menu or the chooser */

static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (g_layers >= 4U || g_layer_px + w * h > 65536U) return 0U;
  if (r->overlay_layer_bitmap(g_layers + 1U, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(g_layers + 1U) != 0) return 0U;
  g_layer_px += w * h;
  return ++g_layers;
}

#define MENU_W 200
#define MENU_H 146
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

/* A coffin lid: black oak, darker towards the bottom, cut corners, a blood-red and a gold line. */
static void board(void) {
  int32_t x, y;
  for (y = 0; y < g_bh; ++y)
    for (x = 0; x < g_bw; ++x) {
      const int32_t ex = x < g_bw - 1 - x ? x : g_bw - 1 - x, ey = y < g_bh - 1 - y ? y : g_bh - 1 - y;
      const uint32_t rr = (uint32_t)(44 - 26 * y / g_bh), gg = (uint32_t)(10 - 6 * y / g_bh), bb = (uint32_t)(24 - 12 * y / g_bh);
      uint32_t c = (rr << 24) | (gg << 16) | (bb << 8) | 0xF0U;
      if (ex + ey < 6) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 6) c = 0x100008FFU;
      else if (ex <= 2 || ey <= 2 || ex + ey <= 8) c = 0xA81828FFU;
      else if (ex == 3 || ey == 3 || ex + ey == 9) c = 0xD8A848FFU;
      put(x, y, c);
    }
}

#define GOLD 0xFFD070FFU
#define SHADE 0x180008FFU
#define WHITE 0xF8ECE0FFU
#define DIM 0xD09890FFU

static uint32_t append(char *line, uint32_t n, uint32_t cap, const char *t) { while (*t != 0 && n + 1U < cap) line[n++] = *t++; line[n] = 0; return n; }

static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const labels[MENU_ITEMS] = {"RESUME", "GO TO STAGE", "STATUS BAR", "RUMBLE", "INFINITE LIVES", "INVINCIBLE", "REFILL ENERGY"};
  char line[24];
  uint32_t i, n;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  board();
  text_center(9, "THE NIGHT IS YOUNG", 1, GOLD, SHADE);
  if (st.in_play != 0U) { n = append(line, 0U, sizeof line, "STAGE "); (void)append(line, n, sizeof line, k_stage[stage_of(st.in_play - 1U)].name); text_center(20, line, 1, DIM, 0U); }
  fill(16, 31, MENU_W - 32, 1, 0xA81828FFU);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 38 + (int32_t)i * 13;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? GOLD : WHITE;
    const uint32_t on = i == ITEM_RUMBLE ? st.rumble : i == ITEM_LIVES ? st.lives : st.invincible;
    const char *value = "";
    if (i == ITEM_STAGE) { n = append(line, 0U, sizeof line, "< "); n = append(line, n, sizeof line, k_stage[st.stage].name); (void)append(line, n, sizeof line, " >"); value = line; }
    else if (i == ITEM_HUD) value = st.hud == HUD_WIDE ? "< WIDE >" : "< CLASSIC >";
    else if (i == ITEM_REFILL) value = st.refilled != 0U ? "FULL" : "";
    else if (i != ITEM_RESUME) value = on != 0U ? "< ON >" : "< OFF >";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, 0xA8182870U); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, GOLD, SHADE); }
    text(24, iy, labels[i], 1, col, SHADE);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, SHADE);
  }
  fill(16, MENU_H - 17, MENU_W - 32, 1, 0xA81828C0U);
  text_center(MENU_H - 12, st.cursor == ITEM_STAGE ? "A GO THERE   B RESUME" : "A SELECT   B RESUME", 1, DIM, 0U);
  if (layer_open(r, 4U, 0U, 0, 12, MENU_W, MENU_H, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* The title's stage chooser: a hint while it is closed. */
#define PICK_W 176
#define PICK_H 15
static uint8_t g_pick[PICK_W * PICK_H * 4];

static void draw_pick(const SegaGenesisRenderApi *r) {
  char line[32];
  uint32_t n = 0U;
  g_buf = g_pick; g_bw = PICK_W; g_bh = PICK_H;
  board();
  if (st.pick != 0U) { n = append(line, 0U, sizeof line, "< STAGE "); n = append(line, n, sizeof line, k_stage[st.stage].name); (void)append(line, n, sizeof line, " >  A OK  B NO"); }
  else if (st.start != 0U) { n = append(line, 0U, sizeof line, "START AT "); n = append(line, n, sizeof line, k_stage[st.start - 1U].name); (void)append(line, n, sizeof line, "  C CHANGE"); }
  else (void)append(line, 0U, sizeof line, "C  CHOOSE A STAGE");
  text_center(4, line, 1, st.pick != 0U ? GOLD : WHITE, SHADE);
  if (layer_open(r, 7U, 0U, 0, -1, PICK_W, PICK_H, 2U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, PICK_W, PICK_H, g_pick, PICK_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The bar is the VDP window over the first four rows of the picture: a frame at each end, the score and the two energies (18 cells), the weapon's frame (4), the stage, the gems and the lives (16). It is drawn anew over
 * the whole width of the view from the window's own cells and the bar's own ground cell. The weapon is a sprite: it goes with its frame. */
#define BAR_ROWS 4U
#define BAR_H 32
#define BAR_W (PICTURE_W + 2 * SIDE_MAX)
#define GROUND 0x8500U
static uint8_t g_bar[BAR_W * BAR_H * 4];

static uint32_t window_cell(const SegaGenesisFrameView *v, uint32_t row, uint32_t col) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U;
  return rd16(v->vram + ((base + row * 128U + col * 2U) & 0xFFFEU));
}

static uint32_t bar_shown(const SegaGenesisFrameView *v) {
  return v->lines[0].registers[18] == BAR_ROWS && window_cell(v, 0U, 1U) == GROUND && window_cell(v, 3U, 38U) == GROUND && window_cell(v, 0U, 0U) != GROUND && window_cell(v, 0U, 19U) != GROUND ? 1U : 0U;
}

/* One 8 x 8 tile at (x, y) of the bar. */
static void draw_tile(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w, int32_t x, int32_t y, uint32_t word) {
  const uint8_t *t = v->vram + (word & 0x7FFU) * 32U;
  int32_t px, py;
  for (py = 0; py < 8; ++py) {
    const int32_t line = y + py, sy = (word & 0x1000U) != 0U ? 7 - py : py;
    if (line < 0 || line >= BAR_H) continue;
    for (px = 0; px < 8; ++px) {
      const int32_t sx = (word & 0x0800U) != 0U ? 7 - px : px;
      const uint8_t two = t[sy * 4 + sx / 2];
      const uint32_t ci = (sx & 1) != 0 ? two & 15U : (uint32_t)two >> 4U;
      uint8_t rgb[3], *d;
      if (ci == 0U || x + px < 0 || x + px >= w || vdp->cram_rgb(v->lines[line].cram, ((word >> 13U) & 3U) * 16U + ci, rgb) != 0) continue;
      d = g_bar + ((size_t)line * (size_t)w + (size_t)(x + px)) * 4U;
      d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
    }
  }
}

static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  const int32_t box = (w - 32) / 2;
  uint8_t gone[8];
  uint32_t row, c, i, idx = 0U, n = 0U;
  for (i = 0U; i < (uint32_t)(w * BAR_H) * 4U; ++i) g_bar[i] = 0U;
  for (row = 0U; row < BAR_ROWS; ++row) {
    const int32_t y = (int32_t)row * 8;
    for (c = 0U; c < (uint32_t)w / 8U; ++c) draw_tile(v, vdp, w, (int32_t)c * 8, y, GROUND);
    draw_tile(v, vdp, w, 0, y, window_cell(v, row, 0U));
    draw_tile(v, vdp, w, w - 16, y, window_cell(v, row, 39U) == GROUND ? window_cell(v, row, 38U) : GROUND);
    draw_tile(v, vdp, w, w - 8, y, window_cell(v, row, 39U));
    for (c = 1U; c < 19U; ++c) if (window_cell(v, row, c) != GROUND) draw_tile(v, vdp, w, 8 + (int32_t)c * 8, y, window_cell(v, row, c));
    for (c = 19U; c < 23U; ++c) draw_tile(v, vdp, w, box + (int32_t)(c - 19U) * 8, y, window_cell(v, row, c));
    for (c = 23U; c < 38U; ++c) if (window_cell(v, row, c) != GROUND) draw_tile(v, vdp, w, w - 328 + (int32_t)c * 8, y, window_cell(v, row, c));
  }
  /* the weapon and anything else the game shows inside its frame: sprites above the window, drawn in the sprite order (the last first) */
  for (i = 0U; i < 80U && n < 8U; ++i) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const int32_t x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128, y = (int32_t)(rd16(e) & 0x3FFU) - 128;
    const int32_t sw = (int32_t)(((e[2] >> 2) & 3U) + 1U) * 8, sh = (int32_t)((e[2] & 3U) + 1U) * 8;
    if ((e[4] & 0x80U) != 0U && x >= 148 && x + sw <= 188 && y >= -4 && y + sh <= BAR_H + 2) gone[n++] = (uint8_t)idx;
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= 80U) break;
  }
  for (i = n; i-- > 0U;) {
    const uint8_t *e = v->vram + ((sat + (uint32_t)gone[i] * 8U) & 0xFFF8U);
    const uint32_t attr = rd16(e + 4), cols = ((e[2] >> 2) & 3U) + 1U, rows = (e[2] & 3U) + 1U;
    const int32_t x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128 - 152 + box, y = (int32_t)(rd16(e) & 0x3FFU) - 128;
    uint32_t tx, ty;
    for (tx = 0U; tx < cols; ++tx)
      for (ty = 0U; ty < rows; ++ty) {
        const uint32_t at = ((attr & 0x0800U) != 0U ? cols - 1U - tx : tx) * rows + ((attr & 0x1000U) != 0U ? rows - 1U - ty : ty);
        draw_tile(v, vdp, w, x + (int32_t)tx * 8, y + (int32_t)ty * 8, (attr & 0xF800U) | ((attr + at) & 0x7FFU));
      }
  }
  if (n != 0U) (void)r->suppress_sprites(gone, n);
  if (layer_open(r, 0U, 1U, 0, 0, (uint32_t)w / 2U, BAR_H, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w / 2U, BAR_H, g_bar, (uint32_t)w * 4U);
  if (layer_open(r, 2U, 1U, 0, 0, (uint32_t)(w - w / 2), BAR_H, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)(w - w / 2), BAR_H, g_bar + (size_t)(w / 2) * 4U, (uint32_t)w * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the crypt walls */
static uint32_t hash2(int32_t a, int32_t b) { uint32_t h = (uint32_t)a * 0x9E3779B1U ^ (uint32_t)b * 0x85EBCA77U; h ^= h >> 15; h *= 0x2C1B3C6DU; return h ^ (h >> 13); }

/* The wall's colour `u` pixels from its inner edge on line `y`: a clustered pier with a red ribbon beside the picture, then a pointed niche with a candle in front of dark stone. Procedural, no asset, no time. */
static uint32_t wall_rgba(int32_t u, int32_t y) {
  const uint32_t n = hash2(u, y) & 7U;
  uint32_t k, red, green, blue;
  if (u < 16) {
    static const uint8_t shaft[16] = {0U, 0U, 40U, 66U, 88U, 98U, 88U, 62U, 36U, 60U, 80U, 88U, 78U, 56U, 36U, 24U};
    const int32_t ring = (y + 20) % 74;
    if (u < 2) return u == 0 ? 0x180408FFU : 0x982030FFU;
    k = shaft[u] + n;
    if (ring < 8) k = ring == 0 || ring == 7 ? 26U : k * 5U / 4U + 14U;
  } else {
    const int32_t x = (u - 16) % 48 - 24, cy = y % 112 - 66, ax = x < 0 ? -x : x, rise = cy < 0 ? cy * cy / 90 : 0, half = 16 - rise;
    if (cy > -40 && cy < 36 && ax < half) {   /* the niche */
      const int32_t fy = cy - 8, glow = ax * ax + fy * fy;
      if (ax <= 2 && cy >= 14 && cy < 32) return ax == 2 ? 0x988878FFU : 0xE0D0B8FFU;                     /* the candle */
      if (cy >= 5 && cy < 14 && ax * 3 <= (cy < 8 ? cy - 4 : 14 - cy + 2)) return ax == 0 ? 0xFFF0B0FFU : 0xF09030FFU;   /* its flame */
      if (cy >= 32) return ax < 8 ? 0x786040FFU : 0x181018FFU;
      k = glow < 400 ? (uint32_t)(400 - glow) / 8U : 0U;
      return ((14U + k) << 24) | ((9U + k / 2U) << 16) | ((16U + k / 5U) << 8) | 0xFFU;
    }
    if (cy > -44 && cy < 40 && ax < half + 3) k = ax == half + 2 ? 84U : 52U;                              /* its frame */
    else {
      const int32_t row = y / 14, by = y % 14, bx = (u + (row & 1) * 11) % 22;
      const uint32_t base = 40U + (hash2(row, (u + (row & 1) * 11) / 22) & 11U);
      k = by == 0 || bx == 0 ? 16U : by == 1 || bx == 1 ? base + 14U : by == 13 || bx == 21 ? base - 12U : base + n;
    }
    if (u < 24) k = k * (uint32_t)(u - 8) / 16U;   /* the pier's shadow */
  }
  k = k * (uint32_t)(330 - y) / 330U;
  red = k * 104U / 100U; green = k * 92U / 100U; blue = k * 112U / 100U;
  return (red << 24) | (green << 16) | (blue << 8) | 0xFFU;
}

static uint8_t g_side[2][COVER_MAX * PICTURE_H * 4];
static uint32_t g_wall[COVER_MAX * PICTURE_H];   /* the wall, drawn once */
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

/* The wall over `cover` columns at one end of the view, from line `top` down, at brightness `lit` (0 = black). */
static void draw_wall(const SegaGenesisRenderApi *r, uint32_t right, int32_t cover, int32_t top, uint32_t lit) {
  uint8_t *d = g_side[right];
  int32_t u, y;
  if (cover <= 0) return;
  if (cover > COVER_MAX) cover = COVER_MAX;
  if (g_wall_ready == 0U) { for (y = 0; y < PICTURE_H; ++y) for (u = 0; u < COVER_MAX; ++u) g_wall[y * COVER_MAX + u] = wall_rgba(u, y); g_wall_ready = 1U; }
  for (y = top; y < PICTURE_H; ++y)
    for (u = 0; u < cover; ++u, d += 4) {
      const uint32_t c = g_wall[y * COVER_MAX + (right == 0U ? cover - 1 - u : u)];
      d[0] = (uint8_t)((c >> 24) * lit / 255U); d[1] = (uint8_t)(((c >> 16) & 255U) * lit / 255U); d[2] = (uint8_t)(((c >> 8) & 255U) * lit / 255U); d[3] = 0xFFU;
    }
  if (layer_open(r, right != 0U ? 2U : 0U, 1U, 0, top, (uint32_t)cover, (uint32_t)(PICTURE_H - top), 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)cover, (uint32_t)(PICTURE_H - top), g_side[right], (uint32_t)cover * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the view */
/* The world x of the picture's left column in this frame: the camera word of the frame's own work RAM, corrected by plane A's horizontal scroll in the frame's VRAM when three lines agree that the picture is a few
 * pixels elsewhere (the word can be a step ahead of the picture). */
static int32_t picture_left(const SegaGenesisFeatures *f) {
  const SegaGenesisFrameView *v = f->frame;
  const int32_t cam = -(int32_t)(int16_t)rd16(v->work_ram + CAM_X);
  int32_t a = 0, b = 0, c = 0, d;
  if (f->vdp->read_hscroll(v->vram, v->lines[60].registers, 0U, 60U, &a) != 0 || f->vdp->read_hscroll(v->vram, v->lines[120].registers, 0U, 120U, &b) != 0 || f->vdp->read_hscroll(v->vram, v->lines[200].registers, 0U, 200U, &c) != 0) return cam;
  if (a != b || b != c) return cam;
  d = ((-a - cam) % 512 + 512 + 256) % 512 - 256;
  return d >= -16 && d <= 16 ? cam + d : cam;
}

/* How many of the 2 x margin extra columns lie left of the picture: centred, moved so that the view stays inside the room, and never more than REACH on either side. */
static int32_t placement(const Room *s, int32_t margin, int32_t cam) {
  int32_t left = margin;
  const int32_t room_left = cam - s->left, room_right = s->right - (cam + PICTURE_W), low = 2 * margin > REACH ? 2 * margin - REACH : 0, high = 2 * margin < REACH ? 2 * margin : REACH;
  if (room_left + room_right < 2 * margin) return margin;   /* a room narrower than the view stands in its middle */
  if (left < 2 * margin - room_right) left = 2 * margin - room_right;
  if (left > room_left) left = room_left;
  if (left < low) left = low;
  if (left > high) left = high;
  return left;
}

static int32_t clamp0(int32_t v, int32_t top) { return v < 0 ? 0 : v > top ? top : v; }

/* A backdrop that does not fill plane B (it holds other data beyond the backdrop's `cells` columns): the columns inside it are the VDP's own words, the ones beyond its edges are the backdrop again, in a mirror.
 * Lines that scroll otherwise than the picture's middle stay with the VDP's words (`rows`: the generic rows). 0 when the picture itself is not on the backdrop. */
#define MIRROR_COLS 16
#define MIRROR_ROWS 64
static uint16_t g_mirror[2][MIRROR_COLS * MIRROR_ROWS];

static uint32_t mirror_backdrop(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t cells, uint8_t rows[PICTURE_H / 8]) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[4] & 7U) << 13U;
  int32_t row, i, s, y, hs = 0, first, at;
  if (v->lines[100].registers[16] != 0x11U || vdp->read_hscroll(v->vram, v->lines[100].registers, 1U, 100U, &hs) != 0) return 0U;   /* 64 x 64 cells */
  hs = ((hs % 512) + 512 + 256) % 512 - 256;   /* the host's window coordinates */
  first = (512 - hs) / 8 - 64;                 /* the window column at the picture's left edge */
  at = (first + 64) % 64;                      /* the same one on the backdrop */
  if (at == 63) at = -1;
  if (at + 40 > cells + 1) return 0U;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t h = 0;
    if (y % 8 == 0) rows[y / 8] = 0U;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &h) != 0) return 0U;
    if (((h - hs) % 512) != 0) rows[y / 8] = (uint8_t)(rows[y / 8] | (1U << (y % 8)));
  }
  for (s = 0; s < 2; ++s)   /* left of the picture, right of it; each window overlaps the picture by a column for the fine scroll */
    for (i = 0; i < MIRROR_COLS; ++i) {
      const int32_t c = at + (s == 0 ? i - MIRROR_COLS + 1 : 40 + i), from = c < 0 ? -1 - c : c >= cells ? 2 * cells - 1 - c : c;
      for (row = 0; row < MIRROR_ROWS; ++row)
        g_mirror[s][row * MIRROR_COLS + i] = (uint16_t)(rd16(v->vram + base + (uint32_t)row * 128U + ((uint32_t)from & 63U) * 2U) ^ (from != c ? 0x0800U : 0U));
    }
  (void)r->scenery_window(1U, first - MIRROR_COLS + 1, 0, MIRROR_COLS, MIRROR_ROWS, g_mirror[0]);
  (void)r->scenery_window(1U, first + 40, 0, MIRROR_COLS, MIRROR_ROWS, g_mirror[1]);
  return 1U;
}

/* The leaning tower (3-5) gives every column of 16 pixels its own height, and the VDP holds the heights of the picture's 20 columns only. The lean is a straight line: it goes on beside the picture. An upright tower
 * is named too: its first lines may still lean. */
#define COLUMNS 20            /* of 16 pixels; read_vscroll counts cells of 8 */
#define TOWER_ROOM 0x1CU
static void lean_on(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  const SegaGenesisFrameLine *l = &v->lines[100];
  uint32_t plane;
  if (vdp->vscroll_is_per_column(l->registers) == 0) return;
  for (plane = 0U; plane < 2U; ++plane) {
    int16_t value[SEGA_GEN_COLUMN_SCROLL_COUNT];
    int32_t h[COLUMNS], i;
    for (i = 0; i < COLUMNS; ++i) {
      if (vdp->read_vscroll(l->vsram, l->registers, plane, 2U * (uint32_t)i, &h[i]) != 0) return;
      if (i != 0) h[i] = h[i - 1] + ((h[i] - h[i - 1]) % 512 + 512 + 256) % 512 - 256;   /* the plane is 512 lines high: a height that wrapped is the near one */
    }
    for (i = 0; i < SEGA_GEN_COLUMN_SCROLL_COUNT; ++i) {
      const int32_t g = i + SEGA_GEN_COLUMN_SCROLL_FIRST, near = g < 0 ? 0 : COLUMNS - 1, run = (h[COLUMNS - 1] - h[0]) * (g - near);
      value[i] = (int16_t)(((g >= 0 && g < COLUMNS ? h[g] : h[near] + (run >= 0 ? run + COLUMNS / 2 : run - COLUMNS / 2) / (COLUMNS - 1)) % 1024 + 1024) % 1024);
    }
    if (r->scenery_column_scroll(plane, SEGA_GEN_COLUMN_SCROLL_FIRST, value, SEGA_GEN_COLUMN_SCROLL_COUNT) != 0) return;
  }
}

/* The saws of 4-8 are two halves, with discs that cut their notches: a disc stands before the saw among the sprites, but behind the scenery. The game hides each of these objects as soon as it has left the television
 * picture. Beside it the missing ones are drawn with the frame's own tiles, on a layer of their own at each side, and in the console's order: the sprites before the saw, a disc with the scenery before it, the saw.
 * (No virtual sprites: the viewer smooths no dither in a frame that has any.) */
typedef struct Saw { uint16_t picture; uint32_t rom; } Saw;   /* the picture's number and where the image describes its pieces: their number - 1, then x, y, size and flips, tile */
#define DISC 2U
static const Saw k_saw[3] = {{0x01F8U, 0x69014U}, {0x071FU, 0x6924CU}, {0x01F9U, 0x69056U}};
#define SAW_ROOM 0x35U
#define OBJECTS 0xB200U
#define OBJECTS_END 0xEE80U
#define HIDDEN_BY_X 0xFFU     /* what the saw's own test writes; any other value hides an object for another reason */
#define SAW_PIECES 8U
#define SAW_TILES 128U
enum { DRAW_SAW, CUT_NOTCH, DRAW_DISC, BEFORE_SAW, FIND_SHIFT };
typedef struct Side { uint8_t *to; int32_t from, cols, top, bottom, dx, dy; } Side;   /* `cols` columns from screen column `from`, the lines drawn so far, and how far the frame's sprites are from the objects */
static uint8_t g_saw[2][2 * SIDE_MAX * PICTURE_H * 4];
static uint32_t g_saw_tile[SAW_TILES], g_saw_tiles;

/* The scenery before a sprite without priority: the colour of the front plane that has priority there, 0 = none. */
static uint32_t scenery_before(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t x, int32_t y) {
  const SegaGenesisFrameLine *l = &v->lines[y];
  uint32_t plane;
  if (l->registers[16] != 0x11U) return 0U;   /* 64 x 64 cells */
  for (plane = 0U; plane < 2U; ++plane) {
    const uint32_t base = plane == 0U ? ((uint32_t)l->registers[2] & 0x38U) << 10U : ((uint32_t)l->registers[4] & 7U) << 13U;
    int32_t hs = 0, vs = 0;
    uint32_t px, py, word, two, ci;
    if (vdp->read_hscroll(v->vram, l->registers, plane, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(l->vsram, l->registers, plane, 0U, &vs) != 0) continue;
    px = (uint32_t)(x - hs) & 511U; py = (uint32_t)(y + vs) & 511U;
    word = rd16(v->vram + base + (py >> 3U) * 128U + (px >> 3U) * 2U);
    px = (px & 7U) ^ ((word & 0x0800U) != 0U ? 7U : 0U); py = (py & 7U) ^ ((word & 0x1000U) != 0U ? 7U : 0U);
    two = v->vram[(word & 0x7FFU) * 32U + py * 4U + px / 2U];
    ci = (px & 1U) != 0U ? two & 15U : two >> 4U;
    if ((word & 0x8000U) != 0U && ci != 0U) return ((word >> 13U) & 3U) * 16U + ci;
  }
  return 0U;
}

static void draw_piece(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, Side *side, int32_t x, int32_t y, uint32_t size, uint32_t word, uint32_t how) {
  const int32_t w = (int32_t)(((size >> 2) & 3U) + 1U) * 8, h = (int32_t)((size & 3U) + 1U) * 8;
  int32_t px, py;
  for (py = y < BAR_H ? BAR_H - y : 0; py < h && y + py < PICTURE_H; ++py)
    for (px = x < side->from ? side->from - x : 0; px < w && x + px < side->from + side->cols; ++px) {
      const int32_t sx = (word & 0x0800U) != 0U ? w - 1 - px : px, sy = (word & 0x1000U) != 0U ? h - 1 - py : py, line = y + py;
      const uint8_t two = v->vram[(((word & 0x7FFU) + (uint32_t)(sx / 8 * (h / 8) + sy / 8)) & 0x7FFU) * 32U + (uint32_t)(sy % 8 * 4 + sx % 8 / 2)];
      const uint32_t ci = (sx & 1) != 0 ? two & 15U : (uint32_t)two >> 4U;
      uint8_t *d = side->to + ((size_t)line * (size_t)side->cols + (size_t)(x + px - side->from)) * 4U;
      uint32_t c = ((word >> 13U) & 3U) * 16U + ci;
      if (ci == 0U || (how == CUT_NOTCH && d[3] == 0U)) continue;
      if (how == BEFORE_SAW) { d[3] = 0U; continue; }
      if (how != DRAW_SAW) { const uint32_t front = scenery_before(v, vdp, x + px, line); if (front != 0U) c = front; }
      if (vdp->cram_rgb(v->lines[line].cram, c, d) != 0) continue;
      d[3] = 0xFFU;
      if (line < side->top) side->top = line;
      if (line > side->bottom) side->bottom = line;
    }
}

/* When the game needs longer than a frame its objects are already a step ahead of the sprites on the screen. The half that is on the screen tells how far: the hidden one has to meet it without a gap. */
#define STEP_MAX 8
static void find_shift(const SegaGenesisFrameView *v, Side *side, int32_t x, int32_t y, uint32_t word) {
  const uint32_t sat = ((uint32_t)v->lines[100].registers[5] & 0x7EU) << 9U;
  uint32_t i, idx = 0U;
  for (i = 0U; i < 80U; ++i) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const int32_t dx = (int32_t)(rd16(e + 6) & 0x1FFU) - 128 - x, dy = (int32_t)(rd16(e) & 0x3FFU) - 128 - y;
    if ((rd16(e + 4) & 0x7FFFU) == word && dx >= -STEP_MAX && dx <= STEP_MAX && dy >= -STEP_MAX && dy <= STEP_MAX) { side->dx = dx; side->dy = dy; return; }
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= 80U) break;
  }
}

/* The halves (`how` = DRAW_SAW) or the discs (DRAW_DISC) of every saw in the room; FIND_SHIFT looks for the halves on the screen. Returns 0 when the image could not be read. */
static uint32_t saw_objects(const SegaModHost *host, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, Side *side, uint32_t how) {
  const uint32_t discs = how == DRAW_DISC ? 1U : 0U, shown = how == DRAW_SAW ? 0U : 1U;
  uint32_t a, i, k;
  for (a = OBJECTS; a < OBJECTS_END; a += 0x80U) {
    const uint8_t *o = v->work_ram + a;
    const int32_t x = (int32_t)(int16_t)rd16(o + 0x18), y = (int32_t)(int16_t)rd16(o + 0x1C);
    const uint32_t hidden = o[0x2E] == HIDDEN_BY_X ? 1U : 0U;
    uint32_t n = 0U;
    if (rd16(o) == 0U || (hidden == 0U && (shown == 0U || o[0x2E] != 0U)) || (hidden != 0U && how == FIND_SHIFT) || x < -400 || x > 800 || y < -200 || y > 400) continue;
    for (k = 0U; k < 3U && rd16(o + 0x28) != k_saw[k].picture; ++k) { }
    if (k == 3U || (k == DISC) != (discs != 0U)) continue;
    if (host->read(SEGA_GEN_SPACE_M68K_ROM, k_saw[k].rom, 2U, &n) != 0 || n >= SAW_PIECES) return 0U;
    for (i = 0U; i <= n; ++i) {
      uint32_t at, look, word;
      if (host->read(SEGA_GEN_SPACE_M68K_ROM, k_saw[k].rom + 2U + 8U * i, 4U, &at) != 0 || host->read(SEGA_GEN_SPACE_M68K_ROM, k_saw[k].rom + 6U + 8U * i, 4U, &look) != 0) return 0U;
      word = ((look >> 16U) & 0x7800U) | ((look + rd16(o + 2)) & 0x7FFU);
      if ((o[0x2B] & 0x80U) != 0U) word = (word & 0x9FFFU) | ((uint32_t)(o[0x2B] & 0x60U) << 8U);
      if (how == FIND_SHIFT) { find_shift(v, side, x + (int32_t)(int16_t)(at >> 16U), y + (int32_t)(int16_t)(at & 0xFFFFU), word); continue; }
      if (g_saw_tiles < SAW_TILES) g_saw_tile[g_saw_tiles++] = word & 0x7FFU;
      draw_piece(v, vdp, side, x + side->dx + (int32_t)(int16_t)(at >> 16U), y + side->dy + (int32_t)(int16_t)(at & 0xFFFFU), (look >> 16U) & 15U, word, how == DRAW_SAW ? DRAW_SAW : hidden != 0U ? DRAW_DISC : CUT_NOTCH);
    }
  }
  return 1U;
}

/* Every other sprite of the frame stands before the saws. */
static void sprites_before(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, Side *side) {
  const uint32_t sat = ((uint32_t)v->lines[100].registers[5] & 0x7EU) << 9U;
  uint32_t i, k, idx = 0U;
  for (i = 0U; i < 80U; ++i) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const uint32_t word = rd16(e + 4);
    for (k = 0U; k < g_saw_tiles && g_saw_tile[k] != (word & 0x7FFU); ++k) { }
    if (k == g_saw_tiles) draw_piece(v, vdp, side, (int32_t)(rd16(e + 6) & 0x1FFU) - 128, (int32_t)(rd16(e) & 0x3FFU) - 128, e[2] & 15U, word, BEFORE_SAW);
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= 80U) break;
  }
}

static void draw_saws(const SegaModHost *host, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t right) {
  uint32_t s, i;
  for (s = 0U; s < 2U; ++s) {
    Side side;
    int32_t lines;
    side.to = g_saw[s]; side.from = s == 0U ? -left : PICTURE_W; side.cols = s == 0U ? left : right; side.top = PICTURE_H; side.bottom = -1; side.dx = side.dy = 0;
    if (side.cols <= 0 || side.cols > 2 * SIDE_MAX) continue;
    for (i = 0U; i < (uint32_t)(side.cols * PICTURE_H) * 4U; ++i) g_saw[s][i] = 0U;
    g_saw_tiles = 0U;
    if (saw_objects(host, v, vdp, &side, FIND_SHIFT) == 0U || saw_objects(host, v, vdp, &side, DRAW_SAW) == 0U || saw_objects(host, v, vdp, &side, DRAW_DISC) == 0U) return;
    if (side.bottom < side.top) continue;
    sprites_before(v, vdp, &side);
    lines = side.bottom - side.top + 1;
    if (layer_open(r, s == 0U ? 0U : 2U, 1U, 0, side.top, (uint32_t)side.cols, (uint32_t)lines, 0U) != 0U)
      (void)r->overlay_bitmap(0, 0, (uint32_t)side.cols, (uint32_t)lines, g_saw[s] + (size_t)(side.top * side.cols) * 4U, (uint32_t)side.cols * 4U);
  }
}

/* Stages 2-5 and 6-1 hide the picture's left 16 pixels behind a curtain, a column of black sprites, because the console has no scroll value for the column that is only partly shown there. In a wide view
 * that column stands in the middle of the scenery: it gets the value of the column next to it, and the curtain is left out. */
#define CURTAIN 0xE4F8U
static void lift_curtain(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const uint8_t clear[8 * 8 * 4] = {0U};
  const uint32_t sat = ((uint32_t)v->lines[100].registers[5] & 0x7EU) << 9U;
  uint8_t gone[8];
  uint32_t i, n = 0U;
  for (i = 0U; i < 80U && n < 8U; ++i) {
    const uint8_t *e = v->vram + ((sat + i * 8U) & 0xFFF8U);
    if (rd16(e + 4) == CURTAIN && (rd16(e + 6) & 0x1FFU) == 128U && (e[2] & 15U) == 7U) gone[n++] = (uint8_t)i;
  }
  if (n == 0U || vdp->vscroll_is_per_column(v->lines[100].registers) == 0) return;
  for (i = 0U; i < 2U; ++i) {   /* this column only: 6-1 gives every band of lines a height of its own, which the host carries on by itself */
    int32_t next = 0;
    int16_t value;
    if (vdp->read_vscroll(v->lines[100].vsram, v->lines[100].registers, i, 0U, &next) != 0) return;
    value = (int16_t)next;
    if (r->scenery_column_scroll(i, -1, &value, 1U) != 0) return;
  }
  if (r->suppress_sprites(gone, n) != 0) return;
  if (g_layers == 0U && layer_open(r, 0U, 1U, 0, 0, 8U, 8U, 1U) != 0U) (void)r->overlay_bitmap(0, 0, 8U, 8U, clear, 32U);   /* the host leaves sprites out only for a callback that draws */
}

static const uint8_t k_all_rows[PICTURE_H / 8] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                  0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  uint32_t mode, room;
  int32_t m;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->vdp == NULL || (v = f->frame) == NULL) return;
  if (v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count < (uint32_t)PICTURE_H) return;
  r = f->render;
  g_layers = 0U; g_layer_px = 0U;
  m = (v->width == (uint32_t)PICTURE_W && v->side <= SIDE_MAX) || (v->width == 256U && v->side <= SIDE_256) ? (int32_t)v->side : 0;   /* the margin this very frame is produced with; 0 at the original aspect */
  mode = rd16(v->work_ram + MODE);
  room = rd16(v->work_ram + ROOM);
  if (m != 0 && v->width == (uint32_t)PICTURE_W && mode == MODE_PLAY && rd16(v->work_ram + PLAY) >= PLAY_FADE && rd16(v->work_ram + PLAY) != PLAY_OVER && room < ROOM_COUNT) {
    const Room *s = &k_room[room];
    const int32_t cam = picture_left(f), left = placement(s, m, cam), right = 2 * m - left;
    const int32_t cover_l = clamp0(s->left - (cam - left), left), cover_r = clamp0(cam + PICTURE_W + right - s->right, right);
    const uint32_t lit = brightness(v, f->vdp), wide = st.hud == HUD_WIDE && (cover_l == 0 || cover_r == 0) ? bar_shown(v) : 0U;   /* between two walls the bar stays over its picture */
    const int32_t top = wide != 0U ? BAR_H : 0;
    uint8_t rows[PICTURE_H / 8];
    { char scene[8] = "stage-"; scene[6] = k_stage[s->stage].name[0]; (void)r->scene(scene, 7U); }
    (void)r->scenery_generic_rows(0U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
    (void)r->scenery_generic_rows(1U, s->backdrop != 0U && mirror_backdrop(r, v, f->vdp, s->backdrop, rows) != 0U ? rows : k_all_rows, PICTURE_H, PICTURE_H / 8U);
    (void)r->view_left((uint32_t)left, (uint32_t)m);
    draw_wall(r, 0U, cover_l, top, lit);
    draw_wall(r, 1U, cover_r, top, lit);
    if (wide != 0U) draw_bar(r, v, f->vdp, PICTURE_W + 2 * m);
    if (room == 0x14U || room == 0x17U || room == 0x42U) lift_curtain(r, v, f->vdp);
    if (room == TOWER_ROOM) lean_on(r, v, f->vdp);
    if (room == SAW_ROOM) draw_saws(h, r, v, f->vdp, left, right);
  } else if (m != 0) {
    const uint32_t lit = mode == 0U ? 0U : brightness(v, f->vdp);
    draw_wall(r, 0U, m, 0, lit);
    draw_wall(r, 1U, m, 0, lit);
  }
  if (st.menu != 0U) draw_menu(h, r);
  else if (mode == MODE_TITLE && rd16(v->work_ram + STEP) == TITLE_MENU && brightness(v, f->vdp) > 128U) draw_pick(r);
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
  if (host->phase == SEGA_MOD_PHASE_RESET) { state_reset(); rumble_forget(); }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) frame_end(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

/* The mod state as STATE_WORDS big-endian words, each with the largest value it can have. */
static void state_words(uint32_t *w, int out) {
  uint32_t *f[STATE_WORDS] = {&st.hud, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.resume_wait, &st.fire, &st.refilled, &st.lives, &st.lives_hold, &st.invincible,
                              &st.rumble, &st.stage, &st.go, &st.pick, &st.start, &st.in_play};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}
static const uint32_t k_state_max[STATE_WORDS] = {HUD_CLASSIC, 1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, 1U, 1U, 1U, LIVES_MAX + 1U, 1U,
                                                  1U, STAGES - 1U, GO_FRAMES, 1U, STAGES, ROOM_COUNT};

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

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "castlevania-bloodlines-widescreen", 1U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
