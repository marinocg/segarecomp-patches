/* Comix Zone (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), typed ROM edits (edits/comix-zone.edits) and the guest routines they call (src/page.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the comic page itself: the guest routines keep eight columns of it on each side of the picture in the game's own plane; the view stays inside the page;
 * (2) the inventory and the energy at the right end of the view;
 * (3) drawn PRINTER'S DOTS (this package's own procedural art) past the edge of a page, where the game's tile cache is full, and beside the title, the story and the cards. They follow the brightness of the game's palette;
 * (4) a pause menu over the game's own pause, and a page choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0x0042 / 0x0044 the columns kept at the left and at the right of the picture, 0x004C the columns still to draw, 0x0094 / 0x0095 what the item routine is asked for (all of them belong to this package's guest routines), 0x8066 the colours of a
 * picture, 0x82EA the size of the page in cells, 0xBF04 the energy (0x4FF full), 0xBF06 the tries left, 0xBF1C the status bar is there, 0xBF1E / 0xBF24 the page and the panel, 0xBFCF / 0xBFD0 the panel and the page a game starts
 * with, 0xBFD6 the pause flag, 0xBFD7 how a page is left, 0xC008 / 0xC00A the camera. With the default options the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define ROOM 0x0042U
#define ROUND 0x004CU          /* columns still to draw since the panel changed */
#define ITEMS_KEEP 0x0094U
#define ITEMS_GIVE 0x0095U
#define COLOURS 0x8066U        /* the title's picture: the only one with these two long words of colours */
#define TITLE_1 0x022A028EUL
#define TITLE_2 0x0CA60EEAUL   /* at COLOURS + 12 */
#define PAGE_SIZE 0x82EAU
#define PAGE_CELLS 0x00680078UL
#define ENERGY 0xBF04U
#define LIVES 0xBF06U
#define BAR 0xBF1CU
#define PAGE 0xBF1EU
#define PANEL 0xBF24U
#define START_PANEL 0xBFCFU
#define START_PAGE 0xBFD0U
#define PAUSE_FLAG 0xBFD6U     /* 0xFF; 1 while a life is being lost */
#define LEAVE 0xBFD7U          /* 0: the page is in play; 1: a try was lost, the page begins again */
#define CAMERA 0xC008U
#define PAGE_W 832

#define ENERGY_FULL 0x4FFU
#define LIVES_MAX 9U
#define KEPT_MAX 1U
#define HURT_LIGHT 3U
#define EXTRA_MS 60U
#define FRESH_FRAMES 100U
#define PICK_UP 208            /* the title's chooser stands at the top: the game's own choices are at the foot */

#define MENU_TITLE "COMIX ZONE"
#define MOD_ID "comix-zone-widescreen"
#define STAGE_WORD " PAGE"
#define SPECIAL_WORD "ENDLESS ITEMS"
#define REFILL_WORD "REFILL ENERGY AND ITEMS"
#define PICK_HINT "C  CHOOSE A PAGE"
#define MENU_W 224
#define STAGES 6U
static const char *const k_stage_name[STAGES] = {"1 MUTANTS", "2 SEWERS", "3 TIBET", "4 TEMPLE", "5 DEAD SHIPS", "6 MORTUS"};

