/* Sonic the Hedgehog (Genesis, USA/Europe REV00), widescreen: every act, the special stage, the title, the demos, the ending and the credits beside the picture, the relocated HUD, a pause menu, rumble and a stage select.
 * Original image SHA-256 46160baa06362c711c9f1a5017cb7371026444936c8af5e93a78996cf32ff2a6. The scenery is rebuilt every frame from the level the running game holds in work RAM: no map, tile or table is stored here. */
#include "src/deluxe.h"

/* Work RAM. */
#define R_CHUNKS 0x0000U      /* 0x52 chunks of 16 x 16 block words */
#define R_LAYOUT 0xA400U      /* 8 rows of 0x80 bytes: 0x40 foreground chunks, 0x40 background chunks */
#define R_BLOCKS 0xB000U      /* four name words each */
#define CHUNK_COUNT 0x52U
#define R_PLAYER 0xD000U
#define R_PLAYER_OBJECT 0xD000U
#define R_LEVEL_OBJECTS 0xD800U /* 96 of 64 bytes */
#define R_LEVEL_OBJECTS_END 0xF000U
#define R_SS_RESULTS_OBJECT 0xD5C0U
#define R_HUD_OBJECT 0xD040U
#define R_SHIELD_OBJECT 0xD180U
#define R_STARS 0xD200U
#define R_SOUND 0xF00AU
#define R_SOUND2 0xF00BU
#define R_MODE 0xF600U
#define R_TITLE_TIME 0xF614U
#define R_PAUSE 0xF63AU
#define R_CAMX 0xF700U
#define R_CAMY 0xF704U
#define R_BGX 0xF708U
#define R_BGY 0xF70CU
#define R_BG2X 0xF710U
#define R_BG_SPLIT 0xF7F0U    /* the background line below which the second background camera counts */
#define R_BOSS_MUSIC 0xF7AAU
#define R_SPEEDS 0xF760U
#define R_RESTART 0xFE02U
#define R_FLASH 0xFE05U
#define R_ZONE 0xFE10U
#define R_ACT 0xFE11U
#define R_LIVES 0xFE12U
#define R_LIVES_DIRTY 0xFE1CU
#define R_RINGS_DIRTY 0xFE1DU
#define R_RINGS 0xFE20U
#define R_TIME 0xFE22U
#define R_SHIELD 0xFE2CU
#define R_INVINCIBLE 0xFE2DU
#define R_SHOES 0xFE2EU
#define R_LAMP 0xFE30U
#define R_EMERALDS 0xFE57U
#define R_SELECT_ON 0xFFE0U

#define P_XPOS 0x08U
#define P_XVEL 0x10U
#define P_TOUCH 0x20U         /* how the object is touched: 0 = not at all, bit 7 = it hurts */
#define P_YPOS 0x0CU          /* of the player's object */
#define P_YVEL 0x12U
#define P_INERTIA 0x14U
#define P_HEIGHT 0x16U
#define P_WIDTH 0x17U
#define P_ANIM 0x1CU
#define P_ANIM_TIME 0x1EU
#define P_STATUS 0x22U
#define P_ROUTINE 0x24U
#define P_LOCK 0x3EU

enum { MODE_TITLE = 0x04, MODE_DEMO = 0x08, MODE_LEVEL = 0x0C, MODE_SPECIAL = 0x10, MODE_ENDING = 0x18, MODE_CREDITS = 0x1C, MODE_SS_RESULTS = 0x7F /* this package's own number */ };

/* ============================================================================================================ the menu */
enum { M_RESUME, M_HUD, M_RUMBLE, M_SPIN, M_MONITOR, M_LIVES, M_INVINCIBLE, M_WARP, ROWS };
static const char *const k_hud_names[] = {"WIDE", "CLASSIC", "OFF"};
enum { G_SHIELD, G_SHOES, G_STARS, G_RINGS, G_LIFE, G_EMERALDS };
static const char *const k_monitor_names[] = {"SHIELD", "SPEED SHOES", "STARS", "50 RINGS", "1 UP", "6 EMERALDS"};
/* The acts in the order they are played, then the special stage. */
#define WARPS 20U
static const char *const k_warp_names[WARPS] = {"GREEN HILL 1", "GREEN HILL 2", "GREEN HILL 3", "MARBLE 1", "MARBLE 2", "MARBLE 3", "SPRING YARD 1", "SPRING YARD 2", "SPRING YARD 3", "LABYRINTH 1", "LABYRINTH 2",
                                                "LABYRINTH 3", "STAR LIGHT 1", "STAR LIGHT 2", "STAR LIGHT 3", "SCRAP BRAIN 1", "SCRAP BRAIN 2", "SCRAP BRAIN 3", "FINAL ZONE", "SPECIAL STAGE"};
static const uint16_t k_warp_act[WARPS] = {0x000U, 0x001U, 0x002U, 0x200U, 0x201U, 0x202U, 0x400U, 0x401U, 0x402U, 0x100U, 0x101U, 0x102U, 0x300U, 0x301U, 0x302U, 0x500U, 0x501U, 0x103U, 0x502U, 0xFFFFU};
static const Row k_rows[ROWS] = {{"RESUME", ROW_RESUME, 0U, 0U, NULL},          {"HUD", ROW_CHOICE, 3U, 0U, k_hud_names},      {"RUMBLE", ROW_TOGGLE, 0U, 1U, NULL},
                                 {"SPIN DASH", ROW_TOGGLE, 0U, 0U, NULL},       {"MONITOR", ROW_ACTION, 6U, 0U, k_monitor_names}, {"INFINITE LIVES", ROW_TOGGLE, 0U, 0U, NULL},
                                 {"INVINCIBLE", ROW_TOGGLE, 0U, 0U, NULL},      {"WARP TO", ROW_LEAVE, WARPS, 0U, k_warp_names}};
static const Theme k_theme = {"SONIC 1", 0x0838B0FFU, 0x58B8F0FFU, 0xF8C020FFU, 0x603800FFU, 0xD88830FFU, 0x884818FFU, 0xFFE040FFU, 0x902000FFU, 0xFFFFFFFFU, 0xFFF060FFU, 0xD8F0FFFFU};

/* st.game: the spin dash's step (SPIN_*); the invincible flag was written; the stage select was asked for on this title; the charge (0 .. SPIN_FULL); a dash is under way;
 * the top speed as the game set it and as the dash raised it (0 = not raised). */
enum { S_SPIN, S_INVINCIBLE_ON, S_SELECTED, S_CHARGE, S_DASH, S_TOP, S_RAISED };
enum { SPIN_NONE, SPIN_CHARGE, SPIN_UNDO, SPIN_GO };
#define SPIN_FULL 0x800U
static const uint32_t k_game_max[GAME_WORDS] = {SPIN_GO, 1U, 1U, SPIN_FULL, 1U, 0xFFFFU, 0xFFFFU, 0U};
enum { CUE_REV = 2, CUE_GO, CUE_WARP };   /* g_cue: what this frame's input did */

static uint32_t mode_of(const SegaModHost *h) { return get(h, R_MODE, 1U); }
static uint32_t in_play(const SegaModHost *h) { return mode_of(h) == MODE_LEVEL ? 1U : 0U; }
static uint32_t paused(const SegaModHost *h) { return get(h, R_PAUSE, 2U) != 0U ? 1U : 0U; }
static uint32_t title_waits(const SegaModHost *h) { const uint32_t t = get(h, R_TITLE_TIME, 2U); return mode_of(h) == MODE_TITLE && t > 8U && t < 0x15AU && get(h, R_HUD_OBJECT, 1U) == 0x0EU && st.game[S_SELECTED] == 0U ? 1U : 0U; }

