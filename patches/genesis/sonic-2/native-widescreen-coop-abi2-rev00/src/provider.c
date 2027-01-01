/* Sonic the Hedgehog 2 (Genesis, World REV00), widescreen and two players apart (src/coop.h). The widescreen part is the one of the widescreen package: every act, the split screen, the special stage, the title, the demos, the menus and the ending beside the picture, the relocated HUD, a pause menu, rumble and a
 * stage select. The exact image is in mod.toml. The scenery is rebuilt every frame from the level the running game holds in work RAM: no map, tile or table is stored here. */
#include "src/deluxe.h"
#include "src/canvas.h"

/* Work RAM. */
#define R_CHUNKS 0x0000U      /* 256 chunks of 8 x 8 block words */
#define R_LAYOUT 0x8000U      /* 16 rows of 0x100 bytes: 0x80 foreground chunks, 0x80 background chunks */
#define R_BLOCKS 0x9000U      /* four name words each */
#define R_PLAYER 0xB000U
#define R_SHIELD_OBJECT 0xD180U
#define R_STARS 0xD200U
#define R_HSCROLL 0xE000U     /* the unwrapped scroll of each line: foreground, background */
#define R_CAMX 0xEE00U
#define R_CAMY 0xEE04U
#define R_CAM2X 0xEE20U       /* the second player's */
#define R_CAM2Y 0xEE24U
#define R_MODE 0xF600U
#define R_VSCROLL_BG 0xF618U
#define R_PAUSE 0xF63AU
#define R_STARTED 0xF711U     /* the title card is over */
#define R_SPEEDS 0xF760U
#define R_BOSS_MUSIC 0xF7AAU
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
#define R_LAMP 0xFE30U
#define R_SPEEDS_TAILS 0xFEC0U
#define R_WHO 0xFF70U         /* 2: Tails alone */
#define R_TITLE_ROW 0xFF86U
#define R_EMERALDS 0xFFB1U
#define R_SELECT_ON 0xFFD0U
#define R_TWO_PLAYERS 0xFFD8U
#define R_TABLE 0xF800U       /* the sprite table the game builds: 80 entries of 8 bytes */
#define R_CAMX_MIN 0xEEC8U    /* how far the camera may go */
#define R_CAMX_MAX 0xEECAU
#define R_SOUND 0xFFE0U
#define R_SOUND2 0xFFE4U
#define R_TITLE_SETTLED 0xB06FU
#define R_TITLE_OBJECT 0xB040U   /* 0x0E once the title's own picture is up */

#define P_YVEL 0x12U          /* of the player's object */
#define P_STATUS 0x22U
#define P_ROUTINE 0x24U
#define P_POWERS 0x2BU        /* bit 0 shield, 1 invincible, 2 speed shoes */
#define P_SPIN 0x39U
#define P_CHARGE 0x3AU

enum { MODE_SEGA = 0x00, MODE_TITLE = 0x04, MODE_DEMO = 0x08, MODE_LEVEL = 0x0C, MODE_SPECIAL = 0x10, MODE_CONTINUE = 0x14, MODE_ENDING = 0x20 };

/* ============================================================================================================ the menu */
enum { M_RESUME, M_HUD, M_RUMBLE, M_MONITOR, M_LIVES, M_INVINCIBLE, M_SCREENS, M_JOIN, M_WARP, ROWS };
static const char *const k_hud_names[] = {"WIDE", "CLASSIC", "OFF"};
enum { G_SHIELD, G_SHOES, G_STARS, G_RINGS, G_LIFE, G_EMERALDS, G_SUPER };
static const char *const k_monitor_names[] = {"SHIELD", "SPEED SHOES", "STARS", "50 RINGS", "1 UP", "7 EMERALDS", "SUPER SONIC"};
/* The acts in the order they are played, then the special stage. */
#define WARPS 21U
static const char *const k_warp_names[WARPS] = {"EMERALD HILL 1", "EMERALD HILL 2", "CHEMICAL PLANT 1", "CHEMICAL PLANT 2", "AQUATIC RUIN 1", "AQUATIC RUIN 2", "CASINO NIGHT 1", "CASINO NIGHT 2", "HILL TOP 1", "HILL TOP 2", "MYSTIC CAVE 1",
                                                "MYSTIC CAVE 2", "OIL OCEAN 1", "OIL OCEAN 2", "METROPOLIS 1", "METROPOLIS 2", "METROPOLIS 3", "SKY CHASE", "WING FORTRESS", "DEATH EGG", "SPECIAL STAGE"};
static const uint16_t k_warp_act[WARPS] = {0x000U, 0x001U, 0xD00U, 0xD01U, 0xF00U, 0xF01U, 0xC00U, 0xC01U, 0x700U, 0x701U, 0xB00U, 0xB01U, 0xA00U, 0xA01U, 0x400U, 0x401U, 0x500U, 0x1000U, 0x600U, 0xE00U, 0xFFFFU};
static const Row k_rows[ROWS] = {{"RESUME", ROW_RESUME, 0U, 0U, NULL},          {"HUD", ROW_CHOICE, 3U, 0U, k_hud_names},   {"RUMBLE", ROW_TOGGLE, 0U, 1U, NULL},         {"MONITOR", ROW_ACTION, 7U, 0U, k_monitor_names},
                                 {"INFINITE LIVES", ROW_TOGGLE, 0U, 0U, NULL},  {"INVINCIBLE", ROW_TOGGLE, 0U, 0U, NULL},   {"OWN SCREENS", ROW_TOGGLE, 0U, 1U, NULL},   {"JOIN VIEW", ROW_TOGGLE, 0U, 0U, NULL},   {"WARP TO", ROW_LEAVE, WARPS, 0U, k_warp_names}};
static const Theme k_theme = {"SONIC 2", 0x182878FFU, 0x3878D8FFU, 0xF8C020FFU, 0x301860FFU, 0xE87820FFU, 0xA04010FFU, 0xFFE040FFU, 0xA01828FFU, 0xFFFFFFFFU, 0xFFF060FFU, 0xD8E8FFFFU};

