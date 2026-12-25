/* Golden Axe (Genesis, World, v1.1): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11) and typed ROM edits (edits/scenery.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the street itself: the ROM edits make the game draw its own name table 80 pixels further on each side of the picture and keep the sprites that stand there, so the VDP's own words are the scenery. At the ends of a stage,
 *     where the view goes further than the name tables do, the columns that were drawn before (far_remember);
 * (2) the status bar at the ends of the view: player 1 at the left, player 2 at the right;
 * (3) a drawn STONE WALL (this package's own procedural art) where there is nothing beside the picture: beside the pictures of one screen, on the title, the menus and the story. It follows the
 *     brightness of the game's palette;
 * (4) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xC170 the next state, 0xC172 the current one (bit 15: set up), 0xFE2C the stage, 0xC210 the camera's x, 0xC202 the stage's width in 16-pixel blocks, 0xC175 the
 * pause flag, 0xC105 who plays, 0xFE35 the life option, 0xFE7C the players' counts (16 bytes each): +0 lives, +2 energy, +4 magic pots, +7 the character; 0xD100 the foes (0x80 bytes each): +0 there, +0x64 energy.
 * With the default options the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define NEXT_STATE 0xC170U
#define STATE 0xC172U
#define STAGE 0xFE2CU
#define CAMERA 0xC210U
#define STAGE_WIDTH 0xC202U
#define PAUSE_FLAG 0xC175U
#define PLAYERS 0xC105U
#define LIFE_OPTION 0xFE35U
#define TITLE_MENU 0xC1A0U
#define COUNTS 0xFE7CU
#define FOE_OBJECTS 0xD100U
#define FOE_SIZE 0x80U
#define FOE_ENERGY_AT 0x64U
#define FOES 8U
#define SKY_IS_BACKDROP 0   /* the backdrop only flashes, between the pages of text */
#define STATE_TITLE 0x04U
#define STATE_SELECT 0x08U
#define STATE_PLAY 0x0CU
#define STATE_DEMO 0x10U
#define STATE_RESCUE 0x24U
#define STATE_OVER 0x40U

#define MENU_TITLE "GOLDEN AXE"
#define MOD_ID "golden-axe-widescreen"
#define STAGES 8U
#define PICK_UP 1              /* the title's chooser stands below the copyright */
static const char *const k_stage_name[STAGES] = {"1", "2", "3", "4", "5", "6", "7", "8"};
#define WALL_R 118             /* the wall's stone */
#define WALL_G 112
#define WALL_B 104
#define LIVES_MAX 99U

enum { ITEM_RESUME, ITEM_STAGE, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_MAGIC, ITEM_REFILL, MENU_ITEMS };

/* The panel: gold on dark stone. */
#define BRIGHT 0xFFE078FFU
#define WHITE 0xF0F0F0FFU
#define DIM 0xB0A890FFU
#define SHADE 0x080808FFU
#define RULE 0x806020FFU
#define CURSOR 0xC0281860U
#define PANEL_TOP 0x343028U
#define PANEL_END 0x100C0CU
#define PANEL_LINE 0xE8B030FFU
#define PANEL_INNER 0x604818FFU

#define PICTURE_W 320
#define PICTURE_H 224
#define SIDE_MAX 64           /* the margin of a 2:1 view */
#define SIDE_256 96           /* the same view around a 256-pixel picture */
#define REACH 80              /* columns beside the picture where the game's own scenery and sprites stand: the whole width of a 16:9 view on one side */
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
  uint32_t magic;        /* 0/1: the magic is always full */
  uint32_t rumble;       /* 0/1: rumble the gamepads (on by default) */
  uint32_t stage;        /* the stage shown by the menu or the title's chooser, 0..STAGES-1 */
  uint32_t go;           /* 1..GO_FRAMES: go to that stage as soon as the game runs, 0 = no */
  uint32_t pick;         /* 1 while the title's chooser is open */
  uint32_t start;        /* the stage + 1 the next new game starts in, 0 = the game's own start */
  uint32_t in_play;      /* 1 while a stage is in play (paused or not) and a player plays it */
} ModState;
#define STATE_WORDS 20U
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
static uint32_t state_of(const SegaModHost *h) { uint32_t s = 0U; return rd(h, STATE, 2U, &s) == 0 ? s & 0x7FFFU : 0U; }
static uint32_t title_shown(const SegaModHost *h) { uint32_t menu = 1U; return state_of(h) == STATE_TITLE && rd(h, TITLE_MENU, 1U, &menu) == 0 && menu == 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { uint32_t p = 0U; return rd(h, PAUSE_FLAG, 1U, &p) == 0 && p != 0U ? 1U : 0U; }
static uint32_t counts_at(uint32_t p) { return COUNTS + p * 0x10U; }
static uint32_t player_plays(const SegaModHost *h, uint32_t p) { uint32_t who = 0U; return rd(h, PLAYERS, 1U, &who) == 0 ? (who >> (p == 0U ? 1U : 4U)) & 1U : 0U; }
static uint32_t player_lives(const SegaModHost *h, uint32_t p, uint32_t *v) { return rd(h, counts_at(p), 1U, v) == 0 && *v <= LIVES_MAX ? 1U : 0U; }
static void set_lives(const SegaModHost *h, uint32_t p, uint32_t v) { (void)wr(h, counts_at(p), 1U, v); }
static uint32_t player_energy(const SegaModHost *h, uint32_t p, uint32_t *v) { return rd(h, counts_at(p) + 2U, 1U, v) == 0 && *v <= 0x80U ? 1U : 0U; }
static uint32_t energy_full(const SegaModHost *h, uint32_t p) { uint32_t o = 0U; (void)p; return rd(h, LIFE_OPTION, 1U, &o) == 0 && o <= 2U ? (o + 3U) * 0x10U : 0x30U; }
static int set_energy(const SegaModHost *h, uint32_t p, uint32_t v) { return wr(h, counts_at(p) + 2U, 1U, v); }
static uint32_t player_magic(const SegaModHost *h, uint32_t p, uint32_t *v) { return rd(h, counts_at(p) + 4U, 1U, v) == 0 && *v < 16U ? 1U : 0U; }
static void keep_magic(const SegaModHost *h, uint32_t p) {   /* as many pots as the character can carry */
  static const uint32_t most[3] = {6U, 9U, 4U};
  uint32_t v = 0U, who = 0U;
  if (player_magic(h, p, &v) != 0U && rd(h, counts_at(p) + 7U, 1U, &who) == 0 && who < 3U && v < most[who]) (void)wr(h, counts_at(p) + 4U, 1U, most[who]);
}
static uint32_t foe_energy(const SegaModHost *h, uint32_t i) {
  uint32_t v = 0U, there = 0U;
  return rd(h, FOE_OBJECTS + i * FOE_SIZE, 2U, &there) == 0 && there != 0U && rd(h, FOE_OBJECTS + i * FOE_SIZE + FOE_ENERGY_AT, 1U, &v) == 0 ? v : 0U;
}
static uint32_t stage_in_play(const SegaModHost *h) { uint32_t s = 0U; return rd(h, STATE, 2U, &s) == 0 && s == (0x8000U | STATE_PLAY) && (player_plays(h, 0U) != 0U || player_plays(h, 1U) != 0U) ? 1U : 0U; }
static uint32_t stage_now(const SegaModHost *h) { uint32_t s = 0U; return rd(h, STAGE, 2U, &s) == 0 && s < STAGES ? s : 0U; }
/* The game's own way into a stage: its number, then the state that sets it up. 1 = done. */
static uint32_t go_stage(const SegaModHost *h, uint32_t n) { if (wr(h, STAGE, 2U, n) == 0) (void)wr(h, NEXT_STATE, 2U, STATE_PLAY); return 1U; }
/* A new game whose character is being chosen: the stage it starts in. */
static void start_stage(const SegaModHost *h, uint32_t n) { if (state_of(h) == STATE_SELECT) (void)wr(h, STAGE, 2U, n); }

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). Each player's own gamepad feels that player's own events. */
#define UNKNOWN 0xFFFFFFFFUL
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_prev_energy[2] = {UNKNOWN, UNKNOWN}, g_prev_lives[2] = {UNKNOWN, UNKNOWN};
static uint32_t g_prev_magic[2] = {UNKNOWN, UNKNOWN};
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
  g_prev_magic[0] = UNKNOWN; g_prev_magic[1] = UNKNOWN;
  for (p = 0U; p < FOES; ++p) g_foe[p] = 0U;
  g_rumble_cue = 0U;
}

