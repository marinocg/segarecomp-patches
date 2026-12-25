/* Sonic 3 & Knuckles (Genesis, the lock-on composite), widescreen: every act of both halves, the bonus stages, the Blue Spheres, the title, the demos, data select, the cutscenes and the endings beside the picture, the
 * relocated HUD, a pause menu, rumble and a stage select. The exact image is in mod.toml. The scenery is rebuilt every frame from the level the running game holds in work RAM: no map, tile or table is stored here. */
#include "src/deluxe.h"
#include "src/canvas.h"

/* Work RAM. */
#define R_CHUNKS 0x0000U      /* 256 chunks of 8 x 8 block words */
#define R_LAYOUT 0x8000U      /* words: columns of the foreground and the background, their rows; then per row the address of a foreground and a background row */
#define R_BLOCKS 0x9000U      /* four name words each */
#define R_PLAYER 0xB000U
#define R_TITLE_READY 0xB094U /* the title's banner is in place */
#define TITLE_FROM 0x4800U    /* the first object of the finished title is one of the title's own: their code lies here */
#define TITLE_TO 0x4D00U
#define R_SHIELD_OBJECT 0xCCE8U
#define R_STARS 0xCD7CU
#define R_HSCROLL 0xE000U     /* the unwrapped scroll of each line: foreground, background */
#define R_CAMX 0xEE78U
#define R_APPARENT 0xEE4EU    /* the zone and act shown to the player */
#define R_MODE 0xF600U
#define R_VSCROLL 0xF616U     /* foreground, background */
#define R_PAUSE 0xF63AU
#define R_SUPER_TAILS 0xF667U
#define R_HUD 0xF711U         /* the HUD's slide; 0 while the title card is up */
#define R_SPEEDS 0xF760U
#define R_RESTART 0xFE02U
#define R_FLASH 0xFE05U
#define R_ZONE 0xFE10U
#define R_ACT 0xFE11U
#define R_LIVES 0xFE12U
#define R_SUPER 0xFE19U
#define R_LIVES_DIRTY 0xFE1CU
#define R_RINGS_DIRTY 0xFE1DU
#define R_RINGS 0xFE20U
#define R_TIME 0xFE22U
#define R_POST 0xFE2AU        /* the last star post; then what it saved */
#define R_KEEP_RINGS 0xFF97U  /* the next start of a level gives the rings and the clock back */
#define R_BIG_RING 0xFE48U    /* the way back is the big ring's */
#define R_SPEEDS_TAILS 0xFEC0U
#define R_WHO 0xFF08U         /* 2: Tails alone */
#define R_TITLE_ROW 0xFF86U
#define R_EMERALDS 0xFFB0U    /* chaos, super, the state of each */
#define R_EMERALDS_MOVED 0xFFBAU
#define R_COMPETITION 0xFFE8U

#define P_ROUTINE 0x05U       /* of the player's object */
#define P_YVEL 0x1AU
#define P_STATUS 0x2AU
#define P_POWERS 0x2BU        /* bit 0 shield, 1 invincible, 2 speed shoes, 4 fire, 5 lightning, 6 bubble */
#define P_STARS_TIME 0x35U
#define P_SHOES_TIME 0x36U
#define P_SPIN 0x3DU
#define P_CHARGE 0x3EU

enum { MODE_SEGA = 0x00, MODE_TITLE = 0x04, MODE_DEMO = 0x08, MODE_LEVEL = 0x0C, MODE_SPHERES = 0x34, MODE_SPHERES_END = 0x48, MODE_COMPETITION = 0x38, MODE_RIVALS = 0x3C, MODE_DATA = 0x4C };

/* ============================================================================================================ the menu */
enum { M_RESUME, M_HUD, M_RUMBLE, M_MONITOR, M_LIVES, M_INVINCIBLE, M_WARP, ROWS };
static const char *const k_hud_names[] = {"WIDE", "CLASSIC", "OFF"};
enum { G_FIRE, G_LIGHTNING, G_BUBBLE, G_SHOES, G_STARS, G_RINGS, G_LIFE, G_SUPER, G_HYPER, GIFTS };
static const char *const k_monitor_names[GIFTS] = {"FIRE SHIELD", "LIGHTNING", "BUBBLE", "SPEED SHOES", "STARS", "50 RINGS", "1 UP", "GO SUPER", "GO HYPER"};
/* The acts in the order they are played, then the stages in between. */
#define WARPS 31U
#define WARP_BONUS 28U
#define WARP_SPHERES 27U
static const char *const k_warp_names[WARPS] = {"ANGEL ISLAND 1", "ANGEL ISLAND 2", "HYDROCITY 1", "HYDROCITY 2", "MARBLE GARDEN 1", "MARBLE GARDEN 2", "CARNIVAL NIGHT 1", "CARNIVAL NIGHT 2", "ICECAP 1", "ICECAP 2", "LAUNCH BASE 1",
                                                "LAUNCH BASE 2", "MUSHROOM HILL 1", "MUSHROOM HILL 2", "FLYING BATTERY 1", "FLYING BATTERY 2", "SANDOPOLIS 1", "SANDOPOLIS 2", "LAVA REEF 1", "LAVA REEF 2", "HIDDEN PALACE", "SKY SANCTUARY",
                                                "DEATH EGG 1", "DEATH EGG 2", "DEATH EGG BOSS", "THE DOOMSDAY", "LAVA REEF BOSS", "BLUE SPHERES", "GUMBALLS", "GLOWING ORBS", "SLOT MACHINE"};
static const uint16_t k_warp_act[WARPS] = {0x0000U, 0x0001U, 0x0100U, 0x0101U, 0x0200U, 0x0201U, 0x0300U, 0x0301U, 0x0500U, 0x0501U, 0x0600U, 0x0601U, 0x0700U, 0x0701U, 0x0400U, 0x0401U,
                                           0x0800U, 0x0801U, 0x0900U, 0x0901U, 0x1601U, 0x0A00U, 0x0B00U, 0x0B01U, 0x1700U, 0x0C00U, 0x1600U, 0xFFFFU, 0x1300U, 0x1400U, 0x1500U};
static const Row k_rows[ROWS] = {{"RESUME", ROW_RESUME, 0U, 0U, NULL},          {"HUD", ROW_CHOICE, 3U, 0U, k_hud_names},   {"RUMBLE", ROW_TOGGLE, 0U, 1U, NULL},         {"MONITOR", ROW_ACTION, GIFTS, 0U, k_monitor_names},
                                 {"INFINITE LIVES", ROW_TOGGLE, 0U, 0U, NULL},  {"INVINCIBLE", ROW_TOGGLE, 0U, 0U, NULL},   {"WARP TO", ROW_LEAVE, WARPS, 0U, k_warp_names}};