/* SPIN DASH, as Sonic 2 has it: Down on the ground, then a jump button winds up. Each further press adds a quarter of the full charge, which fades while nothing is pressed; letting go of Down starts it, at 8 to 12 pixels
 * a frame. While it winds up the game sees Down only. */
static uint32_t spin_pad(const SegaModHost *h, uint32_t pad, uint32_t edge, uint32_t out) {
  const uint32_t jump = BTN_A | BTN_B | BTN_C;
  uint32_t *s = &st.game[S_SPIN], *charge = &st.game[S_CHARGE];
  if (*s >= SPIN_UNDO) return out & ~jump;
  if (*s == SPIN_NONE) {
    if (st.opt[M_SPIN] == 0U || (edge & jump) == 0U || (pad & BTN_DOWN) == 0U || paused(h) != 0U || get(h, R_PLAYER + P_ANIM, 1U) != 8U || get(h, R_PLAYER + P_ROUTINE, 1U) != 2U || (get(h, R_PLAYER + P_STATUS, 1U) & 6U) != 0U || get(h, R_PLAYER + P_INERTIA, 2U) != 0U)
      return out;
    *s = SPIN_CHARGE; *charge = 0U;
  } else if (get(h, R_PLAYER + P_ROUTINE, 1U) != 2U || (get(h, R_PLAYER + P_STATUS, 1U) & 2U) != 0U) { *s = SPIN_UNDO; return out & ~jump; }
  else if ((pad & BTN_DOWN) == 0U) { *s = SPIN_GO; return out & ~jump; }
  else if (paused(h) == 0U) {
    *charge -= *charge >> 5;
    if ((edge & jump) != 0U) *charge = *charge + 0x200U < SPIN_FULL ? *charge + 0x200U : SPIN_FULL;
  }
  if ((edge & jump) != 0U && paused(h) == 0U) g_cue = CUE_REV;
  st.suppress |= pad & jump;
  return out & ~(jump | BTN_LEFT | BTN_RIGHT);
}

/* The game lets an enemy's shot hurt a rolling Sonic too. Not a spin dash: shots (and the caterkiller's spiked segments) within reach of it lose their touch. Spikes, fire and other traps keep theirs. */
static void spin_guard(const SegaModHost *h) {
  static const uint8_t shots[] = {0x1FU /* crabmeat */, 0x20U /* ball hog's ball */, 0x23U /* buzz bomber, newtron */, 0x5FU /* bomb */, 0x60U /* orbinaut */, 0x78U /* caterkiller */};
  const uint32_t px = get(h, R_PLAYER + P_XPOS, 2U), py = get(h, R_PLAYER + P_YPOS, 2U);
  uint32_t o, k;
  for (o = R_LEVEL_OBJECTS; o < R_LEVEL_OBJECTS_END; o += 0x40U) {
    const uint32_t id = get(h, o, 1U);
    if (id == 0U || (get(h, o + P_TOUCH, 1U) & 0x80U) == 0U) continue;
    for (k = 0U; k < sizeof shots && shots[k] != id; ++k) {}
    if (k < sizeof shots && ((get(h, o + P_XPOS, 2U) - px + 0x40U) & 0xFFFFU) < 0x80U && ((get(h, o + P_YPOS, 2U) - py + 0x40U) & 0xFFFFU) < 0x80U) (void)wr(h, o + P_TOUCH, 1U, 0U);
  }
}

static uint32_t magnitude(uint32_t v) { return (v & 0x8000U) != 0U ? 0x10000U - v : v; }

static void dash_end(const SegaModHost *h) {
  if (st.game[S_RAISED] != 0U && get(h, R_SPEEDS, 2U) == st.game[S_RAISED]) (void)wr(h, R_SPEEDS, 2U, st.game[S_TOP]);
  st.game[S_DASH] = st.game[S_TOP] = st.game[S_RAISED] = 0U;
}

/* The game cuts whatever is faster than its top speed the moment Sonic stands up, or steers in the air. After a dash the top speed follows him down instead, until he is no faster than the game's own. */
static void dash_follow(const SegaModHost *h) {
  const uint32_t status = get(h, R_PLAYER + P_STATUS, 1U), now = get(h, R_SPEEDS, 2U);
  const uint32_t speed = magnitude(get(h, R_PLAYER + ((status & 2U) != 0U ? P_XVEL : P_INERTIA), 2U));
  if (st.game[S_RAISED] == 0U || now != st.game[S_RAISED]) st.game[S_TOP] = now;   /* the game's own: also when water or speed shoes have just changed it */
  if (get(h, R_PLAYER + P_ROUTINE, 1U) != 2U || (speed <= st.game[S_TOP] && (status & 4U) == 0U)) { dash_end(h); return; }
  st.game[S_RAISED] = speed > st.game[S_TOP] ? speed : st.game[S_TOP];
  if (st.game[S_RAISED] != now) (void)wr(h, R_SPEEDS, 2U, st.game[S_RAISED]);
  if ((status & 4U) != 0U) spin_guard(h);
}

static void spin_write(const SegaModHost *h) {
  const uint32_t s = st.game[S_SPIN], status = get(h, R_PLAYER + P_STATUS, 1U);
  if (in_play(h) == 0U) { st.game[S_SPIN] = SPIN_NONE; st.game[S_DASH] = st.game[S_TOP] = st.game[S_RAISED] = 0U; return; }   /* the next act sets its own speeds */
  if (paused(h) != 0U) return;
  if (s == SPIN_NONE) { if (st.game[S_DASH] != 0U) dash_follow(h); return; }
  if (s == SPIN_CHARGE) {
    if (get(h, R_PLAYER + P_HEIGHT, 1U) == 0x13U) { (void)wr(h, R_PLAYER + P_HEIGHT, 1U, 0x0EU); (void)wr(h, R_PLAYER + P_WIDTH, 1U, 7U); (void)wr(h, R_PLAYER + P_YPOS, 2U, get(h, R_PLAYER + P_YPOS, 2U) + 5U); }
    (void)wr(h, R_PLAYER + P_ANIM, 1U, 2U); (void)wr(h, R_PLAYER + P_LOCK, 2U, 2U);
    if ((h->frame & 1U) == 0U) (void)wr(h, R_PLAYER + P_ANIM_TIME, 1U, 0U);
    if (g_cue == CUE_REV) (void)wr(h, R_SOUND2, 1U, 0xBEU);
    spin_guard(h);
    return;
  }
  st.game[S_SPIN] = SPIN_NONE;
  (void)wr(h, R_PLAYER + P_LOCK, 2U, 0U);
  if (s == SPIN_GO) {   /* go: the game's own rolling state */
    const uint32_t v = 0x800U + 0x80U * (st.game[S_CHARGE] >> 8);
    (void)wr(h, R_PLAYER + P_STATUS, 1U, status | 4U); (void)wr(h, R_PLAYER + P_ANIM, 1U, 2U);
    (void)wr(h, R_PLAYER + P_INERTIA, 2U, (status & 1U) != 0U ? (0x10000U - v) & 0xFFFFU : v);
    (void)wr(h, R_SOUND2, 1U, 0xBCU);
    st.game[S_DASH] = 1U;
    spin_guard(h);
    g_cue = CUE_GO;
  } else if (get(h, R_PLAYER + P_HEIGHT, 1U) == 0x0EU && (status & 4U) == 0U) {   /* interrupted: standing again */
    (void)wr(h, R_PLAYER + P_HEIGHT, 1U, 0x13U); (void)wr(h, R_PLAYER + P_WIDTH, 1U, 9U); (void)wr(h, R_PLAYER + P_YPOS, 2U, (get(h, R_PLAYER + P_YPOS, 2U) - 5U) & 0xFFFFU);
  }
}