/* 1 when a foe lost energy since the previous frame: a blow landed. */
static uint32_t blow_landed(const SegaModHost *h) {
  uint32_t i, landed = 0U;
  for (i = 0U; i < FOES; ++i) {
    const uint32_t now = foe_energy(h, i);
    if (now < g_foe[i]) landed = 1U;
    g_foe[i] = now;
  }
  return landed;
}

/* The game's events, read at the frame end from the words the package already reads: a hit taken, a lost life, a new life, a meal, the magic, and a light tap for every blow that lands. */
static void rumble_events(const SegaModHost *h, uint32_t paused) {
  uint32_t p;
  const uint32_t quiet = st.rumble == 0U || st.menu != 0U || paused != 0U || st.in_play == 0U ? 1U : 0U;
  const uint32_t landed = blow_landed(h) != 0U && player_plays(h, 0U) + player_plays(h, 1U) == 1U ? 1U : 0U;   /* with two players a blow has no name on it */
  for (p = 0U; p < 2U; ++p) {
    uint32_t energy = 0U, lives = 0U;
    uint32_t magic = UNKNOWN;
    const uint32_t ok = player_plays(h, p) != 0U && player_energy(h, p, &energy) != 0U && player_lives(h, p, &lives) != 0U ? 1U : 0U;
    if (ok != 0U && player_magic(h, p, &magic) == 0U) magic = UNKNOWN;
    if (g_strong[p] != 0U) --g_strong[p];
    if (quiet != 0U) {   /* silence; the events seen meanwhile are not replayed */
      if (g_rumbling[p] != 0U) rumble(h, p, 0U, 0U, 0U);
      if (p == 0U && g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 0U, 22000U, 30000U, 90U); g_rumbling[0] = 0U; }
      g_strong[p] = 0U;
    } else if (ok != 0U && g_prev_energy[p] != UNKNOWN) {
      if (energy == 0U && g_prev_energy[p] != 0U) { rumble(h, p, 65535U, 32000U, 600U); g_strong[p] = 36U; }                    /* knocked out */
      else if (energy < g_prev_energy[p]) {                                                                                  /* a hit: the harder it is, the stronger */
        const uint32_t hurt = (g_prev_energy[p] - energy) * 100U / energy_full(h, p), k = hurt > 25U ? 25U : hurt;
        rumble(h, p, 26000U + k * 1400U, 38000U + k * 1000U, 140U + k * 6U); g_strong[p] = 10U;
      }
      else if (g_prev_magic[p] != UNKNOWN && magic < g_prev_magic[p]) { rumble(h, p, 60000U, 45000U, 700U); g_strong[p] = 42U; }   /* the magic */
      else if (lives == g_prev_lives[p] + 1U && st.lives == 0U) { rumble(h, p, 12000U, 40000U, 160U); g_strong[p] = 10U; }     /* a new life */
      else if (energy > g_prev_energy[p] && g_prev_energy[p] != 0U && st.invincible == 0U && g_strong[p] == 0U) rumble(h, p, 6000U, 24000U, 90U);   /* a meal */
      else if (landed != 0U && g_strong[p] == 0U) rumble(h, p, 9000U, 20000U, 60U);                                            /* a blow lands */
    }
    g_prev_energy[p] = ok != 0U ? energy : UNKNOWN;
    g_prev_lives[p] = ok != 0U ? lives : UNKNOWN;
    g_prev_magic[p] = ok != 0U ? magic : UNKNOWN;
  }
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
      case ITEM_LIVES: st.lives ^= 1U; st.hold[0] = 0U; st.hold[1] = 0U; break;
      case ITEM_INVINCIBLE: st.invincible ^= 1U; break;
      case ITEM_MAGIC: st.magic ^= 1U; break;
      default: if (confirm != 0U) st.fire = 1U; break;
    }
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The title's chooser: C opens it, Left and Right change the stage, A or C takes it, B leaves everything as it was. */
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

/* Infinite lives, invincible, refill and the magic: each writes only its own word, only while a stage is in play. */
static void keep_options(const SegaModHost *h) {
  uint32_t p, v;
  for (p = 0U; p < 2U; ++p) {
    const uint32_t full = energy_full(h, p);
    if (player_plays(h, p) == 0U) { st.hold[p] = 0U; continue; }
    /* the highest count seen is kept (two at least, so that a loss is never the last); a loss is written back */
    if (st.lives != 0U && player_lives(h, p, &v) != 0U) {
      if (v + 1U > st.hold[p]) st.hold[p] = v + 1U;
      if (st.hold[p] < 3U) st.hold[p] = 3U;
      if (v + 1U < st.hold[p]) set_lives(h, p, st.hold[p] - 1U);
    }
    /* an energy that a hit lowered (and did not empty) is full again: never revives */
    if ((st.invincible != 0U || st.fire != 0U) && player_energy(h, p, &v) != 0U && v != 0U && (v >= full || set_energy(h, p, full) == 0) && st.fire != 0U) st.refilled = 1U;
    if (st.magic != 0U) keep_magic(h, p);
  }
}

