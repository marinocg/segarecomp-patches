/* Aladdin (Genesis, USA): widescreen for ONE exact image, ONE native ABI 2 exact-frame provider (strict C11), together with the injected hooks of src/streaming.asm and the typed edits of
 * edits/aladdin.edits.
 *
 * The picture stays the game's native 320 pixels. The injected hooks make the game stream its level map into the WHOLE 512-pixel plane instead of its own 368-pixel window (the extended window of 32 block
 * columns [s, s + 32), s = b - 4 clamped to the level, b = the game's own first streamed column), and the sprite-window edit makes the game's sprite builder also emit the object pieces beside the picture.
 *
 * Scenery is served per frame only when this exact frame shows that it is right (render phase, from the frame's own copies: the work RAM of its onset, its VRAM and its per-line registers and VSRAM).
 * Otherwise the frame is declined and the host presents it without provider scenery (the package's default side style, Comfort, then fills the margins). A frame is served when ALL of these hold:
 * (1) a level is in play (the latched classification below). The rug ride (no block map: two fixed repeating plane textures) has its own rule instead of (3) to (6): both planes' complete name
 *     tables match the ride's texture fingerprints (RIDE_PRINT_A / RIDE_PRINT_B), there is no vertical scroll, the view is centred, and the chasing lava wave's cut left side
 *     (plane B rows 3 to 19, one horizontal scroll on all their lines) is in neither margin nor on the picture's left edge;
 * (2) the raster is steady: 224 lines, display on, the same plane layout on every line (name tables, H40, 64 x 32 planes, scroll modes, no window), whole-screen vertical scroll;
 * (3) the streamed plane (0xFFF165 non-zero: plane B) has one horizontal and one vertical scroll on every line, within 32 pixels of the camera (the picture's left column is world x camera + 16);
 * (4) every visible line of the other plane (a static backdrop or foreground, the same name table for the whole level) shows a plane row whose 64 columns the level's own scrolling shows in the native
 *     picture: k_proven_rows, measured per level; or a fixed texture strip the level fills in all 64 columns (k_texture_rows: the palace's ceiling) whose margin cells all repeat words the picture shows
 *     in that strip in this frame; or a band of one word across the picture (served from that word). Other rows that never scroll in the original (for example the top sky rows of the first stages)
 *     hold columns the game never shows, so a frame showing them is declined;
 * (5) a placement exists: the view's world columns lie inside the level and inside the extended window, the right margin is at most 64 pixels (the builder emits pieces up to screen x 383; the VDP's x is 9 bits)
 *     and the left margin at most 96 (the builder emits pieces from screen x -128 and a piece is at most 32 pixels wide). Centred when it fits, else moved as little as possible; otherwise declined. At 2:1
 *     (128 extra pixels) the left margin must be 64..96, so near the level's left end 2:1 declines;
 * (6) the game streams this position: the camera is within STREAM_SLACK pixels of the game's own streamed column and row (it streams one of each per step, so ordinary play is never further away; a restart
 *     moves both at once). A cell of the streamed plane beside the picture whose map block (the level map in work RAM) also appears in the native picture must hold the same name-table word as the picture
 *     shows for that block; a cell that does not yet (the newest row of a fast fall) is replaced by the picture's word in that frame (repair_streamed). A block the picture itself shows with two different
 *     words (an animated or changed cell) is not used.
 * A screen whose picture ends in one plain colour on every line (Level Complete, the bonus titles, the credits, the ending's night sky) is served as it is: the planes are plain beside it too, and
 * its sprites walk on into the margins (plain_sides).
 * Served frames mark every row of the streamed plane and the admitted rows of the other plane as the VDP's own words (scenery_generic_rows), serve uniform bands from their word (scenery_window) and
 * place the picture (view_left).
 *
 * The HUD: the hud_hide hook moves the HUD class of sprite pieces (palette line 3, patterns 0x680..0x7FF, on a visible line) below the visible lines, and this provider redraws exactly that class and range from the
 * frame's own sprite table, VRAM and per-line palettes as four RGBA layers: at the corners of the whole presentation in a served frame with HUD WIDE, at the picture's own positions otherwise (CLASSIC, and every
 * declined frame), not at all with HUD OFF.
 *
 * Authored side panels (src/panels.c, the data asset assets/panels.aldart): the seven screens the game never draws beyond its picture (title, story, help, Jafar's message, Genie bonus, continue, scarab) get authored margins on a frame without
 * provider scenery. Each screen is recognised from the exact frame (a hash of its planes' colour indices on the picture's outer columns) and the panels are palette-indexed, recoloured from the frame's own
 * per-line CRAM (fades and palette animation follow the picture). The left panel shares the fixed HUD overlay with the HUD's bottom-left group so the right panel can take that group's layer (3).
 *
 * The pause menu replaces the game's plain pause: it is drawn over the paused picture while the game's own pause flag is set, with the HUD left where it is, and closes by sending the game its own Start press.
 * Options (all gameplay changes OFF by default): HUD layout (WIDE, CLASSIC, OFF), apple turbo (A held is delivered as a new A press every 16 frames), infinite lives, infinite apples, invincibility (the game's
 * own no-damage flag) and refill health. The title menu gains LEVEL SELECT (below PRESS START and OPTIONS) drawn with the game's own font: the game's sword cursor reaches it, Left / Right choose a level, and A,
 * B, C or Start starts a new game at that level through the game's own level script; nothing is written to the script anywhere else.
 *
 * A level is in play while the game's per-frame plane-streaming dispatcher runs (a `before` function hook on it observes only; it is called from the level loop and the level's scroll-in, never from the title,
 * story, transition or level-complete screens). The play state is latched while the screen's palette set stays the same, so a paused level (the loop stops, the picture does not) keeps it. The latch, the hook mark
 * and the classification are part of the saved mod state, so a restored state presents the restored frame exactly as the original run did.
 * Work-RAM facts of this one image: the long at 0xFF7DF2 points at the running screen's palette set; the byte at 0xFF7E26 is the level code; the words at 0xFF7DF6 / 0xFF7DF8 are the camera x / y; the word at
 * 0xFF7DB6 is the level's width in 16-pixel blocks and 0xFF7DBC its height in pixels; the word at 0xFF7E06 is the game's streamed column (b = word >> 4); the long at 0xFF9884 + 64 x block row points at that
 * row of the level map (one word per block) in work RAM; the byte at 0xFFF158 is non-zero while the game's pause routine runs; the byte at 0xFFEFFA is the health and 0xFFEFFB its maximum; the byte at
 * 0xFF7E3C is the lives (an ASCII digit); the word at 0xFFEFE0 is the apples (two ASCII digits); a non-zero byte at 0xFF7E20 makes the game skip damage and the loss of a life (the game's own debug flag); the long
 * at 0xFFF572 points into the game's level script. Title menu: the word at 0xFFF13C is the cursor row (0 PRESS START, 1 OPTIONS), 0xFFF13E counts down to the attract demo, 0xFF7EC6 / 0xFF7EC8 are the sword
 * cursor's x / y (y = 0x184 + 16 x row), 0xFFF157 is 0 on the title and 1 on the options screen.
 * Guest writes happen only for the options the player chooses: menu options in a level, the level select on the title. With the defaults the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>
#include "src/panels.h"
static uint32_t g_panel_on;   /* 1 when this callback drew the authored side panels (the HUD's group 2 is then in the fixed overlay) */

#define WIDTH_BLOCKS 0x7DB6U
#define LEVEL_H 0x7DBCU
#define PALETTE_SET 0x7DF2U
#define START_PALETTE 0x128ED2UL   /* the palette set of a black screen */
#define CAM_X 0x7DF6U
#define CAM_Y 0x7DF8U
#define STREAM_COL 0x7E06U
#define STREAM_ROW 0x7E08U
#define LEVEL 0x7E26U
#define COPY_STREAM_B 0xF165U   /* read only from the frame's work-RAM copy (frame.work_ram): no declared range */
#define COPY_MAP_ROWS 0x9884U   /* idem */
#define PAUSE_FLAG 0xF158U
#define HEALTH 0xEFFAU
#define HEALTH_MAX 0xEFFBU
#define HEALTH_FULL 8U
#define LIVES 0x7E3CU
#define APPLES 0xEFE0U
#define NO_DAMAGE 0x7E20U
#define SCRIPT 0xF572U
#define T_CURSOR 0xF13CU
#define T_COUNT 0xF13EU
#define T_SCREEN 0xF157U
#define T_SWORD_X 0x7EC6U
#define T_SWORD_Y 0x7EC8U
#define T_COUNT_FULL 0x5DCU   /* the title's own countdown reload */
#define T_SWORD_Y0 0x184U
#define LEVEL_CODES 13U
#define FRAME_ROWS 224U
#define PICTURE_W 320
#define PICTURE_H 224
#define LEVELS 11U
#define MAX_BLOCKS 0x400U     /* a wider level (the rug ride) has no block map in work RAM and is never extended */
#define RIDE_CODE 8U          /* the rug ride's level code */
/* The rug ride scrolls two fixed plane pictures (per cell-row horizontal scroll, no vertical scroll); the original's own scrolling shows every column of every row of both except plane B rows 3 to 19,
 * the chasing lava wave (see ride_edges). These are 32-bit FNV-style fingerprints (offset basis and prime of FNV-1a, applied per 16-bit word; not the data) of the two complete 64 x 28 name tables
 * of the ride (patterns and scroll are not fingerprinted): a frame is served only when both planes are exactly that texture, so a restart redraw, a half-drawn plane or any
 * other screen is declined. */
#ifndef RIDE_PRINT_A   /* the tests build with a synthetic texture's fingerprints */
#define RIDE_PRINT_A 0xBA82CF6FUL
#define RIDE_PRINT_B 0x262AD4FDUL
#endif
#define SPRITE_LEFT 96        /* the largest left margin whose sprite pieces the builder always emits */
#define SPRITE_RIGHT 64       /* the largest right margin (the builder's bound and the VDP's 9-bit x) */
#define CAM_SLACK 32          /* the streamed plane's scroll may lead the camera by this much */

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
#define MENU_ITEMS 8U
#define TURBO_PERIOD 16U   /* apple turbo: A held is delivered pressed for half of every period (one new press per period) */
#define PENDING_FRAMES 8U   /* a Start press opens the menu only if the game's pause flag is set within this many frames */
#define RESUME_FRAMES 12U   /* after the menu sends Start, a pause flag still set this many frames later reopens the menu */