static void give(const SegaModHost *h, uint32_t what) {
  const uint32_t status = get(h, R_PLAYER + P_STATUS, 1U);
  uint32_t v;
  if (get(h, R_PLAYER + P_ROUTINE, 1U) >= 6U) return;   /* too late */
  if (what == G_SHIELD) { (void)wr(h, R_SHIELD, 1U, 1U); (void)wr(h, R_SHIELD_OBJECT, 1U, 0x38U); (void)wr(h, R_SOUND, 1U, 0xAFU); }
  else if (what == G_SHOES) {
    if ((status & 0x40U) != 0U) return;   /* not under water */
    (void)wr(h, R_SHOES, 1U, 1U); (void)wr(h, R_PLAYER + 0x34U, 2U, 0x4B0U); (void)wr(h, R_SPEEDS, 2U, 0xC00U); (void)wr(h, R_SPEEDS + 2U, 2U, 0x18U); (void)wr(h, R_SPEEDS + 4U, 2U, 0x80U); (void)wr(h, R_SOUND, 1U, 0xE2U);
  } else if (what == G_STARS) {
    (void)wr(h, R_INVINCIBLE, 1U, 1U); (void)wr(h, R_PLAYER + 0x32U, 2U, 0x4B0U);
    for (v = 0U; v < 4U; ++v) { (void)wr(h, R_STARS + v * 0x40U, 1U, 0x38U); (void)wr(h, R_STARS + v * 0x40U + 0x1CU, 1U, v + 1U); }
    if (get(h, R_BOSS_MUSIC, 1U) == 0U) (void)wr(h, R_SOUND, 1U, 0x87U);
  } else if (what == G_RINGS) { v = get(h, R_RINGS, 2U) + 50U; (void)wr(h, R_RINGS, 2U, v > 999U ? 999U : v); (void)wr(h, R_RINGS_DIRTY, 1U, 1U); (void)wr(h, R_SOUND2, 1U, 0xB5U); }
  else if (what == G_LIFE) { v = get(h, R_LIVES, 1U); if (v < 99U) { (void)wr(h, R_LIVES, 1U, v + 1U); (void)wr(h, R_LIVES_DIRTY, 1U, 1U); (void)wr(h, R_SOUND, 1U, 0x88U); } }
  else { for (v = 0U; v < 6U; ++v) (void)wr(h, R_EMERALDS + 1U + v, 1U, v); (void)wr(h, R_EMERALDS, 1U, 6U); (void)wr(h, R_SOUND, 1U, 0x93U); }
  st.done |= 1U << M_MONITOR;
}

static void warp(const SegaModHost *h, uint32_t to) {
  (void)wr(h, R_LAMP, 1U, 0U);
  if (k_warp_act[to] == 0xFFFFU) { (void)wr(h, R_MODE, 1U, MODE_SPECIAL); return; }   /* the act's own loop sees another mode and leaves */
  (void)wr(h, R_ZONE, 2U, k_warp_act[to]); (void)wr(h, R_RESTART, 2U, 1U);
}

static void on_input(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev; st.prev = pad;
  if (st.seq != 0U) {   /* A held, then Start: the game's own way in */
    out = ++st.seq < 4U ? BTN_A : BTN_A | BTN_START;
    if (st.seq > 7U || mode_of(h) != MODE_TITLE) { st.seq = 0U; out = 0U; }
    st.suppress = pad;
    (void)h->input_set(1U, out);
    return;
  }
  out = menu_pad(k_rows, ROWS, M_RUMBLE, pad, edge, in_play(h));
  if (st.menu == 0U && in_play(h) != 0U && st.resume_wait == 0U) out = spin_pad(h, pad, edge, out);
  if ((edge & BTN_A) != 0U && title_waits(h) != 0U) { st.seq = 1U; st.game[S_SELECTED] = 1U; st.suppress = pad; out = BTN_A; }
  if (out != pad) (void)h->input_set(1U, out);
}

static void on_post_input(const SegaModHost *h) {
  if (st.seq != 0U) (void)wr(h, R_SELECT_ON, 1U, 1U);
  spin_write(h);
  if (in_play(h) == 0U) { st.fire = 0U; return; }
  if (st.fire == M_MONITOR + 1U) give(h, st.opt[M_MONITOR]);
  if (st.fire == M_WARP + 1U) warp(h, st.opt[M_WARP]);
  st.fire = 0U;
  if (st.opt[M_INVINCIBLE] != 0U) { (void)wr(h, R_INVINCIBLE, 1U, 1U); st.game[S_INVINCIBLE_ON] = 1U; }
  else if (st.game[S_INVINCIBLE_ON] != 0U) { if (get(h, R_PLAYER + 0x32U, 2U) == 0U) (void)wr(h, R_INVINCIBLE, 1U, 0U); st.game[S_INVINCIBLE_ON] = 0U; }
  hold_lives(h, st.opt[M_LIVES], R_LIVES);
}

static uint32_t g_seen, g_seen_routine, g_seen_lives, g_seen_shield, g_seen_yvel, g_seen_act;
static void on_frame_end(const SegaModHost *h) {
  const uint32_t play = in_play(h), pause = paused(h), cue = g_cue;
  const uint32_t routine = get(h, R_PLAYER + P_ROUTINE, 1U), lives = get(h, R_LIVES, 1U), shield = get(h, R_SHIELD, 1U), yvel = get(h, R_PLAYER + P_YVEL, 2U), act = get(h, R_ZONE, 2U);
  menu_follow(play, pause);
  if (mode_of(h) != MODE_TITLE) st.game[S_SELECTED] = 0U;
  if (rumble_gate(h, st.opt[M_RUMBLE], pause) != 0U && play != 0U && g_seen != 0U && act == g_seen_act) {
    if (routine == 6U && g_seen_routine < 6U) rumble(h, 60000U, 48000U, 420U);
    else if (routine == 4U && g_seen_routine == 2U) rumble(h, 48000U, 36000U, 220U);
    else if (lives > g_seen_lives && routine == 2U) rumble(h, 12000U, 40000U, 260U);
    else if (shield != 0U && g_seen_shield == 0U) rumble(h, 10000U, 24000U, 120U);
    else if (cue == CUE_GO) rumble(h, 36000U, 20000U, 160U);
    else if (cue == CUE_REV) rumble(h, 9000U, 22000U, 70U);
    else if (routine == 2U && (int16_t)yvel <= -0xA00 && (int16_t)g_seen_yvel > -0x800) rumble(h, 26000U, 14000U, 110U);   /* a spring */
  }
  g_seen = play; g_seen_routine = routine; g_seen_lives = lives; g_seen_shield = shield; g_seen_yvel = yvel; g_seen_act = act;
}

/* ============================================================================================================ the level */
static const uint8_t *g_ram;
static int g_off[2][LINES];    /* the world column of screen column 0 */
static unsigned g_level;       /* the game mode is one that shows a level */
static int g_wrow[2];          /* world cell row - plane cell row */