static void post_input(const SegaModHost *h) {
  if (st.start != 0U) start_stage(h, st.start - 1U);
  if (st.in_play != 0U && stage_in_play(h) != 0U) keep_options(h);
  st.fire = 0U;
  if (st.go == 0U) return;
  if (st.menu == 0U && st.resume_wait == 0U && game_paused(h) == 0U) {
    if (st.in_play == 0U || stage_in_play(h) == 0U || go_stage(h, st.stage) != 0U) st.go = 0U;
    else if (++st.go > GO_FRAMES) st.go = 0U;   /* something the game must finish first */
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
  static const char *const labels[MENU_ITEMS] = {"RESUME", "GO TO STAGE", "STATUS BAR", "RUMBLE", "INFINITE LIVES", "INVINCIBLE",
                                                 "MAGIC ALWAYS FULL", "REFILL ENERGY"};
  char line[24];
  uint32_t i, n;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  board();
  text_center(9, MENU_TITLE, 1, BRIGHT, SHADE);
  n = append(line, 0U, sizeof line, "STAGE "); (void)append(line, n, sizeof line, k_stage_name[stage_now(h)]); text_center(20, line, 1, DIM, 0U);
  fill(16, 31, MENU_W - 32, 1, RULE);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 38 + (int32_t)i * 13;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? BRIGHT : WHITE;
    const uint32_t on = i == ITEM_RUMBLE ? st.rumble : i == ITEM_LIVES ? st.lives
                        : i == ITEM_MAGIC ? st.magic
                        : st.invincible;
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
  if (st.pick != 0U) { n = append(line, 0U, sizeof line, "< STAGE "); n = append(line, n, sizeof line, k_stage_name[st.stage]); (void)append(line, n, sizeof line, " >  A OK  B NO"); }
  else if (st.start != 0U) { n = append(line, 0U, sizeof line, "START AT "); n = append(line, n, sizeof line, k_stage_name[st.start - 1U]); (void)append(line, n, sizeof line, "  C CHANGE"); }
  else (void)append(line, 0U, sizeof line, "C  CHOOSE A STAGE");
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

static uint32_t plane_base(const uint16_t *reg, uint32_t plane) { return plane == 0U ? ((uint32_t)reg[2] & 0x38U) << 10U : ((uint32_t)reg[4] & 7U) << 13U; }

/* The pixel of a plane at (x, y) of the picture (x may lie beside it); bit 8: it has priority. The planes are 64 cells wide and 32 or 64 high. */
static uint32_t plane_pixel(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t x, int32_t y) {
  const uint16_t *reg = v->lines[y].registers;
  const uint32_t high = (reg[16] & 0x30U) != 0U ? 511U : 255U;
  int32_t hs = 0, vs = 0;
  uint32_t px, py, word, c;
  if (vdp->read_hscroll(v->vram, reg, plane, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, reg, plane, 0U, &vs) != 0) return 0U;
  px = (uint32_t)(x - hs) & 511U; py = (uint32_t)(y + vs) & high;
  word = rd16(v->vram + ((plane_base(reg, plane) + (py >> 3U) * 128U + (px >> 3U) * 2U) & 0xFFFEU));
  c = tile_pixel(v->vram, word, px & 7U, py & 7U);
  return c == 0U ? 0U : c | ((word & 0x8000U) != 0U ? 0x100U : 0U);
}

/* What the picture shows where the game walks, in the camera's own pixels. */
typedef struct Street {
  uint32_t stage;        /* 0..STAGES-1 */
  int32_t cam;           /* the picture's first column */
  int32_t from, to;      /* the first column of the stage, and the one behind its last */
  uint32_t bar;          /* 1: the status bar is there */
} Street;

static const uint8_t k_all_rows[PICTURE_H / 8] = {255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U};

/* The word of a cell of a plane that stands still. */
static uint32_t cell_word(const SegaGenesisFrameView *v, uint32_t plane, int32_t row, int32_t c) { return rd16(v->vram + ((plane_base(v->lines[0].registers, plane) + (uint32_t)row * 128U + (uint32_t)c * 2U) & 0xFFFEU)); }

/* ------------------------------------------------------------------------------------------------------------ the frame */
#define HUD_PLANE 0U
static uint32_t ram16(const SegaGenesisFrameView *v, uint32_t at) { return rd16(v->work_ram + at); }
static uint32_t frame_title(const SegaGenesisFrameView *v) { return (ram16(v, STATE) & 0x7FFFU) == STATE_TITLE && v->work_ram[TITLE_MENU] == 0U ? 1U : 0U; }
static uint32_t frame_open(const SegaGenesisFrameView *v) { (void)v; return 0U; }

/* A stage from its first block to its last; everything else of the game is one screen wide. */
static uint32_t frame_street(const SegaGenesisFrameView *v, Street *s) {
  const uint32_t state = ram16(v, STATE);
  s->stage = ram16(v, STAGE) < STAGES ? ram16(v, STAGE) : 0U;
  s->cam = (int32_t)ram16(v, CAMERA); s->from = 0; s->to = (int32_t)ram16(v, STAGE_WIDTH) * 16;
  s->bar = state == (0x8000U | STATE_PLAY) || state == (0x8000U | STATE_DEMO) || state == (0x8000U | STATE_OVER) ? 1U : 0U;
  return (s->bar != 0U || state == (0x8000U | STATE_RESCUE)) && s->to >= PICTURE_W && s->to <= 4096 && s->cam + PICTURE_W <= s->to ? 1U : 0U;
}

/* The iris that opens and closes a stage is made of cells of the front plane, and the game opens only the cells of its own picture: beside it each row goes on as the picture's own edge does, curtain or nothing. */
#define CURTAIN 0x55EU
#define SIDE_COLS 16
static uint32_t curtain(const SegaGenesisFrameView *v, int32_t row, int32_t c) { return (cell_word(v, HUD_PLANE, row, c) & 0x7FFU) == CURTAIN ? 1U : 0U; }
static void serve_front(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v) {
  static uint16_t words[2][SIDE_COLS * 28];
  int32_t side, row, c;
  for (side = 0; side < 2; ++side) {
    for (row = 0; row < 28; ++row) {
      const int32_t edge = side == 0 ? 0 : 39;
      const uint32_t word = curtain(v, row, edge) != 0U ? cell_word(v, HUD_PLANE, row, edge) : 0U;
      for (c = 0; c < SIDE_COLS; ++c) words[side][row * SIDE_COLS + c] = (uint16_t)word;
    }
    (void)r->scenery_window(HUD_PLANE, side == 0 ? -SIDE_COLS : 40, 0, SIDE_COLS, 28, words[side]);
  }
}
static void serve(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, Street *s, int32_t reach) {
  (void)vdp; (void)s; (void)reach;
  serve_front(r, v);
}
static void serve_planes(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v) { (void)v; (void)r->scenery_generic_rows(1U, k_all_rows, PICTURE_H, PICTURE_H / 8U); }

#define FAR_PLANES 2U          /* the planes that hold the street */
#define FRONT_PLANE 0U         /* the plane of the bar and the iris has cells of its own beside the picture */
#define TABLE_ROWS 64          /* the name table holds the whole height of a stage */
#define FAR_LINE 150
#define FAR_KEEP 64            /* columns beside the picture that are remembered: the game has drawn them by then */
#define FAR_BUSY(v) ((v)->work_ram[0xC104] & 8U)   /* a magic runs: what it has done to the street is not remembered */
#define FAR_LENT(v) 0U          /* no plane of the street is ever lent to something else */
#define FAR_LOST 1
/* ------------------------------------------------------------------------------------------------------------ the street further out */
/* At an end of a stage the whole extra width of the view lies on one side of the picture, and a 2:1 view then shows more street than the game's name table holds. The camera only goes forward, so what is left of the picture
 * has been in it: the columns that pass are remembered here, by the cells of the plane as it scrolls (128 x 128 cells before they come around). What lies right of it at the start of a stage is in the game's own first
 * drawing. Frame data only: nothing of it is saved, and a state loaded in the middle of a stage begins with an empty memory. */
#define FAR_COLS 58
#define FAR_ROWS 29
#define FAR_RING 128
#define KEEP_LEFT 48           /* columns left of the picture that the game's name tables always hold: a stage's first drawing reaches further right, and the columns that follow it take the place of the leftmost */
#define EDGE_MAX SIDE_MAX     /* a room that is narrower than the view goes on in its own cells, mirrored, up to this far on each side */
static uint16_t g_far[2][FAR_RING][FAR_RING];                /* by plane, row, column */
static uint8_t g_far_there[2][FAR_RING][FAR_RING];
static int32_t g_far_cam = -4096, g_far_start = -1, g_far_line[2], g_far_row[2];
static uint16_t g_far_words[2][FAR_COLS * FAR_ROWS];

/* Left of its own first column a plane has nothing, and its table comes around: a backdrop that moves slower than the street gets there at the start of a stage. */
static uint32_t before_first(const Street *s, int32_t c) { return c < 0 && s->cam < s->from + 4 * SIDE_MAX ? 1U : 0U; }
static int32_t cell_of(int32_t v) { return v >= 0 ? v / 8 : -((7 - v) / 8); }
/* Where plane `plane` stands: the first cell of the picture in its unwrapped cells. The scroll of the line in the middle of the street speaks for the plane. */
static uint32_t far_place(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t *hs, int32_t *vs) {
  if (vdp->read_hscroll(v->vram, v->lines[FAR_LINE].registers, plane, FAR_LINE, hs) != 0 || vdp->read_vscroll(v->lines[FAR_LINE].vsram, v->lines[FAR_LINE].registers, plane, 0U, vs) != 0) return 0U;
#ifdef FAR_OWN
  {   /* unless the game's own scroll of the plane, by which it fills the table, stands on other lines: hills behind a street, say */
    const uint8_t *own = &v->work_ram[FAR_OWN(plane)];
    const uint32_t want = ((uint32_t)own[0] << 8 | own[1]) & 1023U;
    int32_t h, y;
    for (y = 0; y < PICTURE_H && ((uint32_t)*hs & 1023U) != want; y += 8) if (vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &h) == 0 && ((uint32_t)h & 1023U) == want) *hs = h;
  }
#endif
  return 1U;
}
static int32_t g_far_hs[2];
#if FAR_LOST
/* The highest magic takes the patterns of the scenery behind the street for its own picture and wipes the cells that showed them: a remembered cell of such a pattern is wiped too, until the game has brought them back. */
static uint32_t g_far_tile[2048];
static uint8_t g_far_lost[2048];
static uint32_t tile_sum(const SegaGenesisFrameView *v, uint32_t t) {
  uint32_t i, sum = 0x811C9DC5U;
  for (i = 0U; i < 32U; ++i) sum = (sum ^ v->vram[t * 32U + i]) * 0x01000193U;
  return sum;
}
static void far_tiles(const SegaGenesisFrameView *v) {
  uint32_t t, plane;
  int32_t row, c;
  if (FAR_BUSY(v) == 0U) { for (t = 0U; t < 2048U; ++t) { g_far_tile[t] = tile_sum(v, t); g_far_lost[t] = 0U; } return; }
  for (t = 0U; t < 2048U; ++t) g_far_lost[t] = tile_sum(v, t) != g_far_tile[t] ? 1U : 0U;
  for (plane = 0U; plane < 2U; ++plane) if ((FAR_PLANES >> plane & 1U) != 0U && plane != FRONT_PLANE) for (row = 0; row < TABLE_ROWS; ++row) for (c = 0; c < 64; ++c) g_far_lost[cell_word(v, plane, row, c) & 0x7FFU] = 0U;   /* a pattern that only moves is still there */
}
#endif
static void far_forget_plane(uint32_t p) {
  uint32_t y, x;
  for (y = 0U; y < FAR_RING; ++y) for (x = 0U; x < FAR_RING; ++x) g_far_there[p][y][x] = 0U;
}
static void far_forget(void) { far_forget_plane(0U); far_forget_plane(1U); }
/* A plane that is somewhere else at once (a scene that is being set up) is another street. */
static uint32_t far_jumped(int32_t hs, int32_t before) { const uint32_t by = (uint32_t)(hs - before) & 1023U; return by > 64U && by < 960U ? 1U : 0U; }
/* A magic wipes the plane behind the street and brings it back a few rows at a time: a row that shows none of its own cells in the picture. */
static uint32_t far_wiped(const SegaGenesisFrameView *v, uint32_t plane, int32_t r, int32_t c0) {
  int32_t c, same = 0;
  for (c = c0 + 1; c < c0 + PICTURE_W / 8; ++c) {
    const int32_t rr = (TABLE_ROWS == 64 ? r & 63 : r) & (FAR_RING - 1);
    if (g_far_there[plane][rr][c & (FAR_RING - 1)] != 0U && g_far[plane][rr][c & (FAR_RING - 1)] == cell_word(v, plane, r & (TABLE_ROWS - 1), c & 63)) ++same;
  }
  return same < PICTURE_W / 16 ? 1U : 0U;
}
/* Every frame of a street: what the game's own name tables show now. */
static void far_remember(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const Street *s) {
  uint32_t plane;
  const uint32_t begins = s->cam == s->from ? 1U : 0U;
  if (s->cam < g_far_cam || s->cam > g_far_cam + 64) { if (s->cam + 8 < g_far_cam || s->cam > g_far_cam + 64) far_forget(); g_far_start = -1; }
  g_far_cam = s->cam;
#if FAR_LOST
  far_tiles(v);
#endif
  if (FAR_BUSY(v) != 0U) return;
  for (plane = 0U; plane < 2U; ++plane) {
    int32_t hs = 0, vs = 0, c, row, c0, r0, last = (PICTURE_W + FAR_KEEP) / 8;
    if ((FAR_PLANES >> plane & 1U) == 0U || far_place(v, vdp, plane, &hs, &vs) == 0U) continue;
    if (far_jumped(hs, g_far_hs[plane]) != 0U) far_forget_plane(plane);
    g_far_hs[plane] = hs; c0 = cell_of(-hs); r0 = cell_of(vs);
    if (g_far_start < 0 || r0 > g_far_row[plane] + 1 || r0 < g_far_row[plane] - 1) g_far_line[plane] = r0;   /* the height the stage is drawn at */
    g_far_row[plane] = r0;
    if (begins != 0U && (TABLE_ROWS == 64 || r0 == g_far_line[plane])) last = (PICTURE_W + 2 * SIDE_MAX) / 8;   /* the first drawing still stands */
    for (row = TABLE_ROWS == 64 ? 0 : r0; row < (TABLE_ROWS == 64 ? 64 : r0 + 28); ++row)
      for (c = c0 - KEEP_LEFT / 8; c <= c0 + last; ++c) {
        if (c == c0 + last && (hs & 7) == 0) break;
        if (before_first(s, c) != 0U) continue;
        g_far[plane][row & (FAR_RING - 1)][c & (FAR_RING - 1)] = (uint16_t)cell_word(v, plane, row & (TABLE_ROWS - 1), c & 63);
        g_far_there[plane][row & (FAR_RING - 1)][c & (FAR_RING - 1)] = 1U;
      }
  }
  g_far_start = 0;
}
#ifdef FAR_OPENS
/* The game is still opening the stage: right of the picture the plane of the street holds one cell only. */
static uint32_t far_closed(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  uint32_t plane;
  for (plane = 0U; plane < 2U; ++plane) {
    int32_t hs, vs, row, c;
    if ((FAR_PLANES >> plane & 1U) == 0U) continue;
    if (far_place(v, vdp, plane, &hs, &vs) == 0U) return 0U;
    for (row = 2; row < 20; ++row) for (c = 1; c < REACH / 8 - 1; ++c) if (cell_word(v, plane, (cell_of(vs) + row) & (TABLE_ROWS - 1), (cell_of(PICTURE_W - hs) + c) & 63) != cell_word(v, plane, (cell_of(vs) + 2) & (TABLE_ROWS - 1), (cell_of(PICTURE_W - hs) + 1) & 63)) return 0U;
  }
  return 1U;
}
#endif
/* The cells of plane `plane` in a view with `left` columns left of the picture. */
static void far_window(const SegaGenesisFrameView *v, uint32_t plane, const Street *s, int32_t hs, int32_t vs, int32_t left, int32_t m, uint16_t *words) {
  const int32_t c0 = cell_of(-left - hs), r0 = cell_of(vs);
  const uint32_t busy = FAR_LENT(v) != 0U ? 1U : 0U, lent = busy != 0U && (hs > g_far_hs[plane] + 16 || hs < g_far_hs[plane] - 16) ? 1U : 0U;
  int32_t row, i;
  for (row = 0; row < FAR_ROWS; ++row) {
    const uint32_t wiped = busy != 0U && lent == 0U ? far_wiped(v, plane, r0 + row, cell_of(-hs)) : 0U;
    for (i = 0; i < FAR_COLS; ++i) {
      const int32_t own = c0 + i, at = cell_of(s->cam + own * 8 + hs + 4), first = s->from / 8, end = s->to / 8;
      const int32_t in = at < first ? 2 * first - 1 - at : at >= end ? 2 * end - 1 - at : at;   /* past an end of the room its last cells stand mirrored */
      const int32_t c = own + in - at, x = c * 8 + hs, r = r0 + row, rr = (TABLE_ROWS == 64 ? r & 63 : r) & (FAR_RING - 1);
      uint32_t word = cell_word(v, plane, r & (TABLE_ROWS - 1), c & 63), flip = in != at ? 0x0800U : 0U;
      if (wiped != 0U && (x < 0 || x >= PICTURE_W)) { word = cell_word(v, plane, r & (TABLE_ROWS - 1), own & 63); flip = 0U; }   /* the game wipes the whole row of its table */
      else if (lent == 0U && (x < -KEEP_LEFT || x + 8 > PICTURE_W + REACH || before_first(s, c) != 0U || (busy != 0U && (x < 0 || x >= PICTURE_W))) && x < PICTURE_W + 2 * m - left) {
        const int32_t step = x < 0 ? 1 : -1;
        int32_t from = c, k;
        if (((x >= -SIDE_MAX && x < 0) || (x >= PICTURE_W && x + 8 <= PICTURE_W + REACH)) && before_first(s, c) == 0U && g_far_there[plane][rr][c & (FAR_RING - 1)] == 0U) k = 16;   /* the game's own table still has most of these */
        else for (k = 0; k < 16 && g_far_there[plane][rr][from & (FAR_RING - 1)] == 0U; ++k) from += step;
        if (k != 0 && k < 16 && g_far_there[plane][rr][(from + step * (k - 1)) & (FAR_RING - 1)] != 0U) { from += step * (k - 1); flip ^= 0x0800U; }   /* a cell that has never been shown: what stands beside it, mirrored */
        if (k < 16 && g_far_there[plane][rr][from & (FAR_RING - 1)] != 0U) {
          word = g_far[plane][rr][from & (FAR_RING - 1)];
#if FAR_LOST
          if (g_far_lost[word & 0x7FFU] != 0U) word = 0U;
#endif
        }
      }
      words[row * FAR_COLS + i] = (uint16_t)(word ^ flip);
    }
  }
}
/* Shows a view that goes further than the name tables do. 0 = the planes cannot be read: the view stays within them. */
static uint32_t far_show(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const Street *s, int32_t left, int32_t m) {
  int32_t hs[2] = {0, 0}, vs[2] = {0, 0}, y;
  uint32_t plane;
  uint8_t mask[PICTURE_H / 8];
  for (plane = 0U; plane < 2U; ++plane) {
    if ((FAR_PLANES >> plane & 1U) == 0U) continue;
    if (far_place(v, vdp, plane, &hs[plane], &vs[plane]) == 0U) return 0U;
    far_window(v, plane, s, hs[plane], vs[plane], left, m, g_far_words[plane]);
  }
#ifdef FAR_OPENS
  if (far_closed(v, vdp) != 0U)
    for (plane = 0U; plane < 2U; ++plane) if ((FAR_PLANES >> plane & 1U) != 0U) {
      const int32_t from = cell_of(PICTURE_W + REACH - 7 - hs[plane]) - cell_of(-left - hs[plane]);
      int32_t i;
      for (y = 0; y < FAR_ROWS; ++y) for (i = from < 0 ? 0 : from; i < FAR_COLS; ++i) g_far_words[plane][y * FAR_COLS + i] = (uint16_t)cell_word(v, plane, (cell_of(vs[plane]) + 2) & (TABLE_ROWS - 1), (cell_of(PICTURE_W - hs[plane]) + 1) & 63);
    }
#endif
  for (plane = 0U; plane < 2U; ++plane) {
    if (plane == FRONT_PLANE) continue;
    for (y = 0; y < PICTURE_H / 8; ++y) mask[y] = (FAR_PLANES >> plane & 1U) != 0U ? 0U : 0xFFU;
    if ((FAR_PLANES >> plane & 1U) != 0U) {
      for (y = 0; y < PICTURE_H; ++y) {   /* a line that scrolls by itself is a backdrop that comes around */
        int32_t h = 0;
        if (vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &h) != 0 || h != hs[plane]) mask[y / 8] = (uint8_t)(mask[y / 8] | 1U << (y & 7));
      }
      (void)r->scenery_window(plane, cell_of(-left - hs[plane]), cell_of(vs[plane]), FAR_COLS, FAR_ROWS, g_far_words[plane]);
    }
    (void)r->scenery_generic_rows(plane, mask, PICTURE_H, PICTURE_H / 8U);
  }
  return 1U;
}