/* Scene ids follow the game's own level order (its level script plays the codes 1, 3, 0, 4, 5, 7, 8, 9, 10, 12, 11); codes 2 and 6 are never played and declare nothing. */
static const uint8_t stage_of_code[LEVEL_CODES] = {3U, 1U, 0U, 2U, 4U, 5U, 0U, 6U, 7U, 8U, 9U, 11U, 10U};
static const char *const scene_name[11] = {"stage-01", "stage-02", "stage-03", "stage-04", "stage-05", "stage-06", "stage-07", "stage-08", "stage-09", "stage-10", "stage-11"};
/* Per level code: bit r set = row r of the NON-streamed plane is shown by the level's own scrolling in all 64 columns of the native picture (measured over whole-map sweeps of every level). */
static const uint32_t k_proven_rows[LEVEL_CODES] = {0x0FFFF077UL, 0x0FFFF077UL, 0UL, 0x0FFFFFF0UL, 0xFFFFFFFFUL, 0x0FFFFFFFUL, 0UL, 0x0FFFFFFFUL, 0UL, 0x0FFFFFFFUL, 0x0FFFFFF8UL, 0xFFFFFFFFUL, 0x1FFFFFFFUL};
/* Per level code: bit r set = row r of the NON-streamed plane is a fixed texture strip that never scrolls and that the level fills in all 64 columns (the palace's marble ceiling, rows 0..2 of
 * code 10). Such a row has no world position to check, so a frame showing it is served only when, in that frame, the strip's cells in the picture hold no empty word and every margin cell of the
 * strip holds a word (flips aside) that the picture shows somewhere in the strip: the margins continue the same texture, not another screen's leftovers. */
static const uint32_t k_texture_rows[LEVEL_CODES] = {0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0UL, 0x7UL, 0UL, 0UL};
#define TEXTURE_WORDS 64U
#define FLIPS 0x1800U

/* The level select, in the level script's order: the script position just after each level's code word (the first level: the game's own new-game position), the code and the level's name (as the game titles it). The game reads the script from there when the level ends, so the levels that follow are the game's own. */
static const uint32_t k_script_pos[LEVELS] = {0x4082U, 0x408AU, 0x408EU, 0x4096U, 0x409AU, 0x40A2U, 0x40A6U, 0x40AAU, 0x40AEU, 0x40B2U, 0x40B6U};
static const uint8_t k_level_code[LEVELS] = {1U, 3U, 0U, 4U, 5U, 7U, 8U, 9U, 10U, 12U, 11U};
static const char *const k_level_name[LEVELS] = {"AGRABAH MARKET", "THE DESERT", "AGRABAH ROOFTOPS", "SULTAN'S DUNGEON", "CAVE OF WONDERS", "ESCAPE FROM CAVE", "RUG RIDE",
                                                  "INSIDE THE LAMP", "SULTAN'S PALACE", "JAFAR'S QUARTERS", "JAFAR'S PALACE"};

/* The mod state (saved with save states, rewind and replay; reset with the game). Everything that decides a presentation, an input interception or a guest write is here; the render phase only reads it. */
typedef struct AladdinModState {
  uint32_t hud;          /* HUD_WIDE, HUD_CLASSIC, HUD_OFF */
  uint32_t turbo;        /* 0/1 */
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;       /* 0..MENU_ITEMS-1 */
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in a level waits for the game's pause flag */
  uint32_t fire;         /* 1: refill the health at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
  uint32_t lives;        /* 0/1: infinite lives */
  uint32_t apples;       /* 0/1: infinite apples */
  uint32_t invincible;   /* 0/1 */
  uint32_t inv_set;      /* 1: this provider set the game's no-damage flag (cleared again when the option is turned off) */
  uint32_t lives_hold;   /* the lives kept (an ASCII digit), 0 = none yet */
  uint32_t apples_hold;  /* the apples kept (0..99) + 1, 0 = none yet */
  uint32_t turbo_t;      /* the turbo's position in its period while A is held */
  uint32_t lsel;         /* the level select's level, 0..LEVELS-1 */
  uint32_t title;        /* 1 while the game's title menu runs */
  uint32_t title_count;  /* the title countdown at the latest frame end */
  uint32_t title_op;     /* title writes for the next post-input: bit 0 cursor to LEVEL SELECT, bit 1 cursor to PRESS START + the chosen level, bit 2 reload the countdown */
  uint32_t level_palette; /* the level's own palette set since it began, 0xFFFFFFFF = not known yet */
  uint32_t dispatched;   /* 1: the streaming dispatcher ran since the latest frame end (set by the hook) */
  uint32_t play_palette; /* the palette set latched while a level is in play (0xFFFFFFFF: none) */
  uint32_t level_idx;    /* 0 = no level in play, else its stage number (1..11): the rug ride counts, although it declares no scene */
  uint32_t scene_idx;    /* 0 = no scene this frame, else the stage number (1..11) */
  uint32_t rumble;       /* 0/1: rumble the gamepad (on by default) */
} AladdinModState;
#define STATE_WORDS 27U
#define STREAM_SLACK 40         /* the camera's largest distance from the streamed column and row (ordinary play: 32) */
static AladdinModState st;

static void state_reset(void) {
  uint8_t *p = (uint8_t *)&st;
  uint32_t i;
  for (i = 0U; i < (uint32_t)sizeof st; ++i) p[i] = 0U;
  st.hud = HUD_WIDE;
  st.rumble = 1U;
  st.play_palette = 0xFFFFFFFFUL;
  st.level_palette = 0xFFFFFFFFUL;
}

static int rd(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static int wr(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static uint32_t paused(const SegaModHost *h) { uint32_t v = 0U; return rd(h, PAUSE_FLAG, 1U, &v) == 0 && v != 0U ? 1U : 0U; }

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only (output.rumble, ABI minor 7): nothing here enters the guest or the saved mod state, and the viewer's own Rumble setting can switch every rumble off. Two sources:
 * the game's own state at each frame end (a hit, a lost life, a 1-up, a health pickup, the rug ride's lava wave) and the game's own sound effects (the sfx-note hook records each sound the game
 * starts; the ones that mark an impact are answered at the frame end). The game starts its effects only while its own SOUND EFFECTS option is on. */
typedef struct Rumble { uint16_t low, high, ms, prio; } Rumble;
static uint32_t g_rumbling;        /* 1 while a non-zero request may still run */
static uint32_t g_rumble_cue;      /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_level_cue;       /* 1: a level was started from LEVEL SELECT (its first frame in play rumbles) */
static uint32_t g_prev_hp = 0xFFFFFFFFUL, g_prev_lives = 0xFFFFFFFFUL, g_prev_level;
static uint32_t g_hold;            /* frames during which nothing weaker than the latest strong rumble is sent */
static uint32_t g_hold_prio;
static uint32_t g_sfx[4];          /* the effects the game started since the latest frame end (bit per sound number 0..127) */
static uint32_t g_ride_t;          /* the rug ride's beat */
static uint32_t g_death_hold;      /* frames after a lost life during which the lives' own later decrement (the same death) does not rumble again */

static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}

static void rumble_forget(void) {
  uint32_t i;
  g_prev_hp = 0xFFFFFFFFUL; g_prev_lives = 0xFFFFFFFFUL; g_prev_level = 0U; g_hold = 0U; g_hold_prio = 0U; g_rumble_cue = 0U; g_level_cue = 0U; g_ride_t = 0U; g_death_hold = 0U;
  for (i = 0U; i < 4U; ++i) g_sfx[i] = 0U;
}

/* The game's effects that rumble (sound number -> motors, duration, priority), all below a hit (6) and a lost life (9); every other effect (swings, throws, apple pickups, voices, music)
 * does not. Aladdin's own hurt sound is not here: the hit is read from the health itself. */
#define SFX_RUMBLES 11U
static const uint8_t k_sfx_id[SFX_RUMBLES] = {9U, 13U, 16U, 29U, 60U, 67U, 75U, 76U, 77U, 83U, 101U};
static const Rumble k_sfx_rumble[SFX_RUMBLES] = {
  {10000U, 22000U,  90U, 2U},   /*   9 an enemy defeated (the puff) */
  {    0U, 12000U,  60U, 1U},   /*  13 a gem collected: a light tick */
  {40000U, 14000U, 420U, 4U},   /*  16 the cave escape: the lava wave surges */
  {34000U, 16000U, 350U, 3U},   /*  29 the rug ride: the lava bursts and the screen flashes */
  { 8000U, 16000U, 110U, 1U},   /*  60 a splash */
  {20000U, 12000U, 240U, 2U},   /*  67 a water geyser */
  { 6000U, 20000U,  80U, 1U},   /*  75 a bounce (the Genie's level) */
  {18000U,  9000U, 160U, 2U},   /*  76 fire on the floor */
  {32000U, 12000U, 320U, 3U},   /*  77 rocks crumbling under Aladdin */
  {30000U, 10000U, 300U, 3U},   /*  83 the cave escape: falling rock */
  {58000U, 30000U, 480U, 8U}};  /* 101 the rug crashes */