enum { S_INVINCIBLE_ON, S_JOINED, S_PLAYS };   /* st.game: the invincible bit was written; the second player is in this act; they have touched their controller since the title */
static const uint32_t k_game_max[GAME_WORDS] = {1U, 1U, 1U, 0U, 0U, 0U, 0U, 0U};

static uint32_t mode_of(const SegaModHost *h) { return get(h, R_MODE, 1U); }
static uint32_t in_play(const SegaModHost *h) { return mode_of(h) == MODE_LEVEL && get(h, R_TWO_PLAYERS, 2U) == 0U ? 1U : 0U; }
static uint32_t paused(const SegaModHost *h) { return get(h, R_PAUSE, 2U) != 0U ? 1U : 0U; }
static uint32_t title_waits(const SegaModHost *h) { return mode_of(h) == MODE_TITLE && get(h, R_TITLE_SETTLED, 1U) != 0U ? 1U : 0U; }

static void give(const SegaModHost *h, uint32_t what) {
  const uint32_t powers = get(h, R_PLAYER + P_POWERS, 1U), super = get(h, R_SUPER, 1U);
  uint32_t v;
  if (get(h, R_PLAYER + P_ROUTINE, 1U) >= 6U) return;   /* too late */
  if ((what == G_SHIELD || what == G_STARS) && super != 0U) return;
  if (what == G_SHIELD) { (void)wr(h, R_PLAYER + P_POWERS, 1U, powers | 1U); (void)wr(h, R_SHIELD_OBJECT, 1U, 0x38U); (void)wr(h, R_SHIELD_OBJECT + 0x3EU, 2U, R_PLAYER); (void)wr(h, R_SOUND, 1U, 0xAFU); }
  else if (what == G_SHOES) {
    const uint32_t at = get(h, R_WHO, 2U) == 2U ? R_SPEEDS_TAILS : R_SPEEDS;
    if ((get(h, R_PLAYER + P_STATUS, 1U) & 0x40U) != 0U || super != 0U) return;   /* not under water */
    (void)wr(h, R_PLAYER + P_POWERS, 1U, powers | 4U); (void)wr(h, R_PLAYER + 0x34U, 2U, 0x4B0U); (void)wr(h, at, 2U, 0xC00U); (void)wr(h, at + 2U, 2U, 0x18U); (void)wr(h, at + 4U, 2U, 0x80U); (void)wr(h, R_SOUND, 1U, 0xFBU);
  } else if (what == G_STARS) {
    (void)wr(h, R_PLAYER + P_POWERS, 1U, powers | 2U); (void)wr(h, R_PLAYER + 0x32U, 2U, 0x4B0U); (void)wr(h, R_STARS, 1U, 0x35U); (void)wr(h, R_STARS + 0x3EU, 2U, R_PLAYER);
    if (get(h, R_BOSS_MUSIC, 1U) == 0U) (void)wr(h, R_SOUND, 1U, 0x97U);
  } else if (what == G_RINGS) { v = get(h, R_RINGS, 2U) + 50U; (void)wr(h, R_RINGS, 2U, v > 999U ? 999U : v); (void)wr(h, R_RINGS_DIRTY, 1U, 1U); (void)wr(h, R_SOUND, 1U, 0xB5U); }
  else if (what == G_LIFE) { v = get(h, R_LIVES, 1U); if (v < 99U) { (void)wr(h, R_LIVES, 1U, v + 1U); (void)wr(h, R_LIVES_DIRTY, 1U, 1U); (void)wr(h, R_SOUND, 1U, 0x98U); } }
  else { for (v = 0U; v < 7U; ++v) (void)wr(h, R_EMERALDS + 1U + v, 1U, 1U); (void)wr(h, R_EMERALDS, 1U, 7U); (void)wr(h, R_SOUND, 1U, 0x9DU);
    if (what == G_SUPER && get(h, R_RINGS, 2U) < 50U) { (void)wr(h, R_RINGS, 2U, 50U); (void)wr(h, R_RINGS_DIRTY, 1U, 1U); }   /* the next jump, held to its top, does the rest */
  }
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
  if ((edge & BTN_A) != 0U && title_waits(h) != 0U) { st.seq = 1U; st.suppress = pad; out = BTN_A; }
  if (out != pad) (void)h->input_set(1U, out);
}

static void coop_rules(const SegaModHost *h, uint32_t *joined, uint32_t *plays, uint32_t wanted);   /* src/coop.h */
static void on_post_input(const SegaModHost *h) {
  uint32_t powers;
  if (st.seq != 0U) { (void)wr(h, R_SELECT_ON, 1U, 1U); (void)wr(h, R_TITLE_ROW, 1U, 0U); }
  coop_rules(h, &st.game[S_JOINED], &st.game[S_PLAYS], st.opt[M_SCREENS]);
  if (in_play(h) == 0U) { st.fire = 0U; return; }
  if (st.fire == M_MONITOR + 1U) give(h, st.opt[M_MONITOR]);
  if (st.fire == M_WARP + 1U) warp(h, st.opt[M_WARP]);
  st.fire = 0U;
  powers = get(h, R_PLAYER + P_POWERS, 1U);
  if (st.opt[M_INVINCIBLE] != 0U) { if ((powers & 2U) == 0U) (void)wr(h, R_PLAYER + P_POWERS, 1U, powers | 2U); st.game[S_INVINCIBLE_ON] = 1U; }
  else if (st.game[S_INVINCIBLE_ON] != 0U) { if (get(h, R_PLAYER + 0x32U, 2U) == 0U && get(h, R_SUPER, 1U) == 0U) (void)wr(h, R_PLAYER + P_POWERS, 1U, powers & ~2U); st.game[S_INVINCIBLE_ON] = 0U; }
  hold_lives(h, st.opt[M_LIVES], R_LIVES);
}