static const Theme k_theme = {"SONIC 3 & K", 0x3A1030FFU, 0x8C2038FFU, 0xF8B830FFU, 0x201038FFU, 0x2E8B57FFU, 0x14532DFFU, 0xFFE880FFU, 0x601020FFU, 0xFFFFFFFFU, 0xFFF060FFU, 0xFFD8C8FFU};

enum { S_INVINCIBLE_ON, S_PLACE, S_PLACED };   /* st.game: the invincible bit was written; where the picture sits (0 left .. 256 centred .. 512 right); it has been placed once in this act */
static const uint32_t k_game_max[GAME_WORDS] = {1U, 512U, 1U, 0U, 0U, 0U, 0U, 0U};

static uint32_t mode_of(const SegaModHost *h) { return get(h, R_MODE, 1U); }
static uint32_t in_play(const SegaModHost *h) { return mode_of(h) == MODE_LEVEL && get(h, R_COMPETITION, 2U) == 0U ? 1U : 0U; }
static uint32_t paused(const SegaModHost *h) { return get(h, R_PAUSE, 2U) != 0U ? 1U : 0U; }
static uint32_t title_done(const SegaModHost *h) { const uint32_t code = get(h, R_PLAYER, 4U); return code >= TITLE_FROM && code < TITLE_TO ? 1U : 0U; }
static uint32_t title_waits(const SegaModHost *h) { return mode_of(h) == MODE_TITLE && title_done(h) != 0U && get(h, R_TITLE_READY, 4U) != 0U ? 1U : 0U; }

static void rings_to(const SegaModHost *h, uint32_t v) { (void)wr(h, R_RINGS, 2U, v > 999U ? 999U : v); (void)wr(h, R_RINGS_DIRTY, 1U, 1U); }
/* The addresses are the game's own object routines, as its monitors store them. */
static void shield(const SegaModHost *h, uint32_t bit, uint32_t routine) {
  (void)wr(h, R_PLAYER + P_POWERS, 1U, (get(h, R_PLAYER + P_POWERS, 1U) & 0x8EU) | 1U | bit); (void)wr(h, R_SHIELD_OBJECT, 4U, routine); (void)wr(h, R_SHIELD_OBJECT + 0x42U, 2U, R_PLAYER);
}
static void give(const SegaModHost *h, uint32_t what) {
  const uint32_t super = get(h, R_SUPER, 1U) | get(h, R_SUPER_TAILS, 1U);
  uint32_t v;
  if (get(h, R_PLAYER + P_ROUTINE, 1U) >= 6U) return;   /* too late */
  if (what <= G_STARS && super != 0U) return;
  if (what == G_FIRE) shield(h, 0x10U, 0x195A6U);
  else if (what == G_LIGHTNING) { if ((get(h, R_PLAYER + P_STATUS, 1U) & 0x40U) != 0U) return; shield(h, 0x20U, 0x196C2U); }   /* water puts it out */
  else if (what == G_BUBBLE) shield(h, 0x40U, 0x198BEU);
  else if (what == G_SHOES) {
    const uint32_t at = get(h, R_WHO, 2U) == 2U ? R_SPEEDS_TAILS : R_SPEEDS;
    if ((get(h, R_PLAYER + P_STATUS, 1U) & 0x40U) != 0U) return;   /* not under water */
    (void)wr(h, R_PLAYER + P_POWERS, 1U, get(h, R_PLAYER + P_POWERS, 1U) | 4U); (void)wr(h, R_PLAYER + P_SHOES_TIME, 1U, 0x96U); (void)wr(h, at, 2U, 0xC00U); (void)wr(h, at + 2U, 2U, 0x18U); (void)wr(h, at + 4U, 2U, 0x80U);
  } else if (what == G_STARS) {
    (void)wr(h, R_PLAYER + P_POWERS, 1U, get(h, R_PLAYER + P_POWERS, 1U) | 2U); (void)wr(h, R_PLAYER + P_STARS_TIME, 1U, 0x96U); (void)wr(h, R_STARS, 4U, 0x187F0U); (void)wr(h, R_STARS + 0x42U, 2U, R_PLAYER);
  } else if (what == G_RINGS) rings_to(h, get(h, R_RINGS, 2U) + 50U);
  else if (what == G_LIFE) { v = get(h, R_LIVES, 1U); if (v < 99U) { (void)wr(h, R_LIVES, 1U, v + 1U); (void)wr(h, R_LIVES_DIRTY, 1U, 1U); } }
  else {   /* the emeralds and the rings; the player's own double jump does the rest */
    (void)wr(h, R_EMERALDS, 1U, 7U);
    if (what == G_HYPER) { (void)wr(h, R_EMERALDS + 1U, 1U, 7U); (void)wr(h, R_EMERALDS_MOVED, 1U, 1U); }
    else if (get(h, R_EMERALDS + 1U, 1U) < 7U) (void)wr(h, R_EMERALDS_MOVED, 1U, 0U);
    for (v = 0U; v < 7U; ++v) if (what == G_HYPER || get(h, R_EMERALDS + 2U + v, 1U) == 0U) (void)wr(h, R_EMERALDS + 2U + v, 1U, what == G_HYPER ? 3U : 1U);
    if (get(h, R_RINGS, 2U) < 50U) rings_to(h, 50U);
  }
  st.done |= 1U << M_MONITOR;
}

/* What the star post (0) or the big ring (1) notes before it sends the player away, so that the stage leads back to this very place. */
#define ENDING 0x0D01U
#define JUNGLE_X 0x1400U
static void note_place(const SegaModHost *h, uint32_t ring) {
  static const uint16_t k[][4] = {{0xFE2A, 0xFE2B, 0xFE49, 1}, {0xFE10, 0xFE2C, 0xFE4A, 2}, {0xEE4E, 0xFF9A, 0xFF9C, 2}, {0xB010, 0xFE2E, 0xFE4C, 2}, {0xB014, 0xFE30, 0xFE4E, 2}, {0xB00A, 0xFE38, 0xFE56, 2},
                                  {0xB046, 0xFE3A, 0xFE58, 2}, {0xFE20, 0xFE32, 0xFE50, 2}, {0xFE1B, 0xFE43, 0xFE61, 1}, {0xFE22, 0xFE34, 0xFE52, 4}, {0xEE33, 0xFE46, 0xFE64, 1}, {0xEE1A, 0xFE44, 0xFE62, 2},
                                  {0xEE78, 0xFE3C, 0xFE5A, 2}, {0xEE7C, 0xFE3E, 0xFE5C, 2}, {0xF648, 0xFE40, 0xFE5E, 2}, {0xF64E, 0xFE42, 0xFE60, 1}};
  unsigned i;
  if (ring == 0U && get(h, R_POST, 1U) == 0U) (void)wr(h, R_POST, 1U, 1U);
  for (i = 0U; i < sizeof k / sizeof k[0]; ++i) (void)wr(h, k[i][1U + ring], k[i][3], get(h, k[i][0], k[i][3]));
  if (get(h, R_ZONE, 2U) == 0U && get(h, R_WHO, 2U) < 2U && get(h, R_CAMX, 2U) < JUNGLE_X) {   /* between the beach and the jungle the island's scenery is not loaded yet: come back to where the game itself does */
    (void)wr(h, R_POST, 1U, 1U);
    (void)wr(h, k[3][1U + ring], 2U, 0x13A0U); (void)wr(h, k[4][1U + ring], 2U, 0x041AU);
    (void)wr(h, k[12][1U + ring], 2U, JUNGLE_X); (void)wr(h, k[13][1U + ring], 2U, 0x0390U);
  }
}