/* The name word of world cell (cx, cy) of the foreground (0) or background (1) layout; -1 where the layout holds nothing. The map repeats every 2048 lines, as the camera of the wrapping acts does. */
static int world_cell(unsigned plane, int cx, int cy) {
  const uint8_t *ram = g_ram;
  unsigned x, y, chunk, bw, word;
  if (cx < 0 || cx >= 64 * 32) return -1;
  x = (unsigned)cx * 8U; y = (unsigned)cy * 8U & 0x7FFU;
  chunk = ram[R_LAYOUT + plane * 0x40U + (y >> 8) * 0x80U + (x >> 8)] & 0x7FU;
  if (chunk == 0U || chunk > CHUNK_COUNT) return -1;
  bw = u16(ram, R_CHUNKS + (chunk - 1U) * 0x200U + ((y & 0xF0U) + ((x & 0xF0U) >> 4)) * 2U);
  word = u16(ram, R_BLOCKS + (bw & 0x3FFU) * 8U + ((((y >> 3) ^ (bw >> 12)) & 1U) * 2U + (((x >> 3) ^ (bw >> 11)) & 1U)) * 2U);
  return (int)(word ^ (bw & 0x1800U));
}
static int same_cell(int w, unsigned vw) { if (w < 0) w = 0; return (unsigned)w == vw || (((unsigned)w & 0x7FFU) == 0U && (vw & 0x7FFU) == 0U); }

static int near_alias(int v, int ref) { return ref + wrap_to(v - ref + 256, 512) - 256; }

/* Works out where in the level each line of plane `p` lies. A line is only known modulo the 512 pixels of the VDP's plane: the alias next to the camera is right for the foreground; for a background band the game's cameras
 * give the start and the cells of the picture decide. Returns the percentage of the picture's cells that agree with the level. */
static int world_plane(unsigned p) {
  const int cam = p == 0U ? (int)u16(g_ram, R_CAMX) : (int)u16(g_ram, R_BGX), camy = (int)u16(g_ram, p == 0U ? R_CAMY : R_BGY);
  int total = 0, good = 0, full = 0, row0 = 1 << 20, col0 = 0;
  unsigned l;
  g_wrow[p] = floor_div(camy - pl.vs[p][0], 8);
  for (l = 0U; l < LINES; ++l) {
    const int hs = pl.hs[p][l], row = floor_div((int)l + pl.vs[p][l], 8), col = floor_div(-hs, 8);
    int best = -1, k, x, alias;
    if (l != 0U && row == row0 && col == col0) { g_off[p][l] = near_alias(-hs, g_off[p][l - 1U]); continue; }
    row0 = row; col0 = col;
    alias = near_alias(-hs, p == 1U && (int)l + camy >= (int)u16(g_ram, R_BG_SPLIT) ? (int)u16(g_ram, R_BG2X) : cam);
    g_off[p][l] = alias;
    for (k = 0; k < (p == 0U ? 1 : 9) && best < 20; ++k) {
      const int off = alias + 512 * ((k & 1) != 0 ? (k + 1) / 2 : -(k / 2));
      int n = 0;
      if (off < -512) continue;
      for (x = 1; x < 40; x += 2) n += same_cell(world_cell(p, floor_div(off, 8) + x, row + g_wrow[p]), plane_word(p, l, col + x, row));
      if (n > best) { best = n; g_off[p][l] = off; }
    }
    good += best; total += 20;
    for (x = 1; x < 40; x += 2) if ((plane_word(p, l, col + x, row) & 0x7FFU) != 0U) ++full;
  }
  return full * 10 < total && g_level == 0U ? 0 : good * 100 / total;   /* an empty plane says nothing where no level is certain */
}
static int world_serve(unsigned plane, unsigned l) { (void)plane; (void)l; return 1; }
static int world_key(unsigned plane, unsigned l) { return (pl.hs[plane][l] + g_off[plane][l]) / 8; }
static unsigned world_word(unsigned plane, unsigned l, int p) {
  const int row = floor_div((int)l + pl.vs[plane][l], 8), w = world_cell(plane, p + world_key(plane, l), row + g_wrow[plane]);
  return w >= 0 ? (unsigned)w : plane == 1U ? plane_word(1U, l, p, row) : 0U;   /* a background beyond its map repeats */
}
static const Source k_world = {world_serve, world_key, world_word};

/* The camera's last place in each act (zones 0 to 5, four act slots; the ending): the picture's place in the view depends on nothing else, so that a boss that locks the screen does not move it. 0 = centred. */
static const uint16_t k_range[7][4] = {{0x24BF, 0x1EBF, 0x2960, 0}, {0x19BF, 0x10AF, 0x202F, 0x15C0}, {0x17BF, 0x17BF, 0x1800, 0}, {0x1FBF, 0x1FBF, 0x2000, 0}, {0x22C0, 0x28C0, 0x2C00, 0}, {0x21C0, 0x1E40, 0x26C0, 0}, {0x900, 0x900, 0, 0}};

/* ============================================================================================================ the frame */
static void hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const HudPiece k[] = {{0, 8, 4, 2, 0x6CA, 0}, {32, 8, 4, 2, 0x6E2, 0}, {64, 8, 4, 2, 0x6EA, 0}, {0, 24, 4, 2, 0x6DA, 0}, {40, 24, 4, 2, 0x6F2, 0}, {0, 40, 4, 2, 0x6D2, 0}, {32, 40, 1, 2, 0x6CA, 0}, {48, 40, 3, 2, 0x6FA, 0},
                               {0, 200, 2, 2, 0x7D4, 0}, {16, 200, 4, 2, 0x7D8, 0}};
  const unsigned warn = u16(g_ram, R_RINGS) == 0U && (g_ram[R_FLASH] & 8U) == 0U ? 1U : 0U;
  unsigned i;
  if (g_ram[R_HUD_OBJECT] != 0x21U) return;
  hud_clear();
  for (i = 0U; i < sizeof k / sizeof k[0]; ++i) {
    HudPiece p = k[i];
    if (warn != 0U && (i == 5U || i == 6U || (i == 3U && g_ram[R_TIME + 1U] == 9U))) p.line = 1U;   /* the labels flash red */
    hud_piece(v, vdp, &p, 0);
  }
  hud_show(r, st.opt[M_HUD], 16);
}

/* ============================================================================================================ the special stage's maze */
/* The special stage's maze is sprites, and the game only builds the sprites of the blocks inside its own 320 px view (it computes the screen position of a 16 x 16 window of 24 px blocks into a position
 * buffer and culls each block against the picture). The blocks that would be visible in the widescreen margins are therefore never drawn by the game. This reconstructs them: the game's own position
 * grid is extended to more cells (positions are linear in the cell index before one rounding, so the extension is exact and is verified against all 256 buffered positions of the frame, otherwise nothing is
 * added), the sprite pieces of each block type come from the game's own mapping tables (read from the cartridge through the declared `m68k.rom` ranges; the game's sprite table of the frame is the witness that must agree
 * with them), and the pieces that reach into the margins are submitted as one virtual-sprite set whose art is the frame's own VRAM/CRAM; pieces beyond the host's 64 commands are composited into overlay layers.
 * Nothing is remembered between frames and no game art or mapping byte is stored here. */
