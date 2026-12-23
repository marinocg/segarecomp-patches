/* Dynamite Headdy (Genesis, USA/Europe): widescreen for ONE exact image, ONE native ABI 2 exact-frame provider (strict C11). No ROM edit, no guest code.
 *
 * The picture stays the game's native 320 pixels and the game's own work RAM, VRAM and timing are untouched. The game already keeps 88 pixels of its level valid in the
 * name tables on each side of the picture and draws its sprites up to 64 pixels beside it, so this provider only has to decide WHAT of that may be shown:
 * (1) a scrolling stage is declared as a scene and both planes are answered by the VDP's own words beside the picture (exact cells of the stage, nothing is invented);
 * (2) the picture is placed inside the view so that the view stays inside the stage's fixed ends, and never reaches more than 64 pixels past the picture (the game's
 * and the VDP's sprite limit), at any aspect up to 2:1;
 * (3) whatever is then still beyond a stage's end, and the whole margin of every screen that has nothing beside the picture (one-screen stages, logos, cards), is a drawn
 * theatre CURTAIN (this package's own procedural art, constant colours): no left-over cell and no parked actor is ever visible;
 * (4) the curtain opens when a scrolling stage starts and closes when the game leaves it, before the game loads the next one, so no frame shows a half-loaded margin;
 * (5) the spotlights (the health of Headdy and of a boss) move to the corners of the whole view: found in the frame's own sprite table, drawn with the frame's own tiles and
 * palette, their originals left out (suppress_sprites);
 * (6) a pause menu over the game's own pause: head box, HUD layout, rumble, infinite lives, invincibility, refill, auto attack;
 * (7) A on the title's START GAME / OPTIONS menu opens the game's own STAGE SELECT (the provider presses the game's own button sequence on the pad).
 *
 * Work-RAM facts of this one image: 0xFFE802 is the game mode (0x20 a stage in play, 0x28 the attract demo's stage, 0x1C the change between stages with its step in
 * 0xFFE804: 0 and 4 the old picture, 8 loading, 0xC the new picture; 0x0C the title, step 0x58 its menu), 0xFFE806 is 1 while paused, 0xFFE80A/B the pad,
 * 0xFFE814/18 the picture's left / top world pixel, 0xFFE8AA the room, 0xFFE8EC the lives, 0xFFE8FE how far the stage-select sequence got, 0xFFEE0A the head
 * (0 = Headdy's own, else a multiple of 0x20). Objects are structures of arrays, one page (0x100 bytes) per field and 4 bytes per slot from 0xFFD000: flags, +0x200 hit
 * points (slot 0 is Headdy: 32 is full), +0x400 / +0x500 the VDP position.
 * Guest writes happen only for options the player chooses. With the defaults the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define MODE 0xE802U
#define STEP 0xE804U
#define PAUSE_FLAG 0xE806U
#define CAM_X 0xE814U
#define ROOM 0xE8AAU
#define LIVES 0xE8ECU
#define SEQ_STEP 0xE8FEU
#define HEAD 0xEE0AU
#define OBJ 0xD000U
#define HEALTH 0xD200U
#define OBJ_X 0xD400U
#define OBJ_Y 0xD500U
#define MODE_TITLE 0x0CU
#define MODE_CHANGE 0x1CU
#define MODE_PLAY 0x20U
#define MODE_DEMO 0x28U
#define TITLE_MENU 0x58U
#define HEALTH_FULL 32U
#define LIVES_MAX 99U
#define HEAD_SUIT 0x220U      /* from here on: the flying suits of the shooting stages, not heads */
#define PICTURE_W 320
#define PICTURE_H 224
#define FRAME_ROWS 224U
#define REACH 64              /* the most the view may show past the picture on one side: sprites end there */
#define SIDE_W 64             /* the width of a side layer (curtain and spotlight) */
#define SIDE_W_MAX 96         /* the same on a 256-pixel (H32) screen at 2:1 */
#define NO_END 0x3FFFFFFF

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
#define PENDING_FRAMES 8U   /* a Start press opens the menu only if the game's pause flag is set within this many frames */
#define RESUME_FRAMES 12U   /* after the menu sends Start, a pause flag still set this many frames later reopens the menu */
#define GIVE_FRAMES 90U     /* a chosen head box waits at most this long for a free object slot and a Headdy in play */
#define SEQ_FRAMES 120U     /* the stage-select sequence is given up after this many frames */
#define OPEN_FRAMES 24U     /* the curtain's way, in steps of the opening */
#define CLOSE_STEP 5U       /* steps per frame while it closes: 5 frames (the game leaves 5, into its bonus game, or 7 before it loads) */
#define TURBO_DELAY 10U     /* AUTO ATTACK: frames B is held before it repeats */

/* The scrolling stages: the room, its scene and the first world pixel of each end of its map (0 / NO_END = it does not end there: the map loops or runs on). `line` marks a stage whose
 * plane A scrolls per line: its picture is not at one place, so the camera word alone places it. */
typedef struct Stage { uint8_t room, line; const char *scene; int32_t left, right; } Stage;
static const Stage k_stage[] = {
  {0x00U, 0U, "stage-1-1", 0x100, 0x3F00}, {0x02U, 0U, "stage-2-2", 0x100, 0xD20}, {0x04U, 0U, "stage-4-1", 0x100, 0x620}, {0x0CU, 0U, "stage-2-1", 0x100, 0x700},
  {0x10U, 0U, "stage-3-1", 0x100, 0xA00}, {0x12U, 0U, "stage-3-2", 0x100, NO_END}, {0x16U, 0U, "stage-4-2", 0x1A0, 0x980}, {0x18U, 0U, "stage-4-3", 0x100, 0x660},
  {0x1AU, 0U, "stage-5-2", -NO_END, NO_END}, {0x1EU, 1U, "stage-5-4", 0x100, 0x500}, {0x20U, 0U, "stage-7-1", 0x100, 0x800}, {0x22U, 1U, "stage-8-1", 0x100, 0xB00},
  {0x24U, 0U, "stage-8-2", 0x100, 0x2E0}, {0x26U, 0U, "stage-8-3", 0x100, 0x900}, {0x28U, 0U, "stage-8-4", 0x160, 0x800}, {0x2AU, 0U, "stage-8-5", 0x100, 0x1000},
  {0x2EU, 0U, "stage-9-2", 0x100, NO_END}, {0x32U, 0U, "stage-3-3", 0x100, 0x340}, {0x34U, 0U, "stage-4-4", 0x100, 0x320}, {0x36U, 0U, "stage-5-1", 0x100, 0x360},
  {0x40U, 0U, "opening", 0x200, 0x1140}, {0x46U, 0U, "ending", 0x100, 0x1040}, {0x4AU, 0U, "credits", 0x100, NO_END}, {0x50U, 1U, "stage-6-1", 0, NO_END},
  {0x52U, 0U, "stage-6-2", 0x100, NO_END}, {0x54U, 0U, "stage-6-3", 0x100, 0x1D00}, {0x56U, 1U, "stage-6-4", 0x100, 0x500}};