static void warp(const SegaModHost *h, uint32_t to) {
  const uint32_t here = get(h, R_ZONE, 1U), stage = here >= 0x13U && here <= 0x15U ? 1U : 0U;
  if (to == WARP_SPHERES) {
    if (stage == 0U) { note_place(h, 1U); (void)wr(h, R_BIG_RING, 1U, 1U); (void)wr(h, R_KEEP_RINGS, 1U, 1U); }
    (void)wr(h, R_MODE, 1U, MODE_SPHERES);   /* the act's own loop sees another mode and leaves */
    return;
  }
  if (to < WARP_BONUS) (void)wr(h, R_POST, 1U, 0U);
  else if (stage == 0U) note_place(h, 0U);
  (void)wr(h, R_BIG_RING, 1U, to >= WARP_BONUS ? 2U : 0U);   /* 2: a bonus stage, whose start must not become the way back */
  if (to >= WARP_BONUS) (void)wr(h, R_KEEP_RINGS, 1U, 1U);
  (void)wr(h, R_ZONE, 2U, k_warp_act[to]); (void)wr(h, R_APPARENT, 2U, k_warp_act[to]); (void)wr(h, R_APPARENT + 2U, 2U, k_warp_act[to]);
  if (to >= WARP_BONUS) (void)wr(h, R_POST, 1U, 0U);
  (void)wr(h, R_RESTART, 2U, 1U);
}

static void on_input(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev; st.prev = pad;
  if (st.seq != 0U) {   /* Start, with the title's hidden third row chosen */
    out = ++st.seq < 3U ? 0U : BTN_START;
    if (st.seq > 6U || mode_of(h) != MODE_TITLE) { st.seq = 0U; out = 0U; }
    st.suppress = pad;
    (void)h->input_set(1U, out);
    return;
  }
  out = menu_pad(k_rows, ROWS, M_RUMBLE, pad, edge, in_play(h));
  if ((edge & BTN_A) != 0U && title_waits(h) != 0U) { st.seq = 1U; st.suppress = pad; out = 0U; }
  if (out != pad) (void)h->input_set(1U, out);
}

static void on_post_input(const SegaModHost *h) {
  uint32_t powers;
  if (st.seq != 0U && mode_of(h) == MODE_TITLE) (void)wr(h, R_TITLE_ROW, 1U, 2U);
  if (in_play(h) == 0U) { st.fire = 0U; return; }
  if (st.fire == M_MONITOR + 1U) give(h, st.opt[M_MONITOR]);
  if (st.fire == M_WARP + 1U) warp(h, st.opt[M_WARP]);
  st.fire = 0U;
  powers = get(h, R_PLAYER + P_POWERS, 1U);
  if (st.opt[M_INVINCIBLE] != 0U) { if ((powers & 2U) == 0U) (void)wr(h, R_PLAYER + P_POWERS, 1U, powers | 2U); st.game[S_INVINCIBLE_ON] = 1U; }
  else if (st.game[S_INVINCIBLE_ON] != 0U) {
    if (get(h, R_PLAYER + P_STARS_TIME, 1U) == 0U && (get(h, R_SUPER, 1U) | get(h, R_SUPER_TAILS, 1U)) == 0U) (void)wr(h, R_PLAYER + P_POWERS, 1U, powers & ~2U);
    st.game[S_INVINCIBLE_ON] = 0U;
  }
  hold_lives(h, st.opt[M_LIVES], R_LIVES);
}

/* ------------------------------------------------------------------------------------------------------------ where the picture sits */
/* An act that begins at its layout's first column has nothing left of it, and one that ends at its last column nothing to the right: near an end the picture sits towards that side of the view. The place eases after a
 * jump of the camera (the acts of this game run into each other), so it never steps. The Doomsday, Sky Sanctuary and the stages in between stay centred. */
#define PLACE_MARGIN 64
static void follow_place(const SegaModHost *h) {
  const uint32_t mode = mode_of(h), zone = get(h, R_ZONE, 1U), wide = get(h, R_LAYOUT, 2U);
  int want = 256, now = (int)st.game[S_PLACE];
  if ((mode != MODE_LEVEL && mode != MODE_DEMO) || get(h, R_HUD, 1U) == 0U) st.game[S_PLACED] = 0U;
  if ((zone <= 0x09U || zone == 0x0BU || zone == 0x16U) && wide >= 8U && wide <= 0x100U && get(h, R_COMPETITION, 2U) == 0U)
    want = 4 * placement((int)(int16_t)get(h, R_CAMX, 2U), (int)wide * 128 - 320, PLACE_MARGIN);
  if (st.game[S_PLACED] == 0U) now = want;
  else if (now < want) now = want - now > 6 ? now + 6 : want;
  else now = now - want > 6 ? now - 6 : want;
  if ((mode == MODE_LEVEL || mode == MODE_DEMO) && get(h, R_HUD, 1U) != 0U) st.game[S_PLACED] = 1U;
  st.game[S_PLACE] = (uint32_t)now;
}

static uint32_t g_seen, g_seen_routine, g_seen_lives, g_seen_powers, g_seen_yvel, g_seen_spin, g_seen_charge, g_seen_super;
static void on_frame_end(const SegaModHost *h) {
  const uint32_t play = in_play(h), pause = paused(h);
  const uint32_t routine = get(h, R_PLAYER + P_ROUTINE, 1U), lives = get(h, R_LIVES, 1U), powers = get(h, R_PLAYER + P_POWERS, 1U), yvel = get(h, R_PLAYER + P_YVEL, 2U);
  const uint32_t spin = get(h, R_PLAYER + P_SPIN, 1U), charge = get(h, R_PLAYER + P_CHARGE, 2U), super = get(h, R_SUPER, 1U) | get(h, R_SUPER_TAILS, 1U);
  follow_place(h);
  menu_follow(play, pause);
  if (rumble_gate(h, st.opt[M_RUMBLE], pause) != 0U && play != 0U && g_seen != 0U) {
    if (routine == 6U && g_seen_routine < 6U) rumble(h, 60000U, 48000U, 420U);
    else if (routine == 4U && g_seen_routine == 2U) rumble(h, 48000U, 36000U, 220U);
    else if (super != 0U && g_seen_super == 0U) rumble(h, 40000U, 60000U, 600U);
    else if (lives > g_seen_lives && routine == 2U) rumble(h, 12000U, 40000U, 260U);
    else if ((powers & 0x71U & ~g_seen_powers) != 0U) rumble(h, 10000U, 24000U, 120U);
    else if (spin == 0U && g_seen_spin == 1U && routine == 2U) rumble(h, 36000U, 20000U, 160U);
    else if (spin == 1U && (g_seen_spin != 1U || charge > g_seen_charge)) rumble(h, 9000U, 22000U, 70U);
    else if (routine == 2U && (int16_t)yvel <= -0xA00 && (int16_t)g_seen_yvel > -0x800) rumble(h, 26000U, 14000U, 110U);   /* a spring, a cannon */
  }
  g_seen = play; g_seen_routine = routine; g_seen_lives = lives; g_seen_powers = powers; g_seen_yvel = yvel; g_seen_spin = spin; g_seen_charge = charge; g_seen_super = super;
}