#define SS_SCRX 0xF700U         /* words: the stage camera (the same variables as the level camera) */
#define SS_SCRY 0xF704U
#define SS_ANGLE 0xF780U        /* word: the rotation angle; its high byte (low 2 bits cleared) indexes the sine table */
#define SS_POSBUF 0x8000U       /* 16 x 16 x (x word, y word): the screen position of every block of the window, relative to the picture centre */
#define SS_LAYOUT_STRIDE 128U   /* the maze layout (one byte per block, 128 x 128) starts at work RAM 0 */
#define SS_TYPE_MAX 0x4EU       /* block types above this are not drawn */
#define SS_ITEMS 0x4000U        /* the game's item table: per block type 8 bytes, the mapping pointer (long), the mapping frame (word) and the art-tile base (word) */
#define SS_BLOCK 24
#define SS_MAX_PIECES 4U
#define SS_SAT_MAX 80U
typedef struct { int x, y; unsigned w, h, tile; } SsSprite;              /* screen px / px / name-table-style tile word */
typedef struct { uint8_t n; int16_t x[SS_MAX_PIECES], y[SS_MAX_PIECES]; uint8_t wc[SS_MAX_PIECES], hc[SS_MAX_PIECES]; uint16_t tile[SS_MAX_PIECES]; } SsType;   /* pieces relative to the block centre */
typedef struct { uint8_t type; int cx, cy; } SsCell;
static SsType g_sstype[SS_TYPE_MAX + 1U];
static uint8_t g_ssstate[SS_TYPE_MAX + 1U];   /* this frame: 0 not read yet, 1 pieces from the game's mapping (n may be 0: a blank type), 2 not readable */
static SsSprite g_sat[SS_SAT_MAX];
static SsCell g_sscell[256];
static GenesisVirtualSpriteSet g_vset;
static struct { GenesisVirtualSprite s; int dist; } g_cand[512];

static int ss_x(int c, int s, int dx, int dy, int j) { return floor_div(c * dx - s * dy + j * c * SS_BLOCK, 256); }
static int ss_y(int c, int s, int dx, int dy, int j) { return floor_div(s * dx + c * dy + j * s * SS_BLOCK, 256); }

/* Finds the sine/cosine pair (the game's table values) and offsets that reproduce the 256 buffered block positions exactly; 0 on success. */
static int ss_fit(const uint8_t *ram, int *s_out, int *c_out, int *dx0, int *dy0) {
  const int scrx = (int)u16(ram, SS_SCRX), scry = (int)u16(ram, SS_SCRY);
  const int x00 = (int16_t)u16(ram, SS_POSBUF), x015 = (int16_t)u16(ram, SS_POSBUF + 15U * 4U);
  const int y00 = (int16_t)u16(ram, SS_POSBUF + 2U), y015 = (int16_t)u16(ram, SS_POSBUF + 15U * 4U + 2U);
  const int c0 = ((x015 - x00) * 256) / (15 * SS_BLOCK), s0 = ((y015 - y00) * 256) / (15 * SS_BLOCK);
  int s, c, i, j;
  *dx0 = -180 - scrx % SS_BLOCK;
  *dy0 = -180 - scry % SS_BLOCK;
  for (s = s0 - 3; s <= s0 + 3; ++s)
    for (c = c0 - 3; c <= c0 + 3; ++c) {
      int ok = 1;
      for (i = 0; i < 16 && ok; ++i)
        for (j = 0; j < 16; ++j) {
          const unsigned o = SS_POSBUF + (unsigned)(i * 16 + j) * 4U;
          if (ss_x(c, s, *dx0, *dy0 + SS_BLOCK * i, j) != (int16_t)u16(ram, o) || ss_y(c, s, *dx0, *dy0 + SS_BLOCK * i, j) != (int16_t)u16(ram, o + 2U)) { ok = 0; break; }
        }
      if (ok) { *s_out = s; *c_out = c; return 0; }
    }
  return 1;
}

static unsigned ss_read_sat(const SegaGenesisFrameView *v) {
  const unsigned base = ((unsigned)v->lines[0].registers[5] & 0x7EU) << 9;
  unsigned link = 0U, n = 0U;
  do {
    const uint8_t *e = v->vram + ((base + link * 8U) & 0xFFFFU);
    const unsigned size = e[2] & 0xFU;
    g_sat[n].y = (int)((((unsigned)e[0] << 8) | e[1]) & 0x3FFU) - 128;
    g_sat[n].x = (int)((((unsigned)e[6] << 8) | e[7]) & 0x1FFU) - 128;
    g_sat[n].w = (((size >> 2) & 3U) + 1U) * 8U;
    g_sat[n].h = ((size & 3U) + 1U) * 8U;
    g_sat[n].tile = ((unsigned)e[4] << 8) | e[5];
    link = e[3] & 0x7FU;
    ++n;
  } while (link != 0U && n < SS_SAT_MAX);
  return n;
}

/* The mapping data of the block types (SEG-152-T018, ADR 0321). The game keeps, per block type, a pointer to a sprite-mapping table, a frame and an art-tile base in its item table (work RAM); the mapping bytes are in the
 * cartridge, which the provider reads through the declared `m68k.rom` ranges of mod.toml (the only bytes the host materialises). The ranges below are the SAME ranges (byte offsets into the effective image); a
 * pointer or frame outside them is never read (the host would fault the callback): the type is then simply unavailable and the blocks of that type are left out. The record FORMAT (a word offset table, a piece count,
 * 5-byte pieces: y, size, tile word, x) is generic Genesis mapping layout; no mapping byte is stored in this repository. */
#define SS_ROM_RANGES 4U
static const uint32_t k_ss_rom[SS_ROM_RANGES][2] = {{40850U, 40914U}, {60160U, 60199U}, {112908U, 114612U}, {181604U, 181732U}};   /* [begin, end) */

static int ss_rom_get(const SegaModHost *host, uint32_t a, unsigned width, unsigned *out) {
  uint32_t value = 0U;
  for (unsigned i = 0U; i < SS_ROM_RANGES; ++i)
    if (a >= k_ss_rom[i][0] && a + width <= k_ss_rom[i][1]) {
      if (host->read == NULL || host->read(SEGA_GEN_SPACE_M68K_ROM, a, width, &value) != SEGA_MOD_OK) return 1;
      *out = (unsigned)value;
      return 0;
    }
  return 1;
}

/* The pieces of block type `t` from the game's own tables: 0 and out->n pieces (0 = the frame has no piece: a blank type), or 1 when the pointer, the frame or a piece is not readable (never a guess). */
static int ss_rom_type(const SegaModHost *host, const uint8_t *ram, unsigned t, SsType *out) {
  const unsigned ot = SS_ITEMS + t * 8U;
  const uint32_t ptr = (((uint32_t)u16(ram, ot) << 16) | u16(ram, ot + 2U)) & 0xFFFFFFU;
  const unsigned frame = u16(ram, ot + 4U), art = u16(ram, ot + 6U);
  unsigned first, off, cnt, q, y, size, th, tl, x;
  uint32_t a;
  out->n = 0U;
  if (ptr == 0U || (ptr & 1U) != 0U) return 1;
  if (ss_rom_get(host, ptr, 2U, &first) != 0 || (first & 1U) != 0U || frame >= first / 2U) return 1;   /* the offset table is `first / 2` words long */
  if (ss_rom_get(host, ptr + 2U * frame, 2U, &off) != 0) return 1;
  a = ptr + off;
  if (ss_rom_get(host, a, 1U, &cnt) != 0 || cnt > SS_MAX_PIECES) return 1;
  for (q = 0U; q < cnt; ++q) {
    const uint32_t b = a + 1U + 5U * q;
    if (ss_rom_get(host, b, 1U, &y) != 0 || ss_rom_get(host, b + 1U, 1U, &size) != 0 || ss_rom_get(host, b + 2U, 1U, &th) != 0 || ss_rom_get(host, b + 3U, 1U, &tl) != 0 || ss_rom_get(host, b + 4U, 1U, &x) != 0) return 1;
    out->x[q] = (int16_t)(int8_t)x;
    out->y[q] = (int16_t)(int8_t)y;
    out->wc[q] = (uint8_t)(((size >> 2) & 3U) + 1U);
    out->hc[q] = (uint8_t)((size & 3U) + 1U);
    out->tile[q] = (uint16_t)(((th << 8) | tl) + art);
  }
  out->n = (uint8_t)cnt;
  return 0;
}