static uint32_t g_seen, g_seen_routine, g_seen_lives, g_seen_powers, g_seen_yvel, g_seen_act, g_seen_spin, g_seen_charge, g_seen_super;
static void on_frame_end(const SegaModHost *h) {
  const uint32_t play = in_play(h), pause = paused(h);
  const uint32_t routine = get(h, R_PLAYER + P_ROUTINE, 1U), lives = get(h, R_LIVES, 1U), powers = get(h, R_PLAYER + P_POWERS, 1U), yvel = get(h, R_PLAYER + P_YVEL, 2U), act = get(h, R_ZONE, 2U);
  const uint32_t spin = get(h, R_PLAYER + P_SPIN, 1U), charge = get(h, R_PLAYER + P_CHARGE, 2U), super = get(h, R_SUPER, 1U);
  menu_follow(play, pause);
  if (rumble_gate(h, st.opt[M_RUMBLE], pause) != 0U && play != 0U && g_seen != 0U && act == g_seen_act) {
    if (routine == 6U && g_seen_routine < 6U) rumble(h, 60000U, 48000U, 420U);
    else if (routine == 4U && g_seen_routine == 2U) rumble(h, 48000U, 36000U, 220U);
    else if (super == 1U && g_seen_super == 0U) rumble(h, 40000U, 60000U, 600U);
    else if (lives > g_seen_lives && routine == 2U) rumble(h, 12000U, 40000U, 260U);
    else if ((powers & 1U) != 0U && (g_seen_powers & 1U) == 0U) rumble(h, 10000U, 24000U, 120U);
    else if (spin == 0U && g_seen_spin == 1U && routine == 2U) rumble(h, 36000U, 20000U, 160U);
    else if (spin == 1U && (g_seen_spin != 1U || charge > g_seen_charge)) rumble(h, 9000U, 22000U, 70U);
    else if (routine == 2U && (int16_t)yvel <= -0xA00 && (int16_t)g_seen_yvel > -0x800) rumble(h, 26000U, 14000U, 110U);   /* a spring */
  }
  g_seen = play; g_seen_routine = routine; g_seen_lives = lives; g_seen_powers = powers; g_seen_yvel = yvel; g_seen_act = act; g_seen_spin = spin; g_seen_charge = charge; g_seen_super = super;
}

/* ============================================================================================================ sprites that come round */
/* The sprite table keeps nine bits of a column. What the game draws 64 or more columns beyond the right edge of the picture therefore comes round and shows beside its LEFT edge, and the other way: a television never showed
 * either. A `before` hook on the routine that writes an object's sprites sees the object's whole column (D3), the entry it starts at (A2) and the layer being drawn (D7, counting down); it changes nothing. Each finished table is kept with the columns in it, and the
 * picture's own table is looked up among them, so the answer always belongs to the table on the screen, also after a saved state or when online play runs a frame again.
 * One thing comes round on purpose and was seen on a television: the girder in front of Chemical Plant. It stays. */
#define ENTRIES 80U
#define TABLES 4U
typedef struct Table { uint16_t column[ENTRIES]; int16_t from[ENTRIES]; uint8_t starts[ENTRIES]; } Table;
static Table g_table[TABLES];      /* a ring of the last tables; g_build is being filled */
static unsigned g_build, g_last, g_layer;   /* where the last object started, and its layer */
static uint32_t g_drawn;
static uint64_t g_drawn_frame;

static void table_clear(Table *t) { unsigned i; for (i = 0U; i < ENTRIES; ++i) { t->starts[i] = 0U; t->column[i] = 0U; t->from[i] = 0; } }
static void tables_reset(void) { unsigned i; for (i = 0U; i < TABLES; ++i) table_clear(&g_table[i]); g_build = 0U; g_last = 0U; g_layer = 0U; g_drawn = 0U; }
static void on_object(const SegaModHost *h) {
  uint32_t d3 = 0U, d7 = 0U, a2 = 0U, entry;
  if (h->read(SEGA_GEN_SPACE_M68K_HOOK_REGS, 3U, 4U, &d3) != 0 || h->read(SEGA_GEN_SPACE_M68K_HOOK_REGS, 7U, 4U, &d7) != 0 || h->read(SEGA_GEN_SPACE_M68K_HOOK_REGS, 10U, 4U, &a2) != 0) return;
  a2 &= 0xFFFFU;
  if (a2 < R_TABLE || a2 >= R_TABLE + ENTRIES * 8U) return;
  entry = (a2 - R_TABLE) / 8U;
  if (entry < g_last || (d7 & 0xFFFFU) > g_layer || (entry == g_last && g_drawn_frame != h->frame)) table_clear(&g_table[g_build]);   /* a new table */
  g_last = entry; g_layer = d7 & 0xFFFFU; g_drawn = 1U; g_drawn_frame = h->frame;
  g_table[g_build].starts[entry] = 1U; g_table[g_build].from[entry] = (int16_t)(d3 & 0xFFFFU);
}
static void table_keep(const SegaModHost *h) {   /* at the end of a frame in which the game drew its objects */
  unsigned i;
  if (g_drawn == 0U) return;
  for (i = 0U; i < ENTRIES; ++i) g_table[g_build].column[i] = (uint16_t)get(h, R_TABLE + i * 8U + 6U, 2U);
  g_table[(g_build + 1U) % TABLES] = g_table[g_build];   /* a frame that ran long may still be drawing */
  g_build = (g_build + 1U) % TABLES; g_drawn = 0U;
}

