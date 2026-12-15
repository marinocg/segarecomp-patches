/* The Lion King (Genesis, USA/Europe/Japan): widescreen for ONE exact image, ONE native ABI 2 exact-frame provider (strict C11), together with the injected hooks of
 * src/widescreen.asm and the typed edits of edits/lion-king.edits.
 *
 * The picture stays the game's native 320 pixels. The injected dispatcher keeps an extended window of 63 cell columns of plane A valid around the picture (the game's own
 * window is its 42 columns), and the sprite builder's widened object window and piece filter draw the objects beside the picture. Plane B (the backdrop) is a 512-pixel
 * loop the game fills whole, so its columns beside the picture are already the backdrop's own. This provider:
 * (1) declares the current level while one is in play, (2) marks every produced row of both planes as answered by the VDP's own name-table words beside the picture,
 * (3) keeps the view inside the level: the view's world window is the picture's window widened by the margin on each side and clamped to the level's horizontal extent,
 * and the picture is placed inside it (product ADR 0315), so the view never shows a column beyond the level's ends,
 * (4) draws the game's own HUD at the corners of the WHOLE screen: the injected piece hook moves the HUD's sprite pieces below the visible lines, and this provider finds
 * them in the frame's sprite table, decodes the same tiles with the frame's own palette and draws them as RGBA layers anchored to the presentation's corners,
 * (5) opens a pause menu over the game's own pause (the game's pause still runs: the menu is shown while its pause flag is set and closes by sending the game its own
 * Start press). Options: HUD layout (WIDE, CLASSIC, OFF), rumble, infinite lives, invincibility (the health is held at its maximum), refill health,
 * (5b) rumbles the player's gamepad (output.rumble, ABI minor 7) when RUMBLE is on: a hit, a lost life, a health or life pickup, the herd of the Stampede and the
 * start of a level from LEVEL SELECT; the viewer's own Rumble setting can switch every rumble off, and
 * (6) adds LEVEL SELECT to the title menu (below START and OPTIONS): the game's own sun cursor reaches it, Left / Right choose a level, and A, B, C or Start starts a new
 * game at that level through the game's own level-select byte (the one its options-screen cheat menu sets).
 *
 * Work-RAM facts of this one image: the word at 0xFFCD36 points at the camera object (its handler long at +4 is 0x0008B7EE while it runs; its x at +8, the picture's
 * left world column); the word at 0xFFCCCE is the level (1..10, 11..14 the bonus games); 0xFFCCFE is non-zero in a horizontally looping level; 0xFFCD1E is the level
 * map's row stride in bytes (the level is 8 x stride pixels wide); the byte at 0xFF000C is 0xFF while the game's pause loop runs (it pauses the sound driver); the word
 * at 0xFFCCEE is the lives (the HUD shows one less), 0xFFCCF6 the health and 0xFFCCF8 its maximum. Title menu: the word at 0xFFFE12 is the sun cursor's y (0x80
 * START, 0x90 OPTIONS), 0xFFFE16 is non-zero while the cursor moves, 0xFFFE9C counts down to the attract demo, and the byte at 0xFFF289 is the level a new game
 * starts at, minus one (the title sets it to 0; the options screen's cheat menu changes it).
 * Guest writes happen only for the options the player chooses: menu options in a level, the level select on the title. With the defaults the provider writes no
 * guest memory. The painted side art is the package's data asset assets/art.lkart (SegaGenesisFeatures::asset): requested when a painted screen first appears in a widescreen view, and decoded per screen into one bounded pool (presentation state, never saved). */
#include <segarecomp_mod_genesis.h>
#include "src/art.h"

#define PAUSE_FLAG 0x000CU
#define CAM_OBJ 0xCD36U
#define LEVEL 0xCCCEU
#define LOOP 0xCCFEU
#define STRIDE 0xCD1EU
#define LIVES 0xCCEEU
#define HEALTH 0xCCF6U
#define HEALTH_MAX 0xCCF8U
#define T_CURSOR 0xFE12U
#define T_ANIM 0xFE16U
#define T_COUNT 0xFE9CU
#define T_LEVEL 0xF289U
#define CAM_HANDLER 0x0008B7EEUL
#define STAMPEDE_HANDLER 0x001B51B6UL   /* the Stampede has no camera object: while its canyon run is in play the word at 0xFFCD36 points at an object with this handler */
#define T_COUNT_FULL 0x258U   /* the title's own countdown reload */
#define T_START 0x80U
#define T_OPTIONS 0x90U
#define T_LSEL 0xA0U
#define PICTURE_W 320
#define PICTURE_H 224
#define FRAME_ROWS 224U
#define LEVELS 10U
#define SCENES 10U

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
#define HUD_OFF 2U
#define MENU_ITEMS 6U
#define PENDING_FRAMES 8U   /* a Start press opens the menu only if the game's pause flag is set within this many frames */
#define RESUME_FRAMES 12U   /* after the menu sends Start, a pause flag still set this many frames later reopens the menu */

static const char *const scene_name[SCENES] = {"stage-01", "stage-02", "stage-03", "stage-04", "stage-05", "stage-06", "stage-07", "stage-08", "stage-09", "stage-10"};
static const char *const k_level_name[LEVELS] = {"PRIDE ROCK", "JUST CAN'T WAIT", "ELEPHANT GRAVEYARD", "STAMPEDE", "EXILE FROM CANYON", "WILLOW CASCADE", "SIMBA'S DESTINY",
                                                  "BE PREPARED", "SIMBA'S RETURN", "RETURN TO PRIDE ROCK"};
/* Levels presented wide (1 = presented). The others keep the original picture (the HUD, the menu and the level select still work there). */
static const uint8_t k_wide[LEVELS + 1U] = {0U, 1U, 1U, 1U, 0U, 1U, 1U, 1U, 1U, 1U, 1U};   /* level 4 (the stampede) is a pseudo-3D H32 picture: never wide */

static uint32_t scene_idx;  /* 0 = nothing declared this frame, else the level (1..10) */
static uint32_t level_idx;  /* 0 = no level in play, else the level (1..14, the bonus games included): the menu works in every one */
static int32_t cam_x;       /* the camera x (the picture's left world column) at the latest frame end */
static int32_t level_w;     /* the level width in pixels at the latest frame end */
static uint32_t last_cam = 0xFFFFFFFFUL;   /* the camera word of the previous frame end (a moving or settled camera of a live object) */

/* The mod state (saved with save states, rewind and replay; reset with the game). */
typedef struct LionKingModState {
  uint32_t hud;          /* HUD_WIDE, HUD_CLASSIC, HUD_OFF */
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;       /* 0..MENU_ITEMS-1 */
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in a level waits for the game's pause flag */
  uint32_t fire;         /* 1: refill the health at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
  uint32_t lives;        /* 0/1: infinite lives */
  uint32_t invincible;   /* 0/1: the health is held at its maximum */
  uint32_t lives_hold;   /* the lives kept + 1, 0 = none yet */
  uint32_t lsel;         /* the level select's level, 0..LEVELS-1 */
  uint32_t title;        /* 1 while the game's title menu runs */
  uint32_t title_count;  /* the title countdown at the latest frame end */
  uint32_t title_op;     /* title writes for the next post-input: bit 0 cursor to LEVEL SELECT, bit 1 cursor to START + the chosen level, bit 2 reload the countdown */
  uint32_t in_level;     /* the latched level (1..14) while one is in play or paused, 0 otherwise */
  uint32_t rumble;       /* 0/1: rumble the gamepad (on by default) */
} LionKingModState;
#define STATE_WORDS 18U
static LionKingModState st;

static void state_reset(void) {
  uint8_t *p = (uint8_t *)&st;
  uint32_t i;
  for (i = 0U; i < (uint32_t)sizeof st; ++i) p[i] = 0U;
  st.hud = HUD_WIDE;
  st.rumble = 1U;
}