/* ------------------------------------------------------------------------------------------------------------ the wall */
/* A wall of cut stone, procedural: `u` columns away from the picture, line `y`. A pillar stands next to the picture, lit from it; the blocks behind it fall into the dark. */
static uint32_t stone(int32_t light, int32_t k) { return ((uint32_t)(WALL_R * light / 100 * k / 100) << 24) | ((uint32_t)(WALL_G * light / 100 * k / 100) << 16) | ((uint32_t)(WALL_B * light / 100 * k / 100) << 8) | 0xFFU; }
static uint32_t wall_rgba(int32_t u, int32_t y) {
  const int32_t row = y / 16, x = u + (row & 1) * 14, block = x / 28, dx = x % 28, dy = y % 16, grain = (block * 37 + row * 101 + block * row * 13) % 9;
  const int32_t speck = ((u * 73 + y * 151 + (u * y) % 97) % 11) < 2 ? 5 : 0;
  int32_t light, k;
  if (u == 0) return 0x08070AFFU;
  if (u < 16) {   /* the pillar: round, in drums, with a head and a foot */
    const int32_t d = u < 6 ? 6 - u : u - 6, drum = y % 40, head = y < 12 || y >= PICTURE_H - 12;
    light = 96 - d * 6 - speck;
    if (drum == 39 || (head && (y == 11 || y == PICTURE_H - 12))) light = 34;
    else if (drum == 0) light += 10;
    if (head) light += 8;
    if (u == 15) light = 14;
    return stone(light > 0 ? light : 0, 100);
  }
  k = 92 - (u - 16) * 2 / 3;   /* the light of the street */
  if (k < 40) k = 40;
  if (dy == 15 || dx == 27) light = 20;
  else {
    light = 52 + grain * 2 - speck;
    if (dy == 0 || dx == 0) light += 12;
    else if (dy == 14 || dx == 26) light -= 12;
  }
  return stone(light, k);
}