/* ============================================================================================================ the level */
static const uint8_t *g_ram;
static int g_wide[2], g_high[2];   /* of the layouts, in chunks */
static int g_off[2][ROWS_MAX];     /* the world column of screen column 0 */
static int g_wrow[2][ROWS_MAX];    /* world cell row - plane cell row */
static uint8_t g_ok[2][ROWS_MAX];  /* the picture shows the level on this row */

/* The name word of world cell (cx, cy) of the foreground (0) or background (1) layout; -1 outside it. A background goes on past its ends by the width of the plane. */
static int world_cell(unsigned plane, int cx, int cy) {
  const uint8_t *ram = g_ram;
  const int w = g_wide[plane] * 128, h = g_high[plane] * 128;
  int wx = cx * 8;
  const int wy = wrap_to(cy * 8, h);   /* the tall acts go round */
  unsigned x, y, bw, chunk, word;
  if (plane == 1U) {
    if (w >= 512 && wx >= w) wx -= ((wx - w) / 512 + 1) * 512;
    else if (w >= 512 && wx < 0) wx += ((-wx - 1) / 512 + 1) * 512;
    wx = wrap_to(wx, w);
  }
  if (wx < 0 || wx >= w) return -1;
  x = (unsigned)wx; y = (unsigned)wy;
  chunk = ram[(u16(ram, R_LAYOUT + 8U + (y >> 7) * 4U + plane * 2U) + (x >> 7)) & 0xFFFFU];
  bw = u16(ram, R_CHUNKS + chunk * 0x80U + ((((y & 127U) >> 4) * 8U) + ((x & 127U) >> 4)) * 2U);
  word = u16(ram, R_BLOCKS + (bw & 0x3FFU) * 8U + ((((y >> 3) ^ (bw >> 11)) & 1U) * 2U + (((x >> 3) ^ (bw >> 10)) & 1U)) * 2U);
  return (int)(word ^ ((bw & 0xC00U) << 1));
}
static int same_cell(int w, unsigned vw) { if (w < 0) w = 0; return (unsigned)w == vw || (((unsigned)w & 0x7FFU) == 0U && (vw & 0x7FFU) == 0U); }

static int flat_cell(int w) {
  const uint8_t *b = pl.v->vram + ((unsigned)w & 0x7FFU) * 32U;
  unsigned i = 1U;
  while (i < 32U && b[i] == b[0]) ++i;
  return i == 32U ? 1 : 0;
}

/* How many of the picture's cells [6, 34) of a row differ from the level at world cells `c0`, `cy`; stops counting beyond `limit`. */
static int g_solid;   /* matching cells that are not blank: an empty plane matches an empty level */
static int g_forgive; /* the last boss tears the floor out of the plane: what is empty there says nothing, five cells must agree */
static int row_differs(unsigned p, unsigned l, int c0, int cy, int limit) {
  const int col = floor_div(-pl.hs[p][l], 8), row = cell_row(p, l);
  int bad = 0, x;
  g_solid = 0;
  for (x = 6; x < 34; ++x) {
    const unsigned vw = plane_word(p, l, col + x, row);
    if (g_forgive != 0 && (vw & 0x7FFU) == 0U) continue;
    if (same_cell(world_cell(p, c0 + x, cy), vw) == 0) { if (++bad > limit) return bad; }
    else if ((vw & 0x7FFU) != 0U) ++g_solid;
  }
  return g_forgive != 0 && g_solid < 5 ? 28 : bad;
}
/* How many of the plane's own cells beside the picture a candidate agrees with: of two places in the level that look alike in the picture, the one the game drew. */
static int beside_agrees(unsigned p, unsigned l, int c0, int cy, int left_px, int right_px) {
  const int col = floor_div(-pl.hs[p][l], 8), row = cell_row(p, l);
  int n = 0, x;
  for (x = -left_px / 8; x < (320 + right_px) / 8; ++x) if (x < 0 || x >= 40) n += same_cell(world_cell(p, c0 + x, cy), plane_word(p, l, col + x, row));
  return n;
}

/* Works out where in the level each row of plane `p` lies. The game keeps its scroll unwrapped, up to whole planes for a background; a band that no place explains is left to the VDP. Returns the percentage of the
 * picture's cells that agree. */