/* The panel: caption yellow over ink. */
#define BRIGHT 0xFFE838FFU
#define WHITE 0xFFFFFFFFU
#define DIM 0xC8B8D8FFU
#define SHADE 0x080008FFU
#define RULE 0x6C3C80FFU
#define CURSOR 0xF0382870U
#define PANEL_TOP 0x3C1450U
#define PANEL_END 0x14082CU
#define PANEL_LINE 0xFFFFFFFFU
#define PANEL_INNER 0xF0D020FFU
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
static uint32_t word_at(const SegaModHost *h, uint32_t at) { uint32_t v = 0U; return rd(h, at, 2U, &v) == 0 ? v : 0U; }
static uint32_t long_at(const SegaModHost *h, uint32_t at) { uint32_t v = 0U; return rd(h, at, 4U, &v) == 0 ? v : 0U; }
static uint32_t title_shown(const SegaModHost *h) { return byte_at(h, BAR) == 0U && long_at(h, COLOURS) == TITLE_1 && long_at(h, COLOURS + 12U) == TITLE_2 ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return byte_at(h, PAUSE_FLAG) == 0xFFU ? 1U : 0U; }
static uint32_t stage_in_play(const SegaModHost *h) { return byte_at(h, BAR) != 0U && byte_at(h, LEAVE) == 0U && long_at(h, PAGE_SIZE) == PAGE_CELLS && word_at(h, PAGE) < STAGES ? 1U : 0U; }
static uint32_t stage_now(const SegaModHost *h) { const uint32_t p = word_at(h, PAGE); return p < STAGES ? p : 0U; }
static uint32_t lives_get(const SegaModHost *h, uint32_t *v) { *v = byte_at(h, LIVES); return *v <= LIVES_MAX ? 1U : 0U; }
static int lives_set(const SegaModHost *h, uint32_t v) { return wr(h, LIVES, 1U, v); }
static uint32_t energy_get(const SegaModHost *h, uint32_t *v) { *v = word_at(h, ENERGY); if (*v >= 0x8000U) *v = 0U; return *v <= ENERGY_FULL ? 1U : 0U; }
static int energy_set(const SegaModHost *h, uint32_t v) { return wr(h, ENERGY, 2U, v); }

/* REFILL also asks the guest routine for items: one for every empty box. ENDLESS ITEMS is told to it by stage_upkeep. */
static void special_keep(const SegaModHost *h, uint32_t fill_up) { if (fill_up != 0U && byte_at(h, ITEMS_GIVE) == 0U) (void)wr(h, ITEMS_GIVE, 1U, 3U); }

/* The leap into the next panel: a bump. */
static uint32_t g_panel = 0xFFFFFFFFU;
static void extra_forget(void) { g_panel = 0xFFFFFFFFU; }
static uint32_t extra_event(const SegaModHost *h) {
  const uint32_t panel = word_at(h, PAGE) << 16U | word_at(h, PANEL), before = g_panel;
  g_panel = panel;
  return before != 0xFFFFFFFFU && panel != before ? 16000U << 16U | 26000U : 0U;
}