/* The entries of the picture's table that came round; with `shut`, also the two doors of k_door (drawn as scenery). Returns how many. */
#define DOOR_TILE 0x2328U
#define GIRDER 0x6373U   /* its name word, without the flips */
static unsigned strays(uint8_t *out, unsigned zone, unsigned shut) {
  const uint8_t *sat = pl.v->vram;
  const unsigned base = (unsigned)(pl.v->lines[0].registers[5] & 0x7EU) << 9;
  unsigned k, link, seen, n = 0U;
  const Table *t = NULL;
  for (k = 0U; k < TABLES && t == NULL; ++k) {
    const Table *c = &g_table[(g_build + TABLES - k) % TABLES];
    unsigned known = 0U;
    for (link = 0U, seen = 0U, t = c; seen < ENTRIES; ++seen) {
      const uint8_t *e = sat + ((base + link * 8U) & 0xFFFFU);
      if (((unsigned)c->column[link] & 0x1FFU) != (u16(e, 6U) & 0x1FFU)) { t = NULL; break; }
      known += c->starts[link];
      link = e[3] & 0x7FU;
      if (link == 0U || link >= ENTRIES) break;
    }
    if (known == 0U) t = NULL;
  }
  for (link = 0U, seen = 0U, k = ENTRIES; seen < ENTRIES; ++seen) {
    const uint8_t *e = sat + ((base + link * 8U) & 0xFFFFU);
    const int raw = (int)(u16(e, 6U) & 0x1FFU);
    unsigned stray = 0U;
    if (t != NULL) {
      if (t->starts[link] != 0U) k = link;
      if (k < ENTRIES && (zone != 13U || (u16(e, 4U) & 0x67FFU) != GIRDER)) { const int from = t->from[k], x = from + wrap_to(raw - from + 256, 512) - 256; stray = x < 0 || x >= 512 ? 1U : 0U; }   /* the column nearest to its object */
    }
    if (shut != 0U && (u16(e, 4U) & 0x67FCU) == DOOR_TILE && (raw < 128 || raw >= 448)) stray = 1U;
    if (stray != 0U) out[n++] = (uint8_t)link;
    link = e[3] & 0x7FU;
    if (link == 0U || link >= ENTRIES) break;
  }
  return n;
}
static int coop_wide(void);
static unsigned coop_far(uint8_t *out, unsigned shut);   /* src/coop.h */
static void strays_hide(const SegaGenesisRenderApi *r, unsigned zone, unsigned shut, uint32_t carrier) {
  static const uint8_t k_empty[8 * 8 * 4];
  uint8_t out[ENTRIES];
  const unsigned n = coop_wide() != 0 ? coop_far(out, shut) : strays(out, zone, shut);
  if (n == 0U) return;
  if (carrier != 0U && (layer_open(r, LAYER_HUD, 0U, 0U, 0, 0, 8U, 8U, 0U) == 0U || r->overlay_bitmap(0, 0, 8U, 8U, k_empty, 32U) != 0)) return;   /* the host leaves sprites out only together with some output */
  (void)r->suppress_sprites(out, n);
}

/* ============================================================================================================ the level */
static const uint8_t *g_ram;
static int g_off[2][ROWS_MAX];     /* the world column of screen column 0 */
static int g_wrow[2][2];           /* world cell row - plane cell row, of each screen */
static uint8_t g_ok[2][ROWS_MAX];  /* the picture shows the level on this row */
static unsigned g_loading;         /* a title card is up: rows without the level carry its bars */

static unsigned screen_of(unsigned l) { return pl.split != 0 && l >= (unsigned)pl.split ? 1U : 0U; }

/* The name word of world cell (cx, cy) of the foreground (0) or background (1) layout; -1 outside it. In the split screen a cell is as high as a block and shows the block's upper words. Metropolis goes round and round;
 * the backgrounds of Emerald Hill, Hill Top (its sky), Oil Ocean and Death Egg use the first four chunks only. */
static int back_width(unsigned zone, unsigned act) {   /* where the repeated pieces of a backdrop end: to the left of its first column it goes on with the last ones, and the layout has nothing behind them */
  if (zone == 4U || zone == 5U || zone == 13U) return 126 * 128;
  return zone == 15U ? (act == 0U ? 102 : 108) * 128 : 16384;
}
static int world_cell(unsigned plane, int cx, int cy) {
  const uint8_t *ram = g_ram;
  const unsigned zone = ram[R_ZONE];
  int wx = cx * 8, wy = cy * pl.tall;
  unsigned x, y, bw, row, word;
  if (plane == 1U || zone == 4U || zone == 5U) wy = wrap_to(wy, 2048);
  if (plane == 1U) wx = wrap_to(wx, zone == 0U || zone == 10U || zone == 14U || (zone == 7U && wy < 256) ? 512 : back_width(zone, ram[R_ACT]));
  if (wx < 0 || wy < 0 || wx >= 16384 || wy >= 2048) return -1;
  x = (unsigned)wx; y = (unsigned)wy;
  bw = u16(ram, R_CHUNKS + ram[R_LAYOUT + (y >> 7) * 0x100U + plane * 0x80U + (x >> 7)] * 0x80U + ((((y & 127U) >> 4) * 8U) + ((x & 127U) >> 4)) * 2U);
  row = pl.tall == 16 ? 0U : ((y >> 3) ^ (bw >> 11)) & 1U;
  word = u16(ram, R_BLOCKS + (bw & 0x3FFU) * 8U + (row * 2U + (((x >> 3) ^ (bw >> 10)) & 1U)) * 2U);
  return (int)(word ^ ((bw & 0xC00U) << 1));
}
static int same_cell(int w, unsigned vw) { if (w < 0) w = 0; return (unsigned)w == vw || (((unsigned)w & 0x7FFU) == 0U && (vw & 0x7FFU) == 0U); }
static int near_alias(int v, int ref, int size) { return ref + wrap_to(v - ref + size / 2, size) - size / 2; }

static int g_solid;   /* matching cells that are not blank: an empty plane matches an empty level */
static int row_matches(unsigned p, unsigned l, int off, int wrow) {
  const int col = floor_div(-pl.hs[p][l], 8), row = cell_row(p, l);
  int n = 0, x;
  for (x = 1; x < 40; x += 2) {
    const unsigned vw = plane_word(p, l, col + x, row);
    if (same_cell(world_cell(p, floor_div(off, 8) + x, row + wrow), vw) != 0) { ++n; if ((vw & 0x7FFU) != 0U) ++g_solid; }
  }
  return n;   /* of 20 */
}