#define SIDE_W 240             /* half of the picture, and the most that stands beside it */
static uint8_t g_side[2][SIDE_W * PICTURE_H * 4];
static uint32_t g_wall[COVER_MAX * PICTURE_H];   /* the wall, drawn once */
static uint32_t g_wall_ready;

/* The brightness of the frame, 0 .. 255: that of its palette while the planes show a scene, 0 while they are (nearly) black, as between two stages or behind a page of text. */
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
  if (SKY_IS_BACKDROP == 0) shines[0] = 0U;
  for (y = 44; y < 196; y += 8)   /* a pixel of every cell between the lines of the status bar */
    for (x = 4; x < (int32_t)v->width; x += 8) {
      const uint32_t a = plane_pixel(v, vdp, 0U, x, y) & 63U, b = plane_pixel(v, vdp, 1U, x, y) & 63U;
      seen += (uint32_t)shines[a] + shines[b] + (SKY_IS_BACKDROP != 0 && a == 0U && b == 0U ? shines[reg[7] & 63U] : 0U);
    }
  return seen >= 240U ? best : 0U;   /* a page of text on black stays black to both sides */
}

/* ------------------------------------------------------------------------------------------------------------ the two sides of the view */
/* A buffer for one half of the view: `w` columns from view column `x` on. */
typedef struct Side { uint8_t *px; int32_t x, w; } Side;