static int rd(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static int wr(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static uint32_t paused(const SegaModHost *h) { uint32_t v = 0U; return rd(h, PAUSE_FLAG, 1U, &v) == 0 && v == 0xFFU ? 1U : 0U; }

/* A level is in play while the camera object is alive (its handler is the camera's) and the level is 1..14; it is presented wide when it is one of the levels
 * presented, not looping, and its map is at least as wide as the picture. A paused level keeps its latch. */
static uint32_t classify(const SegaModHost *h) {
  uint32_t obj = 0U, handler = 0U, level = 0U, x = 0U, loop = 0U, stride = 0U;
  const uint32_t p = paused(h);
  level_idx = 0U;
  if (rd(h, CAM_OBJ, 2U, &obj) || rd(h, LEVEL, 2U, &level) || rd(h, LOOP, 2U, &loop) || rd(h, STRIDE, 2U, &stride)) { st.in_level = 0U; return 0U; }
  if (obj < 0x8000U || obj > 0xBF70U || rd(h, obj + 4U, 4U, &handler) || rd(h, obj + 8U, 2U, &x) || handler != CAM_HANDLER || level < 1U || level > 14U) {
    last_cam = 0xFFFFFFFFUL;
    /* the Stampede (guest state only): level 4 and the object 0xFFCD36 points at runs the Stampede's handler; its title card, the life-lost screen and the title do not */
    if (level == 4U && obj >= 0x8000U && obj <= 0xBF70U && handler == STAMPEDE_HANDLER) { st.in_level = 4U; level_idx = 4U; return 0U; }
    st.in_level = 0U; return 0U;
  }
  (void)p;
  st.in_level = level;
  level_idx = level;
  cam_x = (int32_t)(int16_t)x;
  last_cam = x;
  level_w = (int32_t)stride * 8;
  if (level > LEVELS || k_wide[level] == 0U || loop != 0U || level_w < PICTURE_W) return 0U;
  return level;
}

/* The game's title menu runs: the cursor rests on one of its rows (or ours), and the title's countdown moved since the latest frame end (the options screen uses the
 * same cursor word but no countdown). */
static uint32_t title_menu(const SegaModHost *h) {
  uint32_t cur = 0U, anim = 1U, count = 0U;
  if (level_idx != 0U || rd(h, T_CURSOR, 2U, &cur) || rd(h, T_ANIM, 2U, &anim) || rd(h, T_COUNT, 2U, &count)) return 0U;
  { const uint32_t moved = count != st.title_count ? 1U : 0U; st.title_count = count;
    return (cur == T_START || cur == T_OPTIONS || cur == T_LSEL) && anim == 0U && count != 0U && count <= T_COUNT_FULL && moved != 0U ? 1U : 0U; }
}

/* The world x of the picture's left column: the camera word, corrected by the frame's own horizontal scroll of plane A (the picture the frame shows) when that differs by at
 * most 32 pixels (the camera word is read at the frame end; the picture can be a few pixels behind it while the camera moves). */
static int32_t picture_left(const SegaGenesisFeatures *f) {
  const SegaGenesisFrameView *v = f->frame;
  int32_t hs = 0, d;
  if (v == NULL || f->vdp == NULL || f->vdp->read_hscroll == NULL || v->vram == NULL || v->lines == NULL || v->line_count <= 100U) return cam_x;
  if (f->vdp->read_hscroll(v->vram, v->lines[100].registers, 0U, 100U, &hs) != 0) return cam_x;
  d = ((-hs - cam_x) % 512 + 512 + 256) % 512 - 256;
  return d >= -32 && d <= 32 ? cam_x + d : cam_x;
}

/* The placement, a pure function of the frame (replay, rewind and load see the same value for the same state): the view's left world x is the centred one clamped
 * to [0, width - view]. */
static uint32_t placement_left(int32_t margin, int32_t pic_left) {
  const int32_t view_w = PICTURE_W + 2 * margin;
  int32_t view_left = pic_left - margin, left;
  if (level_w <= view_w) return (uint32_t)margin;   /* a level narrower than the view: centred */
  if (view_left > level_w - view_w) view_left = level_w - view_w;
  if (view_left < 0) view_left = 0;
  left = pic_left - view_left;
  if (left < 0) left = 0;
  if (left > 2 * margin) left = 2 * margin;
  return (uint32_t)left;
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). The latest request of a callback wins; each one
 * lasts at most a few frames longer than it is renewed, so a paused game, a closed menu or a switched-off option stops it at once (a zero request is sent). */
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_level_cue;      /* 1: a level was started from LEVEL SELECT */
static uint32_t g_prev_hp = 0xFFFFFFFFUL, g_prev_lives = 0xFFFFFFFFUL, g_prev_level;
static uint32_t g_quake;          /* frames left of a running effect (the latest effect owns the motors) */
static uint32_t g_rumbling;       /* 1 while a non-zero request may still be running */
static uint32_t g_silent;         /* 1 while rumble is off, the menu is open or the game is paused (the Stampede's herd is silent too) */
static uint32_t g_death_hold;     /* frames after a death in which the lives' own decrement is the same death */

static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}

/* The game's events, read at the frame end from the words the package already reads: the health (a hit lowers it, a pickup raises it by one), the lives (a lost life,
 * a 1-up) and the level. The Stampede's herd is rendered from its frame (provider_render). */
static void rumble_events(const SegaModHost *h, uint32_t p) {
  uint32_t hp = 0U, full = 0U, lives = 0U, level = 0U;
  const uint32_t ok = rd(h, HEALTH, 2U, &hp) == 0 && rd(h, HEALTH_MAX, 2U, &full) == 0 && rd(h, LIVES, 2U, &lives) == 0 && rd(h, LEVEL, 2U, &level) == 0 && full != 0U && full <= 16U && hp <= full && lives <= 99U ? 1U : 0U;
  g_silent = st.rumble == 0U || st.menu != 0U || p != 0U ? 1U : 0U;
  if (g_silent != 0U) {   /* off, the menu or the game's pause: silence, and the events seen meanwhile are not replayed */
    if (g_rumbling != 0U) rumble(h, 0U, 0U, 0U);
    g_quake = 0U; g_level_cue = 0U;
    if (g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }   /* the switch's buzz, inside the menu */
    g_rumble_cue = 0U;
    if (ok != 0U) { g_prev_hp = hp; g_prev_lives = lives; g_prev_level = level; }
    return;
  }
  g_rumble_cue = 0U;
  if (g_level_cue != 0U) { g_level_cue = 0U; rumble(h, 36000U, 18000U, 260U); g_quake = 14U; }
  if (ok != 0U && level == g_prev_level && level >= 1U && level <= 14U && g_prev_hp != 0xFFFFFFFFUL) {
    const uint32_t died = (hp == 0U && g_prev_hp != 0U) || (lives + 1U == g_prev_lives && g_death_hold == 0U) ? 1U : 0U;   /* the health empties first; the lives drop later */
    if (died != 0U) { rumble(h, 65535U, 32000U, 700U); g_quake = 40U; g_death_hold = 300U; }                            /* a lost life: the longest, strongest */
    else if (hp < g_prev_hp) { rumble(h, 42000U, 60000U, 220U); g_quake = 12U; }                                         /* a hit */
    else if (lives == g_prev_lives + 1U && st.lives == 0U) { rumble(h, 12000U, 40000U, 160U); g_quake = 10U; }           /* a 1-up (not INFINITE LIVES' own write-back) */
    else if (hp == g_prev_hp + 1U && st.invincible == 0U && st.refilled == 0U) { rumble(h, 0U, 26000U, 70U); g_quake = 4U; }   /* a health pickup */
  }
  if (ok != 0U) { g_prev_hp = hp; g_prev_lives = lives; g_prev_level = level; }
  else { g_prev_hp = 0xFFFFFFFFUL; g_prev_lives = 0xFFFFFFFFUL; }
  if (g_quake != 0U) --g_quake;
  if (g_death_hold != 0U) --g_death_hold;
}

/* A reset or a loaded state: the remembered words belong to another moment (nothing is replayed from them). */
static void rumble_forget(void) { g_prev_hp = 0xFFFFFFFFUL; g_prev_lives = 0xFFFFFFFFUL; g_prev_level = 0U; g_quake = 0U; g_death_hold = 0U; g_rumble_cue = 0U; g_level_cue = 0U; }

/* The Stampede (from its frame, in render): the herd's rumble, with a stronger beat each time the canyon image loops (every third image, 15 frames). */
static void rumble_stampede(const SegaModHost *h, uint32_t phase, uint32_t phase_changed) {
  if (g_silent != 0U || st.rumble == 0U || st.menu != 0U || g_quake != 0U) return;
  if (phase_changed != 0U && phase == 0U) rumble(h, 30000U, 9000U, 120U);
  else rumble(h, 9000U, 2500U, 80U);
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

static uint32_t menu_input(uint32_t pad, uint32_t edge) {
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) != 0U) {
    const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U;
    if (st.cursor == 0U) { if (confirm != 0U) return menu_resume(pad); }
    else if (st.cursor == 1U) st.hud = (edge & BTN_LEFT) != 0U ? (st.hud + 2U) % 3U : (st.hud + 1U) % 3U;
    else if (st.cursor == 2U) { st.rumble ^= 1U; if (st.rumble != 0U) g_rumble_cue = 1U; }   /* switched on: a short buzz confirms it */
    else if (st.cursor == 3U) { st.lives ^= 1U; st.lives_hold = 0U; }
    else if (st.cursor == 4U) st.invincible ^= 1U;
    else if (confirm != 0U) st.fire = 1U;
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The title menu: the game knows two rows (START, OPTIONS); LEVEL SELECT is the third. Down on OPTIONS and Up on START move the game's own cursor (the sun) there;
 * on it, Up is the game's own move (to OPTIONS), Down returns to START, Left / Right choose the level, and a select button (A, B, C, Start) starts the game with the
 * chosen level (the cursor is put back on START first, so the game's own Start begins a new game). */
static uint32_t title_input(const SegaModHost *h, uint32_t pad, uint32_t edge, uint32_t out) {
  uint32_t cur = 0U;
  if (rd(h, T_CURSOR, 2U, &cur) != 0) return out;
  if ((cur == T_OPTIONS && (edge & BTN_DOWN) != 0U) || (cur == T_START && (edge & BTN_UP) != 0U)) { st.title_op |= 1U | 4U; st.suppress |= pad & (BTN_UP | BTN_DOWN); return out & ~(BTN_UP | BTN_DOWN); }
  if (cur != T_LSEL) return out;
  if ((edge & BTN_DOWN) != 0U) { st.title_op |= 8U | 4U; st.suppress |= pad & BTN_DOWN; out &= ~BTN_DOWN; }
  if ((edge & (BTN_LEFT | BTN_RIGHT)) != 0U) { st.lsel = (edge & BTN_LEFT) != 0U ? (st.lsel + LEVELS - 1U) % LEVELS : (st.lsel + 1U) % LEVELS; st.title_op |= 4U; }
  if ((edge & (BTN_A | BTN_B | BTN_C | BTN_START)) != 0U) st.title_op |= 2U;
  return out & ~(BTN_LEFT | BTN_RIGHT);
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  if (st.menu != 0U) { (void)h->input_set(1U, menu_input(pad, edge)); return; }
  out = pad;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if (st.title != 0U) out = title_input(h, pad, edge, out);
  if ((edge & BTN_START) != 0U && st.in_level != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

static void post_input(const SegaModHost *h) {
  uint32_t v = 0U;
  if (st.title_op != 0U) {   /* the title menu */
    if ((st.title_op & 2U) != 0U) { if (wr(h, T_LEVEL, 1U, st.lsel) == 0 && wr(h, T_CURSOR, 2U, T_START) == 0) g_level_cue = 1U; }
    else if ((st.title_op & 8U) != 0U) (void)wr(h, T_CURSOR, 2U, T_START);
    else if ((st.title_op & 1U) != 0U) (void)wr(h, T_CURSOR, 2U, T_LSEL);
    if ((st.title_op & 4U) != 0U) (void)wr(h, T_COUNT, 2U, T_COUNT_FULL);
    st.title_op = 0U;
  }
  if (st.title != 0U) st.lives_hold = 0U;   /* a new game starts: its own lives */
  /* infinite lives: the highest lives count seen in a level is kept; a loss (also during the death and restart that follow) is written back */
  if (st.lives != 0U && rd(h, LIVES, 2U, &v) == 0 && v <= 99U) {
    if (st.in_level != 0U && v + 1U > st.lives_hold) st.lives_hold = v + 1U;
    else if (st.lives_hold != 0U && v + 1U < st.lives_hold) (void)wr(h, LIVES, 2U, st.lives_hold - 1U);
  }
  /* invincible: a hit that lowers the health (and does not empty it) is written back to the maximum */
  if ((st.invincible != 0U || st.fire != 0U) && st.in_level != 0U) {
    uint32_t hp = 0U, full = 0U;
    if (rd(h, HEALTH_MAX, 2U, &full) == 0 && full != 0U && full <= 16U && rd(h, HEALTH, 2U, &hp) == 0 && hp != 0U && hp <= full) {
      if (hp == full || wr(h, HEALTH, 2U, full) == 0) { if (st.fire != 0U) st.refilled = 1U; }   /* never revives, never lowers */
    }
  }
  st.fire = 0U;
}

static void frame_end(const SegaModHost *h) {
  const uint32_t p = (scene_idx = classify(h), paused(h));
  st.title = title_menu(h);
  rumble_events(h, p);
  if (st.menu != 0U) { if (p == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (p != 0U && st.in_level != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (p == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ layers */
/* The host accepts four positioned layers per frame sharing 65536 pixels. They are numbered in declaration order: the HUD and the title row first, then
 * the pause menu, then the side art (which is left out when it does not fit). */
static uint32_t g_layers, g_layer_px;
static int32_t g_view_left, g_view_margin;   /* the placement of the frame being rendered (a declared level), else 0 */

static int layers_fit(uint32_t count, uint32_t pixels) { return g_layers + count <= 4U && g_layer_px + pixels <= 65536U ? 1 : 0; }

static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (layers_fit(1U, w * h) == 0) return 0U;
  if (r->overlay_layer_bitmap(g_layers + 1U, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(g_layers + 1U) != 0) return 0U;
  g_layer_px += w * h;
  return ++g_layers;
}

/* ------------------------------------------------------------------------------------------------------------ the HUD */
/* The HUD's pieces are found in the frame's own sprite table (palette line 0, patterns 0x680..0x6CF, y moved by hook_piece) and grouped by the screen quarter they
 * belong to. Each group is drawn into a fixed rectangle of the picture (all of its pieces fit) and that rectangle is a layer anchored to the same corner: of the
 * picture (CLASSIC) or of the whole presentation (WIDE); at 4:3 both are the original. */
typedef struct HudGroup { int16_t x, y; uint16_t w, h; uint8_t anchor; } HudGroup;
static const HudGroup k_groups[4] = {{0, 0, 128U, 64U, 0U}, {192, 0, 128U, 64U, 2U}, {0, 160, 128U, 64U, 6U}, {192, 160, 128U, 64U, 8U}};
#define HUD_PIX (128U * 64U)
static uint8_t g_hud[4][HUD_PIX * 4U];
typedef struct HudPiece { int16_t x, y; uint8_t w, h; uint16_t attr; } HudPiece;
#define MAX_PIECES 32U
static HudPiece g_pieces[MAX_PIECES];
static uint32_t g_piece_count;

static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }

static void find_pieces(const SegaGenesisFrameView *v) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7FU) << 9U;
  uint32_t idx = 0U, n;
  g_piece_count = 0U;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e;
    uint32_t y, link, attr, tile;
    if (sat + idx * 8U + 8U > 65536U) break;
    e = v->vram + sat + idx * 8U;
    y = rd16(e) & 0x3FFU; link = e[3] & 0x7FU; attr = rd16(e + 4); tile = attr & 0x7FFU;
    if (((attr >> 13) & 3U) == 0U && tile >= 0x680U && tile < 0x6D0U && y >= 0x180U && y < 0x180U + PICTURE_H && g_piece_count < MAX_PIECES) {
      HudPiece *pc = &g_pieces[g_piece_count++];
      pc->x = (int16_t)((int32_t)(rd16(e + 6) & 0x1FFU) - 128); pc->y = (int16_t)((int32_t)y - 0x180); pc->w = (uint8_t)(((e[2] >> 2) & 3U) + 1U); pc->h = (uint8_t)((e[2] & 3U) + 1U); pc->attr = (uint16_t)attr;
    }
    if (link == 0U || link >= 80U) break;
    idx = link;
  }
}

/* Draws piece `pc` into an RGBA buffer of `bw` x `bh` whose top-left is picture pixel (ox, oy), with the frame's palette of each line. The first piece drawn on a
 * pixel wins (sprite order). */
static void draw_piece(const HudPiece *pc, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint8_t *buf, int32_t bw, int32_t bh, int32_t ox, int32_t oy) {
  const uint32_t attr = pc->attr, pal = (attr >> 13) & 3U, hf = (attr >> 11) & 1U, vf = (attr >> 12) & 1U;
  int32_t cx, cy, px, py;
  for (cx = 0; cx < pc->w; ++cx)
    for (cy = 0; cy < pc->h; ++cy) {
      const uint32_t tile = ((attr & 0x7FFU) + (uint32_t)(cx * pc->h + cy)) & 0x7FFU;
      const int32_t dcx = hf != 0U ? pc->w - 1 - cx : cx, dcy = vf != 0U ? pc->h - 1 - cy : cy;
      for (py = 0; py < 8; ++py)
        for (px = 0; px < 8; ++px) {
          const int32_t sy = vf != 0U ? 7 - py : py, sx = hf != 0U ? 7 - px : px;
          const uint8_t b = v->vram[(tile * 32U + (uint32_t)sy * 4U + (uint32_t)sx / 2U) & 0xFFFFU];
          const uint32_t ci = (sx & 1) != 0 ? (b & 0x0FU) : (uint32_t)(b >> 4);
          const int32_t x = pc->x + dcx * 8 + px - ox, y = pc->y + dcy * 8 + py - oy, line = pc->y + dcy * 8 + py;
          uint8_t rgb[3], *d;
          uint32_t li;
          if (ci == 0U || x < 0 || y < 0 || x >= bw || y >= bh) continue;
          d = buf + ((size_t)y * (size_t)bw + (size_t)x) * 4U;
          if (d[3] != 0U) continue;
          li = line < 0 ? 0U : (uint32_t)line >= v->line_count ? v->line_count - 1U : (uint32_t)line;
          if (vdp->cram_rgb(v->lines[li].cram, pal * 16U + ci, rgb) != 0) continue;
          d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
        }
    }
}

static uint32_t group_of(const HudPiece *pc, int32_t fw) { return (pc->x + 4 >= fw / 2 ? 1U : 0U) + (pc->y + 4 >= 112 ? 2U : 0U); }

/* At most three groups are drawn at once while the pause menu is open (it needs the fourth layer): the bottom-right group is then not drawn (the game draws none). */
static void draw_hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t menu) {
  const uint32_t ref = st.hud == HUD_WIDE ? 1U : 0U;
  const int32_t fw = v->width == 256U ? 256 : PICTURE_W;   /* the Stampede is a 256-pixel (H32) picture: its right-hand HUD keeps its inset from that picture's edge */
  uint32_t g, i, k;
  for (g = 0U; g < 4U; ++g) {
    const HudGroup *gr = &k_groups[g];
    uint32_t any = 0U;
    int32_t dx, dy;
    const int32_t gx = (g & 1U) != 0U ? fw - (int32_t)gr->w : gr->x;   /* a right-hand rectangle ends at the picture's own right edge */
    if (g == 3U && menu != 0U) continue;
    for (k = 0U; k < (uint32_t)gr->w * gr->h * 4U; ++k) g_hud[g][k] = 0U;
    for (i = 0U; i < g_piece_count; ++i)
      if (group_of(&g_pieces[i], fw) == g) { draw_piece(&g_pieces[i], v, vdp, g_hud[g], gr->w, gr->h, gx, gr->y); any = 1U; }
    if (any == 0U) continue;
    dx = (gr->anchor % 3U) == 0U ? gx : gx + (int32_t)gr->w - fw;
    dy = (gr->anchor / 3U) == 0U ? gr->y : gr->y + (int32_t)gr->h - PICTURE_H;
    if (layer_open(r, gr->anchor, ref, dx, dy, gr->w, gr->h, 1U) == 0U) return;   /* above painted side art (z 0) */
    (void)r->overlay_bitmap(0, 0, gr->w, gr->h, g_hud[g], (uint32_t)gr->w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ text */
#define MENU_W 208
#define MENU_H 136   /* with the HUD layers: 3 x 8192 + 28288 <= 65536 layer pixels */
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

/* The title menu's own bold 7 x 7 font (this package's own drawing, one byte per row, bit 6 = the left column; pitch 8): the game's menu words are heavy white letters with a
 * dark outline and a one-pixel shadow, so the LEVEL SELECT row is drawn in the same weight (the thin 5 x 7 font above is the pause menu's). */

static const uint8_t k_bold[][7] = {
  {62, 99, 99, 127, 99, 99, 99}, {126, 99, 99, 126, 99, 99, 126}, {63, 96, 96, 96, 96, 96, 63}, {124, 102, 99, 99, 99, 102, 124}, {127, 96, 96, 124, 96, 96, 127}, {127, 96, 96, 124, 96, 96, 96},
  {63, 96, 96, 111, 99, 99, 63}, {99, 99, 99, 127, 99, 99, 99}, {62, 28, 28, 28, 28, 28, 62}, {31, 14, 14, 14, 110, 110, 62}, {99, 102, 108, 120, 108, 102, 99}, {96, 96, 96, 96, 96, 96, 127},
  {99, 119, 127, 107, 99, 99, 99}, {99, 115, 123, 111, 103, 99, 99}, {62, 99, 99, 99, 99, 99, 62}, {126, 99, 99, 126, 96, 96, 96}, {62, 99, 99, 99, 107, 102, 61}, {126, 99, 99, 126, 108, 102, 99},
  {63, 96, 96, 62, 3, 3, 126}, {127, 28, 28, 28, 28, 28, 28}, {99, 99, 99, 99, 99, 99, 62}, {99, 99, 99, 99, 54, 54, 28}, {99, 99, 99, 107, 127, 119, 99}, {99, 54, 28, 28, 28, 54, 99},
  {99, 99, 54, 28, 28, 28, 28}, {127, 3, 6, 12, 24, 96, 127}, {62, 99, 103, 107, 115, 99, 62}, {24, 56, 24, 24, 24, 24, 63}, {62, 99, 3, 14, 24, 48, 127}, {126, 3, 3, 62, 3, 3, 126},
  {14, 30, 54, 102, 127, 6, 6}, {127, 96, 126, 3, 3, 99, 62}, {62, 96, 126, 99, 99, 99, 62}, {127, 3, 6, 12, 24, 24, 24}, {62, 99, 99, 62, 99, 99, 62}, {62, 99, 99, 63, 3, 3, 62},
  {6, 12, 24, 48, 24, 12, 6}, {48, 24, 12, 6, 12, 24, 48}, {3, 6, 12, 24, 48, 96, 64}, {0, 0, 0, 127, 127, 0, 0}, {0, 24, 24, 0, 24, 24, 0}, {0, 0, 0, 0, 0, 24, 24},
  {0, 12, 12, 127, 12, 12, 0}, {24, 24, 48, 0, 0, 0, 0}};

/* Draws `s` in the bold font at pitch 8: the dark outline (every neighbour of a glyph pixel) and the shadow (one pixel down-right) first, then the fill. */
static void text_bold(int32_t x, int32_t y, const char *s, uint32_t ink, uint32_t dark) {
  int32_t pass;
  for (pass = 0; pass < 2; ++pass) {
    int32_t cx = x;
    const char *t;
    for (t = s; *t != 0; ++t, cx += 8) {
      uint32_t gi = 0U;
      int32_t r, c;
      while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *t) ++gi;
      if (k_glyph_chars[gi] == 0) continue;   /* space and anything else: blank */
      for (r = 0; r < 7; ++r)
        for (c = 0; c < 7; ++c)
          if ((k_bold[gi][r] >> (6 - c)) & 1U) {
            if (pass == 0) { fill(cx + c - 1, y + r - 1, 3, 3, dark); fill(cx + c + 1, y + r + 1, 1, 1, dark); }
            else fill(cx + c, y + r, 1, 1, ink);
          }
    }
  }
}

static void text(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text_fx(x, y, s, scale, rgba, shadow, 0U); }

static void text_center(int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text((g_bw - text_w(s, scale)) / 2, y, s, scale, rgba, shadow); }

/* ------------------------------------------------------------------------------------------------------------ the pause menu */
static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const hud_names[3] = {"< WIDE >", "< CLASSIC >", "< OFF >"};
  static const char *const labels[MENU_ITEMS] = {"RESUME", "HUD", "RUMBLE", "INFINITE LIVES", "INVINCIBLE", "REFILL HEALTH"};
  const uint32_t gold = 0xFFD050FFU, shade = 0x3A1800FFU, white = 0xFFF2D8FFU, dim = 0xE0B890FFU;
  char line[40];
  int32_t x, y;
  uint32_t i, n = 0U;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  /* panel: a translucent savanna-dusk gradient, cut corners, a dark / gold / dark-gold frame */
  for (y = 0; y < MENU_H; ++y)
    for (x = 0; x < MENU_W; ++x) {
      const int32_t ex = x < MENU_W - 1 - x ? x : MENU_W - 1 - x, ey = y < MENU_H - 1 - y ? y : MENU_H - 1 - y;
      const uint32_t rr = (uint32_t)(96 - 56 * y / MENU_H), gg = (uint32_t)(40 - 24 * y / MENU_H), bb = (uint32_t)(24 - 8 * y / MENU_H);
      uint32_t c = (rr << 24) | (gg << 16) | (bb << 8) | 0xE6U;
      if (ex + ey < 4) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 4) c = 0x180800FFU;
      else if (ex <= 2 || ey <= 2 || ex + ey <= 6) c = 0xF0B040FFU;
      else if (ex == 3 || ey == 3 || ex + ey == 7) c = 0x90581CFFU;
      put(x, y, c);
    }
  text_center(8, "PAUSED", 2, gold, shade);
  if (st.in_level >= 1U && st.in_level <= LEVELS) {   /* "LEVEL 3  ELEPHANT GRAVEYARD" */
    const char *name = k_level_name[st.in_level - 1U];
    const char *pre = "LEVEL ";
    while (*pre != 0) line[n++] = *pre++;
    if (st.in_level >= 10U) line[n++] = (char)('0' + st.in_level / 10U);
    line[n++] = (char)('0' + st.in_level % 10U); line[n++] = ' '; line[n++] = ' ';
    while (*name != 0 && n < sizeof line - 1U) line[n++] = *name++;
    line[n] = 0;
    text_center(26, line, 1, dim, 0U);
  } else if (st.in_level > LEVELS) text_center(26, "BONUS GAME", 1, dim, 0U);
  fill(16, 37, MENU_W - 32, 1, 0xF0B040C0U);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 43 + (int32_t)i * 12;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? gold : white;
    const uint32_t on = i == 2U ? st.rumble : i == 3U ? st.lives : st.invincible;
    const char *value = i == 1U ? hud_names[st.hud] : (i >= 2U && i <= 4U) ? (on != 0U ? "< ON >" : "< OFF >") : i == 5U && st.refilled != 0U ? "FULL" : "";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, 0xF0B04050U); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, gold, shade); }
    text(24, iy, labels[i], 1, col, shade);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, shade);
  }
  fill(16, MENU_H - 19, MENU_W - 32, 1, 0xF0B04080U);
  text_center(MENU_H - 13, "A SELECT   B RESUME", 1, dim, 0U);
  if (layer_open(r, 4U, 1U, 0, 0, MENU_W, MENU_H, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the title menu's LEVEL SELECT */
/* The game's menu words are pre-drawn sprites (START at picture (144, 128), OPTIONS 16 lines below) in heavy white letters with a dark outline and shadow, so the third row is
 * drawn in the same weight (the package's own bold font), 16 lines below OPTIONS where the sun cursor rests for cursor word 0xA0. While the cursor is on it the row shows the
 * chosen level instead (short names, so that the row stays inside the picture). */
#define TITLE_X 128
#define TITLE_Y 156
#define TITLE_W 192
#define TITLE_H 16
static uint8_t g_title[TITLE_W * TITLE_H * 4];
static const char *const k_title_name[LEVELS] = {"PRIDE ROCK", "JUST CAN'T WAIT", "GRAVEYARD", "STAMPEDE", "CANYON EXILE", "WILLOW CASCADE", "SIMBA'S DESTINY", "BE PREPARED", "SIMBA'S RETURN", "TO PRIDE ROCK"};

static void draw_title(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  uint32_t cur = 0U, k, n = 0U;
  char value[32];
  const uint32_t white = 0xF8F8F8FFU, outline = 0x101010FFU;
  if (rd(h, T_CURSOR, 2U, &cur) != 0) return;
  g_buf = g_title; g_bw = TITLE_W; g_bh = TITLE_H;
  for (k = 0U; k < (uint32_t)(TITLE_W * TITLE_H * 4); ++k) g_title[k] = 0U;
  if (cur != T_LSEL) text_bold(144 - TITLE_X, 160 - TITLE_Y, "LEVEL SELECT", white, outline);
  else {   /* on the row: the chosen level in its place, "< 3 GRAVEYARD >" */
    const char *t = k_title_name[st.lsel];
    value[n++] = '<'; value[n++] = ' ';
    if (st.lsel + 1U >= 10U) value[n++] = (char)('0' + (st.lsel + 1U) / 10U);
    value[n++] = (char)('0' + (st.lsel + 1U) % 10U); value[n++] = ' ';
    while (*t != 0 && n < sizeof value - 3U) value[n++] = *t++;
    value[n++] = ' '; value[n++] = '>'; value[n] = 0;
    text_bold(144 - TITLE_X, 160 - TITLE_Y, value, white, outline);
  }
  if (layer_open(r, 0U, 0U, TITLE_X, TITLE_Y, TITLE_W, TITLE_H, 1U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, TITLE_W, TITLE_H, g_title, TITLE_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the backdrop (plane B) beyond its panorama */
/* Plane B is the backdrop. In most levels it is made of horizontal bands that tile the whole 512-pixel plane (the VDP's own words beside the picture are right). In two
 * levels part of it is a bounded picture the game never scrolls past: level 1's 512-pixel panorama (its scroll stays inside it) and level 5's 320-pixel sunset (its sky
 * rows, lines 0..151, never scroll). Beside the picture those rows would show the panorama's other end or an empty plane, so their cells beyond the panorama are answered
 * with the panorama mirrored at its edge (the same tile, horizontally flipped: plane cell -1 shows cell 0 flipped, cell P shows cell P-1 flipped); every other cell is the
 * VDP's own word. Two authored windows (left, right) of plane B in the host's unwrapped plane cells; a frame whose windows would exceed the window limits falls back to the
 * VDP's own words. */
static const uint8_t k_pano_cells[LEVELS + 1U] = {0U, 64U, 0U, 0U, 0U, 40U, 0U, 0U, 0U, 0U, 0U};
static const uint16_t k_pano_lines[LEVELS + 1U] = {0U, 224U, 0U, 0U, 0U, 152U, 0U, 0U, 0U, 0U, 0U};
static uint16_t g_bwin[4096];

static int32_t floor8(int32_t v) { return v >= 0 ? v / 8 : -((-v + 7) / 8); }

static uint16_t backdrop_word(const SegaGenesisFrameView *v, uint32_t base, int32_t pw, int32_t ph, int32_t pano, int32_t mirror_lines, int32_t vs, int32_t c, int32_t r) {
  const int32_t first_line = r * 8 - vs, row = ((r % ph) + ph) % ph;
  int32_t src = ((c % pw) + pw) % pw;
  uint32_t flip = 0U, a;
  if (first_line < mirror_lines && (c < 0 || c >= pano)) {
    src = c < 0 ? -1 - c : 2 * pano - 1 - c;
    src = ((src % pano) + pano) % pano;
    flip = 0x0800U;
  }
  a = (base + 2U * (uint32_t)(row * pw + src)) & 0xFFFFU;
  return (uint16_t)((((uint32_t)v->vram[a] << 8) | v->vram[(a + 1U) & 0xFFFFU]) ^ flip);
}

static int scenery_backdrop(const SegaGenesisRenderApi *r, const SegaGenesisFeatures *f, uint32_t level, int32_t left, int32_t right) {
  const SegaGenesisFrameView *v = f->frame;
  const SegaGenesisVdpHelpers *vdp = f->vdp;
  int32_t pano, lines, vs = 0, pw, ph, side;
  uint32_t base, y, sz;
  if (level > LEVELS || k_pano_cells[level] == 0U || v == NULL || vdp == NULL || v->vram == NULL || v->lines == NULL || v->line_count == 0U || v->width != (uint32_t)PICTURE_W) return 0;
  if (vdp->vscroll_is_per_column(v->lines[0].registers) != 0 || vdp->read_vscroll(v->lines[0].vsram, v->lines[0].registers, 1U, 0U, &vs) != 0) return 0;
  pano = (int32_t)k_pano_cells[level]; lines = (int32_t)k_pano_lines[level];
  base = ((uint32_t)v->lines[0].registers[4] & 7U) << 13U; sz = v->lines[0].registers[16];
  pw = (sz & 3U) == 3U ? 128 : (sz & 3U) == 1U ? 64 : 32; ph = ((sz >> 4) & 3U) == 3U ? 128 : ((sz >> 4) & 3U) == 1U ? 64 : 32;
  for (side = 0; side < 2; ++side) {
    int32_t lo = 0x7FFFFFFF, hi = -0x7FFFFFFF - 1, r0, r1, c, rr, cols, rows;
    const int32_t x0 = side == 0 ? -left : PICTURE_W, x1 = side == 0 ? -1 : PICTURE_W + right - 1;
    if ((side == 0 ? left : right) <= 0) continue;
    for (y = 0U; y < v->line_count; ++y) {
      int32_t hs = 0, a, b;
      if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, y, &hs) != 0) return 0;
      a = floor8(x0 - hs); b = floor8(x1 - hs);
      if (a < lo) lo = a;
      if (b > hi) hi = b;
    }
    r0 = floor8(vs); r1 = floor8((int32_t)v->line_count - 1 + vs);
    cols = hi - lo + 1; rows = r1 - r0 + 1;
    if (cols < 1 || rows < 1 || cols > 128 || rows > 64 || cols * rows > 4096) return 0;
    for (rr = 0; rr < rows; ++rr)
      for (c = 0; c < cols; ++c) g_bwin[rr * cols + c] = backdrop_word(v, base, pw, ph, pano, lines, vs, lo + c, r0 + rr);
    if (r->scenery_window(1U, lo, r0, (uint32_t)cols, (uint32_t)rows, g_bwin) != 0) return 0;
  }
  return 1;
}

/* ------------------------------------------------------------------------------------------------------------ painted side art */
/* Where the game has no scenery beyond the picture (the title backdrop, which the intro, the options screen and the cheat menu share; the Stampede; the
 * bonus games) the margins show painted side strips, and beyond level 1's backdrop panorama the backdrop is painted instead of mirrored. The strips
 * (src/art.h) are indices into the frame's own palette, so the game's fades and its pause dimming apply to them too. The Stampede's panels are animated: the
 * game loops three canyon images, and each has its own pair of panels in which the painted walls slide toward the vanishing point with the picture. */
#define STILL_SIDE 64
#define STAMP_SIDE 96
/* The art is decoded lazily, one scene's group at a time, into one pool sized for the largest group (the Stampede's three phases): a still screen (group 0..4) uses
 * two strips, the Stampede (group 5) six, level 1's panorama (group 6) two. A screen change to another group decodes that group once; the same group is never decoded
 * again while it stays current. The pool is presentation state: it is neither saved nor restored (a loaded state simply decodes what its first frame needs). */
#define GROUP_STAMPEDE LK_STILLS
#define GROUP_PANO (LK_STILLS + 1U)
#define GROUP_NONE 0xFFU
#define ART_POOL (3U * 2U * STAMP_SIDE * 224U)
static uint8_t g_art[ART_POOL];
static uint32_t g_art_group = GROUP_NONE;   /* the group the pool holds */
static uint32_t g_art_blob;                 /* 0 = not requested yet, 1 = the asset and its chunk table are valid, 2 = unavailable (no side art at all this session) */
static uint32_t g_art_bad;                  /* groups whose chunks failed to decode (never retried) */
static const uint8_t *g_blob;
static uint32_t g_blob_size;
static uint32_t g_band_top, g_band_end = 224U;   /* the rows of the current group that hold more than the backdrop colour of their first row (the Stampede: its canyon band) */
static uint32_t g_stamp_phase = 3U;         /* the Stampede's canyon image of the latest rendered frame (3 = none or unknown) */
#define SIDE_MAX 128
static uint8_t g_side[2][SIDE_MAX * 224 * 4];
static uint8_t g_cover[224][2 * SIDE_MAX];   /* sprite pixels in the margins, per line: [0, 128) left of the picture, [128, 256) right of it */

static uint32_t rd32(const uint8_t *p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3]; }

static int rle_decode(const uint8_t *src, uint32_t n, uint8_t *dst, uint32_t cap) {
  uint32_t i = 0U, o = 0U;
  while (i < n) {
    const uint8_t b = src[i++];
    if (b >= 0x80U) {
      uint32_t k = (uint32_t)b - 0x7FU;
      uint8_t val;
      if (i >= n) return 1;
      val = src[i++];
      if (val >= 64U || o + k > cap) return 1;
      while (k-- != 0U) dst[o++] = val;
    } else {
      if (b >= 64U || o >= cap) return 1;
      dst[o++] = b;
    }
  }
  return o == cap ? 0 : 1;
}

/* assets/art.lkart: "LKA1", a big-endian chunk count, (offset, length) per chunk, then the chunks (src/art.h). Every chunk is bounds-checked against the asset. */
static int art_chunk(const uint8_t *blob, uint32_t size, uint32_t index, uint8_t *dst, uint32_t cap) {
  uint32_t at, off, len;
  if (index >= LK_ART_CHUNKS) return 1;
  at = 8U + 8U * index;
  off = rd32(blob + at); len = rd32(blob + at + 4U);
  if (off > size || len > size - off) return 1;
  return rle_decode(blob + off, len, dst, cap);
}

/* host.log is optional: a diagnostic is written only when it was granted. */
static void note(const SegaModHost *h, const char *text) {
  uint32_t n = 0U;
  if (sega_mod_is_granted(h, SEGA_MOD_CAP_HOST_LOG) == 0) return;
  while (text[n] != 0) ++n;
  h->log(text, n);
}

/* The decoded strips of `group` (laid out left, right; the Stampede phase p at p * 2 * STAMP_SIDE * 224), or NULL when the art is unavailable. The asset is requested
 * the first time any group is needed: before that nothing is loaded or decoded. */
static const uint8_t *art_group(const SegaModHost *h, uint32_t group) {
  uint32_t k, bad = 0U;
  if (group == g_art_group) return g_art;
  if (group > GROUP_PANO || (g_art_bad & (1U << group)) != 0U) return NULL;
  if (g_art_blob == 0U) {
    const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
    g_art_blob = 2U;
    if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->asset == NULL) note(h, "lion-king: side art unavailable (no asset support)");
    else if (f->asset(LK_ART_PATH, &g_blob, &g_blob_size) != SEGA_MOD_OK || g_blob == NULL) note(h, "lion-king: side art unavailable (the art asset could not be loaded)");
    else if (g_blob_size < 8U + 8U * LK_ART_CHUNKS || g_blob[0] != 'L' || g_blob[1] != 'K' || g_blob[2] != 'A' || g_blob[3] != '1' || rd32(g_blob + 4U) != LK_ART_CHUNKS)
      note(h, "lion-king: side art unavailable (the art asset is not LKA1 with the expected chunk table)");
    else g_art_blob = 1U;
  }
  if (g_art_blob != 1U) return NULL;
  g_art_group = GROUP_NONE;   /* the pool is being replaced */
  if (group < LK_STILLS) {
    const LkStill *t = &k_stills[group];
    bad = t->side != STILL_SIDE || t->rows != 224U ? 1U : (uint32_t)(art_chunk(g_blob, g_blob_size, t->left, g_art, STILL_SIDE * 224U) | art_chunk(g_blob, g_blob_size, t->right, g_art + STILL_SIDE * 224U, STILL_SIDE * 224U));
  } else if (group == GROUP_STAMPEDE) {
    bad = LK_STAMP_SIDE != STAMP_SIDE ? 1U : 0U;
    for (k = 0U; k < 3U && bad == 0U; ++k)
      bad |= (uint32_t)(art_chunk(g_blob, g_blob_size, k_stampede[k].left, g_art + k * 2U * STAMP_SIDE * 224U, STAMP_SIDE * 224U) |
                        art_chunk(g_blob, g_blob_size, k_stampede[k].right, g_art + (k * 2U + 1U) * STAMP_SIDE * 224U, STAMP_SIDE * 224U));
  } else {
    bad = (uint32_t)(art_chunk(g_blob, g_blob_size, LK_PANO1_L, g_art, LK_PANO_EXT * LK_PANO_ROWS) | art_chunk(g_blob, g_blob_size, LK_PANO1_R, g_art + LK_PANO_EXT * LK_PANO_ROWS, LK_PANO_EXT * LK_PANO_ROWS));
  }
  if (bad != 0U) { g_art_bad |= 1U << group; note(h, "lion-king: side art of one screen left out (a damaged chunk)"); return NULL; }
  {   /* the band: rows where some strip pixel differs from that strip's first pixel (still strips are side * 224, the Stampede's six are 96 * 224) */
    const uint32_t side = group == GROUP_STAMPEDE ? STAMP_SIDE : STILL_SIDE, strips = group == GROUP_STAMPEDE ? 6U : group < LK_STILLS ? 2U : 0U;
    uint32_t y, x, top = 224U, end = 0U;
    for (k = 0U; k < strips; ++k)
      for (y = 0U; y < 224U; ++y)
        for (x = 0U; x < side; ++x)
          if (g_art[k * side * 224U + y * side + x] != g_art[k * side * 224U]) { if (y < top) top = y; if (y + 1U > end) end = y + 1U; break; }
    g_band_top = top < end ? top : 0U; g_band_end = top < end ? end : 224U;
  }
  g_art_group = group;
  return g_art;
}

static uint32_t nt_word(const SegaGenesisFrameView *v, uint32_t base, uint32_t col, uint32_t row) {
  const uint32_t a = (base + 2U * ((row & 31U) * 64U + (col & 63U))) & 0xFFFFU;
  return ((uint32_t)v->vram[a] << 8) | v->vram[(a + 1U) & 0xFFFFU];
}

/* the colour index (0 = transparent) of plane pixel (px, py) of a 64 x 32 plane at `base` */
static uint32_t plane_pixel(const SegaGenesisFrameView *v, uint32_t base, int32_t px, int32_t py) {
  const uint32_t x = (uint32_t)px & 511U, y = (uint32_t)py & 255U, w = nt_word(v, base, x >> 3, y >> 3);
  const uint32_t tx = (w & 0x800U) != 0U ? 7U - (x & 7U) : x & 7U, ty = (w & 0x1000U) != 0U ? 7U - (y & 7U) : y & 7U;
  const uint8_t b = v->vram[((w & 0x7FFU) * 32U + ty * 4U + tx / 2U) & 0xFFFFU];
  return (tx & 1U) != 0U ? b & 0x0FU : (uint32_t)(b >> 4);
}

static uint32_t frame_level(const SegaGenesisFrameView *v) { return v->work_ram != NULL ? ((uint32_t)v->work_ram[LEVEL] << 8) | v->work_ram[LEVEL + 1U] : 0xFFFFU; }

/* A still screen: its two planes are 64 x 32 cells, plane A shows the scroll it was painted for, and at least 14 of its 16 sampled name-table words match. */
static int still_match(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const LkStill *t) {
  const uint16_t *reg = v->lines[100].registers;
  const uint32_t base_a = ((uint32_t)reg[2] & 0x38U) << 10U, base_b = ((uint32_t)reg[4] & 7U) << 13U;
  int32_t hs = 0, vs = 0;
  uint32_t k, ok = 0U;
  if ((reg[16] & 0x33U) != 0x01U || v->width != (uint32_t)t->width || (t->level != 0U && frame_level(v) != t->level)) return 0;
  if (vdp->read_hscroll(v->vram, reg, 0U, 100U, &hs) != 0 || vdp->read_vscroll(v->lines[100].vsram, reg, 0U, 0U, &vs) != 0 || hs != t->hscroll_a || vs != t->vscroll_a) return 0;
  for (k = 0U; k < 16U; ++k) ok += nt_word(v, t->sig[k].plane == 0U ? base_a : base_b, t->sig[k].col, t->sig[k].row) == t->sig[k].word ? 1U : 0U;
  return ok >= 14U ? 1 : 0;
}

/* Two layers at the presentation's left and right edges, each as wide as the margin (at most the strip): the strip columns nearest the picture. */
static uint32_t g_budget_noted;

/* How far the frame's palette is from the one `t` was painted for: the reference colours of its sample indices against what the frame's lines show for them, after the best brightness
 * factor (the game fades its palettes in and out). 0 for a frame in the still's own palette. */
static uint64_t still_pal_error(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const LkStill *t) {
  int32_t f[LK_PAL_REFS][3];
  int64_t fr = 0, rr = 0, e = 0;
  uint32_t i, c;
  for (i = 0U; i < LK_PAL_REFS; ++i) {
    uint8_t px[4] = {0U, 0U, 0U, 0U};
    if (t->pal[i].row < v->line_count && vdp->cram_rgb(v->lines[t->pal[i].row].cram, t->pal[i].idx, px) != 0) px[0] = px[1] = px[2] = 0U;
    f[i][0] = px[0]; f[i][1] = px[1]; f[i][2] = px[2];
    for (c = 0U; c < 3U; ++c) { const int32_t r = c == 0U ? t->pal[i].r : c == 1U ? t->pal[i].g : t->pal[i].b; fr += (int64_t)f[i][c] * r; rr += (int64_t)r * r; }
  }
  for (i = 0U; i < LK_PAL_REFS; ++i)
    for (c = 0U; c < 3U; ++c) {
      const int32_t r = c == 0U ? t->pal[i].r : c == 1U ? t->pal[i].g : t->pal[i].b;
      const int64_t d = (int64_t)f[i][c] * 256 - (rr != 0 ? (int64_t)r * fr * 256 / rr : 0);
      e += (d * d) >> 8;
    }
  return (uint64_t)e;
}

static void draw_still(const SegaModHost *h, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const uint8_t *ldata, const uint8_t *rdata, uint32_t side, uint32_t m) {
  uint32_t y, x, top = 0U, rows = 224U;
  if (m > side) m = side;
  if (layers_fit(2U, 2U * m * 224U) == 0) {   /* tighter: only the rows that hold art (the rest is the backdrop colour; the host's dark side fill shows there) */
    top = g_band_top; rows = g_band_end - g_band_top;
    if (rows == 224U || layers_fit(2U, 2U * m * rows) == 0) {
      if (g_budget_noted == 0U) { g_budget_noted = 1U; note(h, "lion-king: side art left out of a frame (the overlay layer budget is used by the HUD and the menu)"); }
      return;
    }
  }
  for (y = top; y < top + rows; ++y) {
    const uint8_t *cram = v->lines[y < v->line_count ? y : v->line_count - 1U].cram;
    for (x = 0U; x < m; ++x) {
      uint8_t *dl = g_side[0] + ((size_t)(y - top) * m + x) * 4U, *dr = g_side[1] + ((size_t)(y - top) * m + x) * 4U;
      if (vdp->cram_rgb(cram, ldata[y * side + side - m + x], dl) != 0) dl[0] = dl[1] = dl[2] = 0U;
      if (vdp->cram_rgb(cram, rdata[y * side + x], dr) != 0) dr[0] = dr[1] = dr[2] = 0U;
      dl[3] = 0xFFU; dr[3] = 0xFFU;
    }
  }
  if (layer_open(r, 0U, 1U, 0, (int32_t)top, m, rows, 0U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, m, rows, g_side[0], m * 4U);
  if (layer_open(r, 2U, 1U, 0, (int32_t)top, m, rows, 0U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, m, rows, g_side[1], m * 4U);
}

/* The sprite pixels the frame shows in the margins (the host draws the game's own pieces there). */
static void sprite_cover(const SegaGenesisFrameView *v) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7FU) << 9U;
  uint32_t idx = 0U, n;
  for (n = 0U; n < 224U; ++n) { uint32_t k; for (k = 0U; k < 2U * SIDE_MAX; ++k) g_cover[n][k] = 0U; }
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    const int32_t sy = (int32_t)(rd16(e) & 0x3FFU) - 128, sx = (int32_t)(rd16(e + 6) & 0x1FFU) - 128;
    const uint32_t w = ((e[2] >> 2) & 3U) + 1U, h = (e[2] & 3U) + 1U, attr = rd16(e + 4), link = e[3] & 0x7FU;
    int32_t px, py;
    for (py = 0; py < (int32_t)h * 8; ++py) {
      const int32_t line = sy + py;
      if (line < 0 || line >= 224) continue;
      for (px = 0; px < (int32_t)w * 8; ++px) {
        const int32_t x = sx + px;
        const int32_t col = x < 0 ? x + SIDE_MAX : x >= PICTURE_W ? x - PICTURE_W + SIDE_MAX : -1;
        int32_t tx = (attr & 0x800U) != 0U ? (int32_t)w * 8 - 1 - px : px, ty = (attr & 0x1000U) != 0U ? (int32_t)h * 8 - 1 - py : py;
        uint32_t tile;
        uint8_t b;
        if (col < 0 || col >= 2 * SIDE_MAX || (x < 0 && x < -SIDE_MAX)) continue;
        tile = ((attr & 0x7FFU) + (uint32_t)(tx / 8) * h + (uint32_t)(ty / 8)) & 0x7FFU;
        b = v->vram[(tile * 32U + (uint32_t)(ty & 7) * 4U + (uint32_t)(tx & 7) / 2U) & 0xFFFFU];
        if (((tx & 1) != 0 ? (b & 0x0FU) : (uint32_t)(b >> 4)) != 0U) g_cover[line][col] = 1U;
      }
    }
    if (link == 0U || link >= 80U) break;
    idx = link;
  }
}

/* Level 1: beyond its backdrop panorama (plane B x < 0 or >= LK_PANO_W) the margins show the painted panorama wherever plane A and the sprites are
 * transparent. Drawn into two layers at the presentation's edges that also carry the WIDE HUD (the HUD's own layers are not used then), so the layer
 * count and the shared pixel budget hold. Returns 1 when drawn (the HUD is then drawn too). */
static int draw_pano(const SegaModHost *h, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t right) {
  const uint16_t *reg = v->lines[100].registers;
  const uint32_t base_a = ((uint32_t)reg[2] & 0x38U) << 10U;
  const int32_t hud_w = st.hud == HUD_WIDE ? 96 : 0, wl = left > hud_w ? left : hud_w, wr = right > hud_w ? right : hud_w;
  int32_t va = 0, vb = 0, y, x;
  uint32_t i, k;
  const uint8_t *pano;
  if (left < 0 || right < 0 || wl > SIDE_MAX || wr > SIDE_MAX || (reg[16] & 0x33U) != 0x01U || v->line_count < 224U) return 0;
  if (layers_fit(2U, (uint32_t)(wl + wr) * 224U) == 0) return 0;
  if ((pano = art_group(h, GROUP_PANO)) == NULL) return 0;
  if (vdp->vscroll_is_per_column(reg) != 0 || vdp->read_vscroll(v->lines[100].vsram, reg, 0U, 0U, &va) != 0 || vdp->read_vscroll(v->lines[100].vsram, reg, 1U, 0U, &vb) != 0) return 0;
  for (k = 0U; k < (uint32_t)wl * 224U * 4U; ++k) g_side[0][k] = 0U;
  for (k = 0U; k < (uint32_t)wr * 224U * 4U; ++k) g_side[1][k] = 0U;
  if (hud_w != 0)
    for (i = 0U; i < g_piece_count; ++i) {
      if (group_of(&g_pieces[i], PICTURE_W) % 2U == 0U) draw_piece(&g_pieces[i], v, vdp, g_side[0], wl, 224, 0, 0);
      else draw_piece(&g_pieces[i], v, vdp, g_side[1], wr, 224, PICTURE_W - wr, 0);
    }
  sprite_cover(v);
  for (y = 0; y < 224; ++y) {
    int32_t ha = 0, hb = 0;
    const uint8_t *cram = v->lines[y].cram;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 0U, (unsigned)y, &ha) != 0 || vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (unsigned)y, &hb) != 0) return 0;
    for (k = 0U; k < 2U; ++k) {
      const int32_t n = k == 0U ? left : right, w = k == 0U ? wl : wr;
      for (x = 0; x < n; ++x) {
        const int32_t sx = k == 0U ? x - left : PICTURE_W + x, pb = sx - hb, row = y + vb;
        const int32_t lx = k == 0U ? x : w - right + x, cov = k == 0U ? sx + SIDE_MAX : sx - PICTURE_W + SIDE_MAX;
        uint8_t *d = g_side[k] + ((size_t)y * (size_t)w + (size_t)lx) * 4U;
        uint32_t idx;
        if (d[3] != 0U || (pb >= 0 && pb < LK_PANO_W) || pb < -LK_PANO_EXT || pb >= LK_PANO_W + LK_PANO_EXT || row < 0 || row >= LK_PANO_ROWS) continue;
        if (cov >= 0 && cov < 2 * SIDE_MAX && g_cover[y][cov] != 0U) continue;
        if (plane_pixel(v, base_a, sx - ha, y + va) != 0U) continue;
        idx = pb < 0 ? pano[row * LK_PANO_EXT + pb + LK_PANO_EXT] : pano[LK_PANO_EXT * LK_PANO_ROWS + row * LK_PANO_EXT + pb - LK_PANO_W];
        if (vdp->cram_rgb(cram, idx, d) != 0) continue;
        d[3] = 0xFFU;
      }
    }
  }
  if (layer_open(r, 0U, 1U, 0, 0, (uint32_t)wl, 224U, 0U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)wl, 224U, g_side[0], (uint32_t)wl * 4U);
  if (layer_open(r, 2U, 1U, 0, 0, (uint32_t)wr, 224U, 0U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)wr, 224U, g_side[1], (uint32_t)wr * 4U);
  return 1;
}