/* Called from frame_end with the game's pause flag `p`. */
static void rumble_events(const SegaModHost *h, uint32_t p) {
  uint32_t hp = 0U, lives = 0U, i;
  Rumble best = {0U, 0U, 0U, 0U};
  const uint32_t silent = st.rumble == 0U || st.menu != 0U || p != 0U ? 1U : 0U;
  uint32_t sfx[4];
  for (i = 0U; i < 4U; ++i) { sfx[i] = g_sfx[i]; g_sfx[i] = 0U; }
  if (silent != 0U) {
    if (g_rumbling != 0U) rumble(h, 0U, 0U, 0U);
    if (g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }   /* the switch's buzz, inside the menu */
    g_rumble_cue = 0U;
    g_prev_hp = 0xFFFFFFFFUL; g_prev_lives = 0xFFFFFFFFUL;   /* a refill or option change while paused is no event: the next frame starts a new baseline */
    return;
  }
  g_rumble_cue = 0U;
  if (g_hold != 0U) { if (--g_hold == 0U) g_hold_prio = 0U; }
  if (g_death_hold != 0U) --g_death_hold;
  if (st.level_idx == 0U || rd(h, HEALTH, 1U, &hp) != 0 || rd(h, LIVES, 1U, &lives) != 0) { g_prev_hp = 0xFFFFFFFFUL; g_prev_lives = 0xFFFFFFFFUL; g_prev_level = 0U; return; }
  if (g_level_cue != 0U) { g_level_cue = 0U; best = (Rumble){36000U, 18000U, 260U, 2U}; }
  if (g_prev_level == st.level_idx && g_prev_hp != 0xFFFFFFFFUL) {
    Rumble e = {0U, 0U, 0U, 0U};
    if ((lives + 1U == g_prev_lives && g_death_hold == 0U) || (hp == 0U && g_prev_hp != 0U)) { e = (Rumble){65535U, 32000U, 700U, 9U}; g_death_hold = 600U; }   /* a lost life: the longest, strongest */
    else if (lives + 1U == g_prev_lives) { /* the same death's own decrement: no second rumble */ }
    else if (hp < g_prev_hp) e = (Rumble){42000U, 60000U, 220U, 6U};                                                                 /* a hit */
    else if (lives == g_prev_lives + 1U && st.lives == 0U) e = (Rumble){12000U, 40000U, 160U, 3U};                                  /* a 1-up (not INFINITE LIVES' own write-back) */
    else if (hp > g_prev_hp && st.invincible == 0U && st.refilled == 0U) e = (Rumble){0U, 26000U, 90U, 2U};                          /* health back */
    if (e.prio > best.prio) best = e;
  }
  g_prev_hp = hp; g_prev_lives = lives; g_prev_level = st.level_idx;
  for (i = 0U; i < SFX_RUMBLES; ++i)
    if ((sfx[k_sfx_id[i] >> 5] >> (k_sfx_id[i] & 31U) & 1U) != 0U && k_sfx_rumble[i].prio > best.prio) best = k_sfx_rumble[i];
  if (st.level_idx == 7U) {   /* the rug ride: the lava wave's rumble, a soft beat every 24 frames (a stronger rumble running in its place skips it) */
    g_ride_t = (g_ride_t + 1U) % 24U;
    if (g_ride_t == 0U && best.prio == 0U) best = (Rumble){14000U, 3000U, 200U, 1U};
  } else g_ride_t = 0U;
  if (best.prio == 0U || best.prio < g_hold_prio) return;
  rumble(h, best.low, best.high, best.ms);
  g_hold_prio = best.prio; g_hold = best.ms / 17U + 1U;
}

/* Frame end: the level in play (latched) and the scene it declares. */
static void classify(const SegaModHost *h) {
  uint32_t palette = 0U, level = 0U, width = 0U;
  const uint32_t ran = st.dispatched;
  st.dispatched = 0U;
  st.level_idx = 0U;
  st.scene_idx = 0U;
  if (rd(h, PALETTE_SET, 4U, &palette) || rd(h, LEVEL, 1U, &level) || rd(h, WIDTH_BLOCKS, 2U, &width)) { st.play_palette = 0xFFFFFFFFUL; return; }
  if (ran != 0U) { st.play_palette = palette; if (palette != START_PALETTE) st.level_palette = palette; }
  else if (st.play_palette == START_PALETTE && palette != START_PALETTE && (st.level_palette == 0xFFFFFFFFUL || st.level_palette == palette)) st.play_palette = palette;   /* the level's fade-in (a new level,
                                                                      or the same one again): the start-up scrolled in on the black set and now only fades the level's own set in. Any other set ends the level */
  else if (palette != st.play_palette) st.play_palette = 0xFFFFFFFFUL;
  if (st.play_palette == 0xFFFFFFFFUL) st.level_palette = 0xFFFFFFFFUL;
  if (st.play_palette == 0xFFFFFFFFUL || level >= LEVEL_CODES || stage_of_code[level] == 0U) return;
  st.level_idx = stage_of_code[level];
  if ((width != 0U && width <= MAX_BLOCKS) || level == RIDE_CODE) st.scene_idx = stage_of_code[level];   /* the rug ride has no block map: its own admission (admit_ride) */
}