static int world_plane(unsigned p, int left_px, int right_px) {
  int total = 0, good = 0, solid = 0, nx, ny;
  unsigned l;
  g_wide[p] = (int)u16(g_ram, R_LAYOUT + p * 2U); g_high[p] = (int)u16(g_ram, R_LAYOUT + 4U + p * 2U);
  for (l = 0U; l < ROWS_MAX; ++l) g_ok[p][l] = 0U;
  g_forgive = p == 1U && g_ram[R_ZONE] == 0x17U ? 1 : 0;
  if (g_wide[p] <= 0 || g_high[p] <= 0 || g_wide[p] > 0x100 || g_high[p] > 32 || pl.width != 320 || pl.height != (int)LINES || pl.columns != 0) return 0;
  nx = p == 0U ? 1 : (g_wide[p] * 128 + 511) / 512; ny = p == 0U ? 1 : (g_high[p] * 128 + 255) / 256;
  for (l = 0U; l < LINES; ++l) {
    const int hs = pl.hs[p][l], ram_hs = (int)(int16_t)u16(g_ram, R_HSCROLL + l * 4U + p * 2U), ref = (int)(int16_t)u16(g_ram, R_VSCROLL + p * 2U);
    const int off = ((hs - ram_hs) & 0x1FF) == 0 ? -ram_hs : p == 0U ? (int)u16(g_ram, R_CAMX) : -hs;   /* the buffer, as long as the display is made of it */
    const int col = floor_div(off, 8), row = cell_row(p, l), wrow0 = floor_div(ref + wrap_to(pl.vs[p][l] - ref + 128, 256) - 128 - pl.vs[p][l], 8);
    int kx, ky, best = -1;
    total += 28;
    if (p == 1U && g_ram[R_ZONE] == 0x17U && off >= 8 && wrap_to(row + wrow0, 32) >= 28) {   /* the last boss's floor goes with the camera; so much of it may have fallen that nothing is left to compare */
      g_off[p][l] = off; g_wrow[p][l] = wrow0; g_ok[p][l] = 1U; good += 28; solid += 28;
      continue;
    }
    if (l != 0U && g_ok[p][l - 1U] != 0U) {   /* the row above says which plane it is */
      const int k = floor_div(g_off[p][l - 1U] - off + 256, 512) * 512;
      const int bad = row_differs(p, l, floor_div(off + k, 8), row + g_wrow[p][l - 1U], 2);
      if (bad <= 2 && (k == 0 || p == 1U)) { g_off[p][l] = off + k; g_wrow[p][l] = g_wrow[p][l - 1U]; g_ok[p][l] = 1U; good += 28 - bad; solid += g_solid; continue; }
    }
    for (ky = 0; ky < ny; ++ky) for (kx = 0; kx < nx; ++kx) {
      const int limit = p == 0U ? 8 : 2, c0 = col + kx * 64, wrow = wrow0 + ky * 32, bad = row_differs(p, l, c0, row + wrow, limit);
      int score;
      if (bad > limit) continue;
      score = (28 - bad) * 2 + beside_agrees(p, l, c0, row + wrow, left_px, right_px) * 4;
      if (score > best) { best = score; g_off[p][l] = off + kx * 512; g_wrow[p][l] = wrow; g_ok[p][l] = 1U; }
    }
    if (g_ok[p][l] != 0U) { good += 28 - row_differs(p, l, floor_div(g_off[p][l], 8), row + g_wrow[p][l], 28); solid += g_solid; }
  }
  return solid * 10 < total ? 0 : good * 100 / total;
}
static int world_key(unsigned p, unsigned l) { return ((pl.hs[p][l] + g_off[p][l]) / 8 + 0x800) * 0x400 + g_wrow[p][l] + 0x200; }
static int world_serve(unsigned p, unsigned l) { return g_ok[p][l] != 0U ? 1 : 0; }
/* The Death Egg's background is one picture exactly as wide as the screen, with empty columns behind it. Its machinery goes on mirrored; the planet seen from it goes on too, and its horizon keeps falling as it does over
 * the last four cells: a cell of the horizon comes from there, one row lower for every four columns. */
#define PICTURE_CELLS 40
static unsigned beside_death_egg(int c, int cy) {
  const int d = c < 0 ? -1 - c : c - PICTURE_CELLS, at = d % (2 * PICTURE_CELLS), in = at < PICTURE_CELLS ? at : 2 * PICTURE_CELLS - 1 - at;
  const int near_c = c < 0 ? 3 - d % 4 : PICTURE_CELLS - 4 + d % 4, fall = d / 4 + 1, w = wrap_to(cy, g_high[1] * 16) > fall ? world_cell(1U, near_c, cy - fall) : -1;
  if ((g_ram[R_ZONE] == 0x17U || g_ram[R_ACT] != 0U) && w >= 0 && (flat_cell(w) != 0 || flat_cell(world_cell(1U, near_c, cy - fall - 1)) != 0)) return (unsigned)w;
  return (unsigned)world_cell(1U, c < 0 ? in : PICTURE_CELLS - 1 - in, cy) ^ (at < PICTURE_CELLS ? 0x0800U : 0U);
}
/* The last boss's floor: what has fallen at the picture's left edge is gone all the way back, and ahead the floor goes on past the end of the layout, a chunk at a time. */
#define FLOOR_CHUNK 16
static unsigned boss_floor(unsigned l, int c) {
  const int first = floor_div(-pl.hs[1][l], 8), at = c + (pl.hs[1][l] + g_off[1][l]) / 8, wide = g_wide[1] * FLOOR_CHUNK, row = cell_row(1U, l) + g_wrow[1][l];
  int w;
  if (c < first && (plane_word(1U, l, first + 1, cell_row(1U, l)) & 0x7FFU) == 0U) return 0U;
  w = world_cell(1U, at < wide ? at : wide - FLOOR_CHUNK + (at - wide) % FLOOR_CHUNK, row);
  return w >= 0 ? (unsigned)w : 0U;
}
/* Angel Island 1 begins right of the intro's jungle, whose art is gone by then: the rock face where Sonic lands goes on the other way round. */
#define LANDING_X 0x12E8U
#define ROCK_CELL 0x25D
static unsigned world_word(unsigned p, unsigned l, int c) {
  int at = c + (pl.hs[p][l] + g_off[p][l]) / 8, turned = 0, w;
  if (p == 0U && u16(g_ram, R_ZONE) == 0U && at < ROCK_CELL && u16(g_ram, R_CAMX) >= LANDING_X) { at = 2 * ROCK_CELL - 1 - at; turned = 1; }
  w = world_cell(p, at, cell_row(p, l) + g_wrow[p][l]);
  if (turned != 0 && w >= 0) w ^= 0x0800;
  if (p == 1U && (g_ram[R_ZONE] == 0x0BU || g_ram[R_ZONE] == 0x17U) && g_off[1][l] >= 0 && g_off[1][l] < 8 && (g_ram[R_ZONE] == 0x17U || g_wide[1] == 3)) {
    const int wc = c + pl.hs[p][l] / 8;
    if (wc < 0 || wc >= PICTURE_CELLS) return beside_death_egg(wc, cell_row(p, l) + g_wrow[p][l]);
  }
  if (p == 1U && g_ram[R_ZONE] == 0x17U && g_off[1][l] >= 8) return boss_floor(l, c);
  if (p == 1U && (w < 0 || ((unsigned)w & 0x7FFU) == 0U)) return plane_word(p, l, c, cell_row(p, l));   /* a gap in a background's layout: the game goes round its plane there */
  return w >= 0 ? (unsigned)w : 0U;
}
static const Source k_world = {world_serve, world_key, world_word};

/* ============================================================================================================ Blue Spheres */
/* The game shows its board, 32 x 32 fields that go round both ways, as a ball seen from above: every field covers the same angle of it. The numbers of the view are read off its picture and its table of field places; with
 * them the ball goes on beside the picture as far as its horizon, field by field, and what lies on the fields there is drawn from the game's own board, tables and art. */