/* Works out where in the level each row of plane `p` lies. The game's own scroll buffer says it in full (the VDP keeps it modulo the plane); rows whose cells are not the level's are marked. Returns the percentage
 * of the picture that agrees. */
static int world_plane(unsigned p) {
  const int wide = (int)pl.cols * 8, high = (int)pl.rows * pl.tall;
  int total = 0, good = 0, solid = 0, row0 = 1 << 20, col0 = 0;
  unsigned l, s;
  for (s = 0U; s < (pl.split != 0 ? 2U : 1U); ++s) {
    const unsigned from = s != 0U ? (unsigned)pl.split : 0U, to = s == 0U && pl.split != 0 ? (unsigned)pl.split : (unsigned)pl.height;
    const int ref = p == 1U ? (int)(int16_t)u16(g_ram, R_VSCROLL_BG) : s == 0U ? (int)(int16_t)u16(g_ram, R_CAMY) : (int)(int16_t)u16(g_ram, R_CAM2Y) - (int)from;
    int k, best = -1;
    for (k = 0; k < (p == 1U ? 9 : 1); ++k) {   /* a background's height is only known modulo the plane: the picture decides */
      const int wrow = floor_div(near_alias(pl.vs[p][from], ref, high) + high * ((k & 1) != 0 ? (k + 1) / 2 : -(k / 2)) - pl.vs[p][from], pl.tall);
      int n = 0, most = 0;
      for (l = from + 4U; l < to; l += 24U, most += 20) n += row_matches(p, l, near_alias(-pl.hs[p][l], -(int)(int16_t)u16(g_ram, R_HSCROLL + (pl.tall == 16 ? l / 2U : l) * 4U + p * 2U), wide), wrow);
      if (n > best) { best = n; g_wrow[p][s] = wrow; }
      if (n * 10 >= most * 9) break;
    }
  }
  for (l = 0U; l < (unsigned)pl.height; ++l) {
    const int hs = pl.hs[p][l], row = cell_row(p, l), col = floor_div(-hs, 8), off = near_alias(-hs, -(int)(int16_t)u16(g_ram, R_HSCROLL + (pl.tall == 16 ? l / 2U : l) * 4U + p * 2U), wide);
    int n;
    g_off[p][l] = off;
    if (l != 0U && row == row0 && col == col0 && floor_div(off, 8) == floor_div(g_off[p][l - 1U], 8) && (int)l != pl.split) { g_ok[p][l] = g_ok[p][l - 1U]; continue; }
    row0 = row; col0 = col;
    g_solid = 0;
    n = row_matches(p, l, off, g_wrow[p][screen_of(l)]);
    solid += g_solid;
    g_ok[p][l] = n >= 11 ? 1U : 0U;
    good += n; total += 20;
  }
  return total == 0 || solid * 10 < total ? 0 : good * 100 / total;
}
static int world_key(unsigned p, unsigned l) { return g_ok[p][l] != 0U ? (pl.hs[p][l] + g_off[p][l]) / 8 : 0x10000 + pl.hs[p][l]; }
static int world_serve(unsigned p, unsigned l) { return g_ok[p][l] != 0U || g_loading != 0U ? 1 : 0; }

/* Death Egg's first room: its two doors stand outside the original picture and answer to Sonic, so that in a wide view one of them opens and shuts all through the fight. While the camera is held there both are drawn shut, as
 * part of the scenery, from the door's own tiles. Cells: the left column, the top row; each door is 2 x 8. */
#define ROOM_HOLD 0x224U
static const int k_door[2][2] = {{0x1F0 / 8, 0x100 / 8}, {0x380 / 8, 0x140 / 8}};
static unsigned g_shut;
static int is_door(unsigned word) { return (word & 0x67FCU) == DOOR_TILE ? 1 : 0; }
static int door_cell(int cx, int cy) {
  unsigned i;
  for (i = 0U; i < 2U; ++i) { const int x = cx - k_door[i][0], y = cy - k_door[i][1]; if (x >= 0 && x < 2 && y >= 0 && y < 8) return (int)DOOR_TILE + x * 2 + (y & 1); }
  return -1;
}
static unsigned world_word(unsigned p, unsigned l, int c) {
  int w;
  if (g_ok[p][l] == 0U) { g_fill = FILL_EDGE; return fill_word(p, l, c); }
  if (p == 0U && g_shut != 0U && (w = door_cell(c + world_key(p, l), cell_row(p, l) + g_wrow[p][screen_of(l)])) >= 0) return (unsigned)w;
  w = world_cell(p, c + world_key(p, l), cell_row(p, l) + g_wrow[p][screen_of(l)]);
  return w >= 0 ? (unsigned)w : 0U;
}
static const Source k_world = {world_serve, world_key, world_word};

/* The camera's last place in each act: the picture's place in the view depends on nothing else, so that a boss that locks the screen does not move it. 0 = centred (Wing Fortress and Sky Chase begin and end in the sky). */
static const uint16_t k_range[17][2] = {{0x29A0, 0x2940}, {0, 0}, {0, 0}, {0, 0}, {0x2280, 0x1E80}, {0x2A80, 0}, {0, 0}, {0x2800, 0x3280}, {0, 0}, {0, 0}, {0x2F80, 0x2D00}, {0x2380, 0x2400}, {0x27A0, 0x2A80}, {0x2780, 0x2A80}, {0xDC0, 0},
                                        {0x28C0, 0x2B40}, {0, 0}};