/* The pieces of block type `t` for this frame (read once, kept in g_sstype); NULL when the type is not readable. */
static const SsType *ss_type(const SegaModHost *host, const uint8_t *ram, unsigned t) {
  if (t == 0U || t > SS_TYPE_MAX) return NULL;
  if (g_ssstate[t] == 0U) g_ssstate[t] = ss_rom_type(host, ram, t, &g_sstype[t]) == 0 ? 1U : 2U;
  return g_ssstate[t] == 1U ? &g_sstype[t] : NULL;
}

/* The sprite table the game built this frame is a WITNESS of the mapping, not its source: the game emits the pieces of its blocks in cell order, so the sprites that follow (after at most a few leading sprites of other
 * objects) must be exactly the mapping's pieces of the blocks it drew, in that order (same position, size and tile word), for as long as both sequences last (the table may run out first: the game's own limit). Any
 * difference, or a block whose mapping cannot be read, refuses the frame: nothing is ever drawn from a frame the game's own tables contradict. 0 when consistent. */
static int ss_witness(const SegaModHost *host, const uint8_t *ram, unsigned nsat, unsigned ncell) {
  for (unsigned p0 = 0U; p0 < 8U; ++p0) {
    unsigned p = p0, k, ok = 1U;
    for (k = 0U; k < ncell && ok != 0U && p < nsat; ++k) {
      const SsType *ty = ss_type(host, ram, g_sscell[k].type);
      if (ty == NULL) return 1;
      for (unsigned q = 0U; q < ty->n && p < nsat; ++q, ++p) {
        const SsSprite *sp = &g_sat[p];
        if (sp->x != g_sscell[k].cx + ty->x[q] || sp->y != g_sscell[k].cy + ty->y[q] || sp->w != (unsigned)ty->wc[q] * 8U || sp->h != (unsigned)ty->hc[q] * 8U || sp->tile != ty->tile[q]) { ok = 0U; break; }
      }
    }
    if (ok != 0U) return 0;
    if (p0 + 1U >= nsat) break;
  }
  return 1;
}

/* Pieces beyond the host's 64 virtual-sprite commands are composited into RGBA overlay layers instead (the sprite ABI is unchanged). A piece's pixel is exactly what a hardware sprite shows (column-major tiles,
 * flips, palette line, colour 0 transparent, the clip of a straddling piece). The overlay is drawn above every sprite, so the overlay set is closed under the game's stacking: a piece is moved into it too when it
 * overlaps an overlay piece that the game draws beneath it (earlier = on top). One layer per side, at most 256 x 256 each and 65,536 pixels together; when that does not hold the frame falls back to the farthest
 * pieces being dropped (never a fault). */
static int ss_px(const SegaGenesisFrameView *v, const GenesisVirtualSprite *sp, int cx, int cy, uint8_t o[4]) {
  const unsigned w = (unsigned)sp->width_cells * 8U, h = (unsigned)sp->height_cells * 8U;
  const unsigned px = (unsigned)cx, py = (unsigned)cy;
  const unsigned sx = sp->h_flip != 0U ? w - 1U - px : px, sy = sp->v_flip != 0U ? h - 1U - py : py;
  const unsigned tile = ((unsigned)sp->tile_index + (sx >> 3) * (unsigned)sp->height_cells + (sy >> 3)) & 0x7FFU;
  const uint8_t b = v->vram[(tile * 32U + (sy & 7U) * 4U + ((sx & 7U) >> 1)) & 0xFFFFU];
  const unsigned idx = (sx & 1U) == 0U ? (unsigned)(b >> 4) : (unsigned)(b & 15U);
  const int gx = sp->x + cx, gy = sp->y + cy;
  if (idx == 0U) return 0;
  if (sp->has_clip != 0U && (gx < sp->clip_x || gx >= sp->clip_x + (int)sp->clip_w || gy < sp->clip_y || gy >= sp->clip_y + (int)sp->clip_h)) return 0;
  {
    const unsigned c = (unsigned)sp->palette * 16U + idx, word = ((unsigned)v->lines[0].cram[c * 2U] << 8) | v->lines[0].cram[c * 2U + 1U];
    o[0] = (uint8_t)(((word >> 1) & 7U) * 255U / 7U); o[1] = (uint8_t)(((word >> 5) & 7U) * 255U / 7U); o[2] = (uint8_t)(((word >> 9) & 7U) * 255U / 7U); o[3] = 255U;
  }
  return 1;
}

/* The part of a piece that can show: its box cut to the presented extent [lo, hi) x [0, height) and to its clip. 0 when nothing of it can show. */
static int ss_visible(const GenesisVirtualSprite *sp, int lo, int hi, int height, int box[4]) {
  int x0 = sp->x, y0 = sp->y, x1 = sp->x + sp->width_cells * 8, y1 = sp->y + sp->height_cells * 8;
  if (sp->has_clip != 0U) {
    if (x0 < sp->clip_x) x0 = sp->clip_x;
    if (y0 < sp->clip_y) y0 = sp->clip_y;
    if (x1 > sp->clip_x + (int)sp->clip_w) x1 = sp->clip_x + (int)sp->clip_w;
    if (y1 > sp->clip_y + (int)sp->clip_h) y1 = sp->clip_y + (int)sp->clip_h;
  }
  if (x0 < lo) x0 = lo;
  if (x1 > hi) x1 = hi;
  if (y0 < 0) y0 = 0;
  if (y1 > height) y1 = height;
  box[0] = x0; box[1] = y0; box[2] = x1; box[3] = y1;
  return x1 > x0 && y1 > y0;
}

static uint8_t g_ovr[256U * 256U * 4U];
static uint8_t g_ov[512];   /* 1: the piece goes to the overlay */

/* One side's overlay layer from the listed pieces (ascending game order; composited lowest-priority first so the first command wins). 0 on success, 1 when the layer cannot hold them (nothing submitted). */
static int ss_layer_side(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, unsigned side, int lo, int hi, unsigned ncand, unsigned *pixels, int submit) {
  int bx0 = 1 << 20, by0 = 1 << 20, bx1 = -(1 << 20), by1 = -(1 << 20), box[4];
  unsigned k, cw, ch;
  for (k = 0U; k < ncand; ++k) {
    if (g_ov[k] == 0U || (side == 0U) != (g_cand[k].s.x < 160)) continue;
    if (!ss_visible(&g_cand[k].s, lo, hi, (int)v->height, box)) continue;
    if (box[0] < bx0) bx0 = box[0];
    if (box[1] < by0) by0 = box[1];
    if (box[2] > bx1) bx1 = box[2];
    if (box[3] > by1) by1 = box[3];
  }
  if (bx1 <= bx0 || by1 <= by0) return 0;
  cw = (unsigned)(bx1 - bx0);
  ch = (unsigned)(by1 - by0);
  if (cw > 256U || ch > 256U || *pixels + cw * ch > 65536U) return 1;
  *pixels += cw * ch;
  if (submit == 0) return 0;
  for (unsigned z = 0U; z < cw * ch * 4U; ++z) g_ovr[z] = 0U;
  for (k = ncand; k > 0U; --k) {
    const GenesisVirtualSprite *sp = &g_cand[k - 1U].s;
    if (g_ov[k - 1U] == 0U || (side == 0U) != (sp->x < 160) || !ss_visible(sp, lo, hi, (int)v->height, box)) continue;
    for (int gy = box[1]; gy < box[3]; ++gy)
      for (int gx = box[0]; gx < box[2]; ++gx) {
        uint8_t o[4];
        if (ss_px(v, sp, gx - sp->x, gy - sp->y, o)) { uint8_t *d = &g_ovr[((unsigned)(gy - by0) * cw + (unsigned)(gx - bx0)) * 4U]; d[0] = o[0]; d[1] = o[1]; d[2] = o[2]; d[3] = o[3]; }
      }
  }
  if (r->overlay_layer_bitmap(side + 1U, 0U, 1U, bx0 - lo, by0, cw, ch, 0U) != 0 || r->overlay_target(side + 1U) != 0 || r->overlay_bitmap(0, 0, cw, ch, g_ovr, cw * 4U) != 0) return 1;
  return 0;
}