/* GO TO: the page is left as if a try were lost, which begins the page that PAGE names; that try is given back first. */
static void stage_go(const SegaModHost *h, uint32_t s) { const uint32_t n = byte_at(h, LIVES); if (wr(h, LIVES, 1U, n < LIVES_MAX ? n + 1U : LIVES_MAX) == 0 && wr(h, PAGE, 2U, s) == 0) (void)wr(h, LEAVE, 1U, 1U); }
/* A new game reads its first page and panel after the story. 1 when it is set up. */
static uint32_t stage_start(const SegaModHost *h, uint32_t s) { return wr(h, START_PAGE, 1U, s) == 0 && wr(h, START_PANEL, 1U, 0U) == 0 ? 1U : 0U; }
static void stage_upkeep(const SegaModHost *h) {
  if (st.in_play != 0U && byte_at(h, START_PAGE) != 0U && byte_at(h, START_PAGE) == word_at(h, PAGE)) (void)wr(h, START_PAGE, 1U, 0U);   /* taken: a game started later begins where the game itself does */
  if (byte_at(h, ITEMS_KEEP) != st.special) (void)wr(h, ITEMS_KEEP, 1U, st.special);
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

/* ------------------------------------------------------------------------------------------------------------ the printer's dots */
/* A field of printer's dots as in a comic, procedural: `u` columns away from the picture, line `y`. A white gutter and an ink line stand next to the picture; the dots grow towards the outside and the foot. */
static uint32_t wall_rgba(int32_t u, int32_t y) {
  int32_t a, b, size, d, r, g, bl;
  if (u < 1) return 0x000000FFU;
  if (u < 4) return 0xF0F0F0FFU;
  if (u < 6) return 0x080008FFU;
  a = ((u + y) % 12 + 12) % 12 - 6; b = ((u - y) % 12 + 252) % 12 - 6;   /* a grid at 45 degrees */
  size = 6 + u * 22 / COVER_MAX + y * 20 / PICTURE_H;
  d = a * a + b * b;
  r = 250 - y * 70 / PICTURE_H; g = 196 - y * 150 / PICTURE_H; b = 32 + y * 60 / PICTURE_H; bl = b;
  if (d < size) { r = 196 - y * 110 / PICTURE_H; g = 40 - y * 20 / PICTURE_H; bl = 60 + y * 50 / PICTURE_H; }
  else if (d < size + 5) { r = (r + 196) / 2; g = (g + 40) / 2; bl = (bl + 70) / 2; }
  if (u < 12) { r = r * (u + 8) / 20; g = g * (u + 8) / 20; bl = bl * (u + 8) / 20; }   /* the shadow of the page */
  return ((uint32_t)r << 24) | ((uint32_t)g << 16) | ((uint32_t)bl << 8) | 0xFFU;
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
/* ------------------------------------------------------------------------------------------------------------ the page */
static const uint8_t k_all_rows[PICTURE_H / 8] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                  0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};

/* How many of the 2 x margin extra columns lie left of the picture: centred, moved so that the view stays inside the page. A page narrower than the view stands in its middle. */
static int32_t placement(int32_t margin, int32_t room_left, int32_t room_right) {
  if (room_left + room_right <= 2 * margin) return room_left + (2 * margin - room_left - room_right) / 2;
  if (room_left < margin) return room_left;
  return room_right < margin ? 2 * margin - room_right : margin;
}

/* ------------------------------------------------------------------------------------------------------------ the inventory and the energy */
/* They are the first sprites of the game's table: the bar, the pointer and the items, the three boxes and, last, the shadow at their right. For the wide view they are left out of the picture and drawn again at the end of the view. */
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

#define HUD_MAX 30U
static void draw_hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, int32_t dr) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint8_t list[HUD_MAX];
  uint32_t i, n = 0U, idx = 0U, end = 0U;
  if (dr == 0) return;
  for (i = 0U; i < 128U; ++i) g_set.authored_cram[i] = v->lines[0].cram[i];
  g_set.budget_mode = GENESIS_VSPRITE_BUDGET_EXTENDED; g_set.space = GENESIS_VSPRITE_SPACE_PRESENTATION; g_set.count = 0U;
  while (n < HUD_MAX) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const int32_t x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128, y = (int32_t)(rd16(e) & 0x3FFU) - 128;
    if ((rd16(e + 4) & 0x8000U) == 0U || x < 216 || y >= 64) break;
    list[n++] = (uint8_t)idx;
    if (x == 305 && (e[2] & 15U) == 2U) { end = n; break; }   /* the shadow: nothing of the bar comes after it */
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= 80U) break;
  }
  if (end == 0U) return;
  for (i = 0U; i < end; ++i) {
    const uint8_t *e = v->vram + ((sat + list[i] * 8U) & 0xFFF8U);
    hud_piece(v, ((e[2] >> 2) & 3U) + 1U, (e[2] & 3U) + 1U, rd16(e + 4), (int32_t)(rd16(e + 6) & 0x1FFU) - 128 + dr, (int32_t)(rd16(e) & 0x3FFU) - 128);
  }
  if (g_set.count != end || r->virtual_sprites(&g_set) != 0) return;
  (void)r->suppress_sprites(list, end);
  (void)r->view_bound(SEGA_GEN_COMPONENT_SPRITES);
}

static uint32_t rd32(const uint8_t *p) { return rd16(p) << 16U | rd16(p + 2); }
static uint32_t frame_title(const SegaGenesisFrameView *v) { return v->work_ram[BAR] == 0U && rd32(v->work_ram + COLOURS) == TITLE_1 && rd32(v->work_ram + COLOURS + 12U) == TITLE_2 ? 1U : 0U; }