/* The game's title menu runs: the screen flag says title, the sword is at the title's x (based at 0xD4; the game sways it. The options screen's is based at 0xB4 and sets the screen flag) and on a row, and the title's countdown moved since the latest frame end. */
static uint32_t title_menu(const SegaModHost *h) {
  uint32_t scr = 1U, sx = 0U, sy = 0U, cur = 9U, count = 0U;
  if (st.level_idx != 0U || rd(h, T_SCREEN, 1U, &scr) || rd(h, T_SWORD_X, 2U, &sx) || rd(h, T_SWORD_Y, 2U, &sy) || rd(h, T_CURSOR, 2U, &cur) || rd(h, T_COUNT, 2U, &count)) return 0U;
  { const uint32_t moved = count != st.title_count ? 1U : 0U; st.title_count = count;
    return scr == 0U && sx >= 0xC0U && sx <= 0xEFU && cur <= 2U && sy == T_SWORD_Y0 + 16U * cur && count != 0U && count <= T_COUNT_FULL && moved != 0U ? 1U : 0U; }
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
    else if (st.cursor == 3U) st.turbo ^= 1U;
    else if (st.cursor == 4U) { st.lives ^= 1U; st.lives_hold = 0U; }
    else if (st.cursor == 5U) { st.apples ^= 1U; st.apples_hold = 0U; }
    else if (st.cursor == 6U) st.invincible ^= 1U;
    else if (confirm != 0U) st.fire = 1U;
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The title menu: the game knows two rows (PRESS START, OPTIONS); LEVEL SELECT is the third. Down on OPTIONS and Up on PRESS START move the game's own cursor (and sword) there; on it, Up and Down are
 * the game's own moves, Left / Right choose the level, and a select button (A, B, C, Start) starts the game with the chosen level (the cursor is put back on PRESS START first). */
static uint32_t title_input(const SegaModHost *h, uint32_t pad, uint32_t edge, uint32_t out) {
  uint32_t cur = 0U;
  if (rd(h, T_CURSOR, 2U, &cur) != 0 || cur > 2U) return out;
  if ((cur == 1U && (edge & BTN_DOWN) != 0U) || (cur == 0U && (edge & BTN_UP) != 0U)) { st.title_op |= 1U | 4U; st.suppress |= pad & (BTN_UP | BTN_DOWN); return out & ~(BTN_UP | BTN_DOWN); }
  if (cur != 2U) return out;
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
  if (st.turbo != 0U && st.level_idx != 0U && (pad & BTN_A) != 0U) {   /* apple turbo: pressed for the first half of every period while held */
    if ((st.turbo_t % TURBO_PERIOD) >= TURBO_PERIOD / 2U) out &= ~BTN_A;
    st.turbo_t = (st.turbo_t + 1U) % TURBO_PERIOD;
  } else st.turbo_t = 0U;
  if ((edge & BTN_START) != 0U && st.level_idx != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

/* Two ASCII digits (the apples) as 0..99, or 100 when they are not digits. */
static uint32_t digits2(uint32_t w) { const uint32_t hi = (w >> 8) & 0xFFU, lo = w & 0xFFU; return hi >= 0x30U && hi <= 0x39U && lo >= 0x30U && lo <= 0x39U ? (hi - 0x30U) * 10U + lo - 0x30U : 100U; }

static void post_input(const SegaModHost *h) {
  uint32_t v = 0U;
  if (st.title_op != 0U && st.title != 0U) {   /* the title menu: written only while the title menu is still detected */
    if ((st.title_op & 2U) != 0U) {
      if (wr(h, SCRIPT, 4U, k_script_pos[st.lsel]) == 0 && wr(h, LEVEL, 1U, k_level_code[st.lsel]) == 0) { (void)wr(h, T_CURSOR, 2U, 0U); (void)wr(h, T_SWORD_Y, 2U, T_SWORD_Y0); g_level_cue = 1U; }
    } else if ((st.title_op & 1U) != 0U) { (void)wr(h, T_CURSOR, 2U, 2U); (void)wr(h, T_SWORD_Y, 2U, T_SWORD_Y0 + 32U); }
    if ((st.title_op & 4U) != 0U) (void)wr(h, T_COUNT, 2U, T_COUNT_FULL);
  }
  st.title_op = 0U;
  if (st.title != 0U) { st.lives_hold = 0U; st.apples_hold = 0U; }   /* a new game starts: its own lives and apples */
  if (st.invincible != 0U) { if (rd(h, NO_DAMAGE, 1U, &v) == 0 && v == 0U && wr(h, NO_DAMAGE, 1U, 0xFFU) == 0) st.inv_set = 1U; }
  else if (st.inv_set != 0U) { (void)wr(h, NO_DAMAGE, 1U, 0U); st.inv_set = 0U; }
  /* infinite lives / apples: the highest value seen in a level is kept; a loss (also during the death and restart that follow a level) is written back */
  if (st.lives != 0U && rd(h, LIVES, 1U, &v) == 0 && v >= 0x30U && v <= 0x39U) {
    if (st.level_idx != 0U && v > st.lives_hold) st.lives_hold = v;
    else if (st.lives_hold != 0U && v < st.lives_hold) (void)wr(h, LIVES, 1U, st.lives_hold);
  }
  if (st.apples != 0U && rd(h, APPLES, 2U, &v) == 0 && digits2(v) < 100U) {
    const uint32_t n = digits2(v);
    if (st.level_idx != 0U && n + 1U > st.apples_hold) st.apples_hold = n + 1U;
    else if (st.apples_hold != 0U && n + 1U < st.apples_hold) { const uint32_t k = st.apples_hold - 1U; (void)wr(h, APPLES, 2U, ((0x30U + k / 10U) << 8) | (0x30U + k % 10U)); }
  }
  if (st.fire != 0U) {
    uint32_t hp = 0U, full = HEALTH_FULL;
    st.fire = 0U;
    if (rd(h, HEALTH_MAX, 1U, &full) != 0 || full == 0U || full > 16U) full = HEALTH_FULL;
    if (rd(h, HEALTH, 1U, &hp) == 0 && hp != 0U && hp <= full && (hp == full || wr(h, HEALTH, 1U, full) == 0)) st.refilled = 1U;   /* never revives, never lowers */
  }
}

static void frame_end(const SegaModHost *h) {
  uint32_t p;
  classify(h);
  p = paused(h);
  st.title = title_menu(h);
  rumble_events(h, p);
  if (st.menu != 0U) { if (p == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (p != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (p == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ the HUD */
/* The HUD's pieces are found in the frame's own sprite table (palette line 3, patterns 0x680..0x7FF, y moved by hud_hide) and grouped by the screen quarter they belong to. Each group is drawn into a fixed
 * rectangle of the picture (all of its pieces fit) and that rectangle is a layer anchored to the same corner: of the picture (CLASSIC) or of the whole presentation (WIDE); at 4:3 both are the original. */
typedef struct HudGroup { int16_t x, y; uint16_t w, h; uint8_t anchor; } HudGroup;
static const HudGroup k_groups[4] = {{8, 4, 144U, 48U, 0U}, {200, 16, 112U, 32U, 2U}, {8, 176, 56U, 40U, 6U}, {224, 184, 88U, 32U, 8U}};
#define HUD_PIX (144U * 48U)
static uint8_t g_hud[4][HUD_PIX * 4U];
typedef struct HudPiece { int16_t x, y; uint8_t w, h; uint16_t attr; } HudPiece;
#define MAX_PIECES 80U
static HudPiece g_pieces[MAX_PIECES];
static uint32_t g_piece_count;

static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }

static void find_pieces(const SegaGenesisFrameView *v) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint32_t idx = 0U, n;
  g_piece_count = 0U;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e;
    uint32_t y, link, attr, tile;
    if (sat + idx * 8U + 8U > 65536U) break;
    e = v->vram + sat + idx * 8U;
    y = rd16(e) & 0x3FFU; link = e[3] & 0x7FU; attr = rd16(e + 4); tile = attr & 0x7FFU;
    if (((attr >> 13) & 3U) == 3U && tile >= 0x680U && y >= 0x180U && y < 0x180U + PICTURE_H && g_piece_count < MAX_PIECES) {   /* exactly what hud_hide moved */
      HudPiece *pc = &g_pieces[g_piece_count++];
      pc->x = (int16_t)((int32_t)(rd16(e + 6) & 0x1FFU) - 128); pc->y = (int16_t)((int32_t)y - 0x180); pc->w = (uint8_t)(((e[2] >> 2) & 3U) + 1U); pc->h = (uint8_t)((e[2] & 3U) + 1U); pc->attr = (uint16_t)attr;
    }
    if (link == 0U || link >= 80U) break;
    idx = link;
  }
}

/* Draws piece `pc` into an RGBA buffer of `bw` x `bh` whose top-left is picture pixel (ox, oy); `cram` (NULL: the frame's line of each row) gives the colours. The first piece drawn on a pixel wins (sprite order). */
static void draw_piece(const HudPiece *pc, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const uint8_t *cram, uint8_t *buf, int32_t bw, int32_t bh, int32_t ox, int32_t oy) {
  const uint32_t attr = pc->attr, pal = (attr >> 13) & 3U, hf = (attr >> 11) & 1U, vf = (attr >> 12) & 1U;
  int32_t cx, cy, px, py;
  for (cx = 0; cx < pc->w; ++cx)
    for (cy = 0; cy < pc->h; ++cy) {
      const uint32_t tile = ((attr & 0x7FFU) + (uint32_t)(cx * pc->h + cy)) & 0x7FFU;
      const int32_t dcx = hf != 0U ? pc->w - 1 - cx : cx, dcy = vf != 0U ? pc->h - 1 - cy : cy;
      for (py = 0; py < 8; ++py)
        for (px = 0; px < 8; ++px) {
          const int32_t sx = vf != 0U ? 7 - py : py, sxx = hf != 0U ? 7 - px : px;
          const uint8_t b = v->vram[(tile * 32U + (uint32_t)sx * 4U + (uint32_t)sxx / 2U) & 0xFFFFU];
          const uint32_t ci = (sxx & 1) != 0 ? (b & 0x0FU) : (uint32_t)(b >> 4);
          const int32_t x = pc->x + dcx * 8 + px - ox, y = pc->y + dcy * 8 + py - oy, line = pc->y + dcy * 8 + py;
          uint8_t rgb[3], *d;
          if (ci == 0U || x < 0 || y < 0 || x >= bw || y >= bh) continue;
          d = buf + ((size_t)y * (size_t)bw + (size_t)x) * 4U;
          if (d[3] != 0U) continue;
          if (cram == NULL) {
            const uint32_t li = line < 0 ? 0U : (uint32_t)line >= v->line_count ? v->line_count - 1U : (uint32_t)line;
            if (vdp->cram_rgb(v->lines[li].cram, pal * 16U + ci, rgb) != 0) continue;
          } else if (vdp->cram_rgb(cram, pal * 16U + ci, rgb) != 0) continue;
          d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
        }
    }
}

static uint32_t group_of(const HudPiece *pc) { return (pc->x >= 160 ? 1U : 0U) + (pc->y >= 112 ? 2U : 0U); }

/* While the pause menu is open the two right-hand groups share one layer (a column the picture's height at the right edge), so the menu has a layer of its own (four layers at most). */
#define COL_X 200
#define COL_W 112U
static uint8_t g_col[COL_W * (uint32_t)PICTURE_H * 4U];

static void draw_hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t merge_right, uint32_t ref) {
  uint32_t g, i, k, col_any = 0U;
  if (merge_right != 0U) for (k = 0U; k < COL_W * (uint32_t)PICTURE_H * 4U; ++k) g_col[k] = 0U;
  for (g = 0U; g < 4U; ++g) {
    const HudGroup *gr = &k_groups[g];
    const uint32_t right = (g & 1U) != 0U && merge_right != 0U ? 1U : 0U;
    uint32_t any = 0U;
    int32_t dx, dy;
    if (g == 2U && g_panel_on != 0U) continue;   /* drawn into the fixed overlay with the left panel (panels below) */
    if (right == 0U) for (k = 0U; k < (uint32_t)gr->w * gr->h * 4U; ++k) g_hud[g][k] = 0U;
    for (i = 0U; i < g_piece_count; ++i)
      if (group_of(&g_pieces[i]) == g) {
        if (right != 0U) draw_piece(&g_pieces[i], v, vdp, NULL, g_col, (int32_t)COL_W, PICTURE_H, COL_X, 0);
        else draw_piece(&g_pieces[i], v, vdp, NULL, g_hud[g], gr->w, gr->h, gr->x, gr->y);
        any = 1U;
      }
    if (right != 0U) { col_any |= any; continue; }
    if (any == 0U) continue;
    dx = (gr->anchor % 3U) == 0U ? gr->x : gr->x + (int32_t)gr->w - PICTURE_W;
    dy = (gr->anchor / 3U) == 0U ? gr->y : gr->y + (int32_t)gr->h - PICTURE_H;
    if (r->overlay_layer_bitmap(g + 1U, gr->anchor, ref, dx, dy, gr->w, gr->h, 0U) != 0 || r->overlay_target(g + 1U) != 0) return;
    (void)r->overlay_bitmap(0, 0, gr->w, gr->h, g_hud[g], (uint32_t)gr->w * 4U);
  }
  if (col_any != 0U && r->overlay_layer_bitmap(2U, 5U, ref, COL_X + (int32_t)COL_W - PICTURE_W, 0, COL_W, PICTURE_H, 0U) == 0 && r->overlay_target(2U) == 0)
    (void)r->overlay_bitmap(0, 0, COL_W, PICTURE_H, g_col, COL_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the pause menu */
#define MENU_W 208
#define MENU_H 150   /* with the HUD layers: 6912 + 25088 + 2240 + 31200 <= 65536 layer pixels */
static uint8_t g_menu[MENU_W * MENU_H * 4];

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
  if (x < 0 || y < 0 || x >= MENU_W || y >= MENU_H) return;
  d = g_menu + ((size_t)y * MENU_W + (size_t)x) * 4U;
  d[0] = (uint8_t)(rgba >> 24); d[1] = (uint8_t)(rgba >> 16); d[2] = (uint8_t)(rgba >> 8); d[3] = (uint8_t)rgba;
}

static void fill(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) { int32_t i, j; for (j = 0; j < h; ++j) for (i = 0; i < w; ++i) put(x + i, y + j, rgba); }

/* Blends `rgba` (straight alpha) over the panel's own pixels (the panel stays as opaque as it was). */
static void tint(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) {
  const uint32_t a = rgba & 0xFFU;
  int32_t i, j, k;
  for (j = y; j < y + h; ++j)
    for (i = x; i < x + w; ++i) {
      uint8_t *d;
      if (i < 0 || j < 0 || i >= MENU_W || j >= MENU_H) continue;
      d = g_menu + ((size_t)j * MENU_W + (size_t)i) * 4U;
      for (k = 0; k < 3; ++k) d[k] = (uint8_t)((d[k] * (255U - a) + ((rgba >> (24 - 8 * k)) & 0xFFU) * a + 127U) / 255U);
    }
}

static int32_t text_w(const char *s, int32_t scale) { int32_t n = 0; while (s[n] != 0) ++n; return n == 0 ? 0 : (n * 6 - 1) * scale; }

static void text(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) {
  for (; *s != 0; ++s, x += 6 * scale) {
    uint32_t gi = 0U;
    int32_t r, c;
    while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *s) ++gi;
    if (k_glyph_chars[gi] == 0) continue;   /* space and anything else: blank */
    for (r = 0; r < 7; ++r)
      for (c = 0; c < 5; ++c)
        if ((k_glyphs[gi][r] >> (4 - c)) & 1U) {
          if (shadow != 0U) fill(x + c * scale + 1, y + r * scale + 1, scale, scale, shadow);
          fill(x + c * scale, y + r * scale, scale, scale, rgba);
        }
  }
}

static void text_center(int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text((MENU_W - text_w(s, scale)) / 2, y, s, scale, rgba, shadow); }

static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const hud_names[3] = {"< WIDE >", "< CLASSIC >", "< OFF >"};
  static const char *const labels[MENU_ITEMS] = {"RESUME", "HUD", "RUMBLE", "APPLE TURBO", "INFINITE LIVES", "INFINITE APPLES", "INVINCIBLE", "REFILL HEALTH"};
  const uint32_t gold = 0xFFD65AFFU, shade = 0x3C1400FFU, white = 0xF4ECD8FFU, dim = 0xB4A0C8FFU;
  char line[40];
  int32_t x, y;
  uint32_t i, n = 0U;
  /* panel: a translucent night-sky gradient, cut corners, a dark / gold / dark-gold frame */
  for (y = 0; y < MENU_H; ++y)
    for (x = 0; x < MENU_W; ++x) {
      const int32_t ex = x < MENU_W - 1 - x ? x : MENU_W - 1 - x, ey = y < MENU_H - 1 - y ? y : MENU_H - 1 - y;
      const uint32_t rr = (uint32_t)(44 - 32 * y / MENU_H), gg = (uint32_t)(18 - 8 * y / MENU_H), bb = (uint32_t)(80 - 40 * y / MENU_H);
      uint32_t c = (rr << 24) | (gg << 16) | (bb << 8) | 0xE6U;
      if (ex + ey < 4) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 4) c = 0x140800FFU;
      else if (ex <= 2 || ey <= 2 || ex + ey <= 6) c = 0xE8B040FFU;
      else if (ex == 3 || ey == 3 || ex + ey == 7) c = 0x8C5A14FFU;
      put(x, y, c);
    }
  text_center(8, "PAUSED", 2, gold, shade);
  if (st.level_idx >= 1U && st.level_idx <= LEVELS) {   /* "STAGE 3  AGRABAH ROOFTOPS" */
    const char *name = k_level_name[st.level_idx - 1U];
    const char *pre = "STAGE ";
    while (*pre != 0) line[n++] = *pre++;
    if (st.level_idx >= 10U) line[n++] = (char)('0' + st.level_idx / 10U);
    line[n++] = (char)('0' + st.level_idx % 10U); line[n++] = ' '; line[n++] = ' ';
    while (*name != 0 && n < sizeof line - 1U) line[n++] = *name++;
    line[n] = 0;
    text_center(26, line, 1, dim, 0U);
  }
  fill(16, 37, MENU_W - 32, 1, 0xE8B040C0U);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 43 + (int32_t)i * 11;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? gold : white;
    const uint32_t on = i == 2U ? st.rumble : i == 3U ? st.turbo : i == 4U ? st.lives : i == 5U ? st.apples : st.invincible;
    const char *value = i == 1U ? hud_names[st.hud] : (i >= 2U && i <= 6U) ? (on != 0U ? "< ON >" : "< OFF >") : i == 7U && st.refilled != 0U ? "FULL" : "";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, 0xE8B04050U); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, gold, shade); }
    text(24, iy, labels[i], 1, col, shade);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, shade);
  }
  fill(16, MENU_H - 19, MENU_W - 32, 1, 0xE8B04080U);
  text_center(MENU_H - 13, "A SELECT   B RESUME", 1, dim, 0U);
  if (r->overlay_layer_bitmap(4U, 4U, 1U, 0, 0, MENU_W, MENU_H, 3U) != 0 || r->overlay_target(4U) != 0) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the title menu's LEVEL SELECT */