/* Chooses the overlay set (the farthest pieces beyond the command limit, closed under the game's stacking) and submits it; 0 when the sprites that remain fit the command limit and the overlay carries the rest. */
static int ss_overflow_overlay(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, unsigned ncand, int lo, int hi) {
  unsigned a, b, n_ov = 0U, pixels = 0U, changed;
  int ba[4], bb[4];
  for (a = 0U; a < ncand; ++a) g_ov[a] = 0U;
  while (ncand - n_ov > GENESIS_VSPRITE_MAX) {
    unsigned far = ncand;
    for (a = 0U; a < ncand; ++a) if (g_ov[a] == 0U && (far == ncand || g_cand[a].dist >= g_cand[far].dist)) far = a;
    g_ov[far] = 1U;
    ++n_ov;
  }
  do {   /* a sprite the game draws above an overlay piece it overlaps would end up beneath it */
    changed = 0U;
    for (a = 0U; a < ncand; ++a) {
      if (g_ov[a] != 0U || !ss_visible(&g_cand[a].s, lo, hi, (int)v->height, ba)) continue;
      for (b = a + 1U; b < ncand; ++b) {
        if (g_ov[b] == 0U || !ss_visible(&g_cand[b].s, lo, hi, (int)v->height, bb)) continue;
        if (ba[0] < bb[2] && bb[0] < ba[2] && ba[1] < bb[3] && bb[1] < ba[3]) { g_ov[a] = 1U; ++n_ov; changed = 1U; break; }
      }
    }
  } while (changed != 0U);
  if (ss_layer_side(r, v, 0U, lo, hi, ncand, &pixels, 0) != 0 || ss_layer_side(r, v, 1U, lo, hi, ncand, &pixels, 0) != 0) return 1;   /* both sides fit: nothing is submitted otherwise */
  pixels = 0U;
  if (ss_layer_side(r, v, 0U, lo, hi, ncand, &pixels, 1) != 0 || ss_layer_side(r, v, 1U, lo, hi, ncand, &pixels, 1) != 0) return 1;
  return 0;
}

/* Submits the maze blocks that reach into the margins as virtual sprites (presentation space). Silent on any doubt: the frame then simply has no maze in its margins, as before. */
static void ss_margin_maze(const SegaModHost *host, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const uint8_t *ram, unsigned left_px, unsigned margin_px) {
  const int right_px = (int)(2U * margin_px - left_px), lpx = (int)left_px;
  const int scrx = (int)u16(ram, SS_SCRX), scry = (int)u16(ram, SS_SCRY);
  int s, c, dx0, dy0, i, j;
  unsigned nsat, ncell = 0U, ncand = 0U, n, q;
  if (margin_px == 0U || v->lines == NULL || v->vram == NULL) return;
  if (ss_fit(ram, &s, &c, &dx0, &dy0) != 0) return;
  /* the blocks the game drew: its own 16 x 16 window, culled against the picture exactly as the game does (position + 0x120 in [0x70, 0x1D0), position + 0xF0 in [0x70, 0x170)) */
  for (i = 0; i < 16; ++i)
    for (j = 0; j < 16; ++j) {
      const unsigned o = SS_POSBUF + (unsigned)(i * 16 + j) * 4U;
      const int px = (int16_t)u16(ram, o), py = (int16_t)u16(ram, o + 2U);
      const unsigned t = ram[(((unsigned)(scry / SS_BLOCK + i)) * SS_LAYOUT_STRIDE + (unsigned)(scrx / SS_BLOCK + j)) & 0xFFFFU];
      if (t == 0U || t > SS_TYPE_MAX || px < -176 || px >= 176 || py < -128 || py >= 128) continue;
      g_sscell[ncell].type = (uint8_t)t;
      g_sscell[ncell].cx = px + 160;
      g_sscell[ncell].cy = py + 112;
      ++ncell;
    }
  nsat = ss_read_sat(v);
  for (unsigned t = 0U; t <= SS_TYPE_MAX; ++t) g_ssstate[t] = 0U;
  if (ncell != 0U && ss_witness(host, ram, nsat, ncell) != 0) return;   /* the frame contradicts the game's own mapping: nothing is drawn */
  for (i = -24; i < 40; ++i)
    for (j = -24; j < 40; ++j) {
      const int row = scry / SS_BLOCK + i, col = scrx / SS_BLOCK + j;
      const int cx = ss_x(c, s, dx0, dy0 + SS_BLOCK * i, j) + 160, cy = ss_y(c, s, dx0, dy0 + SS_BLOCK * i, j) + 112;
      unsigned t;
      if (row < 0 || row >= 128 || col < 0 || col >= 128 || cy < -16 || cy >= 240 || cx < -16 - lpx || cx >= 336 + right_px) continue;
      t = ram[(unsigned)row * SS_LAYOUT_STRIDE + (unsigned)col];
      if (t == 0U || t > SS_TYPE_MAX || ss_type(host, ram, t) == NULL || g_sstype[t].n == 0U) continue;
      for (q = 0U; q < g_sstype[t].n && ncand < 512U; ++q) {
        const int x = cx + g_sstype[t].x[q], y = cy + g_sstype[t].y[q], w = (int)g_sstype[t].wc[q] * 8;
        GenesisVirtualSprite *sp = &g_cand[ncand].s;
        if ((x >= 0 && x + w <= 320) || x + w <= -lpx || x >= 320 + right_px) continue;   /* wholly inside the picture (the game drew it) or beyond what is presented */
        for (unsigned zb = 0U; zb < (unsigned)sizeof(*sp); ++zb) ((uint8_t *)sp)[zb] = 0U;
        sp->provenance = GENESIS_VSPRITE_MOD_AUTHORED;
        sp->layer = (g_sstype[t].tile[q] & 0x8000U) != 0U ? GENESIS_VSPRITE_LAYER_ABOVE_ALL : GENESIS_VSPRITE_LAYER_BETWEEN;
        sp->width_cells = g_sstype[t].wc[q];
        sp->height_cells = g_sstype[t].hc[q];
        sp->palette = (uint8_t)((g_sstype[t].tile[q] >> 13) & 3U);
        sp->v_flip = (uint8_t)((g_sstype[t].tile[q] >> 12) & 1U);
        sp->h_flip = (uint8_t)((g_sstype[t].tile[q] >> 11) & 1U);
        sp->tile_index = (uint16_t)(g_sstype[t].tile[q] & 0x7FFU);
        sp->x = (int16_t)x;
        sp->y = (int16_t)y;
        if (x < 0 && x + w > 0) { sp->has_clip = 1U; sp->clip_x = (int16_t)(-lpx); sp->clip_y = 0; sp->clip_w = (uint16_t)(lpx > 320 ? 320 : lpx); sp->clip_h = (uint16_t)v->height; if (lpx > 320) sp->clip_x = -320; }   /* only the margin part: the picture keeps its native pixels */
        else if (x < 320 && x + w > 320) { sp->has_clip = 1U; sp->clip_x = 320; sp->clip_y = 0; sp->clip_w = (uint16_t)(right_px > 320 ? 320 : right_px); sp->clip_h = (uint16_t)v->height; }
        g_cand[ncand].dist = x < 0 ? -x : x + w - 320;
        ++ncand;
      }
    }
  if (ncand == 0U) return;
  /* at most GENESIS_VSPRITE_MAX commands: the pieces beyond the limit go to the overlay (exact, see ss_overflow_overlay). Where the overlay cannot hold them the farthest pieces are dropped one at a time instead; the remaining
   * pieces keep the game's cell order (the first command wins, as in the game's own sprite table), so overlapping blocks stack exactly as the game stacks them */
  if (ncand > GENESIS_VSPRITE_MAX && ss_overflow_overlay(r, v, ncand, -lpx, 320 + right_px) == 0) {
    unsigned kept = 0U;
    for (q = 0U; q < ncand; ++q) if (g_ov[q] == 0U) g_cand[kept++] = g_cand[q];
    ncand = kept;
  }
  while (ncand > GENESIS_VSPRITE_MAX) {
    unsigned drop = 0U;
    for (q = 1U; q < ncand; ++q) if (g_cand[q].dist >= g_cand[drop].dist) drop = q;
    for (q = drop; q + 1U < ncand; ++q) g_cand[q] = g_cand[q + 1U];
    --ncand;
  }
  for (n = 0U; n < ncand; ++n) g_vset.sprites[n] = g_cand[n].s;
  g_vset.budget_mode = GENESIS_VSPRITE_BUDGET_EXTENDED;
  g_vset.space = GENESIS_VSPRITE_SPACE_PRESENTATION;
  g_vset.count = n;
  for (q = 0U; q < GENESIS_VSPRITE_VRAM_BYTES; ++q) g_vset.authored_vram[q] = v->vram[q];
  for (q = 0U; q < GENESIS_VSPRITE_CRAM_BYTES; ++q) g_vset.authored_cram[q] = v->lines[0].cram[q];
  (void)r->virtual_sprites(&g_vset);
}