#define STAGES ((uint32_t)(sizeof k_stage / sizeof k_stage[0]))

/* The game's own stage-select order: the room of each of its 30 entries and the label it shows. */
typedef struct { uint8_t room, label; } Entry;
static const Entry k_entry[30] = {
  {0x3CU, 0x01U}, {0x00U, 0x11U}, {0x0CU, 0x21U}, {0x02U, 0x22U}, {0x06U, 0x23U}, {0x10U, 0x31U},
  {0x12U, 0x32U}, {0x32U, 0x33U}, {0x14U, 0x34U}, {0x04U, 0x41U}, {0x16U, 0x42U}, {0x18U, 0x43U},
  {0x34U, 0x44U}, {0x36U, 0x51U}, {0x1AU, 0x52U}, {0x1CU, 0x53U}, {0x1EU, 0x54U}, {0x50U, 0x61U},
  {0x52U, 0x62U}, {0x54U, 0x63U}, {0x56U, 0x64U}, {0x20U, 0x71U}, {0x22U, 0x81U}, {0x24U, 0x82U},
  {0x26U, 0x83U}, {0x28U, 0x84U}, {0x2AU, 0x85U}, {0x2CU, 0x91U}, {0x2EU, 0x92U}, {0x30U, 0x93U}};

/* The heads the menu hands out (the names are this package's). The secret-bonus head, which leaves the stage, and the three harmful ones are not offered. */
#define HEADS 12U
static const char *const k_head_name[HEADS] = {"HAMMER", "SPEED", "TIME STOP", "SPIKES", "STARS", "GHOST", "TINY", "BOMB", "VACUUM", "PIG SHOT", "TRIPLE", "ORBIT"};
static const uint16_t k_head_id[HEADS] = {0x020U, 0x040U, 0x060U, 0x080U, 0x0A0U, 0x0E0U, 0x100U, 0x120U, 0x140U, 0x160U, 0x1E0U, 0x200U};