/* Drawn with the game's own font: character c is pattern 0x7C0 + c - 0x20 (the game's text routine), in the palette line of the title's own text. The rows are found from the game's OPTIONS text on
 * plane A (which also checks the font): LEVEL SELECT two rows below it, the chosen level two rows further, centred. */
#define FONT_BASE 0x7C0U
#define TITLE_W 256
#define TITLE_H 24
static uint8_t g_title[TITLE_W * TITLE_H * 4];

static uint32_t name_word(const SegaGenesisFrameView *v, uint32_t base, uint32_t pw, uint32_t ph, uint32_t col, uint32_t row) {
  const uint32_t a = (base + 2U * ((row % ph) * pw + col % pw)) & 0xFFFFU;
  return a + 1U < 65536U ? rd16(v->vram + a) : 0U;
}

static void glyph(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, char c, uint32_t pal, int32_t x, int32_t y, int32_t screen_y) {
  const uint32_t tile = FONT_BASE + (uint32_t)(uint8_t)c - 0x20U;
  int32_t px, py;
  if ((uint8_t)c < 0x21U || (uint8_t)c > 0x5FU) return;
  for (py = 0; py < 8; ++py)
    for (px = 0; px < 8; ++px) {
      const uint8_t b = v->vram[(tile * 32U + (uint32_t)py * 4U + (uint32_t)px / 2U) & 0xFFFFU];
      const uint32_t ci = (px & 1) != 0 ? (b & 0x0FU) : (uint32_t)(b >> 4);
      const int32_t line = screen_y + py, dx = x + px, dy = y + py;
      uint8_t rgb[3], *d;
      if (ci == 0U || dx < 0 || dy < 0 || dx >= TITLE_W || dy >= TITLE_H || line < 0) continue;
      if (vdp->cram_rgb(v->lines[(uint32_t)line < v->line_count ? (uint32_t)line : v->line_count - 1U].cram, pal * 16U + ci, rgb) != 0) continue;
      d = g_title + ((size_t)dy * TITLE_W + (size_t)dx) * 4U;
      d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
    }
}