static void side_put(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const Side *b, int32_t x, int32_t y, uint32_t colour) {
  uint8_t *d;
  if (x < b->x || x >= b->x + b->w || y < 0 || y >= PICTURE_H) return;
  d = b->px + ((size_t)y * (size_t)b->w + (size_t)(x - b->x)) * 4U;
  if (vdp->cram_rgb(v->lines[y].cram, colour & 63U, d) == 0) d[3] = 0xFFU;
}

/* The wall over the outer `cover` columns of a buffer, at brightness `lit` (0 = black). */
static void side_wall(const Side *b, uint32_t right, int32_t cover, uint32_t lit) {
  int32_t u, y;
  if (cover > COVER_MAX) cover = COVER_MAX;
  if (cover > b->w) cover = b->w;
  if (g_wall_ready == 0U) { for (y = 0; y < PICTURE_H; ++y) for (u = 0; u < COVER_MAX; ++u) g_wall[y * COVER_MAX + u] = wall_rgba(u, y); g_wall_ready = 1U; }
  for (y = 0; y < PICTURE_H; ++y)
    for (u = 0; u < cover; ++u) {
      const uint32_t c = g_wall[y * COVER_MAX + u];
      uint8_t *d = b->px + ((size_t)y * (size_t)b->w + (size_t)(right == 0U ? cover - 1 - u : b->w - cover + u)) * 4U;
      d[0] = (uint8_t)((c >> 24) * lit / 255U); d[1] = (uint8_t)(((c >> 16) & 255U) * lit / 255U); d[2] = (uint8_t)(((c >> 8) & 255U) * lit / 255U); d[3] = 0xFFU;
    }
}

/* Shows the lines y0 .. y1 of the outer `w` columns of a buffer. */
static void side_show(const SegaGenesisRenderApi *r, const Side *b, uint32_t right, int32_t w, int32_t y0, int32_t y1, uint32_t z) {
  const uint8_t *from = b->px + ((size_t)y0 * (size_t)b->w + (size_t)(right == 0U ? 0 : b->w - w)) * 4U;
  if (layer_open(r, right != 0U ? 2U : 0U, 1U, 0, y0, (uint32_t)w, (uint32_t)(y1 - y0), z) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, (uint32_t)(y1 - y0), from, (uint32_t)b->w * 4U);
}

static void draw_wall(const SegaGenesisRenderApi *r, uint32_t right, int32_t cover, uint32_t lit) {
  Side b;
  if (cover <= 0) return;
  if (cover > COVER_MAX) cover = COVER_MAX;
  b.px = g_side[right]; b.x = 0; b.w = cover;
  side_wall(&b, right, cover, lit);
  side_show(r, &b, right, cover, 0, PICTURE_H, 1U);
}

/* How many of the 2 x margin extra columns lie left of the picture: centred, moved so that the view stays inside the stage, and never more than `reach` on either side. */
static int32_t placement(int32_t margin, int32_t cam, int32_t room_from, int32_t room_to, int32_t reach) {
  int32_t left = margin;
  const int32_t room_left = cam - room_from, room_right = room_to - (cam + PICTURE_W), low = 2 * margin > reach ? 2 * margin - reach : 0, high = 2 * margin < reach ? 2 * margin : reach;
  if (room_left + room_right < 2 * margin) left = room_left + (2 * margin - room_left - room_right) / 2;   /* a room narrower than the view stands in its middle */
  else {
    if (left < 2 * margin - room_right) left = 2 * margin - room_right;
    if (left > room_left) left = room_left;
  }
  if (left < low) left = low;
  if (left > high) left = high;
  return left;
}