/* Death Egg's last room, from the camera's first place in it to its last: it is 512 columns wide, so the view is kept inside its walls as at the ends of an act, and returns to the middle slowly on both ways out. */
#define ROOM_FIRST 0x680
#define ROOM_LAST 0x740
static int room_placement(int cam, int left, int margin) {
  const int ramp = RAMP * margin;
  if (cam >= ROOM_FIRST && cam <= ROOM_LAST) return placement(cam - ROOM_FIRST, ROOM_LAST - ROOM_FIRST, margin);
  if (cam < ROOM_FIRST && ROOM_FIRST - cam < ramp) return left * (ROOM_FIRST - cam) / ramp;
  if (cam > ROOM_LAST && cam - ROOM_LAST < ramp) return 2 * margin - (2 * margin - left) * (cam - ROOM_LAST) / ramp;
  return left;
}

/* The columns of the view left of a camera that stands at `cam`. */
static int view_at(int cam, int range, int margin) {
  const int left = margin > 0 && range > 0 ? placement(cam, range, margin) : margin;
  return margin > 0 && g_ram[R_ZONE] == 14U ? room_placement(cam, left, margin) : left;
}

/* ============================================================================================================ the half-pipe */
/* The picture of the half-pipe continued: every colour boundary that crosses the picture's edge goes on in its own direction. g_edge holds the EDGE_IN columns next to the edge, column 0 at the edge itself. */
#define EDGE_IN 72
#define EDGE_MARKS 40
#define HOOP_WIDTH 110
enum { PIPE_SKY = 0, PIPE_WALL = 49, PIPE_RIM = 50, PIPE_POST = 52, PIPE_POST_LIT = 53, PIPE_FAR = 54, PIPE_RAIL = 55 };   /* the colours of the track's art */
typedef struct Mark { int32_t y, slope, bend; uint8_t above, below; } Mark;   /* 1/256 pixel, per column outwards */
static uint8_t g_edge[LINES][EDGE_IN];
static Mark g_mark[EDGE_MARKS];
static Mark g_outer, g_low;   /* the outer side of a near hoop (bend 0: none), the rim's lower side */
static int g_hoop_w, g_hoop_from, g_hoop_to;   /* a hoop cut by the edge: its outer side ends that many columns outside, between these rows */
static int edge_crossing(int x, int y, unsigned a, unsigned b) { return y > 0 && y < (int)LINES && g_edge[y - 1][x] == a && g_edge[y][x] == b ? 1 : 0; }
static int edge_trace(Mark *m, int from) {   /* follows the boundary into the picture: the slope of the least-squares line through its first point; returns the columns followed */
  int x, y = m->y >> 8, d, best, step = 0, n = 0, miss = 0;
  int32_t sxx = 0, sxy = 0;
  const int y0 = y;
  for (x = from + 1; x < from + 25 && x < EDGE_IN; ++x) {
    best = 1000;
    for (d = 0; d <= 7 && best == 1000; ++d) {
      if (edge_crossing(x, y + step + d, m->above, m->below) != 0) best = step + d;
      else if (edge_crossing(x, y + step - d, m->above, m->below) != 0) best = step - d;
    }
    if (best == 1000) { if (++miss > 2) break; continue; }
    y += best; step = (step + best) / 2; ++n;
    sxx += (x - from) * (x - from); sxy += (x - from) * (y - y0);
  }
  m->slope = n >= 3 ? -(sxy * 256) / sxx : 0; m->bend = 0;
  return n;
}
static unsigned edge_marks(void) {
  unsigned n = 0U, k, y, post = 0U;
  int x, low = -1, rows, seen[EDGE_MARKS];
  g_hoop_w = 0; g_outer.bend = 0;
  for (y = 1U; y < LINES && n < EDGE_MARKS; ++y) if (g_edge[y][0] != g_edge[y - 1U][0]) {
    if (n != 0U && (int)y - (g_mark[n - 1U].y >> 8) < 4 && g_edge[y - 1U][0] == PIPE_SKY) { g_mark[n - 1U].below = g_edge[y][0]; continue; }   /* the thin gap behind the rim */
    g_mark[n].y = (int32_t)y * 256; g_mark[n].above = n != 0U ? g_mark[n - 1U].below : g_edge[y - 1U][0]; g_mark[n].below = g_edge[y][0];
    if (g_mark[n].below == PIPE_POST || g_mark[n].below == PIPE_POST_LIT) post = n + 1U;
    if (g_mark[n].above != g_mark[n].below) { g_mark[n].above = g_edge[y - 1U][0]; seen[n] = edge_trace(&g_mark[n], 0); if (n != 0U) g_mark[n].above = g_mark[n - 1U].below; ++n; }
  }
  if (n > 1U && g_mark[0].above == PIPE_FAR) {   /* a far piece of the track rising past the edge: it ends just outside */
    for (k = 0U; k + 1U < n && g_mark[k].below != PIPE_RIM; ++k) { }
    if (g_mark[k].below == PIPE_RIM && k != 0U) { post = k; g_mark[0].above = PIPE_SKY; }
  }
  while (post != 0U && post + 1U < n && g_mark[post].below == PIPE_RAIL) ++post;
  if (post != 0U && post < n && g_mark[0].above == PIPE_SKY && (g_mark[post].y >> 8) < 64) {   /* a post cut by the edge: the rim starts behind it */
    for (k = post; k < n; ++k) { g_mark[k - post] = g_mark[k]; seen[k - post] = seen[k]; }
    n -= post; g_mark[0].above = PIPE_SKY; g_mark[0].y += 512;
  } else post = 0U;
  for (k = 0U; k < n && low < 0; ++k) if (g_mark[k].above == PIPE_RIM && g_mark[k].below == PIPE_WALL) low = (int)k;
  if (low >= 1) {
    rows = (g_mark[low].y - g_mark[low - 1].y) >> 8;
    if (rows > 64) {   /* the rim and a hoop in one: the rim's own lower side is seen behind the hoop */
      const int top = g_mark[low - 1].y >> 8;
      for (x = 2; x < 40 && g_hoop_w == 0; ++x) for (y = (unsigned)top + 16U; (int)y < top + 64 && y < LINES; ++y) if (edge_crossing(x, (int)y, PIPE_RIM, PIPE_WALL) != 0) {
        Mark m; m.y = (int32_t)y * 256; m.above = PIPE_RIM; m.below = PIPE_WALL;
        if (edge_trace(&m, x) < 6) break;
        g_hoop_to = g_mark[low].y >> 8; m.y += m.slope * x; g_hoop_from = m.y >> 8; g_hoop_w = x < 13 ? 16 - x : 3; g_mark[low] = m; rows = (m.y - g_mark[low - 1].y) >> 8; seen[low] = 24;
        break;
      }
    }
    if (g_mark[low - 1].above == PIPE_SKY && (post != 0U || seen[low - 1] < 12 || g_mark[low - 1].slope > g_mark[low].slope) && rows < 64) g_mark[low - 1].slope = g_mark[low].slope - rows * 256 / 90;   /* the rim widens towards the eye */
    for (k = (unsigned)low + 1U; k < n; ++k) if (g_mark[k].slope < -64) g_mark[k].bend = -1;   /* a hoop turns upwards */
    for (k = (unsigned)low + 1U; k < n; ++k) if (g_mark[k].bend != 0 && g_mark[k].below == PIPE_RIM && (k + 1U == n || g_mark[k + 1U].below != PIPE_WALL)) { g_low = g_mark[low]; g_outer = g_mark[k]; g_outer.y += HOOP_WIDTH * 256; }   /* its outer side is still below the picture */
  }
  return n;
}
static void edge_column(unsigned n, int u, uint8_t *out, unsigned stride) {   /* column u >= 1 beyond the edge */
  unsigned k; int y = 0, to;
  uint8_t c = n != 0U ? g_mark[0].above : g_edge[0][0];
  for (k = 0U; k < n; ++k) {
    to = (g_mark[k].y + g_mark[k].slope * u + g_mark[k].bend * u * u) >> 8;
    if (to > (int)LINES) to = (int)LINES;
    for (; y < to; ++y) out[(unsigned)y * stride] = c;
    c = g_mark[k].below;
  }
  for (; y < (int)LINES; ++y) out[(unsigned)y * stride] = c;
  if (g_outer.bend != 0) for (y = (g_outer.y + g_outer.slope * u + g_outer.bend * u * u) >> 8; y < (int)LINES; ++y) if (y >= 0 && out[(unsigned)y * stride] == PIPE_RIM && y >= (g_low.y + g_low.slope * u) >> 8) out[(unsigned)y * stride] = PIPE_WALL;
  if (u <= g_hoop_w) for (y = g_hoop_from; y < g_hoop_to && y < (int)LINES; ++y) {
    const int h = g_hoop_to - g_hoop_from, t = y - g_hoop_from;
    if (y >= 0 && out[(unsigned)y * stride] == PIPE_WALL && u * h * h <= g_hoop_w * (h * h - t * t)) out[(unsigned)y * stride] = PIPE_RIM;
  }
}