/* A head box as the game itself makes one, resting in the air: the two words of each field page from 0xFFD000 on (position and contents are filled in). */
#define BOX_PAGES 23U
static const uint16_t k_box[BOX_PAGES][2] = {{0x8085U, 0U}, {0x18U, 2U}, {1U, 0U}, {7U, 0U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {8U, 0U}, {12U, 0U},
                                             {0x1AU, 0x85DEU}, {0x1AU, 0x85F0U}, {0U, 0x100U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {0U, 0U}, {0x20U, 0U}};
#define BOX_CONTENTS 0xE0FEU   /* + 4 x slot: the head inside */
#define BOX_FIRST 20U          /* the slots a head box is collected from */
#define BOX_LAST 39U

/* The mod state (saved with save states, rewind and replay; reset with the game). */
typedef struct HeaddyModState {
  uint32_t hud;          /* HUD_WIDE, HUD_CLASSIC, HUD_OFF */
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;       /* 0..MENU_ITEMS-1 */
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in a stage waits for the game's pause flag */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
  uint32_t fire;         /* 1: refill the health at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t lives;        /* 0/1: infinite lives */
  uint32_t lives_hold;   /* the lives kept + 1, 0 = none yet */
  uint32_t invincible;   /* 0/1: the health is held full */
  uint32_t rumble;       /* 0/1: rumble the gamepad (on by default) */
  uint32_t turbo;        /* 0/1: AUTO ATTACK */
  uint32_t held;         /* frames B has been held (AUTO ATTACK) */
  uint32_t head;         /* the head shown in the menu, 0..HEADS-1 */
  uint32_t give;         /* 1..GIVE_FRAMES: a head box is wanted, 0 = none */
  uint32_t seq;          /* 1..SEQ_FRAMES: the stage-select sequence runs */
  uint32_t open;         /* the curtain: 0 closed .. OPEN_FRAMES open */
  uint32_t stage;        /* the scrolling stage on the screen, k_stage index + 1, 0 = none */
  uint32_t in_play;      /* the room + 1 while a stage is in play (paused or not), 0 otherwise */
} HeaddyModState;
#define STATE_WORDS 21U
static HeaddyModState st;

static void state_reset(void) {
  uint8_t *p = (uint8_t *)&st;
  uint32_t i;
  for (i = 0U; i < (uint32_t)sizeof st; ++i) p[i] = 0U;
  st.hud = HUD_WIDE;
  st.rumble = 1U;
}

static int rd(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static int wr(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }

static uint32_t stage_of(uint32_t room) { uint32_t i; for (i = 0U; i < STAGES; ++i) if (k_stage[i].room == room) return i + 1U; return 0U; }

/* What a frame with this mode, step and room shows: the scrolling stage (k_stage index + 1) on the screen. While the game leaves a stage (steps 0 and 4) the room word
 * already names the next one, so the stage is the one that was latched. */
static uint32_t shown_stage(uint32_t mode, uint32_t step, uint32_t room, uint32_t latched) {
  if (mode == MODE_PLAY || mode == MODE_DEMO || (mode == MODE_CHANGE && step == 0x0CU)) return stage_of(room);
  if (mode == MODE_CHANGE && step <= 4U) return latched;
  return 0U;
}

static uint32_t leaving(uint32_t mode, uint32_t step) { return mode == MODE_CHANGE && step <= 4U ? 1U : 0U; }

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). */
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_prev_hp = 0xFFFFFFFFUL, g_prev_lives = 0xFFFFFFFFUL, g_prev_head = 0xFFFFFFFFUL, g_prev_room = 0xFFFFFFFFUL;
static uint32_t g_rumbling;       /* 1 while a non-zero request may still be running */

static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}

/* A reset or a loaded state: the remembered words belong to another moment (nothing is replayed from them). */
static void rumble_forget(void) { g_prev_hp = 0xFFFFFFFFUL; g_prev_lives = 0xFFFFFFFFUL; g_prev_head = 0xFFFFFFFFUL; g_prev_room = 0xFFFFFFFFUL; g_rumble_cue = 0U; }

/* The game's events, read at the frame end from the words the package already reads: a hit, a lost life, a new life, a new head. */
static void rumble_events(const SegaModHost *h, uint32_t mode, uint32_t room, uint32_t paused) {
  uint32_t hp = 0U, lives = 0U, head = 0U;
  const uint32_t ok = (mode == MODE_PLAY || mode == MODE_CHANGE) && rd(h, HEALTH, 2U, &hp) == 0 && rd(h, LIVES, 2U, &lives) == 0 && rd(h, HEAD, 2U, &head) == 0 && hp <= HEALTH_FULL && lives <= LIVES_MAX ? 1U : 0U;
  if (st.rumble == 0U || st.menu != 0U || paused != 0U) {   /* silence; the events seen meanwhile are not replayed */
    if (g_rumbling != 0U) rumble(h, 0U, 0U, 0U);
    if (g_rumble_cue != 0U && st.rumble != 0U && st.menu != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }   /* the switch's buzz, inside the menu */
  } else if (ok != 0U && g_prev_lives != 0xFFFFFFFFUL) {
    if (lives + 1U == g_prev_lives) rumble(h, 65535U, 32000U, 600U);                                                                          /* a lost life */
    else if (lives == g_prev_lives + 1U && st.lives == 0U) rumble(h, 12000U, 40000U, 160U);                                                      /* a new life */
    else if (mode == MODE_PLAY && room == g_prev_room && hp < g_prev_hp) rumble(h, 42000U, 60000U, 200U);                                        /* a hit */
    else if (mode == MODE_PLAY && room == g_prev_room && head != g_prev_head && head != 0U && head < HEAD_SUIT) rumble(h, 9000U, 34000U, 110U);   /* a new head */
  }
  g_rumble_cue = 0U;
  if (ok != 0U) { g_prev_hp = hp; g_prev_lives = lives; g_prev_head = head; g_prev_room = room; }
  else rumble_forget();
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
enum { ITEM_RESUME, ITEM_HEAD, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_REFILL, ITEM_TURBO };

static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

/* A head box can be handed out while Headdy wears a head (not a flying suit). */
static uint32_t head_allowed(const SegaModHost *h) { uint32_t v = 0U; return rd(h, HEAD, 2U, &v) == 0 && v < HEAD_SUIT ? 1U : 0U; }

static uint32_t menu_input(const SegaModHost *h, uint32_t pad, uint32_t edge) {
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) != 0U) {
    const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U, back = (edge & BTN_LEFT) != 0U ? 1U : 0U;
    switch (st.cursor) {
      case ITEM_RESUME: if (confirm != 0U) return menu_resume(pad); break;
      case ITEM_HEAD:
        if (confirm == 0U) st.head = back != 0U ? (st.head + HEADS - 1U) % HEADS : (st.head + 1U) % HEADS;
        else if (head_allowed(h) != 0U) { st.give = 1U; return menu_resume(pad); }
        break;
      case ITEM_HUD: st.hud = back != 0U ? (st.hud + 2U) % 3U : (st.hud + 1U) % 3U; break;
      case ITEM_RUMBLE: st.rumble ^= 1U; if (st.rumble != 0U) g_rumble_cue = 1U; break;
      case ITEM_LIVES: st.lives ^= 1U; st.lives_hold = 0U; break;
      case ITEM_INVINCIBLE: st.invincible ^= 1U; break;
      case ITEM_REFILL: if (confirm != 0U) st.fire = 1U; break;
      default: st.turbo ^= 1U; st.held = 0U; break;
    }
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

static uint32_t title_menu(const SegaModHost *h) {
  uint32_t mode = 0U, step = 0U;
  return rd(h, MODE, 2U, &mode) == 0 && rd(h, STEP, 2U, &step) == 0 && mode == MODE_TITLE && step == TITLE_MENU ? 1U : 0U;
}

/* The game's own stage-select sequence: its counter says which button it waits for, so every press is the right one whatever was pressed before. Two frames down,
 * two frames up. The game leaves the menu step on the last press, which ends it. */
static uint32_t sequence_input(const SegaModHost *h) {
  static const uint8_t k_seq[6] = {BTN_C, BTN_A, BTN_LEFT, BTN_RIGHT, BTN_B, BTN_START};
  uint32_t at = 0U, phase;
  if (title_menu(h) == 0U || st.seq >= SEQ_FRAMES || rd(h, SEQ_STEP, 2U, &at) != 0 || at > 5U) { st.seq = 0U; return 0U; }
  phase = st.seq++ & 3U;
  return phase == 1U ? k_seq[at] : 0U;
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  if (st.menu != 0U) { (void)h->input_set(1U, menu_input(h, pad, edge)); return; }
  if (st.seq != 0U) { st.suppress = pad; (void)h->input_set(1U, sequence_input(h)); return; }
  out = pad;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if ((edge & BTN_A) != 0U && title_menu(h) != 0U) {   /* not while the player types the sequence: its second button is A */
    uint32_t at = 1U;
    if (rd(h, SEQ_STEP, 2U, &at) == 0 && at == 0U) { st.seq = 1U; st.suppress |= BTN_A; out &= ~BTN_A; }
  }
  if ((edge & BTN_START) != 0U && st.in_play != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (st.turbo != 0U && st.in_play != 0U && (out & BTN_B) != 0U) {
    if (st.held < TURBO_DELAY + 8U) ++st.held; else st.held = TURBO_DELAY + 1U;
    if (st.held > TURBO_DELAY && st.held <= TURBO_DELAY + 3U) out &= ~BTN_B;   /* three frames up, five down */
  } else st.held = 0U;
  if (out != pad) (void)h->input_set(1U, out);
}

/* Puts a head box beside Headdy, on the side it faces: a free slot of the ones boxes are collected from, filled as the game fills it. Returns 1 when done. */
static uint32_t give_box(const SegaModHost *h) {
  uint32_t slot, v = 0U, x = 0U, y = 0U, flip = 0U, i;
  if (rd(h, OBJ, 2U, &v) != 0 || (v & 0x8000U) == 0U || head_allowed(h) == 0U || rd(h, OBJ_X, 2U, &x) != 0 || rd(h, OBJ_Y, 2U, &y) != 0 || rd(h, OBJ + 2U, 2U, &flip) != 0) return 0U;
  if (x < 0x80U || x > 0x1C0U || y < 0x80U || y > 0x160U) return 0U;
  for (slot = BOX_FIRST; slot <= BOX_LAST; ++slot) if (rd(h, OBJ + 4U * slot, 2U, &v) == 0 && v == 0U) break;
  if (slot > BOX_LAST) return 0U;
  x = (flip & 0x0800U) != 0U ? x - 28U : x + 28U;
  if (x < 0x90U) x = 0x90U;
  if (x > 0x1B0U) x = 0x1B0U;
  for (i = BOX_PAGES; i-- > 0U;) {   /* the flags word last: the box exists only when it is whole */
    const uint32_t at = OBJ + 0x100U * i + 4U * slot, first = i == 4U ? x : i == 5U ? y : k_box[i][0];
    if (wr(h, at + 2U, 2U, k_box[i][1]) != 0) return 0U;
    if (i == 0U && wr(h, BOX_CONTENTS + 4U * slot, 2U, k_head_id[st.head]) != 0) return 0U;
    if (wr(h, at, 2U, first) != 0) return 0U;
  }
  return 1U;
}

static void post_input(const SegaModHost *h) {
  uint32_t v = 0U, mode = 0U, paused = 0U;
  if (rd(h, MODE, 2U, &mode) != 0 || rd(h, PAUSE_FLAG, 2U, &paused) != 0) return;
  if (mode == MODE_TITLE) st.lives_hold = 0U;   /* a new game starts: its own lives */
  /* infinite lives: the highest count seen is kept (two at least, so that the next loss is never the last); a loss is written back */
  if (st.lives != 0U && (mode == MODE_PLAY || mode == MODE_CHANGE) && rd(h, LIVES, 2U, &v) == 0 && v <= LIVES_MAX) {
    if (v + 1U > st.lives_hold) st.lives_hold = v + 1U;
    if (st.lives_hold < 3U) st.lives_hold = 3U;
    if (v + 1U < st.lives_hold) (void)wr(h, LIVES, 2U, st.lives_hold - 1U);
  }
  /* invincible / refill: a health that a hit lowered (and did not empty) is full again: never revives */
  if ((st.invincible != 0U || st.fire != 0U) && mode == MODE_PLAY && rd(h, HEALTH, 2U, &v) == 0 && v != 0U && v <= HEALTH_FULL)
    if ((v == HEALTH_FULL || wr(h, HEALTH, 2U, HEALTH_FULL) == 0) && st.fire != 0U) st.refilled = 1U;
  st.fire = 0U;
  if (st.give != 0U && st.menu == 0U && paused == 0U && st.resume_wait == 0U) {
    if (mode != MODE_PLAY || ++st.give > GIVE_FRAMES || give_box(h) != 0U) st.give = 0U;
  }
}

static void frame_end(const SegaModHost *h) {
  uint32_t mode = 0U, step = 0U, room = 0U, p = 0U, now;
  if (rd(h, MODE, 2U, &mode) != 0 || rd(h, STEP, 2U, &step) != 0 || rd(h, ROOM, 2U, &room) != 0 || rd(h, PAUSE_FLAG, 2U, &p) != 0) return;
  p = p != 0U ? 1U : 0U;
  st.in_play = mode == MODE_PLAY && room <= 0xFEU ? room + 1U : 0U;
  /* the curtain: open towards the stage on the screen, closing while the game leaves it, shut everywhere else */
  now = shown_stage(mode, step, room, st.stage);
  if (now == 0U || now != st.stage) st.open = 0U;
  else if (leaving(mode, step) != 0U) st.open = st.open > CLOSE_STEP ? st.open - CLOSE_STEP : 0U;
  else if (st.open < OPEN_FRAMES) ++st.open;
  st.stage = now;
  rumble_events(h, mode, room, p);
  if (st.menu != 0U) { if (p == 0U || st.in_play == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (p != 0U && st.in_play != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (p == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ layers and text */
static uint32_t g_layers, g_layer_px;   /* at most four layers a frame, sharing 65536 pixels: the two sides, the menu or the title's hint */

static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (g_layers >= 4U || g_layer_px + w * h > 65536U) return 0U;
  if (r->overlay_layer_bitmap(g_layers + 1U, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(g_layers + 1U) != 0) return 0U;
  g_layer_px += w * h;
  return ++g_layers;
}

#define MENU_W 208
#define MENU_H 160   /* with the two side layers: 28672 + 33280 <= 65536 layer pixels */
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

/* A theatre board: deep red, darker towards the bottom, cut corners, a gold frame. */
static void board(void) {
  int32_t x, y;
  for (y = 0; y < g_bh; ++y)
    for (x = 0; x < g_bw; ++x) {
      const int32_t ex = x < g_bw - 1 - x ? x : g_bw - 1 - x, ey = y < g_bh - 1 - y ? y : g_bh - 1 - y;
      const uint32_t rr = (uint32_t)(112 - 64 * y / g_bh), gg = (uint32_t)(16 - 8 * y / g_bh), bb = (uint32_t)(28 - 8 * y / g_bh);
      uint32_t c = (rr << 24) | (gg << 16) | (bb << 8) | 0xF0U;
      if (ex + ey < 4) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 4) c = 0x200008FFU;
      else if (ex <= 2 || ey <= 2 || ex + ey <= 6) c = 0xF0B828FFU;
      else if (ex == 3 || ey == 3 || ex + ey == 7) c = 0x906010FFU;
      put(x, y, c);
    }
}

/* ------------------------------------------------------------------------------------------------------------ the pause menu */
static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const hud_names[3] = {"< WIDE >", "< CLASSIC >", "< OFF >"};
  static const char *const labels[MENU_ITEMS] = {"RESUME", "HEAD BOX", "HUD", "RUMBLE", "INFINITE LIVES", "INVINCIBLE", "REFILL HEALTH", "AUTO ATTACK"};
  const uint32_t gold = 0xFFD848FFU, shade = 0x300008FFU, white = 0xFFF4E0FFU, dim = 0xE8B8A0FFU;
  const uint32_t heads = head_allowed(h);
  char line[24];
  uint32_t i, n = 0U;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  board();
  text_center(8, "INTERMISSION", 2, gold, shade);
  for (i = 0U; i < 30U; ++i)
    if (st.in_play != 0U && k_entry[i].room == st.in_play - 1U) {   /* "SCENE 3-1", as the stage select names it */
      const char *pre = "SCENE ";
      while (*pre != 0) line[n++] = *pre++;
      line[n++] = (char)('0' + (k_entry[i].label >> 4)); line[n++] = '-'; line[n++] = (char)('0' + (k_entry[i].label & 15U)); line[n] = 0;
      text_center(27, line, 1, dim, 0U);
    }
  fill(16, 38, MENU_W - 32, 1, 0xF0B828C0U);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 44 + (int32_t)i * 12;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? gold : white;
    const uint32_t on = i == ITEM_RUMBLE ? st.rumble : i == ITEM_LIVES ? st.lives : i == ITEM_INVINCIBLE ? st.invincible : st.turbo;
    char head[20];
    const char *value = "";
    if (i == ITEM_HEAD) {
      uint32_t k = 0U;
      const char *t = k_head_name[st.head];
      head[k++] = '<'; head[k++] = ' ';
      while (*t != 0 && k < sizeof head - 3U) head[k++] = *t++;
      head[k++] = ' '; head[k++] = '>'; head[k] = 0;
      value = heads != 0U ? head : "NOT HERE";
    } else if (i == ITEM_HUD) value = hud_names[st.hud];
    else if (i == ITEM_REFILL) value = st.refilled != 0U ? "FULL" : "";
    else if (i != ITEM_RESUME) value = on != 0U ? "< ON >" : "< OFF >";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, 0xF0B82850U); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, gold, shade); }
    text(24, iy, labels[i], 1, col, shade);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, shade);
  }
  fill(16, MENU_H - 19, MENU_W - 32, 1, 0xF0B82880U);
  text_center(MENU_H - 13, st.cursor == ITEM_HEAD ? "A HAND IT OUT   B RESUME" : "A SELECT   B RESUME", 1, dim, 0U);
  if (layer_open(r, 4U, 1U, 0, 0, MENU_W, MENU_H, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* The hint below the title's START GAME / OPTIONS box. */
#define HINT_W 104
#define HINT_H 15
static uint8_t g_hint[HINT_W * HINT_H * 4];

static void draw_hint(const SegaGenesisRenderApi *r) {
  g_buf = g_hint; g_bw = HINT_W; g_bh = HINT_H;
  board();
  text_center(4, "A  STAGE SELECT", 1, 0xFFF4E0FFU, 0x300008FFU);
  if (layer_open(r, 0U, 0U, 108, 177, HINT_W, HINT_H, 2U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, HINT_W, HINT_H, g_hint, HINT_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the spotlights */
/* The HUD is two spotlights hanging into the picture, Headdy's at the left and a boss's at the right: each is a 32 x 32 sprite (the lamp, pattern 0x590) with a 32 x 16 sprite below
 * it (the light, whose colour is the health: pattern 0x580 left, 0x588 right). They swing in and out from above. */
typedef struct Piece { int32_t x, y; uint8_t w, h, entry; uint16_t attr; } Piece;
#define MAX_PIECES 8U
static Piece g_pieces[MAX_PIECES];
static uint32_t g_piece_count;

static void find_pieces(const SegaGenesisFrameView *v) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint32_t idx = 0U, n;
  g_piece_count = 0U;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e = v->vram + sat + idx * 8U;
    const uint32_t attr = rd16(e + 4), tile = attr & 0x7FFU, size = e[2] & 15U, link = e[3] & 0x7FU;
    const int32_t x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128, y = (int32_t)(rd16(e) & 0x3FFU) - 128;
    const uint32_t right = x >= PICTURE_W / 2 ? 1U : 0U;
    if (((tile == 0x590U && size == 15U) || (tile == (right != 0U ? 0x588U : 0x580U) && size == 13U)) && y > -48 && y <= 32 && (right != 0U ? x >= PICTURE_W - SIDE_W && x <= PICTURE_W - 32 : x >= 0 && x <= SIDE_W - 32) && g_piece_count < MAX_PIECES) {
      Piece *p = &g_pieces[g_piece_count++];
      p->x = x; p->y = y; p->w = (uint8_t)(((size >> 2) & 3U) + 1U); p->h = (uint8_t)((size & 3U) + 1U); p->entry = (uint8_t)idx; p->attr = (uint16_t)attr;
    }
    if (link == 0U || link >= 80U) break;
    idx = link;
  }
}

/* One-frame ghosts. The game shows some objects for a single frame just outside its own picture, where it creates them, before it moves them to their place or takes them away: unseen at the original
 * aspect, a flash in a margin. A sprite that lies wholly beside the picture is therefore left out until some sprite was near its place in one of the last LOOKBACK frames: a real arrival starts one frame
 * later, a blinking or moving object is not affected. Presentation only, derived from the frames shown; it starts afresh (nothing left out) after a load, a rewind or any other jump. */
#define LOOKBACK 3U
#define RECORDS (LOOKBACK + 1U)
#define SPRITES 80U
#define NEAR_PX 28
#define SKIP_MAX 4U            /* frames the host may leave undrawn without the history being dropped */
static struct { int16_t x[SPRITES], y[SPRITES]; uint32_t n; } g_seen[RECORDS];
static uint32_t g_seen_frames;    /* frames recorded without a jump, at most LOOKBACK */
static uint64_t g_seen_last;      /* the guest frame of the newest record */
static uint32_t g_seen_at;        /* and its place in g_seen */
static uint8_t g_ghost[SPRITES];
static uint32_t g_ghosts;

static void find_ghosts(const SegaGenesisFrameView *v, uint64_t frame) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U, slot = (g_seen_at + 1U) % RECORDS;
  uint32_t idx = 0U, n, count = 0U;
  if (g_seen_frames != 0U && frame == g_seen_last) return;   /* the same frame drawn again: the same answer */
  if (frame - g_seen_last > SKIP_MAX) g_seen_frames = 0U;   /* also a frame number that went back */
  g_ghosts = 0U;
  for (n = 0U; n < SPRITES; ++n) {
    const uint8_t *e = v->vram + sat + idx * 8U;
    const uint32_t link = e[3] & 0x7FU;
    const int32_t x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128, y = (int32_t)(rd16(e) & 0x3FFU) - 128, wide = (int32_t)(((e[2] >> 2) & 3U) + 1U) * 8;
    if (g_seen_frames == LOOKBACK && y > -32 && y < PICTURE_H && ((x + wide <= 0 && x + wide > -REACH) || (x >= PICTURE_W && x < PICTURE_W + REACH))) {
      uint32_t k, i, known = 0U;
      for (k = 1U; k <= LOOKBACK && known == 0U; ++k) {
        const uint32_t from = (slot + RECORDS - k) % RECORDS;
        for (i = 0U; i < g_seen[from].n && known == 0U; ++i) {
          const int32_t dx = x - g_seen[from].x[i], dy = y - g_seen[from].y[i];
          known = dx >= -NEAR_PX && dx <= NEAR_PX && dy >= -NEAR_PX && dy <= NEAR_PX ? 1U : 0U;
        }
      }
      if (known == 0U) g_ghost[g_ghosts++] = (uint8_t)idx;
    }
    g_seen[slot].x[count] = (int16_t)x; g_seen[slot].y[count] = (int16_t)y; ++count;
    if (link == 0U || link >= SPRITES) break;
    idx = link;
  }
  g_seen[slot].n = count; g_seen_last = frame; g_seen_at = slot;
  if (g_seen_frames < LOOKBACK) ++g_seen_frames;
}

/* Draws a piece into the RGBA buffer (w x 224) whose left column is picture column `ox`, with the frame's own palette of each line; the first piece on a pixel wins (sprite order). */
static void draw_piece(const Piece *p, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint8_t *buf, int32_t w, int32_t ox) {
  const uint32_t attr = p->attr, pal = (attr >> 13) & 3U;
  int32_t x, y;
  for (y = 0; y < p->h * 8; ++y)
    for (x = 0; x < p->w * 8; ++x) {
      const int32_t sx = (attr & 0x0800U) != 0U ? p->w * 8 - 1 - x : x, sy = (attr & 0x1000U) != 0U ? p->h * 8 - 1 - y : y, line = p->y + y, dx = p->x + x - ox;
      const uint32_t tile = ((attr & 0x7FFU) + (uint32_t)(sx / 8 * p->h + sy / 8)) & 0x7FFU;
      const uint8_t b = v->vram[tile * 32U + (uint32_t)(sy & 7) * 4U + (uint32_t)(sx & 7) / 2U];
      const uint32_t ci = (sx & 1) != 0 ? (uint32_t)(b & 0x0FU) : (uint32_t)(b >> 4);
      uint8_t rgb[3], *d;
      if (ci == 0U || line < 0 || line >= PICTURE_H || line >= (int32_t)v->line_count || dx < 0 || dx >= w) continue;
      d = buf + ((size_t)line * (size_t)w + (size_t)dx) * 4U;
      if (d[3] != 0U || vdp->cram_rgb(v->lines[line].cram, pal * 16U + ci, rgb) != 0) continue;
      d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
    }
}

/* ------------------------------------------------------------------------------------------------------------ the towers of stage 4-1 */
/* The ground of this stage is a row of towers, 32 pixels wide, that rise and sink on their own: each 16-pixel column of plane A has its own vertical scroll. The VDP holds the scroll of the 20 columns of the original
 * picture only, and it cannot show the partly visible column at the left edge right, so the game covers it with a black strip of seven sprites. A wide view shows more columns and has the strip in its middle.
 * The package therefore names the scroll of the other columns, from the towers' own heights, and leaves the strip out. */
#define TOWER_ROOM 0x04U
#define TOWER_Y 0xD530U        /* 16 towers, four bytes each; they repeat every 512 pixels */
#define TOWERS 16U
#define TOWER_END 0x3A0        /* from here on the ground stands still */
#define COLUMN_FIRST SEGA_GEN_COLUMN_SCROLL_FIRST
#define COLUMNS SEGA_GEN_COLUMN_SCROLL_COUNT
#define PICTURE_COLUMNS 20
static uint8_t g_mask[SPRITES];      /* the strip's sprites, when it is left out */
static uint32_t g_masks;
static uint16_t g_tower[TOWERS];     /* the heights at the last frame drawn: the scroll of a frame can be one step behind the work RAM */
static uint32_t g_tower_known;

/* The scroll of column `n` (0 = the picture's first whole one) for a picture whose left edge is at world pixel `cam`: the game's own rule. */
static int32_t tower_scroll(const uint16_t *y, int32_t cam, int32_t n) {
  if (cam + 16 * (n + 1) > TOWER_END) return 0;
  return 0x1E0 - (int32_t)(int16_t)y[(uint32_t)((((cam + 15) >> 4) + n) >> 1) & (TOWERS - 1U)];
}
static uint32_t tower_matches(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const uint16_t *y, int32_t cam) {
  uint32_t n, same = 0U;
  for (n = 0U; n < PICTURE_COLUMNS; ++n) {
    int32_t shown = 0;
    if (vdp->read_vscroll(v->lines[0].vsram, v->lines[0].registers, 0U, n * 2U, &shown) == 0 && ((shown ^ tower_scroll(y, cam, (int32_t)n)) & 0x3FF) == 0) ++same;
  }
  return same;
}
static void towers(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t cam) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint16_t now[TOWERS];
  const uint16_t *use = now;
  int16_t a[COLUMNS], b[COLUMNS];
  int32_t behind = 0;
  uint32_t i, idx = 0U;
  for (i = 0U; i < TOWERS; ++i) now[i] = (uint16_t)rd16(v->work_ram + TOWER_Y + i * 4U);
  if (r->size >= offsetof(SegaGenesisRenderApi, scenery_column_scroll) + sizeof r->scenery_column_scroll && r->scenery_column_scroll != NULL && vdp->vscroll_is_per_column(v->lines[0].registers) != 0 &&
      vdp->read_vscroll(v->lines[0].vsram, v->lines[0].registers, 1U, 0U, &behind) == 0) {
    if (g_tower_known != 0U && tower_matches(v, vdp, g_tower, cam) > tower_matches(v, vdp, now, cam)) use = g_tower;
    for (i = 0U; i < (uint32_t)COLUMNS; ++i) { a[i] = (int16_t)tower_scroll(use, cam, (int32_t)i + COLUMN_FIRST); b[i] = (int16_t)behind; }
    if (r->scenery_column_scroll(0U, COLUMN_FIRST, a, COLUMNS) == 0 && r->scenery_column_scroll(1U, COLUMN_FIRST, b, COLUMNS) == 0)
      for (i = 0U; i < SPRITES; ++i) {
        const uint8_t *e = v->vram + sat + idx * 8U;
        if (rd16(e + 4) == 0xC490U && (rd16(e + 6) & 0x1FFU) == 128U && (e[2] & 15U) == 7U) g_mask[g_masks++] = (uint8_t)idx;   /* 16 x 32 pixels at x = 0 */
        idx = e[3] & 0x7FU;
        if (idx == 0U || idx >= SPRITES) break;
      }
  }
  for (i = 0U; i < TOWERS; ++i) g_tower[i] = now[i];
  g_tower_known = 1U;
}

/* ------------------------------------------------------------------------------------------------------------ the curtain */
/* The curtain's colour `u` pixels from its inner edge, `x` pixels from the edge of the view, on line `y`: a gold cord, red folds that sway a little, a gold hem with a fringe and a scalloped
 * valance above. A pure function (no palette, no time): the curtain never changes colour or flickers whatever the game shows. */
static uint32_t curtain_rgba(int32_t u, int32_t x, int32_t y) {
  static const uint8_t fold[16] = {30U, 38U, 50U, 64U, 80U, 94U, 100U, 96U, 88U, 78U, 68U, 58U, 48U, 40U, 34U, 28U};   /* percent */
  static const int8_t sway[8] = {0, 1, 2, 2, 1, 0, -1, -1};
  const int32_t s = (x & 31) - 16, drop = 30 - s * s / 16;   /* the valance: 30 lines at the middle of a swag, 14 at its ends */
  uint32_t k, red, green, blue;
  if (y < drop) {
    if (y >= drop - 3) return y == drop - 1 ? 0x906010FFU : 0xF0B828FFU;
    k = 44U + (uint32_t)(((y + s * s / 12) & 7) * 7);
  } else if (u < 3) return u == 0 ? 0x402000FFU : ((y + u) & 3) < 2 ? 0xF0B828FFU : 0xA87018FFU;
  else if (y >= PICTURE_H - 12) return y < PICTURE_H - 9 ? 0xF0B828FFU : (x & 1) == 0 ? 0xC88C20FFU : 0x603808FFU;
  else {
    k = fold[(u + 12 + sway[(y / 14) & 7]) & 15];
    if (y < drop + 5) k = k * 3U / 5U;      /* the valance's shadow */
    if (u == 3) k = k / 2U;                 /* the cord's shadow */
    k = k * (uint32_t)(300 - y / 2) / 300U;
  }
  red = 232U * k / 100U; green = 26U * k / 100U; blue = 34U * k / 100U;
  return (red << 24) | (green << 16) | (blue << 8) | 0xFFU;
}

static uint8_t g_side[2][SIDE_W_MAX * PICTURE_H * 4];

/* One side layer: the spotlight (when it is moved) in front of `cover` pixels of curtain. `right` mirrors it. */
static void draw_side(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t right, int32_t w, int32_t cover, uint32_t hud) {
  uint8_t *buf = g_side[right];
  int32_t x, y;
  uint32_t i, any = cover > 0 || g_ghosts != 0U || g_masks != 0U ? 1U : 0U;   /* the host leaves sprites out only with a drawn layer */
  for (i = 0U; i < (uint32_t)(w * PICTURE_H) * 4U; ++i) buf[i] = 0U;
  if (hud != 0U)
    for (i = 0U; i < g_piece_count; ++i)
      if ((g_pieces[i].x >= PICTURE_W / 2 ? 1U : 0U) == right) { any = 1U; if (st.hud == HUD_WIDE) draw_piece(&g_pieces[i], v, vdp, buf, w, right != 0U ? PICTURE_W - w : 0); }
  if (any == 0U) return;
  if (cover > w) cover = w;
  for (y = 0; y < PICTURE_H; ++y)
    for (x = 0; x < cover; ++x) {
      uint8_t *d = buf + ((size_t)y * (size_t)w + (size_t)(right != 0U ? w - 1 - x : x)) * 4U;
      uint32_t c;
      if (d[3] != 0U) continue;
      c = curtain_rgba(cover - 1 - x, x, y);
      d[0] = (uint8_t)(c >> 24); d[1] = (uint8_t)(c >> 16); d[2] = (uint8_t)(c >> 8); d[3] = 0xFFU;
    }
  if (layer_open(r, right != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, PICTURE_H, 1U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, (uint32_t)w, PICTURE_H, buf, (uint32_t)w * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the view */
/* The world x of the picture's left column in this frame: the camera word of the frame's own work RAM, corrected by plane A's horizontal scroll in the frame's VRAM when that says the picture is a
 * few pixels elsewhere (scroll = 0x200 - camera, modulo the 512-pixel plane). */
static int32_t picture_left(const SegaGenesisFeatures *f, const Stage *s) {
  const SegaGenesisFrameView *v = f->frame;
  const int32_t cam = (int32_t)(int16_t)rd16(v->work_ram + CAM_X);
  int32_t hs = 0, d;
  if (s->line != 0U || v->line_count <= 100U || f->vdp->read_hscroll(v->vram, v->lines[100].registers, 0U, 100U, &hs) != 0) return cam;
  d = ((-hs - cam) % 512 + 512 + 256) % 512 - 256;
  return d >= -16 && d <= 16 ? cam + d : cam;
}

/* How many of the 2 x margin extra columns lie left of the picture: centred, moved so that the view stays inside the stage, and never more than REACH on either side. */
static int32_t placement(const Stage *s, int32_t margin, int32_t cam) {
  int32_t left = margin;
  const int32_t room_left = cam - s->left, room_right = s->right - (cam + PICTURE_W), low = 2 * margin > REACH ? 2 * margin - REACH : 0, high = 2 * margin < REACH ? 2 * margin : REACH;
  if (left < 2 * margin - room_right) left = 2 * margin - room_right;
  if (left > room_left) left = room_left;
  if (left < low) left = low;
  if (left > high) left = high;
  return left;
}

static int32_t clamp0(int32_t v, int32_t top) { return v < 0 ? 0 : v > top ? top : v; }

static void provider_render(const SegaModHost *h) {
  static const uint8_t all_rows[FRAME_ROWS / 8U] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                     0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  uint32_t mode, step, shown, layout, can_hide;
  int32_t m, w, cover_l, cover_r;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->vdp == NULL || (v = f->frame) == NULL) return;
  if (v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count == 0U) return;
  r = f->render;
  g_layers = 0U; g_layer_px = 0U; g_piece_count = 0U; g_masks = 0U;
  can_hide = r->size >= offsetof(SegaGenesisRenderApi, suppress_sprites) + sizeof r->suppress_sprites && r->suppress_sprites != NULL ? 1U : 0U;
  layout = can_hide != 0U ? st.hud : HUD_CLASSIC;   /* a host that cannot leave the originals out keeps them */
  mode = rd16(v->work_ram + MODE); step = rd16(v->work_ram + STEP);
  m = v->side > SIDE_W_MAX ? 0 : (int32_t)v->side;   /* the margin this very frame is produced with; 0 at the original aspect */
  shown = v->width == (uint32_t)PICTURE_W ? shown_stage(mode, step, rd16(v->work_ram + ROOM), st.stage) : 0U;
  cover_l = m; cover_r = m;
  if (shown != 0U) {
    const Stage *s = &k_stage[shown - 1U];
    uint32_t len = 0U;
    while (s->scene[len] != 0) ++len;
    (void)r->scene(s->scene, len);
    (void)r->scenery_generic_rows(0U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    (void)r->scenery_generic_rows(1U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    if (m != 0) {
      const int32_t open = shown == st.stage ? (int32_t)st.open : 0, cam = picture_left(f, s), goal = placement(s, m, cam);
      const int32_t left = m + (goal - m) * open / (int32_t)OPEN_FRAMES, right = 2 * m - left;   /* the picture glides from the centre to its place behind the moving curtain */
      const int32_t shut = (int32_t)OPEN_FRAMES - open;
      const int32_t end_l = clamp0(s->left - (cam - left), left), end_r = clamp0(cam + PICTURE_W + right - s->right, right);
      cover_l = (left * shut * shut + (int32_t)(OPEN_FRAMES * OPEN_FRAMES) - 1) / (int32_t)(OPEN_FRAMES * OPEN_FRAMES);
      cover_r = (right * shut * shut + (int32_t)(OPEN_FRAMES * OPEN_FRAMES) - 1) / (int32_t)(OPEN_FRAMES * OPEN_FRAMES);
      if (cover_l < end_l) cover_l = end_l;
      if (cover_r < end_r) cover_r = end_r;
      (void)r->view_left((uint32_t)left, (uint32_t)m);
      find_pieces(v);
      if (layout != HUD_CLASSIC && g_piece_count != 0U) {
        uint8_t entries[MAX_PIECES];
        uint32_t i;
        for (i = 0U; i < g_piece_count; ++i) entries[i] = g_pieces[i].entry;
        (void)r->suppress_sprites(entries, g_piece_count);
      }
      if (can_hide != 0U && s->room == TOWER_ROOM) towers(r, v, f->vdp, cam);
      if (g_masks != 0U) (void)r->suppress_sprites(g_mask, g_masks);
      if (can_hide != 0U) find_ghosts(v, h->frame);
      if (g_ghosts != 0U) (void)r->suppress_sprites(g_ghost, g_ghosts);
    }
  }
  if (shown == 0U || m == 0 || can_hide == 0U) g_ghosts = 0U;
  if (shown == 0U || m == 0 || k_stage[shown - 1U].room != TOWER_ROOM) g_tower_known = 0U;
  if (m != 0) {
    const uint32_t hud = shown != 0U && layout != HUD_CLASSIC ? 1U : 0U;
    w = m > SIDE_W ? SIDE_W_MAX : SIDE_W;
    draw_side(r, v, f->vdp, 0U, w, cover_l, hud);
    draw_side(r, v, f->vdp, 1U, w, cover_r, hud);
  }
  if (st.menu != 0U) draw_menu(h, r);
  else if (mode == MODE_TITLE && step == TITLE_MENU && st.seq == 0U) draw_hint(r);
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

static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) {
  (void)state; (void)h; (void)hook_id;
  return 0;
}

/* The mod state as STATE_WORDS big-endian words, each with the largest value it can have. */
static void state_words(uint32_t *w, int out) {
  uint32_t *f[STATE_WORDS] = {&st.hud, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.resume_wait, &st.fire, &st.refilled, &st.lives, &st.lives_hold, &st.invincible,
                              &st.rumble, &st.turbo, &st.held, &st.head, &st.give, &st.seq, &st.open, &st.stage, &st.in_play};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}
static const uint32_t k_state_max[STATE_WORDS] = {HUD_OFF, 1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, 1U, 1U, 1U, LIVES_MAX + 1U, 1U,
                                                  1U, 1U, TURBO_DELAY + 8U, HEADS - 1U, GIVE_FRAMES, SEQ_FRAMES, OPEN_FRAMES, STAGES, 0xFFU};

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

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "dynamite-headdy-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