#define R_BALL_STEP 0xE420U    /* word: 0 .. 15 walking over two fields, 16 .. 22 turning */
#define R_BALL_X 0xE422U
#define R_BALL_Y 0xE424U
#define R_BALL_ANGLE 0xE426U   /* its upper two bits: the way the player looks */
#define R_BALL_LIFT 0xE44AU
#define R_BALL_KINDS 0xE480U   /* 8 bytes per kind: its table of sprites in the cartridge, its first tile, its frame */
#define R_BALL_BOARD 0xF100U
#define BALL_VIEWS 8U          /* walking, and seven steps of a turn */
#define BALL_COLS 15
#define BALL_ROWS 16
#define FIELD 0.08723f         /* the angle of a field */
typedef struct Eye { float dist, up, mid, radius, sin_t, cos_t; } Eye;
static const Eye k_ground = {0.92281f, 0.74427f, 112.092f, 0.99267f, 0.708342f, 0.705869f}, k_things = {0.92226f, 0.74431f, 111.92f, 1.0f, 0.708624f, 0.705586f};
static const float k_turn[BALL_VIEWS][2] = {{1.0f, 0.0f}, {0.980785f, -0.195090f}, {0.923880f, -0.382683f}, {0.831470f, -0.555570f}, {0.707107f, -0.707107f}, {0.555570f, -0.831470f}, {0.382683f, -0.923880f}, {0.195090f, -0.980785f}};
static uint8_t g_ball[BALL_VIEWS][2][LINES][CANVAS_SIDE];   /* 0 = sky, else 1 + the place within two fields in 1/127 */
static uint8_t g_ball_have[BALL_VIEWS];
static int g_ball_margin;

static float root(float v) { float r = v > 1.0f ? v : 1.0f; int i; if (v <= 0.0f) return 0.0f; for (i = 0; i < 12; ++i) r = 0.5f * (r + v / r); return r; }
static float arc_tan(float y, float x) {   /* the angle of (x, y) */
  const float ax = x < 0.0f ? -x : x, ay = y < 0.0f ? -y : y;
  float t, s, a;
  if (ax == 0.0f && ay == 0.0f) return 0.0f;
  t = ax > ay ? ay / ax : ax / ay; s = t * t;
  a = t * (0.9999993f + s * (-0.3332985f + s * (0.1994654f + s * (-0.1390853f + s * (0.0964200f + s * (-0.0559099f + s * (0.0218612f - s * 0.0040541f)))))));
  if (ay > ax) a = 1.5707963f - a;
  if (x < 0.0f) a = 3.1415927f - a;
  return y < 0.0f ? -a : a;
}
static float sine(float a) { const float s = a * a; return a * (1.0f - s * (0.16666667f - s * (0.00833333f - s * (0.00019841f - s * 0.00000276f)))); }
static float cosine(float a) { return sine(1.5707963f - (a < 0.0f ? -a : a)); }

/* The place on the ball seen at (x, y) of the picture, in fields: column (8 = the player's) and row; 0 = the sky. */
static int ball_place(unsigned view, float x, float y, float *col, float *row) {
  const Eye *e = &k_ground;
  const float dx = (x - 159.5f) / 256.0f, dy = (y - e->mid) / 256.0f, a = dx * dx + dy * dy + 1.0f, b = dy * e->up + e->dist, q = b * b - a * (e->up * e->up + e->dist * e->dist - e->radius * e->radius);
  float s, X, Y, Z, t;
  if (q < 0.0f) return 0;
  s = (b - root(q)) / a;
  X = s * dx / e->radius; Y = (s * dy - e->up) / e->radius; Z = (s - e->dist) / e->radius;
  t = Y * e->cos_t + Z * e->sin_t; Z = -Y * e->sin_t + Z * e->cos_t; Y = t;
  t = X * k_turn[view][0] + Z * k_turn[view][1]; Z = -X * k_turn[view][1] + Z * k_turn[view][0]; X = t;
  *col = 8.0f + arc_tan(X, root(1.0f - X * X)) / FIELD; *row = 6.0f + arc_tan(Z, -Y) / FIELD;
  return 1;
}
static int whole(float v) { const int i = (int)v; return (float)i > v ? i - 1 : i; }
static void ball_view(unsigned view, int margin) {
  unsigned side, l;
  int u;
  for (side = 0U; side < 2U; ++side) for (l = 0U; l < LINES; ++l) for (u = 0; u < margin; ++u) {
    float c, w;
    uint8_t v = 0U;
    if (ball_place(view, side == 0U ? (float)(-1 - u) : (float)(pl.width + u), (float)l, &c, &w) != 0) {
      w += (float)whole(c); w = w * 0.5f; w -= (float)whole(w);
      v = (uint8_t)(1 + (int)(w * 254.0f));
    }
    g_ball[view][side][l][u] = v;
  }
  g_ball_have[view] = 1U;
}

/* The two colours of the ground, from the picture itself: at places in the middle of a field. 0 = the picture does not show the ball. */
static int ball_colours(unsigned view, unsigned step, unsigned out[2]) {
  unsigned votes[2][64], l, c, k, d;
  int x;
  for (c = 0U; c < 64U; ++c) { votes[0][c] = 0U; votes[1][c] = 0U; }
  for (l = 64U; l < 164U; l += 7U) for (x = 5; x < 320; x += 26) {
    float col, row;
    int i, j;
    if (ball_place(view, (float)x, (float)l, &col, &row) == 0) continue;
    if (view == 0U) row += (float)step * 0.125f;
    i = whole(col); j = whole(row); col -= (float)i; row -= (float)j;
    if (col < 0.25f || col > 0.75f || row < 0.25f || row > 0.75f) continue;
    ++votes[(unsigned)(i + j) & 1U][plane_pixel(0U, x, l)];
  }
  for (k = 0U; k < 2U; ++k) {
    unsigned all = 0U, best = 0U;
    for (c = 1U; c < 64U; ++c) for (d = c + 1U; d < 64U && votes[k][c] != 0U; ++d) if (canvas_cram(c) == canvas_cram(d)) { votes[k][c] += votes[k][d]; votes[k][d] = 0U; }   /* the steps between two fields are the same colours under other numbers */
    for (c = 0U; c < 64U; ++c) { all += votes[k][c]; if (votes[k][c] > votes[k][best]) best = c; }
    if (best == 0U || votes[k][best] * 3U < all * 2U) return 0;
    out[k] = best;
  }
  return 1;
}