/* Continues the picture of the pipe over `margin` columns on both sides; 0 = the picture does not show the pipe. */
static int pipe_draw(const SegaGenesisRenderApi *r, int margin) {
  unsigned side, l, n, wrong = 0U, sky = 0U;
  int x, u;
  if (margin > CANVAS_SIDE) margin = CANVAS_SIDE;
  for (side = 0U; side < 2U; ++side) for (l = 0U; l < LINES; ++l) {
    const unsigned c = plane_pixel(0U, side == 0U ? 0 : pl.width - 1, l);
    if (c == PIPE_SKY) ++sky;
    else if (c < PIPE_WALL || c > PIPE_RAIL) ++wrong;
  }
  if (wrong > 8U || sky >= 2U * LINES - 8U) return 0;
  for (side = 0U; side < 2U; ++side) {
    for (l = 0U; l < LINES; ++l) for (x = 0; x < EDGE_IN; ++x) g_edge[l][x] = (uint8_t)plane_pixel(0U, side == 0U ? x : pl.width - 1 - x, l);
    n = edge_marks();
    for (u = 1; u <= margin; ++u) edge_column(n, u, &g_canvas[side][0][u - 1], CANVAS_SIDE);
  }
  canvas_show(r, margin);
  return 1;
}

#include "src/coop.h"

/* ============================================================================================================ the frame */
static void hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const HudPiece k[] = {{0, 8, 4, 2, 0x6CA, 1}, {32, 8, 4, 2, 0x6E2, 1}, {64, 8, 4, 2, 0x6EA, 1}, {0, 24, 4, 2, 0x6DA, 1}, {40, 24, 4, 2, 0x6F2, 1}, {0, 40, 4, 2, 0x6D2, 1}, {32, 40, 1, 2, 0x6CA, 1}, {48, 40, 3, 2, 0x6FA, 1},
                               {0, 200, 2, 2, 0x7D4, 0}, {16, 200, 4, 2, 0x7D8, 1}};
  const unsigned warn = (g_ram[R_FLASH] & 8U) == 0U ? 1U : 0U;
  unsigned i;
  hud_clear();
  for (i = 0U; i < sizeof k / sizeof k[0]; ++i) {
    HudPiece p = k[i];
    if (warn != 0U && (((i == 5U || i == 6U) && u16(g_ram, R_RINGS) == 0U) || (i == 3U && g_ram[R_TIME + 1U] == 9U))) p.line = 0U;   /* the labels flash red */
    hud_piece(v, vdp, &p, 0);
  }
  hud_show(r, st.opt[M_HUD], 16);
}
/* The camera's last place in this act, 0 = the picture stays centred. */
static int act_range(unsigned zone, unsigned act) { return zone < 17U && act < 2U ? (int)k_range[zone][act] : 0; }

static const char *where_name(const SegaModHost *h) {
  const uint32_t act = get(h, R_ZONE, 2U);
  uint32_t i;
  for (i = 0U; i + 1U < WARPS; ++i) if (k_warp_act[i] == act) return k_warp_names[i];
  return "PAUSED";
}