static void draw_title(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const char word[] = "OPTIONS";
  const uint16_t *reg = v->lines[0].registers;
  const uint32_t base = ((uint32_t)reg[2] & 0x38U) << 10U, sz = reg[16];
  const uint32_t pw = (sz & 3U) == 3U ? 128U : (sz & 3U) == 1U ? 64U : 32U, ph = ((sz >> 4) & 3U) == 3U ? 128U : ((sz >> 4) & 3U) == 1U ? 64U : 32U;
  uint32_t row, col, k, pal = 0U, found = 0U, n = 0U;
  int32_t hs = 0, vs = 0, sx, sy, ox;
  char value[24];
  for (row = 0U; row < ph && found == 0U; ++row)
    for (col = 0U; col + 7U <= pw && found == 0U; ++col) {
      for (k = 0U; k < 7U; ++k) if ((name_word(v, base, pw, ph, col + k, row) & 0x7FFU) != FONT_BASE + (uint32_t)(uint8_t)word[k] - 0x20U) break;
      if (k == 7U) { found = 1U; pal = (name_word(v, base, pw, ph, col, row) >> 13) & 3U; break; }
    }
  if (found == 0U) return;
  --row;   /* the loop advanced past the found row */
  if (vdp->read_hscroll(v->vram, reg, 0U, 0U, &hs) != 0 || vdp->read_vscroll(v->lines[0].vsram, reg, 0U, 0U, &vs) != 0) return;
  sx = (((int32_t)(col * 8U) + hs) % (int32_t)(pw * 8U) + (int32_t)(pw * 8U)) % (int32_t)(pw * 8U);
  sy = (((int32_t)(row * 8U) - vs) % (int32_t)(ph * 8U) + (int32_t)(ph * 8U)) % (int32_t)(ph * 8U) + 16;   /* LEVEL SELECT: two rows below OPTIONS */
  if (sx < 32 || sx + 12 * 8 > 32 + TITLE_W || sy + TITLE_H > PICTURE_H) return;
  for (k = 0U; k < (uint32_t)(TITLE_W * TITLE_H * 4); ++k) g_title[k] = 0U;
  ox = sx - 32;
  { const char *t = "LEVEL SELECT"; for (k = 0U; t[k] != 0; ++k) glyph(v, vdp, t[k], pal, ox + (int32_t)k * 8, 0, sy); }
  { const char *t = k_level_name[st.lsel]; value[n++] = '<'; value[n++] = ' '; while (*t != 0) value[n++] = *t++; value[n++] = ' '; value[n++] = '>'; }
  for (k = 0U; k < n; ++k) glyph(v, vdp, value[k], pal, (TITLE_W - (int32_t)n * 8) / 2 + (int32_t)k * 8, 16, sy + 16);
  if (r->overlay_layer_bitmap(1U, 0U, 0U, 32, sy, TITLE_W, TITLE_H, 1U) != 0 || r->overlay_target(1U) != 0) return;
  (void)r->overlay_bitmap(0, 0, TITLE_W, TITLE_H, g_title, TITLE_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ frame admission */
static uint32_t ru16(const uint8_t *ram, uint32_t a) { return ((uint32_t)ram[a & 0xFFFFU] << 8) | (uint32_t)ram[(a + 1U) & 0xFFFFU]; }
static uint32_t ru32(const uint8_t *ram, uint32_t a) { return (ru16(ram, a) << 16) | ru16(ram, a + 2U); }
static int32_t s16(uint32_t v) { return (int32_t)(int16_t)(uint16_t)v; }
/* the signed difference a - b of two values on a circle of n, in [-n/2, n/2) */
static int32_t wrap_diff(int32_t a, int32_t b, int32_t n) { return ((a - b) % n + n + n / 2) % n - n / 2; }

/* The placement: the picture's left offset in a view of 2 * margin extra columns. The view's world columns [pic - left, pic - left + 320 + 2 * margin) must lie in [lo, hi), the left margin `left` may be at most
 * SPRITE_LEFT and the right one, 2 * margin - left, at most SPRITE_RIGHT. Centred when legal, else the legal offset nearest the centre; 1 = no legal placement. Pure: tests drive it exhaustively. */
static int place(int32_t margin, int32_t pic, int32_t lo, int32_t hi, int32_t *left) {
  int32_t min = 2 * margin - SPRITE_RIGHT, max = SPRITE_LEFT;
  if (margin <= 0 || lo >= hi) return 1;
  if (min < 0) min = 0;
  if (max > 2 * margin) max = 2 * margin;
  if (min < pic + PICTURE_W + 2 * margin - hi) min = pic + PICTURE_W + 2 * margin - hi;
  if (max > pic - lo) max = pic - lo;
  if (min > max) return 1;
  *left = margin < min ? min : (margin > max ? max : margin);
  return 0;
}

/* The extended window's world columns for the game's streamed block column b: [16 s, 16 s + 512) with s = b - 4 clamped to [0, width - 32], cut to the level. */
static void stream_window(int32_t b, int32_t width, int32_t *lo, int32_t *hi) {
  int32_t s = b - 4;
  if (s > width - 32) s = width - 32;
  if (s < 0) s = 0;
  *lo = 16 * s;
  *hi = 16 * s + 512 < 16 * width ? 16 * s + 512 : 16 * width;
}

/* The map word of world block (bx, by) from the level map in the frame's work RAM; 1 = outside the map. */
static int map_word(const uint8_t *ram, int32_t bx, int32_t by, int32_t width, int32_t height_px, uint32_t *mw) {
  uint32_t rowp, off;
  if (bx < 0 || by < 0 || bx >= width || by * 16 >= height_px || COPY_MAP_ROWS + (uint32_t)by * 64U + 4U > 65536U) return 1;
  rowp = ru32(ram, COPY_MAP_ROWS + (uint32_t)by * 64U);
  if (rowp < 0xFF0000U || rowp > 0xFFFFFFU) return 1;
  off = rowp - 0xFF0000U + 2U * (uint32_t)bx;
  if (off + 2U > 65536U) return 1;
  *mw = ru16(ram, off);
  return 0;
}

static int32_t floor8(int32_t v) { return v >= 0 ? v / 8 : -((-v + 7) / 8); }

/* The self-check table: (map word, cell of the block) + 1 -> the name-table word the native picture shows for it, or a conflict (the picture shows it with two words). */
#define SC_SLOTS 2048U
#define SC_CONFLICT 0x10000U
static uint32_t sc_key[SC_SLOTS], sc_word[SC_SLOTS];

/* The slot of `key` (inserted empty when `insert` and absent), or SC_SLOTS. */
static uint32_t sc_slot(uint32_t key, uint32_t insert) {
  uint32_t i = (uint32_t)(key * 2654435761U) >> 21, n;
  for (n = 0U; n < SC_SLOTS; ++n, i = (i + 1U) & (SC_SLOTS - 1U)) {
    if (sc_key[i] == key) return i;
    if (sc_key[i] == 0U) {
      if (insert == 0U) return SC_SLOTS;
      sc_key[i] = key; sc_word[i] = SC_CONFLICT << 1;   /* empty */
      return i;
    }
  }
  return SC_SLOTS;
}

typedef struct Probe { const uint8_t *ram, *vram; uint32_t nt; int32_t hs, vs, pic, top, width, height; } Probe;

/* The streamed plane's word at screen (x, y) and the key of the world cell the frame's scroll puts there; 1 = no map cell. */
static int probe(const Probe *p, int32_t x, int32_t y, uint32_t *word, uint32_t *key) {
  const int32_t wx = p->pic + x, wy = p->top + y;
  const uint32_t col = (uint32_t)(((x - p->hs) % 512 + 512) % 512) >> 3, row = (uint32_t)(((y + p->vs) % 256 + 256) % 256) >> 3;
  uint32_t mw = 0U;
  if (wx < 0 || wy < 0 || map_word(p->ram, wx >> 4, wy >> 4, p->width, p->height, &mw) != 0) return 1;
  *word = ru16(p->vram, p->nt + 2U * (row * 64U + col));
  *key = ((mw << 2) | (((uint32_t)wy >> 3) & 1U) << 1 | (((uint32_t)wx >> 3) & 1U)) + 1U;
  return 0;
}

/* The streamed plane beside the picture: every cell whose block and cell the picture also shows, with one word, must hold that word. A row with a cell that does not is served from a window of this frame's own
 * words with those cells corrected; every other row is the VDP's own. 1 when the view leaves the level map. */
static uint8_t g_str_rows[FRAME_ROWS / 8U];
static uint16_t g_fix[4096];
static int32_t g_fix_c0, g_fix_r0;
static uint32_t g_fix_cols, g_fix_rows, g_fixed_cells;
static int repair_streamed(const Probe *p, int32_t left, int32_t right) {
  const int32_t hs = p->hs, vs = p->vs;
  int32_t x, y, c, r;
  uint32_t i, word = 0U, key = 0U;
  for (i = 0U; i < SC_SLOTS; ++i) sc_key[i] = 0U;
  for (i = 0U; i < FRAME_ROWS / 8U; ++i) g_str_rows[i] = 0xFFU;
  g_fixed_cells = 0U;
  for (y = 4; y < PICTURE_H; y += 8)   /* what the native picture shows for each world cell */
    for (x = 4; x < PICTURE_W; x += 8)
      if (probe(p, x, y, &word, &key) == 0 && (i = sc_slot(key, 1U)) < SC_SLOTS) {
        if (sc_word[i] == (SC_CONFLICT << 1)) sc_word[i] = word;
        else if ((sc_word[i] & 0xFFFFU) != word) sc_word[i] |= SC_CONFLICT;
      }
  g_fix_c0 = floor8(-left - hs); g_fix_cols = (uint32_t)(floor8(PICTURE_W + right - 1 - hs) - g_fix_c0 + 1);
  g_fix_r0 = floor8(vs); g_fix_rows = (uint32_t)(floor8(PICTURE_H - 1 + vs) - g_fix_r0 + 1);
  if (g_fix_cols * g_fix_rows > 4096U) return 1;
  for (r = 0; r < (int32_t)g_fix_rows; ++r)
    for (c = 0; c < (int32_t)g_fix_cols; ++c) {
      const uint32_t col = (uint32_t)(((g_fix_c0 + c) % 64 + 64) % 64), row = (uint32_t)(((g_fix_r0 + r) % 32 + 32) % 32);
      uint16_t *out = &g_fix[(uint32_t)r * g_fix_cols + (uint32_t)c];
      *out = (uint16_t)ru16(p->vram, p->nt + 2U * (row * 64U + col));
      x = (g_fix_c0 + c) * 8 + hs + 4; y = (g_fix_r0 + r) * 8 - vs + 4;
      if ((x >= 4 && x < PICTURE_W - 4) || y < 0 || y >= PICTURE_H) continue;
      if (probe(p, x, y, &word, &key) != 0) return 1;   /* the view leaves the level map */
      if ((i = sc_slot(key, 0U)) >= SC_SLOTS || (sc_word[i] & (SC_CONFLICT | (SC_CONFLICT << 1))) != 0U || sc_word[i] == word) continue;
      *out = (uint16_t)sc_word[i]; ++g_fixed_cells;
      for (y -= 4, i = 0U; i < 8U; ++i, ++y) if (y >= 0 && y < PICTURE_H) g_str_rows[y >> 3] &= (uint8_t)~(1U << (y & 7));
    }
  return 0;
}

/* Column 0 of some levels is filler the original never scrolls to (one block repeated down the whole level beside real columns): the view stops after it. */
static int32_t first_column(const uint8_t *ram, int32_t width, int32_t height) {
  uint32_t a = 0U, b = 0U, w = 0U;
  int32_t y, varied = 0;
  if (map_word(ram, 0, 0, width, height, &a) != 0 || map_word(ram, 1, 0, width, height, &b) != 0) return 0;
  for (y = 16; y < height; y += 16) {
    if (map_word(ram, 0, y >> 4, width, height, &w) != 0) break;
    if (w != a) return 0;
    if (map_word(ram, 1, y >> 4, width, height, &w) == 0 && w != b) varied = 1;
  }
  return varied;
}

/* The other plane (not streamed: one name table for the whole level). A screen line whose plane row is in `proven` (the level's own scrolling shows all 64 columns of that row in the native picture) is
 * answered by the VDP's own words. A line of any other row (a band the original never scrolls, so its columns beyond the picture are never shown and may hold anything) is served only when the picture shows
 * that row as ONE repeated word: the margins then continue that word (from the VDP's own cells where they already hold it, else from an authored window of it). Otherwise 1 (the frame is declined). */
static uint8_t g_other_rows[FRAME_ROWS / 8U];
static uint32_t g_band_word[64];   /* per unwrapped band cell row (modulo 64): the band's word, or 0x10000 = not a band */
static uint16_t g_tex_word[TEXTURE_WORDS];   /* the texture strip's words (flips cleared) seen in the picture this frame, one set shared by the strip's rows */
static uint32_t g_tex_count;
static int32_t g_win_c0, g_win_c1, g_win_r0, g_win_r1;   /* the band window's cells (inclusive); c0 > c1 = none */
static uint16_t g_win[4096];

static uint32_t tex_has(uint32_t word) {
  uint32_t i;
  if ((word & 0x7FFU) == 0U) return 0U;   /* tile 0 (empty, whatever its attributes) never belongs to a strip */
  for (i = 0U; i < g_tex_count; ++i) if (g_tex_word[i] == (uint16_t)(word & ~FLIPS)) return 1U;
  return 0U;
}

/* The texture strip's words in the picture (lines showing a texture row that is not proven); 1 = an empty word in the strip, too many words, or no scroll. */
static uint32_t texture_words(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t op, uint32_t nt, uint32_t proven, uint32_t texture) {
  uint32_t y, row, word;
  int32_t x, hs, vs;
  g_tex_count = 0U;
  if (texture == 0U) return 0U;
  for (y = 0U; y < FRAME_ROWS; ++y) {
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, op, y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, op, 0U, &vs) != 0) return 1U;
    row = (uint32_t)((((int32_t)y + vs) % 256 + 256) % 256) >> 3;
    if (((proven >> row) & 1U) != 0U || ((texture >> row) & 1U) == 0U) continue;
    for (x = 0; x < PICTURE_W; x += 8) {
      word = ru16(v->vram, nt + 2U * (row * 64U + ((uint32_t)((x - hs) % 512 + 512) % 512 >> 3)));
      if ((word & 0x7FFU) == 0U) return 1U;   /* an empty cell (tile 0, any attributes) in the strip: not a texture strip */
      if (tex_has(word) == 0U) { if (g_tex_count == TEXTURE_WORDS) return 1U; g_tex_word[g_tex_count++] = (uint16_t)(word & ~FLIPS); }
    }
  }
  return 0U;
}