static int32_t clamp0(int32_t v, int32_t top) { return v < 0 ? 0 : v > top ? top : v; }

/* The colour a sprite shows at (x, y), 0 = none; bit 8: it has priority. The first sprite of the list wins. */
static uint32_t sprite_pixel(const SegaGenesisFrameView *v, int32_t x, int32_t y) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint32_t i, idx = 0U;
  for (i = 0U; i < 80U; ++i) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const int32_t h = (int32_t)((e[2] & 3U) + 1U) * 8, w = (int32_t)(((e[2] >> 2) & 3U) + 1U) * 8;
    int32_t px = x - ((int32_t)(rd16(e + 6) & 0x1FFU) - 128), py = y - ((int32_t)(rd16(e) & 0x3FFU) - 128);
    idx = e[3] & 0x7FU;
    if (px >= 0 && py >= 0 && px < w && py < h) {
      const uint32_t word = rd16(e + 4);
      uint32_t c;
      if ((word & 0x0800U) != 0U) px = w - 1 - px;
      if ((word & 0x1000U) != 0U) py = h - 1 - py;
      c = tile_pixel(v->vram, (word & 0xE000U) | ((word + (uint32_t)(px / 8 * (h / 8) + py / 8)) & 0x7FFU), (uint32_t)px & 7U, (uint32_t)py & 7U);
      if (c != 0U) return c | ((word & 0x8000U) != 0U ? 0x100U : 0U);
    }
    if (idx == 0U || idx >= 80U) break;
  }
  return 0U;
}

/* What the picture shows at (x, y) without the bar's own plane: the other plane, the sprites and the backdrop, by priority. */
static uint32_t behind(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t bar_plane, int32_t x, int32_t y) {
  const uint32_t s = sprite_pixel(v, x, y), c = plane_pixel(v, vdp, bar_plane ^ 1U, x, y);
  if ((s & 0x100U) != 0U) return s;
  if ((c & 0x100U) != 0U) return c;
  return s != 0U ? s : c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 0x3FU;
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The bar: the magic at the top, the lives and the energy at the bottom. A line of text in the middle (CREDITS) stays where it is. */
#define BAR_BANDS 2
static const int32_t k_band[BAR_BANDS][2] = {{8, 40}, {200, 216}};
/* Whether plane `plane` stands still on line `y`. */
static uint32_t still(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t y) {
  int32_t hs = 1, vs = 1;
  return vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &hs) == 0 && hs == 0 && vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, plane, 0U, &vs) == 0 && vs == 0 ? 1U : 0U;
}
static uint32_t bar_shown(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  int32_t row;
  if (still(v, vdp, HUD_PLANE, 100) == 0U) return 0U;
  for (row = 0; row < 28; ++row) if (curtain(v, row, 0) != 0U || curtain(v, row, 39) != 0U || curtain(v, row, 20) != 0U) return 0U;
  return 1U;
}
#define BAR_DX 0
static uint32_t bar_word(const SegaGenesisFrameView *v, int32_t row, int32_t c) { return cell_word(v, HUD_PLANE, row, c); }
/* The bar's cells lie over the scenery with transparent colours around them: every pixel of them is taken out of the picture and drawn again nearer to the end of the view it belongs to, player 1 (the left half) to the
 * left end and player 2 to the right one. */
static void bar_compose(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const Side *b, int32_t left, int32_t w) {
  int32_t pass, k, row, c, px, py;
  for (pass = 0; pass < 2; ++pass)
    for (k = 0; k < BAR_BANDS; ++k)
      for (row = k_band[k][0] / 8; row < k_band[k][1] / 8; ++row)
        for (c = 0; c < 40; ++c) {
          const uint32_t word = bar_word(v, row, c);
          const int32_t to = pass == 0 ? left + c * 8 + BAR_DX : c < 20 ? c * 8 : w - PICTURE_W + c * 8;
          if ((word & 0x7FFU) == 0U || to + 8 <= b->x || to >= b->x + b->w) continue;
          for (py = 0; py < 8; ++py)
            for (px = 0; px < 8; ++px) {
              const uint32_t colour = tile_pixel(v->vram, word, (uint32_t)px, (uint32_t)py);
              if (colour != 0U) side_put(v, vdp, b, to + px, row * 8 + py, pass == 0 ? behind(v, vdp, HUD_PLANE, c * 8 + px + BAR_DX, row * 8 + py) : colour);
            }
        }
}

static void bar_moved(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v) { (void)r; (void)v; }