static void on_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *r;
  const SegaGenesisFrameView *v;
  const char *scene;
  unsigned mode, level, zone, act, two, own = 1U, n = 0U, p;
  unsigned hud_up;
  int margin, left, right, fg;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->frame == NULL || f->vdp == NULL || f->frame->work_ram == NULL || f->frame->lines == NULL || f->frame->vram == NULL) return;
  r = f->render; v = f->frame; g_ram = st.game[S_JOINED] != 0U ? coop_ram(v->work_ram) : v->work_ram;
  mode = g_ram[R_MODE] & 0x7FU; zone = g_ram[R_ZONE]; act = g_ram[R_ACT]; two = u16(g_ram, R_TWO_PLAYERS) != 0U ? 1U : 0U;
  level = mode == MODE_LEVEL || mode == MODE_DEMO ? 1U : 0U;
  scene = level != 0U ? (two != 0U ? "split-screen" : mode == MODE_DEMO ? "demo" : "level") : mode == MODE_ENDING ? "ending" : mode == MODE_SPECIAL ? "special-stage" : mode == MODE_TITLE ? "title" : "screen";
  while (scene[n] != 0) ++n;
  (void)r->scene(scene, n);
  g_layer_px = 0U;
  planes_read(v, f->vdp);
  margin = (int)v->side; left = margin;
  if (margin > 0 && pl.usable != 0) {
    g_loading = level != 0U && (g_ram[R_STARTED] == 0U || (g_ram[R_MODE] & 0x80U) != 0U) ? 1U : 0U;
    fg = pl.width == 320 && mode != MODE_SPECIAL && mode != MODE_TITLE ? world_plane(0U) : 0;
    if ((level != 0U || fg >= 80) && two == 0U && act_range(zone, act) != 0 && mode != MODE_ENDING) left = placement((int)u16(g_ram, R_CAMX), act_range(zone, act), margin);
    if (level != 0U && two == 0U && zone == 14U) left = room_placement((int)u16(g_ram, R_CAMX), left, margin);
    g_shut = level != 0U && zone == 14U && g_ram[R_STARTED] != 0U && u16(g_ram, R_CAMX) == ROOM_HOLD && u16(g_ram, R_CAMX_MIN) == ROOM_HOLD && u16(g_ram, R_CAMX_MAX) == ROOM_HOLD ? 1U : 0U;
    right = 2 * margin - left;
    if (level != 0U || fg >= 80) {
      fill_plane(r, &k_world, 0U, left, right);
      (void)world_plane(1U);
      fill_plane(r, &k_world, 1U, left, right);
    } else if (mode == MODE_SPECIAL && pl.width == 256) { if (pipe_draw(r, margin) == 0) fill(r, 0U, FILL_EDGE, left, right); fill(r, 1U, FILL_OWN, left, right); }
    else if (mode == MODE_SPECIAL) for (p = 0U; p < 2U; ++p) fill(r, p, FILL_EDGE, left, right);
    else if (mode == MODE_SEGA || (mode == MODE_TITLE && g_ram[R_TITLE_OBJECT] != 0x0EU)) for (p = 0U; p < 2U; ++p) fill(r, p, FILL_EDGE, left, right);   /* the stripes, the text before the title */
    else if (mode == MODE_TITLE) { fill(r, 0U, FILL_BLANK, left, right); fill(r, 1U, FILL_OWN, left, right); }   /* the island's plane is wider than the picture */
    else { fill(r, 0U, FILL_BLANK, left, right); fill(r, 1U, FILL_REPEAT, left, right); }   /* the menus' wallpaper */
    if (left != margin) (void)r->view_left((uint32_t)left, (uint32_t)margin);
  }
  hud_up = level != 0U && g_ram[R_STARTED] != 0U && two == 0U ? 1U : 0U;
  if (hud_up != 0U) hud(r, v, f->vdp);
  if (hud_up != 0U && st.game[S_JOINED] != 0U && st.menu == 0U) own = coop_picture(f, margin, act_range(zone, act), st.opt[M_HUD], st.opt[M_JOIN]) == 0 ? 1U : 0U;   /* the menu is on the game's own picture: both see that */
  if (own != 0U && (margin > 0 || coop_wide() != 0) && pl.usable != 0 && level != 0U && two == 0U && pl.width == 320) strays_hide(r, zone, g_shut, hud_up != 0U && st.opt[M_HUD] != HUD_OFF ? 0U : 1U);
  if (st.menu != 0U) menu_draw(h, r, &k_theme, k_rows, ROWS, where_name(h));
  else if (title_waits(h) != 0U) sign_draw(r, &k_theme, "A: LEVEL SELECT", 4);
}

static int provider_init(void *state, const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  (void)state;
  state_reset(k_rows, ROWS); tables_reset();
  return h->platform == SEGA_MOD_PLATFORM && f != NULL && f->size >= offsetof(SegaGenesisFeatures, players) + sizeof f->players && f->players != NULL ? 0 : 1;
}
static void provider_phase(void *state, const SegaModHost *h) {
  (void)state;
  if (h->phase == SEGA_MOD_PHASE_RESET) { state_reset(k_rows, ROWS); tables_reset(); g_seen = 0U; g_rumbling = 0U; g_cue = 0U; }
  else if (h->phase == SEGA_MOD_PHASE_INPUT) on_input(h);
  else if (h->phase == SEGA_MOD_PHASE_POST_INPUT) on_post_input(h);
  else if (h->phase == SEGA_MOD_PHASE_FRAME_END) { table_keep(h); on_frame_end(h); }
  else if (h->phase == SEGA_MOD_PHASE_RENDER) on_render(h);
}
static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) { (void)state; (void)hook_id; on_object(h); return 0; }
static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) { (void)state; return state_save(out, cap, len); }
static int provider_load(void *state, const uint8_t *in, uint32_t len) { (void)state; g_seen = 0U; return state_load(k_rows, ROWS, k_game_max, in, len); }
static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 10U, SEGA_MOD_PLATFORM, "sonic2.widescreen-coop", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};
const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