static uint32_t other_plane(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t op, uint32_t proven, uint32_t texture, int32_t left, int32_t right) {
  const uint16_t *r0 = v->lines[0].registers;
  const uint32_t nt = op != 0U ? ((uint32_t)(r0[4] & 0x07U) << 13) : ((uint32_t)(r0[2] & 0x38U) << 10);
  uint32_t y, i;
  int32_t x, hs, vs;
  if (texture_words(v, vdp, op, nt, proven, texture) != 0U) texture = 0U;   /* no usable texture this frame: those rows take the band rule below */
  for (i = 0U; i < FRAME_ROWS / 8U; ++i) g_other_rows[i] = 0U;
  for (i = 0U; i < 64U; ++i) g_band_word[i] = 0x10000U;
  g_win_c0 = 1; g_win_c1 = 0; g_win_r0 = 0; g_win_r1 = -1;
  for (y = 0U; y < FRAME_ROWS; ++y) {
    uint32_t row, word, need = 0U;
    int32_t cell_row;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, op, y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, op, 0U, &vs) != 0) return 1;
    row = (uint32_t)((((int32_t)y + vs) % 256 + 256) % 256) >> 3;
    if (((proven >> row) & 1U) != 0U) { g_other_rows[y >> 3] |= (uint8_t)(1U << (y & 7U)); continue; }
    if (((texture >> row) & 1U) != 0U) {   /* a texture strip: served when every margin cell continues the strip's texture, else the band rule below */
      for (x = -left; x < PICTURE_W + right; ++x) {
        if (x == 0) x = PICTURE_W;
        if (x >= PICTURE_W + right) break;
        if (tex_has(ru16(v->vram, nt + 2U * (row * 64U + ((uint32_t)((x - hs) % 512 + 512) % 512 >> 3)))) == 0U) break;
      }
      if (x >= PICTURE_W + right) { g_other_rows[y >> 3] |= (uint8_t)(1U << (y & 7U)); continue; }
    }
    word = ru16(v->vram, nt + 2U * (row * 64U + ((uint32_t)((0 - hs) % 512 + 512) % 512 >> 3)));
    for (x = 0; x < PICTURE_W; x += x == PICTURE_W - 8 ? 7 : 8)   /* the band in the picture: one word */
      if (ru16(v->vram, nt + 2U * (row * 64U + ((uint32_t)((x - hs) % 512 + 512) % 512 >> 3))) != word) return 1;
    for (x = -left; x < PICTURE_W + right; ++x) {   /* the margins: already that word? */
      if (x == 0) x = PICTURE_W;
      if (x >= PICTURE_W + right) break;
      if (ru16(v->vram, nt + 2U * (row * 64U + ((uint32_t)((x - hs) % 512 + 512) % 512 >> 3))) != word) { need = 1U; break; }
    }
    if (need == 0U) { g_other_rows[y >> 3] |= (uint8_t)(1U << (y & 7U)); continue; }
    cell_row = floor8((int32_t)y + vs);
    if (g_win_r1 < g_win_r0) { g_win_r0 = cell_row; g_win_r1 = cell_row; g_win_c0 = floor8(-left - hs); g_win_c1 = floor8(PICTURE_W + right - 1 - hs); }
    if (cell_row < g_win_r0) g_win_r0 = cell_row;
    if (cell_row > g_win_r1) g_win_r1 = cell_row;
    if (floor8(-left - hs) < g_win_c0) g_win_c0 = floor8(-left - hs);
    if (floor8(PICTURE_W + right - 1 - hs) > g_win_c1) g_win_c1 = floor8(PICTURE_W + right - 1 - hs);
    if (g_win_r1 - g_win_r0 >= 64 || g_win_c1 - g_win_c0 >= 128 || (g_win_r1 - g_win_r0 + 1) * (g_win_c1 - g_win_c0 + 1) > 4096) return 1;
    i = (uint32_t)cell_row & 63U;   /* the window spans fewer than 64 rows: unique */
    if (g_band_word[i] != 0x10000U && g_band_word[i] != word) return 1;
    g_band_word[i] = word;
  }
  return 0;
}

/* Builds the band window's words (a row that is not a band is never looked up: its lines are answered by the VDP); 1 = nothing to submit. */
static uint32_t band_window(uint32_t *cols, uint32_t *rows) {
  int32_t r, c;
  if (g_win_c0 > g_win_c1 || g_win_r0 > g_win_r1) return 1;
  *cols = (uint32_t)(g_win_c1 - g_win_c0 + 1); *rows = (uint32_t)(g_win_r1 - g_win_r0 + 1);
  for (r = 0; r < (int32_t)*rows; ++r)
    for (c = 0; c < (int32_t)*cols; ++c) g_win[(uint32_t)r * *cols + (uint32_t)c] = (uint16_t)(g_band_word[(uint32_t)(g_win_r0 + r) & 63U] & 0xFFFFU);
  return 0;
}

/* Rule (2): 224 lines, display on, one plane layout on every line, 64 x 32 planes in H40, whole-screen vertical scroll, no window on screen. 0 = steady. */
static uint32_t steady(const SegaGenesisFrameView *v) {
  static const uint8_t same[] = {0U, 2U, 3U, 4U, 5U, 11U, 12U, 13U, 16U, 17U, 18U};
  const uint16_t *r0 = v->lines[0].registers;
  uint32_t y, k;
  for (y = 0U; y < FRAME_ROWS; ++y) {
    const uint16_t *r = v->lines[y].registers;
    if ((r[1] & 0x40U) == 0U) return 1U;   /* display off on a line */
    for (k = 0U; k < sizeof same; ++k) if (r[same[k]] != r0[same[k]]) return 1U;
  }
  return (r0[16] & 0x33U) != 0x01U || (r0[12] & 0x81U) != 0x81U || (r0[11] & 0x04U) != 0U || (r0[17] & 0x9FU) != 0U ||
         !((r0[18] & 0x80U) != 0U ? (uint32_t)(r0[18] & 0x1FU) * 8U >= FRAME_ROWS : (r0[18] & 0x1FU) == 0U) ? 1U : 0U;
}

static uint32_t print_rows(const uint8_t *vram, uint32_t nt) {
  uint32_t h = 0x811C9DC5UL, i;
  for (i = 0U; i < 28U * 64U; ++i) { h ^= ru16(vram, nt + 2U * i); h *= 16777619UL; h &= 0xFFFFFFFFUL; }
  return h;
}

/* The ride's one finite formation: the chasing lava wave, in plane B rows 3 to 19 (the fingerprints fix the layout). These are the only rows of the ride the original never shows in full (43 of
 * 64 columns): the wave's leading (right) side is drawn artwork, its left side a straight cut the original never shows. Every line of those rows must have one horizontal scroll (per-cell-row or
 * full-screen scroll; a per-line scroll that differs inside them declines), and the wave's left side (an empty column of the rows' union followed by a drawn one) must not be presented: not in the
 * left margin and not on the picture's left edge (-margin < x <= 0), not in the right margin (320 <= x < 320 + margin). 1 when the frame is declined. */
#define RIDE_WAVE_R0 3U
#define RIDE_WAVE_R1 19U
static uint32_t ride_edges(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t margin) {
  const uint32_t nt = (uint32_t)(v->lines[0].registers[4] & 0x07U) << 13;
  uint64_t occ = 0U;
  uint32_t y, r, c;
  int32_t hs0 = 0, hs, x;
  for (y = RIDE_WAVE_R0 * 8U; y < RIDE_WAVE_R1 * 8U + 8U; ++y) {
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, y, &hs) != 0) return 1U;
    if (y == RIDE_WAVE_R0 * 8U) hs0 = hs;
    else if (hs != hs0) return 1U;
  }
  for (r = RIDE_WAVE_R0; r <= RIDE_WAVE_R1; ++r)
    for (c = 0U; c < 64U; ++c) if ((ru16(v->vram, nt + 2U * (r * 64U + c)) & 0x7FFU) != 0U) occ |= (uint64_t)1U << c;
  for (c = 0U; c < 64U; ++c)
    if (((occ >> c) & 1U) != 0U && ((occ >> ((c + 63U) & 63U)) & 1U) == 0U) {
      x = ((((int32_t)c * 8 + hs0 + margin) % 512) + 512) % 512 - margin;   /* the left side's screen x, in [-margin, 512 - margin) */
      if ((x > -margin && x <= 0) || (x >= 320 && x < 320 + margin)) return 1U;
    }
  return 0U;
}

/* The rug ride: steady raster, no vertical scroll on either plane, and both planes exactly the ride's texture. The view is centred (the texture repeats: no level end). */
static uint32_t admit_ride(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t margin, int32_t *left) {
  const uint16_t *r0 = v->lines[0].registers;
  uint32_t y, pl, i;
  int32_t vs;
  if (steady(v) != 0U) return SEGA_GEN_REASON_BAD_SCROLL;
  for (y = 0U; y < FRAME_ROWS; ++y)
    for (pl = 0U; pl < 2U; ++pl)
      if (vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, pl, 0U, &vs) != 0 || (vs % 256 + 256) % 256 != 0) return SEGA_GEN_REASON_BAD_SCROLL;
  if (print_rows(v->vram, (uint32_t)(r0[2] & 0x38U) << 10) != RIDE_PRINT_A || print_rows(v->vram, (uint32_t)(r0[4] & 0x07U) << 13) != RIDE_PRINT_B) return SEGA_GEN_REASON_MISMATCH;
  if (margin > SPRITE_RIGHT || margin > SPRITE_LEFT || ride_edges(v, vdp, margin) != 0U) return SEGA_GEN_REASON_MISMATCH;
  for (i = 0U; i < FRAME_ROWS / 8U; ++i) { g_other_rows[i] = 0xFFU; g_str_rows[i] = 0xFFU; }   /* every row of both planes: the VDP's own words */
  g_win_c0 = 1; g_win_c1 = 0; g_win_r0 = 0; g_win_r1 = -1;           /* no band window */
  g_fixed_cells = 0U;
  *left = margin;
  return 0U;
}