/* The crests of the water in front of a street are twelve sprites that the game lays side by side from the picture's first column on. Beside the picture the same two pieces of the same frame go on. */
#define CRESTS 12U
#define CREST_W 32
#define CREST_H 24
static uint32_t crests(const SegaGenesisFrameView *v, int32_t *y, uint32_t word[2]) {
  const uint8_t *sat = v->vram + (((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U);
  uint32_t i;
  for (i = 0U; i < CRESTS; ++i) {
    const uint8_t *e = sat + i * 8U;
    if (rd16(e) != rd16(sat) || e[2] != 0x0EU || (rd16(e + 6) & 0x1FFU) != 128U + i * (uint32_t)CREST_W || rd16(e + 4) != rd16(sat + (i & 1U) * 8U + 4U)) return 0U;
  }
  *y = (int32_t)(rd16(sat) & 0x3FFU) - 128; word[0] = rd16(sat + 4); word[1] = rd16(sat + 12);
  return *y >= 200 && *y < PICTURE_H ? 1U : 0U;
}
static void side_crests(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const Side *b, int32_t left, int32_t y0, const uint32_t word[2]) {
  int32_t x, y;
  for (x = b->x; x < b->x + b->w; ++x) {
    const int32_t at = x - left + 4 * CREST_W;   /* from the first piece left of a 2:1 view on */
    const uint32_t piece = word[at / CREST_W & 1];
    if (x >= left && x < left + PICTURE_W) continue;
    for (y = 0; y < CREST_H && y0 + y < PICTURE_H; ++y) {
      const uint32_t c = tile_pixel(v->vram, piece + (uint32_t)(at % CREST_W / 8 * (CREST_H / 8) + y / 8), (uint32_t)at & 7U, (uint32_t)y & 7U);
      if (c != 0U) side_put(v, vdp, b, x, y0 + y, c);
    }
  }
}
/* The crests without a bar of the view's width to lie under. */
static void draw_crests(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, int32_t left) {
  uint32_t word[2], i;
  int32_t y = 0, n;
  if (crests(v, &y, word) == 0U) return;
  for (i = 0U; i < 2U; ++i) {
    Side b;
    b.px = g_side[i]; b.x = i == 0U ? 0 : left + PICTURE_W; b.w = i == 0U ? left : 2 * m - left;
    if (b.w <= 0) continue;
    for (n = 0; n < b.w * PICTURE_H * 4; ++n) b.px[n] = 0U;
    side_crests(v, vdp, &b, left, y, word);
    side_show(r, &b, i, b.w, 200, PICTURE_H, 1U);
  }
}

/* The wall and the bar on both sides. The bar is drawn in bands of its own, or together with the wall as one layer of the whole height, whichever the frame's layers have room for; else it stays in the picture. */
static void draw_sides(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const Street *s, int32_t m, int32_t left, const int32_t cover[2], uint32_t lit) {
  const int32_t w = PICTURE_W + 2 * m;
  const uint32_t walls = (cover[0] > 0 ? 1U : 0U) + (cover[1] > 0 ? 1U : 0U);
  uint32_t wide = st.hud == HUD_WIDE && s->bar != 0U && walls < 2U && bar_shown(v, vdp) != 0U ? 1U : 0U, whole = 0U, i, need = 0U;
  int32_t k, high = 0;
  Side b[2];
  b[0].px = g_side[0]; b[0].x = 0; b[0].w = left + PICTURE_W / 2;
  if (b[0].w > SIDE_W) b[0].w = SIDE_W;
  if (b[0].w < w - SIDE_W) b[0].w = w - SIDE_W;
  b[1].px = g_side[1]; b[1].x = b[0].w; b[1].w = w - b[0].w;
  int32_t crest_y = 0, foot = 0;
  uint32_t crest[2] = {0U, 0U};
  if (wide != 0U && crests(v, &crest_y, crest) != 0U) foot = PICTURE_H - k_band[BAR_BANDS - 1][1];   /* the lower band goes down to the end of the picture */
  for (k = 0; k < BAR_BANDS; ++k) high += k_band[k][1] - k_band[k][0];
  high += foot;
  if (b[0].w > SIDE_W || b[1].w > SIDE_W) wide = 0U;
  if (wide != 0U && g_layers + walls + 2U * BAR_BANDS > 4U) whole = 1U;   /* (the wall's bands count for nothing else) */
  if (wide != 0U) {
    for (i = 0U; i < 2U; ++i) need += whole != 0U && cover[i] > 0 ? (uint32_t)(b[i].w * PICTURE_H) : (uint32_t)(b[i].w * high) + (uint32_t)(cover[i] > 0 ? cover[i] * PICTURE_H : 0);
    if (g_layer_px + need > 65536U || (whole != 0U && g_layers + walls + (2U - walls) * BAR_BANDS > 4U)) wide = 0U;
  }
  if (wide == 0U) { draw_wall(r, 0U, cover[0], lit); draw_wall(r, 1U, cover[1], lit); draw_crests(r, v, vdp, m, left); return; }
  for (i = 0U; i < 2U; ++i) {
    int32_t n;
    for (n = 0; n < b[i].w * PICTURE_H * 4; ++n) b[i].px[n] = 0U;
    if (cover[i] > 0) side_wall(&b[i], i, cover[i], lit);
    if (cover[i] > 0 && whole == 0U) side_show(r, &b[i], i, cover[i], 0, PICTURE_H, 1U);
    if (foot != 0) side_crests(v, vdp, &b[i], left, crest_y, crest);
    bar_compose(v, vdp, &b[i], left, w);
    if (whole != 0U && cover[i] > 0) side_show(r, &b[i], i, b[i].w, 0, PICTURE_H, 2U);
    else for (k = 0; k < BAR_BANDS; ++k) side_show(r, &b[i], i, b[i].w, k_band[k][0], k_band[k][1] + (k == BAR_BANDS - 1 ? foot : 0), 2U);
  }
  bar_moved(r, v);
}

/* The view shows what is left of a plane's own first column: the game's table comes around there. */
static uint32_t first_seen(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const Street *s, int32_t left) {
  uint32_t plane;
  int32_t hs, vs;
  for (plane = 0U; plane < 2U; ++plane) if ((FAR_PLANES >> plane & 1U) != 0U && far_place(v, vdp, plane, &hs, &vs) != 0U && before_first(s, cell_of(-left - hs)) != 0U) return 1U;
  return 0U;
}

static void draw_street(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, Street *s, int32_t m) {
  int32_t left, right, short_by, cover[2];
  serve(r, v, vdp, s, REACH);
  far_remember(v, vdp, s);
  left = placement(m, s->cam, s->from, s->to, 2 * SIDE_MAX);
  short_by = PICTURE_W + 2 * m - (s->to - s->from);
  if (short_by <= 0 || short_by > 2 * EDGE_MAX) short_by = 0;
  if ((FAR_LENT(v) == 0U && short_by == 0 && first_seen(v, vdp, s, left) == 0U && left <= KEEP_LEFT && 2 * m - left <= REACH) || far_show(r, v, vdp, s, left, m) == 0U) {
    left = placement(m, s->cam, s->from, s->to, REACH);
    serve_planes(r, v);
    short_by = 0;
  }
  right = 2 * m - left;
  cover[0] = short_by != 0 ? 0 : clamp0(s->from - (s->cam - left), left); cover[1] = short_by != 0 ? 0 : clamp0(s->cam + PICTURE_W + right - s->to, right);
  (void)r->view_left((uint32_t)left, (uint32_t)m);
  draw_sides(r, v, vdp, s, m, left, cover, brightness(v, vdp));
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  int32_t m;
  Street s;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->vdp == NULL || (v = f->frame) == NULL) return;
  if (v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count < (uint32_t)PICTURE_H) return;
  r = f->render;
  g_layers = 0U; g_layer_px = 0U;
  m = (v->width == (uint32_t)PICTURE_W && v->side <= SIDE_MAX) || (v->width == 256U && v->side <= SIDE_256) ? (int32_t)v->side : 0;   /* the margin this very frame is produced with; 0 at the original aspect */
  if (st.menu != 0U) draw_menu(h, r);
  else if (frame_title(v) != 0U && brightness(v, f->vdp) > 128U) draw_pick(r);   /* the title is there */
  if (m == 0) return;
  if (v->width == (uint32_t)PICTURE_W && frame_street(v, &s) != 0U) {
    char scene[16];
    (void)r->scene(scene, append(scene, append(scene, 0U, sizeof scene, "stage-"), sizeof scene, k_stage_name[s.stage]));
    draw_street(r, v, f->vdp, &s, m);
  } else if (v->width == (uint32_t)PICTURE_W && frame_open(v) != 0U) {   /* a picture whose planes go on beside it */
    (void)r->scene("title", 5U);
    (void)r->scenery_generic_rows(0U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
    (void)r->scenery_generic_rows(1U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
  } else {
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
                                    &st.magic,
                                    &st.rumble, &st.stage, &st.go, &st.pick, &st.start, &st.in_play};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}
static const uint32_t k_state_max[STATE_WORDS] = {HUD_CLASSIC, 1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, 1U, 1U, 1U, LIVES_MAX + 1U, LIVES_MAX + 1U, 1U,
                                                  1U,
                                                  1U, STAGES - 1U, GO_FRAMES, 1U, STAGES, 1U};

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