#define HORIZON 0x54   /* from here on a thing stands behind the horizon */
typedef struct Thing { int x, y, size; unsigned kind, left_out; } Thing;   /* left_out: the game does not draw it, as its middle is not in the picture */
static int rom(const SegaModHost *h, uint32_t at, uint32_t size, unsigned *out) { uint32_t v = 0U; if (h->read(SEGA_GEN_SPACE_M68K_ROM, at, size, &v) != 0) return 1; *out = (unsigned)v; return 0; }
static void ball_thing(const SegaModHost *h, const Thing *t, int margin) {
  const unsigned at = R_BALL_KINDS + t->kind * 8U, art = u16(g_ram, at + 4U), frame = u16(g_ram, at + 6U);
  const uint32_t table = ((uint32_t)u16(g_ram, at) << 16) | u16(g_ram, at + 2U);
  unsigned first, count, i, y, shape, tile, x;
  uint32_t list;
  if (table == 0U || (table & 1U) != 0U || rom(h, table + ((frame & 0x8000U) != 0U ? 0U : (uint32_t)((t->size >> 2) - 6) * 2U) + ((frame * 2U) & 0xFFFFU), 2U, &first) != 0) return;
  list = table + first;
  if (rom(h, list, 2U, &count) != 0 || count > 8U) return;
  for (i = count; i-- > 0U;) {   /* the first piece is in front */
    const uint32_t p = list + 2U + 6U * i;
    int wide, high, px, py, x0, y0;
    if (rom(h, p, 1U, &y) != 0 || rom(h, p + 1U, 1U, &shape) != 0 || rom(h, p + 2U, 2U, &tile) != 0 || rom(h, p + 4U, 2U, &x) != 0) return;
    tile += art; wide = (int)((shape >> 2) & 3U) * 8 + 8; high = (int)(shape & 3U) * 8 + 8;
    x0 = t->x + (int)(int16_t)x; y0 = t->y + (int)(int8_t)y - (int)(int16_t)u16(g_ram, R_BALL_LIFT);
    for (py = 0; py < high; ++py) for (px = 0; px < wide; ++px) {
      const int sx = x0 + px, sy = y0 + py, u = sx < pl.width / 2 ? -1 - sx : sx - pl.width;
      const unsigned tx = (unsigned)((tile & 0x800U) != 0U ? wide - 1 - px : px), ty = (unsigned)((tile & 0x1000U) != 0U ? high - 1 - py : py);
      const unsigned n = (tile & 0x7FFU) + (tx >> 3) * (unsigned)(high >> 3) + (ty >> 3);
      uint8_t b;
      if (u < (t->left_out != 0U ? -CANVAS_INNER : 0) || u >= margin || sy < 0 || sy >= (int)LINES) continue;
      b = pl.v->vram[(n * 32U + (ty & 7U) * 4U + ((tx & 7U) >> 1)) & 0xFFFFU];
      b = (tx & 1U) != 0U ? b & 15U : (uint8_t)(b >> 4);
      if (b == 0U) continue;
      b = (uint8_t)(((tile >> 13) & 3U) * 16U + b);
      if (u >= 0) g_canvas[sx < 0 ? 0 : 1][sy][u] = b;
      else { g_inner[t->size < HORIZON ? 1 : 0][sx < pl.width / 2 ? 0 : 1][sy][-1 - u] = b; g_inner_used = 1U; }
    }
  }
}

/* What lies on the fields whose things reach into the margins, far ones first. The game draws those of its own window of 15 x 16 fields; its sprites cover ours there, at the same places. */
static Thing g_things[512];
static unsigned ball_things(unsigned view, unsigned step, int margin) {
  static const int8_t k_way[4][2] = {{1, -1}, {-1, -1}, {-1, 1}, {1, 1}};
  const unsigned places = u16(g_ram, step * 4U + 2U);   /* the game's own table of this step */
  const unsigned angle = g_ram[R_BALL_ANGLE], way = angle >> 6, swap = way & 1U;
  int ahead = (int)g_ram[swap != 0U ? R_BALL_X : R_BALL_Y], i, j;
  const int across = (int)g_ram[swap != 0U ? R_BALL_Y : R_BALL_X], part = (int)(step & 7U);
  unsigned n = 0U, k;
  if (angle < 0x80U && ((0x1F - (int)(u16(g_ram, swap != 0U ? R_BALL_X : R_BALL_Y) + 0x100U + (u16(g_ram, swap != 0U ? R_BALL_Y : R_BALL_X) & 0x100U))) & 0xE0) != 0) ++ahead;
  for (j = -12; j <= 28; ++j) for (i = -9; i <= 25; ++i) {
    const Eye *e = &k_things;
    const int c = (across + k_way[way][0] * (i - 8)) & 31, w = (ahead + k_way[way][1] * (j - 6)) & 31;
    const float b = (float)(i - 8) * 0.08719f, a = ((float)(j - 6) - (view == 0U ? (float)part * 0.125f : 0.0f)) * 0.08719f, cb = cosine(b);
    const unsigned kind = g_ram[R_BALL_BOARD + (unsigned)(swap != 0U ? c * 32 + w : w * 32 + c)];
    float X, Y, Z, t;
    Thing *o = &g_things[n];
    if (kind == 0U || n >= sizeof g_things / sizeof g_things[0]) continue;
    X = sine(b); Y = -cb * cosine(a); Z = cb * sine(a);
    t = X * k_turn[view][0] - Z * k_turn[view][1]; Z = X * k_turn[view][1] + Z * k_turn[view][0]; X = t;
    t = Y * e->cos_t - Z * e->sin_t; Z = Y * e->sin_t + Z * e->cos_t; Y = t;
    o->size = (int)(129.15f * Z + 118.63f + 0.5f); o->kind = kind;
    if (Z + e->dist < 0.12f || o->size < 0x18 || o->size >= 0x58) continue;
    o->x = whole(159.5f + 256.0f * X / (Z + e->dist)); o->y = whole(e->mid + 256.0f * (Y + e->up) / (Z + e->dist) + 0.5f);
    if (o->x > 24 && o->x < pl.width - 24) continue;
    if (o->x < -margin - 24 || o->x > pl.width + margin + 24 || o->y < -24 || o->y > (int)LINES + 24) continue;
    o->left_out = i >= 0 && i < BALL_COLS && j >= 0 && j < BALL_ROWS && u16(g_ram, places + (unsigned)(j * BALL_COLS + i) * 6U) != 0U ? 0U : 1U;
    ++n;
  }
  for (k = 1U; k < n; ++k) { const Thing t = g_things[k]; unsigned m = k; while (m > 0U && g_things[m - 1U].size < t.size) { g_things[m] = g_things[m - 1U]; --m; } g_things[m] = t; }
  return n;
}