static void provider_render(const SegaModHost *h) {
  static const uint8_t all_rows[FRAME_ROWS / 8U] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                     0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  if (features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  if (features->frame != NULL && features->frame->lines != NULL && features->frame->line_count > 100U && (features->frame->lines[100].registers[1] & 0x40U) == 0U) return;   /* the display is off (a screen change): nothing is shown, nothing is declared or drawn */
  g_layers = 0U; g_layer_px = 0U;
  if (scene_idx != 0U) {
    uint32_t m = 0U, left = 0U;
    { const char *n = scene_name[scene_idx - 1U]; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
    (void)render->scenery_generic_rows(0U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    if (render->view_margin(&m) == 0 && m != 0U && m <= 96U) { left = placement_left((int32_t)m, picture_left(features)); (void)render->view_left(left, m); }
    else m = 0U;
    if (m == 0U || scenery_backdrop(render, features, scene_idx, (int32_t)left, (int32_t)(2U * m - left)) == 0) (void)render->scenery_generic_rows(1U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    g_view_left = (int32_t)left; g_view_margin = (int32_t)m;
  }
  if (st.title != 0U) draw_title(h, render);
  /* the HUD, the menu and the side art: any frame (the HUD is wherever the game draws it) */
  if (features->frame != NULL && features->vdp != NULL && features->frame->vram != NULL && features->frame->lines != NULL && features->frame->line_count != 0U) {
    const SegaGenesisFrameView *v = features->frame;
    uint32_t k, pano = 0U;
    uint32_t m = 0U, still = LK_STILLS, ph = 3U, stampede = 0U;
    const uint8_t *art;
    find_pieces(v);
    /* the side art of this frame: the Stampede (its canyon image's phase) or a recognised still screen; nothing is loaded at the original aspect (margin 0) */
    if (scene_idx == 0U) {
      if (render->view_margin(&m) != 0) m = 0U;
      if (frame_level(v) == 4U && v->width == 256U) {
        int32_t hs = 0;
        stampede = 1U;
        if (features->vdp->read_hscroll(v->vram, v->lines[100].registers, 0U, 100U, &hs) == 0)
          for (k = 0U; k < 3U; ++k) if (hs == k_stampede_scroll[k]) ph = k;   /* an unknown scroll keeps ph = 3: no panel (explicit fallback) */
        rumble_stampede(h, ph, ph != g_stamp_phase ? 1U : 0U);   /* the herd rumbles whatever happens to the art */
        g_stamp_phase = ph;
      } else if (m != 0U) {
        uint64_t best = 0U;
        for (k = 0U; k < LK_STILLS; ++k)
          if (still_match(v, features->vdp, &k_stills[k]) != 0) {   /* stills that share a backdrop are told apart by the palette they were painted for */
            const uint64_t e = still_pal_error(v, features->vdp, &k_stills[k]);
            if (still == LK_STILLS || e < best) { still = k; best = e; }
          }
      }
    }
    if (scene_idx == 1U && g_view_margin != 0 && st.hud != HUD_CLASSIC && st.menu == 0U)
      pano = (uint32_t)draw_pano(h, render, v, features->vdp, g_view_left, 2 * g_view_margin - g_view_left);
    /* with the pause menu open over a painted screen the HUD steps aside: the menu and the side art fill the layer budget (the HUD returns on resume) */
    if (pano == 0U && st.hud != HUD_OFF && g_piece_count != 0U && !(st.menu != 0U && m != 0U && ((stampede != 0U && ph < 3U) || still < LK_STILLS)))
      draw_hud(render, v, features->vdp, st.menu);
    if (st.menu != 0U) draw_menu(h, render);
    if (m != 0U && stampede != 0U && ph < 3U && (art = art_group(h, GROUP_STAMPEDE)) != NULL)
      draw_still(h, render, v, features->vdp, art + ph * 2U * STAMP_SIDE * 224U, art + (ph * 2U + 1U) * STAMP_SIDE * 224U, STAMP_SIDE, m);
    else if (still < LK_STILLS && (art = art_group(h, still)) != NULL)
      draw_still(h, render, v, features->vdp, art, art + STILL_SIDE * 224U, STILL_SIDE, m);
  }
  g_view_left = 0; g_view_margin = 0;
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  if (host->platform != SEGA_MOD_PLATFORM || host->platform_features == NULL) return 1;
  state_reset();   /* the defaults (RUMBLE on) hold before the first reset too; the art is loaded only when a screen first needs it */
  return 0;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { scene_idx = 0U; level_idx = 0U; cam_x = 0; level_w = 0; last_cam = 0xFFFFFFFFUL; state_reset(); rumble_forget(); }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) frame_end(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) {
  (void)state; (void)h; (void)hook_id;
  return 0;
}

/* The mod state is the options, the menus and the kept values (18 big-endian words). The view is rebuilt from the guest's RAM at the next frame end. */
static void state_words(uint32_t *w, int out) {
  uint32_t *f[STATE_WORDS] = {&st.hud, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.fire, &st.refilled, &st.resume_wait, &st.lives, &st.invincible,
                              &st.lives_hold, &st.lsel, &st.title, &st.title_count, &st.title_op, &st.in_level, &st.rumble};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}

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
  for (i = 0U; i < STATE_WORDS; ++i) v[i] = ((uint32_t)in[4U * i] << 24U) | ((uint32_t)in[4U * i + 1U] << 16U) | ((uint32_t)in[4U * i + 2U] << 8U) | (uint32_t)in[4U * i + 3U];
  if (v[0] > HUD_OFF || v[1] > 1U || v[2] >= MENU_ITEMS || v[3] > 0xFFU || v[4] > 0xFFU || v[5] > PENDING_FRAMES || v[6] > 1U || v[7] > 1U || v[8] > RESUME_FRAMES || v[9] > 1U ||
      v[10] > 1U || v[11] > 100U || v[12] >= LEVELS || v[13] > 1U || v[14] > 0xFFFFU || v[15] > 15U || v[16] > 14U || v[17] > 1U)
    return 1;
  state_words(v, 0);
  scene_idx = 0U; level_idx = 0U; last_cam = 0xFFFFFFFFUL;
  rumble_forget();
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "lion-king-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