/* The frame's admission: 0 and the placement, or the decline reason. */
static uint32_t admit(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t margin, int32_t *left) {
  const uint8_t *ram = v->work_ram;
  const uint16_t *r0;
  uint32_t y, code, pl;
  int32_t hs = 0, vs = 0, h2, v2, cam, camy, pic, top, width, height, b, lo, hi;
  Probe p;
  if (st.scene_idx == 0U) return SEGA_GEN_REASON_UNSUPPORTED_SCENE;
  if (ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count < FRAME_ROWS || v->height != FRAME_ROWS) return SEGA_GEN_REASON_BAD_STATE;
  code = ram[LEVEL];
  if (code == RIDE_CODE && stage_of_code[code] == st.scene_idx) return admit_ride(v, vdp, margin, left);
  width = (int32_t)ru16(ram, WIDTH_BLOCKS); height = (int32_t)ru16(ram, LEVEL_H);
  if (code >= LEVEL_CODES || stage_of_code[code] != st.scene_idx || width <= 0 || width > (int32_t)MAX_BLOCKS || height <= 0) return SEGA_GEN_REASON_BAD_STATE;
  r0 = v->lines[0].registers;
  if (steady(v) != 0U) return SEGA_GEN_REASON_BAD_SCROLL;
  pl = ram[COPY_STREAM_B] != 0U ? 1U : 0U;
  for (y = 0U; y < FRAME_ROWS; ++y) {
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, pl, y, &h2) != 0 || vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, pl, 0U, &v2) != 0) return SEGA_GEN_REASON_BAD_SCROLL;
    if (y == 0U) { hs = h2; vs = v2; }
    else if (h2 != hs || v2 != vs) return SEGA_GEN_REASON_BAD_SCROLL;   /* the streamed plane is one rigid picture */
  }
  cam = s16(ru16(ram, CAM_X)); camy = s16(ru16(ram, CAM_Y));
  { const int32_t dx = cam - s16(ru16(ram, STREAM_COL)), dy = camy - s16(ru16(ram, STREAM_ROW));   /* the game has not streamed this position yet */
    if (dx > STREAM_SLACK || dx < -STREAM_SLACK || dy > STREAM_SLACK || dy < -STREAM_SLACK) return SEGA_GEN_REASON_BAD_SCROLL; }
  pic = cam + 16 + wrap_diff(-hs, cam + 16, 512);
  top = camy + 16 + wrap_diff(vs, camy + 16, 256);
  if (pic - (cam + 16) > CAM_SLACK || pic - (cam + 16) < -CAM_SLACK || top - (camy + 16) > CAM_SLACK || top - (camy + 16) < -CAM_SLACK) return SEGA_GEN_REASON_BAD_SCROLL;
  b = s16(ru16(ram, STREAM_COL)) >> 4;
  stream_window(b, width, &lo, &hi);
  if (lo < 16 && first_column(ram, width, height) != 0) lo = 16;
  if (place(margin, pic, lo, hi, left) != 0) return SEGA_GEN_REASON_MISMATCH;
  if (other_plane(v, vdp, 1U - pl, k_proven_rows[code], k_texture_rows[code], *left, 2 * margin - *left) != 0) return SEGA_GEN_REASON_UNSUPPORTED_SCENE;
  p.ram = ram; p.vram = v->vram; p.nt = pl != 0U ? ((uint32_t)(r0[4] & 0x07U) << 13) : ((uint32_t)(r0[2] & 0x38U) << 10);
  p.hs = hs; p.vs = vs; p.pic = pic; p.top = top; p.width = width; p.height = height;
  if (repair_streamed(&p, *left, 2 * margin - *left) != 0) return SEGA_GEN_REASON_MISMATCH;
  return 0U;
}

/* ---------------------------------------------------------------------------------------- authored side panels (src/panels.c) */
#define FIXED_W 128U
static uint8_t g_fixed[FIXED_W * (uint32_t)PICTURE_H * 4U];
static void panels(const SegaModHost *h, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  const int32_t side = (int32_t)v->side;
  uint32_t i, k;
  int32_t s;
  if (st.menu != 0U || side <= 0 || side >= (int32_t)FIXED_W) return;
  s = aladdin_panels_scene(v, vdp);
  if (s < 0 || aladdin_panels_load(h) == 0U) return;   /* the asset is requested only when a panel screen first appears beside a margin */
  if (st.hud != HUD_OFF)
    for (i = 0U; i < g_piece_count; ++i)   /* the group's pieces must fit the fixed overlay beside the margin, else no panels (the HUD stays as it is) */
      if (group_of(&g_pieces[i]) == 2U && (g_pieces[i].x < 0 || (int32_t)g_pieces[i].x + 8 * (int32_t)g_pieces[i].w > (int32_t)FIXED_W - side)) return;
  for (k = 0U; k < FIXED_W * (uint32_t)PICTURE_H * 4U; ++k) g_fixed[k] = 0U;
  if (st.hud != HUD_OFF)
    for (i = 0U; i < g_piece_count; ++i)
      if (group_of(&g_pieces[i]) == 2U) draw_piece(&g_pieces[i], v, vdp, NULL, g_fixed, (int32_t)FIXED_W, PICTURE_H, -side, 0);
  if (aladdin_panels_left(v, vdp, s, g_fixed, FIXED_W) == 0U || r->overlay_target(0U) != 0) return;
  (void)r->overlay_bitmap(0, 0, FIXED_W, PICTURE_H, g_fixed, FIXED_W * 4U);
  g_panel_on = 1U;
  (void)aladdin_panels_right(r, v, vdp, s, 3U);
}

/* A screen of one steady layout whose planes show, on each line, one colour index in the picture's outermost columns and in both margins: nothing is missing beside it. */
static uint32_t plain_sides(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  const int32_t side = (int32_t)v->side;
  int32_t x;
  uint32_t y;
  if (v->line_count < FRAME_ROWS || v->height != FRAME_ROWS || side > SPRITE_RIGHT || steady(v) != 0U) return 0U;
  for (y = 0U; y < FRAME_ROWS; ++y) {
    const uint32_t c = aladdin_panels_index(v, vdp, 0, y);
    for (x = -side; x < PICTURE_W + side; ++x) {
      if (x == 0) x = PICTURE_W - 1;
      if (aladdin_panels_index(v, vdp, x, y) != c) return 0U;
    }
  }
  return 1U;
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  const SegaGenesisFrameView *v;
  uint32_t served = 0U, plain = 0U;
  if (features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL || features->frame == NULL || features->vdp == NULL) return;
  render = features->render; v = features->frame;
  if (v->vram == NULL || v->lines == NULL || v->line_count == 0U) return;
  if ((v->requested & SEGA_GEN_COMPONENT_SCENERY) != 0U && v->side > 0U) {
    int32_t left = 0;
    const uint32_t reason = admit(v, features->vdp, (int32_t)v->side, &left);
    if (reason != 0U && plain_sides(v, features->vdp) != 0U) {
      uint32_t i;
      for (i = 0U; i < FRAME_ROWS / 8U; ++i) g_str_rows[i] = 0xFFU;
      (void)render->scene("plain-screen", 12U);
      (void)render->view_left(v->side, v->side);
      (void)render->scenery_generic_rows(0U, g_str_rows, FRAME_ROWS, FRAME_ROWS / 8U);
      (void)render->scenery_generic_rows(1U, g_str_rows, FRAME_ROWS, FRAME_ROWS / 8U);
      plain = 1U;
    } else if (reason != 0U) { (void)render->scene("screen", 6U); (void)render->decline(SEGA_GEN_COMPONENT_SCENERY, reason); }   /* its HUD, side panels and menus are declared content */
    else {
      const char *n = scene_name[st.scene_idx - 1U];
      uint32_t len = 0U;
      while (n[len] != 0) ++len;
      (void)render->scene(n, len);
      (void)render->view_left((uint32_t)left, v->side);
      const uint32_t streamed = v->work_ram[COPY_STREAM_B] != 0U ? 1U : 0U;
      uint32_t cols = 0U, rows = 0U;
      (void)render->scenery_generic_rows(streamed, g_str_rows, FRAME_ROWS, FRAME_ROWS / 8U);
      (void)render->scenery_generic_rows(1U - streamed, g_other_rows, FRAME_ROWS, FRAME_ROWS / 8U);
      if (g_fixed_cells != 0U) (void)render->scenery_window(streamed, g_fix_c0, g_fix_r0, g_fix_cols, g_fix_rows, g_fix);
      if (band_window(&cols, &rows) == 0U) (void)render->scenery_window(1U - streamed, g_win_c0, g_win_r0, cols, rows, g_win);
      served = 1U;
    }
  }
  /* the HUD, the menu and the title's LEVEL SELECT: any frame (the HUD is wherever the game draws it) */
  find_pieces(v);
  g_panel_on = 0U;
  if (served == 0U) { aladdin_panels_plain(v, features->vdp, plain); panels(h, render, v, features->vdp); }   /* the authored side panels of the screens without scenery (on a plain screen: its stars) */
  served |= plain;
  if (st.title != 0U) { draw_title(render, v, features->vdp); return; }
  if (st.hud != HUD_OFF && g_piece_count != 0U) draw_hud(render, v, features->vdp, st.menu, st.hud == HUD_WIDE && served != 0U ? 1U : 0U);
  if (st.menu != 0U) draw_menu(h, render);
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  if (host->platform != SEGA_MOD_PLATFORM || host->platform_features == NULL) return 1;
  state_reset(); rumble_forget();   /* the defaults (RUMBLE on) hold before the first reset too; the panels are loaded only when a screen first needs them */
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

/* The `before` hooks only observe. Hook 0 (sfx-note): the game starts sound effect d0 (recorded for the frame end's rumble, presentation only). Hook 1 (stream-dispatch): a level frame ran. */
static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) {
  uint32_t id = 0U;
  (void)state;
  if (hook_id == 1U) { st.dispatched = 1U; return 0; }
  if (hook_id == 0U && h->read(SEGA_GEN_SPACE_M68K_HOOK_REGS, 0U, 4U, &id) == 0 && id < 128U) g_sfx[id >> 5] |= 1UL << (id & 31U);
  return 0;
}

/* The mod state: the options, the menus, the kept values and the level classification (27 big-endian words, 108 bytes). */
static void state_words(uint32_t *w, int out) {
  uint32_t *f[STATE_WORDS] = {&st.hud, &st.turbo, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.fire, &st.refilled, &st.resume_wait, &st.lives, &st.apples, &st.invincible,
                              &st.inv_set, &st.lives_hold, &st.apples_hold, &st.turbo_t, &st.lsel, &st.title, &st.title_count, &st.title_op, &st.dispatched, &st.play_palette, &st.level_idx, &st.scene_idx,
                              &st.rumble, &st.level_palette};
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
  if (v[0] > HUD_OFF || v[1] > 1U || v[2] > 1U || v[3] >= MENU_ITEMS || v[4] > 0xFFU || v[5] > 0xFFU || v[6] > PENDING_FRAMES || v[7] > 1U || v[8] > 1U || v[9] > RESUME_FRAMES || v[10] > 1U ||
      v[11] > 1U || v[12] > 1U || v[13] > 1U || (v[14] != 0U && (v[14] < 0x30U || v[14] > 0x39U)) || v[15] > 100U || v[16] >= TURBO_PERIOD || v[17] >= LEVELS || v[18] > 1U || v[19] > 0xFFFFU || v[20] > 7U || (v[20] != 0U && v[18] == 0U) ||
      v[21] > 1U || (v[18] != 0U && v[23] != 0U) || v[23] > LEVELS || v[24] > LEVELS || (v[24] != 0U && v[24] != v[23]) || (v[23] != 0U && v[22] == 0xFFFFFFFFUL) ||
      v[25] > 1U)
    return 1;
  state_words(v, 0);
  rumble_forget();   /* a restored state starts with no rumble history (nothing of it is guest state) */
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "aladdin-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