/* How much of each side the walls cover: at once where there is nothing yet, and they give way slowly, so that nothing springs. Presentation only. */
static int32_t g_cover[2];
static uint32_t g_new = 1U;   /* a page that begins: its walls stand until it is there */
static int32_t ease(uint32_t side, int32_t to) { g_cover[side] = to < g_cover[side] - 2 ? g_cover[side] - 2 : to; return g_cover[side]; }
/* Where the page stands. The game waves a band of lines (water, a page that trembles): what two of three lines agree on is the page. */
static uint32_t page_scroll(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t *hs) {
  static const uint32_t at[3] = {112U, 4U, 220U};
  int32_t x[3] = {0, 0, 0};
  uint32_t i;
  for (i = 0U; i < 3U; ++i) if (vdp->read_hscroll(v->vram, v->lines[at[i]].registers, 1U, at[i], &x[i]) != 0) return 0U;
  *hs = x[0] != x[1] && x[1] == x[2] ? x[1] : x[0];
  return 1U;
}
static void draw_page(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const uint32_t page = rd16(v->work_ram + PAGE), lit = brightness(v, vdp);
  int32_t cam = (int32_t)rd16(v->work_ram + CAMERA), hs = 0, room_l, room_r, from, to, left, right, cover_l, cover_r;
  if (cam >= 0x8000) cam -= 0x10000;
  if (page_scroll(v, vdp, &hs) != 0U) { const int32_t d = wrap(-hs - cam, 512); if (d > -32 && d < 32) cam += d; }   /* where this very picture was taken */
  room_l = (int32_t)rd16(v->work_ram + ROOM) * 8; room_r = (int32_t)rd16(v->work_ram + ROOM + 2U) * 8;
  if (rd16(v->work_ram + ROUND) == 0U) g_new = 0U;
  from = cam < 0 ? cam : cam - room_l >= 8 ? cam - room_l : 0;   /* less than a column missing: the page's first one is there */
  to = cam + PICTURE_W + room_r < PAGE_W ? cam + PICTURE_W + room_r : PAGE_W;
  if (to < cam + PICTURE_W) to = cam + PICTURE_W;
  /* the view is placed on the page as if all of it were there: only the walls move when there is less room */
  left = placement(m, cam > 0 ? cam : 0, PAGE_W - cam - PICTURE_W > 0 ? PAGE_W - cam - PICTURE_W : 0);
  right = 2 * m - left;
  cover_l = clamp0(ease(0U, g_new != 0U ? left : clamp0(left - (cam - from), left)), left);
  cover_r = clamp0(ease(1U, g_new != 0U ? right : clamp0(right - (to - cam - PICTURE_W), right)), right);
  { char scene[7] = "page-0"; scene[5] = (char)('1' + page); (void)r->scene(scene, 6U); }
  (void)r->scenery_generic_rows(0U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
  (void)r->scenery_generic_rows(1U, k_all_rows, PICTURE_H, PICTURE_H / 8U);
  (void)r->view_left((uint32_t)left, (uint32_t)m);
  draw_wall(r, 0U, cover_l, lit);
  draw_wall(r, 1U, cover_r, lit);
  draw_hud(r, v, st.hud == HUD_WIDE ? right - cover_r : 0);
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
  if (st.menu != 0U) draw_menu(h, r, rd16(v->work_ram + PAGE) < STAGES ? rd16(v->work_ram + PAGE) : 0U);
  else if (frame_title(v) != 0U && brightness(v, f->vdp) > 128U) draw_pick(r);   /* the title is there */
  if (m == 0) return;
  if (v->work_ram[BAR] != 0U && rd32(v->work_ram + PAGE_SIZE) == PAGE_CELLS && rd16(v->work_ram + PAGE) < STAGES) draw_page(r, v, f->vdp, m);
  else {
    const uint32_t lit = brightness(v, f->vdp);
    g_new = 1U;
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