static const char *where_name(const SegaModHost *h) {
  const uint32_t act = get(h, R_ZONE, 2U);
  uint32_t i;
  for (i = 0U; i + 1U < WARPS; ++i) if (k_warp_act[i] == act) return k_warp_names[i];
  return "PAUSED";
}

/* What the picture shows. The game writes the next mode's number first and then fades the old picture out under it: a giant ring's special stage starts over a level that still has its HUD object, and the way back
 * into the level starts over the maze, whose player is the special stage's object. The special stage's results are a blank screen that runs under the level's number. */
static unsigned scene_mode(void) {
  const unsigned mode = g_ram[R_MODE] & 0x7FU;
  if (mode == MODE_SPECIAL && g_ram[R_HUD_OBJECT] == 0x21U) return MODE_LEVEL;
  if (mode == MODE_LEVEL && g_ram[R_PLAYER_OBJECT] == 0x09U) return MODE_SPECIAL;
  if (mode == MODE_LEVEL && (g_ram[R_MODE] & 0x80U) == 0U && g_ram[R_SS_RESULTS_OBJECT] == 0x7EU) return MODE_SS_RESULTS;
  return mode;
}

static void on_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  const char *scene = "screen";
  unsigned mode, level, zone, act, n = 0U, fg = 0U;
  int margin, left, right;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->frame == NULL || f->vdp == NULL || f->frame->work_ram == NULL || f->frame->lines == NULL || f->frame->vram == NULL) return;
  r = f->render; v = f->frame; g_ram = v->work_ram;
  mode = scene_mode(); zone = g_ram[R_ZONE]; act = g_ram[R_ACT];
  level = mode == MODE_LEVEL || mode == MODE_DEMO || mode == MODE_ENDING ? 1U : 0U; g_level = level != 0U && (g_ram[R_MODE] & 0x80U) == 0U ? 1U : 0U;
  scene = mode == MODE_LEVEL ? "level" : mode == MODE_DEMO ? "demo" : mode == MODE_ENDING ? "ending" : mode == MODE_SPECIAL ? "special-stage" : mode == MODE_TITLE ? "title" : "screen";
  while (scene[n] != 0) ++n;
  (void)r->scene(scene, n);
  g_layer_px = 0U;
  planes_read(v, f->vdp);
  margin = (int)v->side; left = margin;
  if (margin > 0 && pl.usable != 0) {
    if (mode != MODE_SPECIAL && mode != MODE_TITLE && mode != MODE_SS_RESULTS) fg = world_plane(0U) >= 50 ? 1U : 0U;   /* also while a level fades out under the next mode's number */
    if ((level != 0U || fg != 0U) && zone < 7U && act < 4U && k_range[zone][act] != 0U) left = placement((int)u16(g_ram, R_CAMX), (int)k_range[zone][act], margin);
    right = 2 * margin - left;
    if (mode == MODE_SPECIAL) {   /* two planes that wrap by design, and the maze the game leaves out beside its picture */
      fill(r, 0U, FILL_OWN, left, right); fill(r, 1U, FILL_OWN, left, right);
      ss_margin_maze(h, r, v, g_ram, (unsigned)left, (unsigned)margin);
    } else {
      if (fg != 0U) fill_plane(r, &k_world, 0U, left, right); else fill(r, 0U, FILL_BLANK, left, right);
      if ((level != 0U || fg != 0U || mode == MODE_TITLE) && world_plane(1U) >= 50) fill_plane(r, &k_world, 1U, left, right); else fill(r, 1U, FILL_BLANK, left, right);
      if (mode == MODE_TITLE) park_out(r, title_waits(h) == 0U ? 1U : 0U);   /* the column of sprites that hides Sonic's lower half */
    }
    if (left != margin) (void)r->view_left((uint32_t)left, (uint32_t)margin);
  }
  if (level != 0U) hud(r, v, f->vdp);
  if (st.menu != 0U) menu_draw(h, r, &k_theme, k_rows, ROWS, where_name(h));
  else if (title_waits(h) != 0U) sign_draw(r, &k_theme, "A: LEVEL SELECT", 204);
}

static int provider_init(void *state, const SegaModHost *h) {
  (void)state;
  state_reset(k_rows, ROWS);
  return h->platform == SEGA_MOD_PLATFORM && h->platform_features != NULL ? 0 : 1;
}
static void provider_phase(void *state, const SegaModHost *h) {
  (void)state;
  if (h->phase == SEGA_MOD_PHASE_RESET) { state_reset(k_rows, ROWS); g_seen = 0U; g_rumbling = 0U; g_cue = 0U; }
  else if (h->phase == SEGA_MOD_PHASE_INPUT) on_input(h);
  else if (h->phase == SEGA_MOD_PHASE_POST_INPUT) on_post_input(h);
  else if (h->phase == SEGA_MOD_PHASE_FRAME_END) on_frame_end(h);
  else if (h->phase == SEGA_MOD_PHASE_RENDER) on_render(h);
}
static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) { (void)state; (void)h; (void)hook_id; return 0; }
static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) { (void)state; return state_save(out, cap, len); }
static int provider_load(void *state, const uint8_t *in, uint32_t len) { (void)state; g_seen = 0U; return state_load(k_rows, ROWS, k_game_max, in, len); }
static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "sonic1.native-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};
const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