/* The ball and what lies on it beside the picture; 0 = the picture does not show it. */
static int ball_draw(const SegaModHost *h, const SegaGenesisRenderApi *r, int margin) {
  const unsigned step = u16(g_ram, R_BALL_STEP), view = step >= 16U ? step - 15U : 0U;
  unsigned colour[2], n, k, side, l, shift;
  uint8_t shade[256];
  int u;
  if (margin > CANVAS_SIDE) margin = CANVAS_SIDE;
  if (view >= BALL_VIEWS || pl.width != 320 || pl.height != (int)LINES) return 0;
  if (g_ball_margin != margin) { g_ball_margin = margin; for (k = 0U; k < BALL_VIEWS; ++k) g_ball_have[k] = 0U; }
  if (g_ball_have[view] == 0U) ball_view(view, margin);
  else { for (k = 0U; k < BALL_VIEWS && g_ball_have[k] != 0U; ++k) { } if (k < BALL_VIEWS) ball_view(k, margin); }   /* one a frame, before a turn needs it */
  if (ball_colours(view, step, colour) == 0) return 0;
  shift = view == 0U ? step * 127U / 8U : 0U;
  for (k = 0U; k < 256U; ++k) shade[k] = k == 0U ? 0U : (uint8_t)colour[(((k - 1U) + shift) % 254U) / 127U];
  n = ball_things(view, step, margin);
  for (k = 0U; k < 2U; ++k) for (side = 0U; side < 2U; ++side) for (l = 0U; l < LINES; ++l) for (u = 0; u < CANVAS_INNER; ++u) g_inner[k][side][l][u] = 0U;
  g_inner_used = 0U;
  for (side = 0U; side < 2U; ++side) for (l = 0U; l < LINES; ++l) for (u = 0; u < margin; ++u) g_canvas[side][l][u] = 0U;
  for (k = 0U; k < n && g_things[k].size >= HORIZON; ++k) ball_thing(h, &g_things[k], margin);   /* half behind the horizon */
  for (side = 0U; side < 2U; ++side) for (l = 0U; l < LINES; ++l) {
    const uint8_t *b = g_ball[view][side][l];
    uint8_t *d = g_canvas[side][l];
    for (u = 0; u < margin; ++u) if (b[u] != 0U) d[u] = shade[b[u]];
  }
  for (; k < n; ++k) ball_thing(h, &g_things[k], margin);
  canvas_show(r, margin);
  return 1;
}

/* ============================================================================================================ the frame */
static void hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const HudPiece k[] = {{0, 8, 4, 2, 0x6CA, 1}, {32, 8, 4, 2, 0x6E2, 1}, {64, 8, 4, 2, 0x6EA, 1}, {0, 24, 4, 2, 0x6DA, 1}, {40, 24, 4, 2, 0x6F2, 1}, {0, 40, 4, 2, 0x6D2, 1}, {32, 40, 1, 2, 0x6CA, 1}, {48, 40, 3, 2, 0x6FA, 1},
                               {0, 200, 2, 2, 0x7D4, 0}, {16, 200, 4, 2, 0x7D8, 1}};
  const unsigned warn = (g_ram[R_FLASH] & 8U) == 0U ? 1U : 0U;
  const int slide = (int)(int8_t)g_ram[R_HUD] - 1;
  unsigned i;
  hud_clear();
  for (i = 0U; i < sizeof k / sizeof k[0]; ++i) {
    if (warn != 0U && (((i == 5U || i == 6U) && u16(g_ram, R_RINGS) == 0U) || (i == 3U && g_ram[R_TIME + 1U] == 9U))) continue;   /* the labels blink */
    hud_piece(v, vdp, &k[i], slide);
  }
  hud_show(r, st.opt[M_HUD], 16);
}

static const char *where_name(const SegaModHost *h) {
  const uint32_t act = get(h, R_ZONE, 2U);
  uint32_t i;
  for (i = 0U; i < WARPS; ++i) if (k_warp_act[i] == act) return k_warp_names[i];
  return "PAUSED";
}

static void on_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  const char *scene;
  unsigned mode, level, zone, ball, n = 0U, p;
  int margin, left, right, fg;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->frame == NULL || f->vdp == NULL || f->frame->work_ram == NULL || f->frame->lines == NULL || f->frame->vram == NULL) return;
  r = f->render; v = f->frame; g_ram = v->work_ram;
  mode = g_ram[R_MODE] & 0x7FU; zone = g_ram[R_ZONE];
  ball = mode == MODE_SPHERES || mode == MODE_SPHERES_END ? 1U : 0U;
  level = mode == MODE_LEVEL || mode == MODE_DEMO ? 1U : 0U;
  scene = level != 0U ? (u16(g_ram, R_COMPETITION) != 0U ? "competition" : mode == MODE_DEMO ? "demo" : zone >= 0x13U && zone <= 0x15U ? "bonus-stage" : "level") : ball != 0U ? "special-stage" : mode == MODE_TITLE ? "title" : "screen";
  while (scene[n] != 0) ++n;
  (void)r->scene(scene, n);
  g_layer_px = 0U;
  planes_read(v, f->vdp);
  margin = (int)v->side; left = margin;
  if (margin > 0 && pl.usable != 0) {
    if (level != 0U && st.game[S_PLACED] != 0U) left = (int)st.game[S_PLACE] * margin / 256;
    right = 2 * margin - left;
    n = mode == MODE_TITLE ? (title_done(h) != 0U ? 2U : 1U) : 0U;   /* the finished title; before it, Sonic's entrance or the last of a demo */
    if (ball != 0U && ball_draw(h, r, margin) == 0) ball = 0U;
    fg = ball != 0U || mode == MODE_SPHERES || n == 2U || mode == MODE_SEGA ? 0 : world_plane(0U, left, right);
    if (level != 0U || fg >= 80) {
      if (u16(g_ram, R_ZONE) == ENDING) fill(r, 0U, FILL_EDGE, left, right);   /* beside the ending's sky its layout keeps pieces the game never shows */
      else fill_plane(r, &k_world, 0U, left, right);
      if (u16(g_ram, R_ZONE) == ENDING) fill(r, 1U, FILL_OWN, left, right);
      else { (void)world_plane(1U, left, right); fill_plane(r, &k_world, 1U, left, right); }
    } else if (n == 2U) { g_bounce = 5; fill(r, 0U, FILL_EDGE, left, right); fill(r, 1U, FILL_MIRROR, left, right); g_bounce = 64; }   /* the emblem alone in the middle; the sky and the sea go on */
    else if (n == 1U || mode == MODE_SEGA) for (p = 0U; p < 2U; ++p) fill(r, p, FILL_EDGE, left, right);
    else if (ball != 0U) fill(r, 1U, FILL_OWN, left, right);
    else if (mode == MODE_SPHERES) { fill(r, 0U, FILL_EDGE, left, right); fill(r, 1U, FILL_OWN, left, right); }
    else if (mode == MODE_DATA) { fill(r, 0U, FILL_MIRROR, left, right); fill(r, 1U, FILL_OWN, left, right); }   /* the wallpaper is in front of the backdrop, the slots scroll on the other plane */
    else if (mode == MODE_COMPETITION || mode == MODE_RIVALS) { fill(r, 0U, FILL_EDGE, left, right); fill(r, 1U, FILL_MIRROR, left, right); }
    else { fill(r, 0U, FILL_BLANK, left, right); fill(r, 1U, FILL_REPEAT, left, right); }   /* the menus' wallpaper */
    if (left != margin) (void)r->view_left((uint32_t)left, (uint32_t)margin);
  }
  if (level != 0U && g_ram[R_HUD] != 0U && u16(g_ram, R_COMPETITION) == 0U && v->height == LINES) hud(r, v, f->vdp);
  if (st.menu != 0U) menu_draw(h, r, &k_theme, k_rows, ROWS, where_name(h));
  else if (title_waits(h) != 0U) sign_draw(r, &k_theme, "A: LEVEL SELECT", 4);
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
static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "sonic3k.native-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};
const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
