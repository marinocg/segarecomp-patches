/* Earthworm Jim Special Edition (USA, Sega CD): widescreen levels, the status figures at the ends of the view, a pause menu, a level choice on the title and gamepad rumble. A native ABI 2
 * minor 8 provider (product ADRs 0358, 0405 and 0406). With the default options it writes no guest memory: only what the player chooses in a menu is written.
 *
 * In the game's scrolling levels, plane A is drawn from a map of 16 x 16 pixel blocks in sub-CPU PRG RAM and a table of four name-table words per block in Word RAM. The provider builds the
 * cells beside the picture from the same two tables (frame.sub_ram), aligned with the scroll the VDP applies to the frame. A frame is served only when the level tables reproduce the plane A
 * cells the picture itself shows; every other scene (menus, cut scenes, levels drawn another way) is declined and presented as without this package.
 * Strict C11, SDK headers only. */
#include <segarecomp_mod_scd.h>

/* Side art (art.c). */
extern const uint16_t ewj_art_cram[8][16];
extern const uint8_t ewj_art_pixels[8][224 * 32];

#define PICTURE_W 320
#define PICTURE_H 224
#define MAP_BASE 0x20000U     /* sub PRG RAM: the level's block map, rows of 16-bit block offsets */
#define MAP_LIMIT 0x2A000U    /* the game's variables follow */
#define VAR_STRIDE 0x2A25AU   /* bytes per map row */
#define VAR_WIDTH 0x2A25CU    /* map width in blocks */
#define VAR_HEIGHT 0x2A260U   /* map height in blocks */
#define VAR_CAMERA_X 0x2A264U
#define VAR_CAMERA_Y 0x2A266U
#define VAR_BLOCKS 0x2A2ACU   /* sub address of the block table (in Word RAM) */
#define SUB_WORD_RAM 0x80000U
#define SUB_WORD_END 0xC0000U
#define REFERENCE_LINE 200    /* a line of the playfield: upper lines may be a band the game scrolls on its own */
#define CAMERA_SLACK 48       /* the camera variables may be a few frames ahead of the VDP's scroll */
#define MAX_COLS 128
#define MAX_ROWS 64
#define COLUMNS 20            /* 16 px column groups of per-column vertical scroll */
#define SIDE_GROUPS 8         /* groups beside the picture on each side: 128 px, more than the widest margin served */
#define MASK_PARTS 7          /* the game's black sprite column over the left 16 px: seven 16 x 32 sprites */

static const char *const k_level[31] = {"NEW JUNK CITY", "WHAT THE HECK? 1", "WHAT THE HECK? 2", "WHAT THE HECK? 3", "SNOT A PROBLEM 1", "SNOT A PROBLEM 2", "SNOT A PROBLEM 3", "FOR PETE'S SAKE", "BUTTVILLE 1", "BUTTVILLE 2", "LEVEL 5 - 1", "LEVEL 5 - 2", "LEVEL 5 - 3", "INTESTINAL DISTRESS", "DOWN THE TUBES", "TUBE RACE", "ANDY ASTEROIDS 1", "ANDY ASTEROIDS 2", "ANDY ASTEROIDS 3", "ANDY ASTEROIDS 4", "ANDY ASTEROIDS 5", "ANDY ASTEROIDS 6", "ANDY ASTEROIDS 7", "WHO TURNED OUT THE LIGHT 1", "WHO TURNED OUT THE LIGHT 2", "WHO TURNED OUT THE LIGHT 3", "WHO TURNED OUT THE LIGHT 4", "WHO TURNED OUT THE LIGHT 5", "PSYCROW", "BIG BRUTY", "MORE JUNK"}; /* the game's own title cards */

#define VAR_LEVEL 0x2A280U       /* the level entry, 0..30 (read by the game when it loads) */
#define VAR_NO_DAMAGE 0x2A298U   /* the game's own invincibility flag */
#define VAR_LIVES 0x2A2BCU       /* one ASCII digit */
#define VAR_AMMO 0x2F41AU        /* four ASCII digits */
#define VAR_ENERGY 0x2F422U      /* four ASCII digits, 0000..0100 */
#define VAR_PAUSED 0x2F624U
#define PROGRAM 0x7A02U          /* the loaded program, told by its first jump target */
#define PROGRAM_TITLE 0x000087FEU
#define PROGRAM_CONTINUE 0x000081BEU
#define LEVELS 31U

enum { ITEM_RESUME, ITEM_LEVEL, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_AMMO, ITEM_REFILL, ITEM_ART, MENU_ITEMS };
#define GO_UNPAUSE 1U   /* a level was chosen: wait for the game to run again */
#define GO_LEAVE 2U     /* the game was sent to its continue screen */
#define GO_ANSWER 3U    /* the continue screen is up: answer yes */
#define HOLD_FRAMES 700U /* the chosen level is held for the whole of its loading: letting go earlier mixes two levels */
#define GO_LIMIT 3000U  /* frames after which a pending choice is given up */

/* The mod state (save states, rewind and replay carry it; a reset restores the defaults). */
static struct State {
  uint32_t classic, menu, cursor, prev, suppress, pending, resume_wait, refill, refilled, lives, invincible, ammo, no_rumble, level, go, go_frames, pick, start, hold, kept_lives, damage_off, no_art;
} st;
#define STATE_WORDS ((uint32_t)(sizeof(struct State) / 4U))

static uint32_t g_prev_energy = 0xFFFFU, g_prev_lives = 0xFFFFU, g_prev_ammo = 0xFFFFU, g_kick;

static void state_reset(void) {
  uint32_t *w = (uint32_t *)&st, i;
  for (i = 0U; i < STATE_WORDS; ++i) w[i] = 0U;
  g_prev_energy = g_prev_lives = g_prev_ammo = 0xFFFFU;
  g_kick = 0U;
}

static uint32_t mem(const SegaModHost *h, uint32_t offset, uint32_t width) {
  uint32_t v = 0U;
  (void)h->read(SEGA_SCD_SPACE_SUB_PRG_RAM, offset, width, &v);
  return v;
}
static void poke(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t value) { (void)h->write(SEGA_SCD_SPACE_SUB_PRG_RAM, offset, width, value); }

/* A four-digit ASCII counter; 0xFFFF when it is not one. */
static uint32_t counter(const SegaModHost *h, uint32_t offset) {
  const uint32_t raw = mem(h, offset, 2U) << 16U | mem(h, offset + 2U, 2U);
  uint32_t i, v = 0U;
  for (i = 0U; i < 4U; ++i) {
    const uint32_t d = (raw >> (24U - 8U * i) & 0xFFU) - '0';
    if (d > 9U) return 0xFFFFU;
    v = v * 10U + d;
  }
  return v;
}
static void set_counter(const SegaModHost *h, uint32_t offset, uint32_t value) {
  poke(h, offset, 2U, ('0' + value / 1000U % 10U) << 8U | ('0' + value / 100U % 10U));
  poke(h, offset + 2U, 2U, ('0' + value / 10U % 10U) << 8U | ('0' + value % 10U));
}

/* ------------------------------------------------------------------------------------------------------------ rumble (presentation only) */
static void rumble(const SegaCdFeatures *f, uint32_t low, uint32_t high, uint32_t ms) {
  if (f != NULL && f->size >= sizeof(SegaCdFeatures) && f->rumble != NULL && st.no_rumble == 0U) (void)f->rumble(1U, low, high, ms);
}

static void rumble_events(const SegaModHost *h) {
  const SegaCdFeatures *f = (const SegaCdFeatures *)h->platform_features;
  const uint32_t energy = counter(h, VAR_ENERGY), ammo = counter(h, VAR_AMMO), digit = mem(h, VAR_LIVES, 1U) - '0';
  const uint32_t lives = digit <= 9U ? digit : 0xFFFFU, program = mem(h, PROGRAM, 2U) << 16U | mem(h, PROGRAM + 2U, 2U);
  const uint32_t live = program != PROGRAM_TITLE && program != PROGRAM_CONTINUE && mem(h, VAR_PAUSED, 1U) == 0U && st.go == 0U;
  if (g_kick != 0U) --g_kick;
  if (live && energy <= 200U && g_prev_energy <= 200U) {
    if (energy == 0U && g_prev_energy != 0U) rumble(f, 65535U, 32000U, 600U);
    else if (energy < g_prev_energy) { const uint32_t k = g_prev_energy - energy > 16U ? 16U : g_prev_energy - energy; rumble(f, 24000U + k * 1800U, 36000U + k * 1200U, 130U + k * 8U); }
    else if (energy > g_prev_energy && g_prev_energy != 0U && st.invincible == 0U && st.refill == 0U) rumble(f, 6000U, 24000U, 90U);
  }
  if (live && lives <= 9U && g_prev_lives <= 9U && lives == g_prev_lives + 1U && st.lives == 0U) rumble(f, 12000U, 40000U, 160U);
  if (live && ammo <= 9999U && g_prev_ammo <= 9999U && ammo < g_prev_ammo && g_kick == 0U) { rumble(f, 0U, 14000U, 50U); g_kick = 6U; }
  g_prev_energy = energy;
  g_prev_lives = lives;
  g_prev_ammo = ammo;
}

/* ------------------------------------------------------------------------------------------------------------ input and menus */
static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U;
  st.suppress = pad & ~SEGA_SCD_BUTTON_START;
  st.resume_wait = 1U;
  return SEGA_SCD_BUTTON_START; /* the game's own unpause, after the empty pads the menu delivered */
}

static uint32_t menu_input(uint32_t pad, uint32_t edge) {
  const uint32_t confirm = edge & (SEGA_SCD_BUTTON_A | SEGA_SCD_BUTTON_C), left = edge & SEGA_SCD_BUTTON_LEFT, right = edge & SEGA_SCD_BUTTON_RIGHT;
  if ((edge & (SEGA_SCD_BUTTON_B | SEGA_SCD_BUTTON_START)) != 0U) return menu_resume(pad);
  if ((edge & SEGA_SCD_BUTTON_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS, st.refilled = 0U;
  if ((edge & SEGA_SCD_BUTTON_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS, st.refilled = 0U;
  switch (st.cursor) {
    case ITEM_RESUME: if (confirm != 0U) return menu_resume(pad); break;
    case ITEM_LEVEL:
      if (left != 0U) st.level = (st.level + LEVELS - 1U) % LEVELS;
      if (right != 0U) st.level = (st.level + 1U) % LEVELS;
      if (confirm != 0U) { st.go = GO_UNPAUSE; st.go_frames = 0U; return menu_resume(pad); }
      break;
    case ITEM_HUD: if ((left | right | confirm) != 0U) st.classic ^= 1U; break;
    case ITEM_RUMBLE: if ((left | right | confirm) != 0U) st.no_rumble ^= 1U; break;
    case ITEM_LIVES: if ((left | right | confirm) != 0U) st.lives ^= 1U, st.kept_lives = 0U; break;
    case ITEM_INVINCIBLE: if ((left | right | confirm) != 0U) st.invincible ^= 1U; break;
    case ITEM_AMMO: if ((left | right | confirm) != 0U) st.ammo ^= 1U; break;
    case ITEM_REFILL: if (confirm != 0U) st.refill = 1U, st.refilled = 1U; break;
    case ITEM_ART: if ((left | right | confirm) != 0U) st.no_art ^= 1U; break;
    default: break;
  }
  return 0U; /* the paused game sees no button while the menu is open */
}

/* The title's level choice: C opens it, Left / Right change it, A takes it, B leaves. */
static uint32_t title_input(uint32_t pad, uint32_t edge) {
  uint32_t out = pad;
  if (st.pick == 0U) {
    if ((edge & SEGA_SCD_BUTTON_C) != 0U) { st.pick = 1U; st.level = st.start != 0U ? st.start - 1U : 0U; st.suppress |= SEGA_SCD_BUTTON_C; out &= ~SEGA_SCD_BUTTON_C; }
    if ((edge & SEGA_SCD_BUTTON_START) != 0U && st.start != 0U) st.hold = 1U; /* a game starts: its first level is the chosen one */
    return out;
  }
  if ((edge & SEGA_SCD_BUTTON_LEFT) != 0U) st.level = (st.level + LEVELS - 1U) % LEVELS;
  if ((edge & SEGA_SCD_BUTTON_RIGHT) != 0U) st.level = (st.level + 1U) % LEVELS;
  if ((edge & SEGA_SCD_BUTTON_A) != 0U) st.start = st.level + 1U, st.pick = 0U;
  if ((edge & SEGA_SCD_BUTTON_B) != 0U) st.start = 0U, st.pick = 0U;
  st.suppress = pad;
  return 0U;
}

static void input(const SegaModHost *h) {
  uint32_t pad = 0U, out, edge, program;
  if (h->input_get(1U, &pad) != SEGA_MOD_OK) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  program = mem(h, PROGRAM, 2U) << 16U | mem(h, PROGRAM + 2U, 2U);
  if (st.go == GO_ANSWER) { /* the continue screen: yes (right of the two answers), then Start */
    const uint32_t t = st.go_frames;
    (void)h->input_set(1U, t >= 60U && t < 90U ? SEGA_SCD_BUTTON_RIGHT : t >= 110U && t < 118U ? SEGA_SCD_BUTTON_START : 0U);
    return;
  }
  if (st.menu != 0U) { (void)h->input_set(1U, menu_input(pad, edge)); return; }
  if (st.go != 0U) { (void)h->input_set(1U, st.go == GO_UNPAUSE && st.resume_wait == 1U ? SEGA_SCD_BUTTON_START : 0U); return; }
  out = pad;
  if (program == PROGRAM_TITLE) out = title_input(pad, edge);
  else st.pick = 0U;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if ((edge & SEGA_SCD_BUTTON_START) != 0U && program != PROGRAM_TITLE && program != PROGRAM_CONTINUE && st.resume_wait == 0U) st.pending = 1U; /* the game pauses on this press: the menu opens when its flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

static void post_input(const SegaModHost *h) {
  const uint32_t program = mem(h, PROGRAM, 2U) << 16U | mem(h, PROGRAM + 2U, 2U), paused = mem(h, VAR_PAUSED, 1U) != 0U;
  const uint32_t digit = mem(h, VAR_LIVES, 1U) - '0';
  rumble_events(h);
  if (st.pending != 0U) {
    if (paused != 0U) { st.menu = 1U; st.cursor = 0U; st.pending = 0U; st.refilled = 0U; st.level = mem(h, VAR_LEVEL, 1U) % LEVELS; }
    else if (++st.pending > 8U) st.pending = 0U;
  }
  if (st.menu != 0U && paused == 0U) st.menu = 0U;
  if (st.resume_wait != 0U) {
    if (paused == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > 30U) { st.resume_wait = 0U; st.menu = st.go == 0U; st.go = 0U; }
  }
  if (program == PROGRAM_TITLE) g_prev_energy = 0xFFFFU;
  /* a level chosen on the title: held while the new game loads, released when the level runs */
  if (st.hold != 0U) {
    if (st.start == 0U || st.hold > HOLD_FRAMES) st.hold = 0U, st.start = 0U;
    else { poke(h, VAR_LEVEL, 1U, st.start - 1U); ++st.hold; }
  }
  /* a level chosen in the pause menu: the game's own way there is its continue screen, so the last life and the energy are taken and the screen is answered */
  if (st.go != 0U) {
    if (++st.go_frames > GO_LIMIT) st.go = 0U;
    if (st.go == GO_UNPAUSE && paused == 0U) {
      poke(h, VAR_LEVEL, 1U, st.level); poke(h, VAR_NO_DAMAGE, 1U, 0U); poke(h, VAR_LIVES, 1U, '0'); set_counter(h, VAR_ENERGY, 0U);
      st.go = GO_LEAVE; st.go_frames = 0U;
    } else if (st.go == GO_LEAVE && program == PROGRAM_CONTINUE) st.go = GO_ANSWER, st.go_frames = 0U;
    else if (st.go == GO_ANSWER && program != PROGRAM_CONTINUE) st.go = 0U;
    else if (st.go == GO_ANSWER && st.go_frames > 130U) st.go_frames = 0U; /* not taken: answer again */
    return;
  }
  if (program == PROGRAM_TITLE || program == PROGRAM_CONTINUE) return;
  /* the player's own options */
  if (st.invincible != 0U) { poke(h, VAR_NO_DAMAGE, 1U, 0xFFU); st.damage_off = 1U; }
  else if (st.damage_off != 0U) { poke(h, VAR_NO_DAMAGE, 1U, 0U); st.damage_off = 0U; }
  if (st.lives != 0U && digit <= 9U) {
    if (digit > st.kept_lives) st.kept_lives = digit;
    else if (digit < st.kept_lives) poke(h, VAR_LIVES, 1U, '0' + st.kept_lives);
  }
  if (st.ammo != 0U && counter(h, VAR_AMMO) < 1000U) set_counter(h, VAR_AMMO, 1000U);
  if (st.refill != 0U) {
    if (counter(h, VAR_ENERGY) != 0U && counter(h, VAR_ENERGY) <= 200U) set_counter(h, VAR_ENERGY, 100U); /* never revives */
    if (counter(h, VAR_AMMO) < 1000U) set_counter(h, VAR_AMMO, 1000U);
    st.refill = 0U;
  }
}

/* ------------------------------------------------------------------------------------------------------------ drawing: layers, text, menu */
static uint32_t g_layers, g_layer_px;
static uint8_t g_buf_menu[250 * 160 * 4];
static uint8_t *g_buf;
static int g_bw, g_bh;

static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (g_layers >= 4U || g_layer_px + w * h > 65536U) return 0U;
  if (r->overlay_layer_bitmap(g_layers + 1U, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(g_layers + 1U) != 0) return 0U;
  g_layer_px += w * h;
  return ++g_layers;
}

/* A 5 x 7 pixel font (this package's own), one byte per row, bit 4 = the left column. */
static const char k_glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789<>/-:.'?!";
static const uint8_t k_glyphs[][7] = {
  {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
  {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 2, 18, 12}, {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
  {17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
  {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4}, {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4}, {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
  {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}, {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14}, {14, 17, 1, 2, 4, 8, 31}, {31, 2, 4, 2, 1, 17, 14},
  {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14}, {6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8}, {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
  {2, 4, 8, 16, 8, 4, 2}, {8, 4, 2, 1, 2, 4, 8}, {1, 2, 2, 4, 8, 8, 16}, {0, 0, 0, 31, 0, 0, 0}, {0, 12, 12, 0, 12, 12, 0}, {0, 0, 0, 0, 0, 12, 12}, {4, 4, 8, 0, 0, 0, 0}, {14, 17, 1, 2, 4, 0, 4}, {4, 4, 4, 4, 4, 0, 4}};

static void put(int x, int y, uint32_t rgba) {
  uint8_t *d;
  if (x < 0 || y < 0 || x >= g_bw || y >= g_bh) return;
  d = g_buf + ((size_t)y * (size_t)g_bw + (size_t)x) * 4U;
  d[0] = (uint8_t)(rgba >> 24); d[1] = (uint8_t)(rgba >> 16); d[2] = (uint8_t)(rgba >> 8); d[3] = (uint8_t)rgba;
}

static int text_w(const char *s) { int n = 0; while (s[n] != 0) ++n; return n == 0 ? 0 : n * 6 - 1; }

static void text(int x, int y, const char *s, uint32_t rgba) {
  int pass, r, c;
  for (pass = 1; pass >= 0; --pass) {
    const char *t;
    int cx = x + pass;
    for (t = s; *t != 0; ++t, cx += 6) {
      uint32_t gi = 0U;
      while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *t) ++gi;
      if (k_glyph_chars[gi] == 0) continue;
      for (r = 0; r < 7; ++r)
        for (c = 0; c < 5; ++c)
          if (((k_glyphs[gi][r] >> (4 - c)) & 1U) != 0U) put(cx + c, y + r + pass, pass != 0 ? 0x000000FFU : rgba);
    }
  }
}

static void panel(int w, int h) {
  int x, y;
  g_buf = g_buf_menu; g_bw = w; g_bh = h;
  for (y = 0; y < h; ++y)
    for (x = 0; x < w; ++x) {
      const int ex = x < w - 1 - x ? x : w - 1 - x, ey = y < h - 1 - y ? y : h - 1 - y;
      put(x, y, ex + ey < 3 ? 0U : ex == 0 || ey == 0 || ex + ey == 3 ? 0x102008FFU : ex == 1 || ey == 1 || ex + ey == 4 ? 0x90D040FFU : (uint32_t)(20 + 30 * y / h) << 24 | (uint32_t)(40 + 20 * y / h) << 16 | 0x20F2U);
    }
}

static uint32_t append(char *line, uint32_t n, uint32_t cap, const char *t) { while (*t != 0 && n + 1U < cap) line[n++] = *t++; line[n] = 0; return n; }

static void level_label(char *line, uint32_t cap, const char *before, uint32_t level, const char *after) {
  const char number[3] = {(char)('0' + (level + 1U) / 10U), (char)('0' + (level + 1U) % 10U), 0};
  uint32_t n = append(line, 0U, cap, before);
  n = append(line, n, cap, number);
  n = append(line, n, cap, " ");
  n = append(line, n, cap, k_level[level]);
  (void)append(line, n, cap, after);
}

#define MENU_W 210
#define MENU_H (52 + 12 * MENU_ITEMS)
static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const labels[MENU_ITEMS] = {"RESUME", "GO TO LEVEL", "STATUS BAR", "RUMBLE", "INFINITE LIVES", "INVINCIBLE", "ENDLESS AMMO", "REFILL", "SIDE ART"};
  char line[48];
  uint32_t i;
  panel(MENU_W, MENU_H);
  text((MENU_W - text_w("EARTHWORM JIM")) / 2, 8, "EARTHWORM JIM", 0xFFE060FFU);
  level_label(line, sizeof line, "< ", st.level, " >");
  text((MENU_W - text_w(line)) / 2, 20, line, st.cursor == ITEM_LEVEL ? 0xFFFFFFFFU : 0x90A080FFU);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int y = 36 + 12 * (int)i;
    const uint32_t on = i == ITEM_RUMBLE ? st.no_rumble == 0U : i == ITEM_LIVES ? st.lives : i == ITEM_INVINCIBLE ? st.invincible : i == ITEM_ART ? st.no_art == 0U : st.ammo;
    const uint32_t color = i == st.cursor ? 0xFFE060FFU : 0xF0F0F0FFU;
    const char *value = i == ITEM_RESUME || i == ITEM_LEVEL ? "" : i == ITEM_HUD ? (st.classic != 0U ? "CLASSIC" : "WIDE") : i == ITEM_REFILL ? (st.refilled != 0U ? "DONE" : "") : on != 0U ? "ON" : "OFF";
    if (i == st.cursor) text(10 + (int)((h->frame >> 3) & 1U), y, ">", 0xFFE060FFU);
    text(22, y, labels[i], color);
    text(MENU_W - 14 - text_w(value), y, value, color);
  }
  text((MENU_W - text_w("A SELECT   B RESUME")) / 2, MENU_H - 12, "A SELECT   B RESUME", 0x90A080FFU);
  if (layer_open(r, 4U, 0U, 0, 0, MENU_W, MENU_H, 3U) != 0U) (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_buf, MENU_W * 4U);
}

static void draw_pick(const SegaGenesisRenderApi *r) {
  char line[48];
  int w;
  if (st.pick != 0U) level_label(line, sizeof line, "< ", st.level, " >  A OK");
  else if (st.start != 0U) level_label(line, sizeof line, "START AT ", st.start - 1U, "  C CHANGE");
  else (void)append(line, 0U, sizeof line, "C: CHOOSE A LEVEL");
  w = text_w(line) + 12;
  if (w > 250) w = 250;
  panel(w, 15);
  text((w - text_w(line)) / 2, 4, line, st.pick != 0U ? 0xFFE060FFU : 0xF0F0F0FFU);
  if (layer_open(r, 7U, 0U, 0, -2, (uint32_t)w, 15U, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, 15U, g_buf, (uint32_t)w * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the status figures at the ends of the view */
/* They are the game's sprites of the fourth palette with priority whose patterns lie in its status tiles. For a wide view they are left out of the picture and drawn again in three layers:
 * lives and face at the top left, ammunition at the bottom left, energy at the top right. */
#define HUD_MAX 40
typedef struct { int x, y, w, h; uint32_t attr; uint8_t entry, group; } Piece;
static Piece g_piece[HUD_MAX];
static uint8_t g_hud_buf[3][120 * 184 * 4];

/* Three level families lay the figures out differently (`level` is the entry index): the bungee levels hang a rope meter at each side (tiles of their own), and the tube race levels run a
 * gauge down the left with the bubble counter beside it. */
static uint32_t status_sprites(const SegaGenesisFrameView *view, uint32_t level) {
  const uint32_t table = (uint32_t)(view->lines[0].registers[5] & 0x7EU) << 9;
  const int bungee = level >= 4U && level <= 6U, tube = level >= 16U && level <= 22U;
  uint32_t i = 0U, n, found = 0U;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e = &view->vram[(table + i * 8U) & 0xFFF8U];
    const uint32_t attr = (uint32_t)(e[4] << 8 | e[5]), tile = attr & 0x7FFU;
    const int y = (int)(((e[0] << 8) | e[1]) & 0x3FF) - 128, x = (int)(((e[6] << 8) | e[7]) & 0x1FF) - 128, w = 8 * (((e[2] >> 2) & 3) + 1), h = 8 * ((e[2] & 3) + 1);
    int group = -1;
    if (x >= 0 && x + w <= PICTURE_W && y >= 0 && y + h <= PICTURE_H) {
      const int figure = (attr & 0xE000U) == 0xE000U && tile >= 0x680U && tile != 0x6BCU;
      if (tube) { if (figure && x < 120) group = 0; }
      else if (figure && (y < 56 || y >= 176)) group = y >= 176 ? 1 : x < 56 ? 0 : 2;
      if (bungee && y >= 32 && y < 136) {
        if (x == 16 && (attr & 0xE000U) == 0xE000U && tile >= 0x4C0U && tile < 0x4E0U) group = 0;
        if (x == 288 && (attr & 0xE000U) == 0xA000U && tile >= 0x460U && tile < 0x480U) group = 2;
      }
    }
    if (group >= 0 && found < HUD_MAX) {
      Piece *p = &g_piece[found++];
      p->x = x; p->y = y; p->w = w; p->h = h; p->attr = attr; p->entry = (uint8_t)i; p->group = (uint8_t)group;
    }
    i = e[3] & 0x7FU;
    if (i == 0U || i >= 80U) break;
  }
  return found;
}

static void draw_status(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *view, const SegaGenesisVdpHelpers *vdp, uint32_t level) {
  const uint32_t n = status_sprites(view, level);
  uint8_t gone[HUD_MAX];
  uint32_t i, count = 0U;
  int g;
  for (g = 0; g < 3; ++g) {
    int x0 = PICTURE_W, y0 = PICTURE_H, x1 = 0, y1 = 0, w, h, x, y;
    for (i = 0U; i < n; ++i) {
      const Piece *p = &g_piece[i];
      if (p->group != g) continue;
      if (p->x < x0) x0 = p->x;
      if (p->y < y0) y0 = p->y;
      if (p->x + p->w > x1) x1 = p->x + p->w;
      if (p->y + p->h > y1) y1 = p->y + p->h;
    }
    w = x1 - x0; h = y1 - y0;
    if (w <= 0 || h <= 0 || w > 120 || h > 184) continue;
    g_buf = g_hud_buf[g]; g_bw = w; g_bh = h;
    for (y = 0; y < h; ++y)
      for (x = 0; x < w; ++x) put(x, y, 0U);
    for (i = n; i-- > 0U;) { /* the first sprite of the table lies on top */
      const Piece *p = &g_piece[i];
      if (p->group != g) continue;
      for (y = 0; y < p->h; ++y)
        for (x = 0; x < p->w; ++x) {
          const int sx = (p->attr & 0x0800U) != 0U ? p->w - 1 - x : x, sy = (p->attr & 0x1000U) != 0U ? p->h - 1 - y : y;
          const uint32_t tile = ((p->attr & 0x7FFU) + (uint32_t)(sx / 8 * (p->h / 8) + sy / 8)) & 0x7FFU;
          const uint8_t two = view->vram[tile * 32U + (uint32_t)(sy % 8) * 4U + (uint32_t)(sx % 8) / 2U];
          const uint32_t ci = (sx & 1) != 0 ? two & 15U : (uint32_t)two >> 4U;
          uint8_t rgb[3];
          if (ci != 0U && vdp->cram_rgb(view->lines[p->y + y].cram, ((p->attr >> 13) & 3U) * 16U + ci, rgb) == 0) put(p->x - x0 + x, p->y - y0 + y, (uint32_t)rgb[0] << 24 | (uint32_t)rgb[1] << 16 | (uint32_t)rgb[2] << 8 | 0xFFU);
        }
    }
    /* reference 1: the whole view; the figures keep their distance from the top or bottom and from their own end */
    if (layer_open(r, g == 0 ? 0U : g == 1 ? 6U : 2U, 1U, g == 2 ? -(x0 > 8 ? 8 : x0) : x0, g == 1 ? -(PICTURE_H - y1) : y0, (uint32_t)w, (uint32_t)h, 1U) == 0U) continue;
    if (r->overlay_bitmap(0, 0, (uint32_t)w, (uint32_t)h, g_buf, (uint32_t)w * 4U) != 0) continue;
    for (i = 0U; i < n; ++i)
      if (g_piece[i].group == g) gone[count++] = g_piece[i].entry;
  }
  if (count != 0U) (void)r->suppress_sprites(gone, count);
}

static uint16_t g_words[MAX_COLS * MAX_ROWS];
static int16_t g_delta[PICTURE_H];
static int g_hs[PICTURE_H];
static uint8_t g_approximate[PICTURE_H / 8];
static int16_t g_columns[COLUMNS + 2 * SIDE_GROUPS];

typedef struct {
  const SegaModHost *host;
  uint32_t width, height, stride, blocks; /* blocks: offset of the block table in Word RAM */
  int failed;
} Level;

static uint32_t rd(Level *v, uint32_t space, uint32_t offset) {
  uint32_t value = 0U;
  if (v->host->read(space, offset, 2U, &value) != SEGA_MOD_OK) v->failed = 1;
  return value;
}

static int floor_div(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

/* The value congruent to `residue` modulo `period` that lies nearest `near`. */
static int unwrap(int residue, int near, int period) {
  int v = near + ((residue - near) % period + period) % period;
  return v - near > period / 2 ? v - period : v;
}

/* The name-table word of level cell (cx, cy), in 8 x 8 cells. Outside the map: the empty word. */
static uint16_t level_cell(Level *v, int cx, int cy) {
  uint32_t block, at;
  if (cx < 0 || cy < 0 || cx >= (int)v->width * 2 || cy >= (int)v->height * 2) return 0U;
  block = rd(v, SEGA_SCD_SPACE_SUB_PRG_RAM, MAP_BASE + (uint32_t)(cy / 2) * v->stride + (uint32_t)(cx / 2) * 2U);
  at = v->blocks + block + (uint32_t)((cy & 1) * 2 + (cx & 1)) * 2U;
  if ((at & 1U) != 0U || at + 2U > SUB_WORD_END - SUB_WORD_RAM) { v->failed = 1; return 0U; } /* tables half loaded: not a level */
  return (uint16_t)rd(v, SEGA_SCD_SPACE_SUB_WORD_RAM, at);
}

static int open_level(Level *v, const SegaModHost *host) {
  uint32_t high, low, table;
  v->host = host;
  v->failed = 0;
  v->stride = rd(v, SEGA_SCD_SPACE_SUB_PRG_RAM, VAR_STRIDE);
  v->width = rd(v, SEGA_SCD_SPACE_SUB_PRG_RAM, VAR_WIDTH);
  v->height = rd(v, SEGA_SCD_SPACE_SUB_PRG_RAM, VAR_HEIGHT);
  high = rd(v, SEGA_SCD_SPACE_SUB_PRG_RAM, VAR_BLOCKS);
  low = rd(v, SEGA_SCD_SPACE_SUB_PRG_RAM, VAR_BLOCKS + 2U);
  table = high << 16 | low;
  if (v->failed || v->width < 20U || v->width > 2048U || v->height < 14U || v->height > 2048U || v->stride != v->width * 2U || v->stride * v->height > MAP_LIMIT - MAP_BASE ||
      table < SUB_WORD_RAM || table >= SUB_WORD_END || (table & 1U) != 0U)
    return 0;
  v->blocks = table - SUB_WORD_RAM;
  return 1;
}

/* Does a window position register cover any of `cells` positions? Bit 7: from the position to the far edge; otherwise from the near edge up to it. */
static int window_shows(uint16_t reg, int cells) { return (reg & 0x80U) != 0U ? (int)(reg & 0x1FU) < cells : (reg & 0x1FU) != 0U; }

/* The game hides its column loading under a column of black sprites at the picture's left edge. Beside a wider picture that column is a hole, so those entries are left out. */
static uint32_t find_mask(const SegaGenesisFrameView *view, uint8_t *entries) {
  const uint32_t table = (uint32_t)(view->lines[0].registers[5] & 0x7EU) << 9;
  uint32_t i = 0U, n, found = 0U, rows = 0U, tile = 0U;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e = &view->vram[(table + i * 8U) & 0xFFF8U];
    const int y = (int)(((e[0] << 8) | e[1]) & 0x3FF) - 128, x = (int)(((e[6] << 8) | e[7]) & 0x1FF) - 128;
    const uint32_t attr = (uint32_t)(e[4] << 8 | e[5]);
    if (x == 0 && (e[2] & 0x0FU) == 0x07U && (attr & 0x8000U) != 0U && y >= 0 && y < PICTURE_H && y % 32 == 0 && (found == 0U || attr == tile) && (rows & 1U << (y / 32)) == 0U) {
      tile = attr;
      rows |= 1U << (y / 32);
      if (found < MASK_PARTS) entries[found++] = (uint8_t)i;
    }
    i = e[3] & 0x7FU;
    if (i == 0U || i >= 80U) break;
  }
  return found == MASK_PARTS ? found : 0U;
}

/* Does the word's pattern hold no visible pixel? */
static int blank(const SegaGenesisFrameView *view, uint16_t word) {
  const uint8_t *tile = &view->vram[(word & 0x7FFU) * 32U];
  uint32_t i;
  for (i = 0U; i < 32U; ++i)
    if (tile[i] != 0U) return 0;
  return 1;
}

/* ------------------------------------------------------------------------------------------------------------ side art */
/* Four screens have art drawn for this package beside the picture: the loading card before a level, the second loading picture, the one-screen sky of FOR PETE'S SAKE and the asteroid levels,
 * whose tunnel ends just past the original picture. It is drawn as the package's own sprites in the margins, above what lies there; where the level's platforms or one of the game's sprites
 * show, the art is cut away pixel by pixel, so it stays behind them. */
enum { ART_CARD, ART_TRUCK, ART_SKY, ART_ASTEROIDS };
#define SKY_LEVEL 7U
#define SKY_ROWS 144          /* the sky's art ends here: below are the moving platforms */
#define SKY_REACH 176         /* between these rows the art's last rows are reflected, where the level has nothing: the sky's glow reaches down there */
#define ART_W 64
static GenesisVirtualSpriteSet g_set;
static uint8_t g_cover[PICTURE_H][2 * ART_W]; /* 1 = something of the game shows here: left margin, then right */

/* A loading screen is told by the patterns of two parts of its picture that no level name or animation reaches. */
static uint32_t screen_hash(const SegaGenesisFrameView *view, int plane_b, int x0, int y0) {
  const uint16_t *reg = view->lines[0].registers;
  const uint32_t base = plane_b != 0 ? (uint32_t)(reg[4] & 7U) << 13 : (uint32_t)(reg[2] & 0x38U) << 10;
  uint32_t hash = 2166136261U, i;
  int x, y;
  for (y = y0; y < y0 + 4; ++y)
    for (x = x0; x < x0 + 8; ++x) {
      const uint32_t at = (base + (uint32_t)(y * 64 + x) * 2U) & 0xFFFEU;
      const uint32_t tile = (uint32_t)(view->vram[at] << 8 | view->vram[at + 1U]) & 0x7FFU;
      for (i = 0U; i < 32U; ++i) hash = (hash ^ view->vram[tile * 32U + i]) * 16777619U;
    }
  return hash;
}

static int loading_screen(const SegaGenesisFrameView *view) {
  const uint16_t *reg = view->lines[0].registers;
  if ((reg[1] & 0x40U) == 0U || (reg[16] & 0x33U) != 0x01U) return -1;
  if (screen_hash(view, 0, 30, 12) == 0x132FA419U && screen_hash(view, 0, 2, 18) == 0xA5610F8AU) return ART_CARD;
  if (screen_hash(view, 0, 16, 12) == 0x41DBA286U && screen_hash(view, 0, 22, 10) == 0x29C72D05U) return ART_TRUCK;
  return -1;
}

static void cover_sprites(const SegaGenesisFrameView *view, const uint8_t *gone, uint32_t gone_count) {
  const uint32_t table = (uint32_t)(view->lines[0].registers[5] & 0x7EU) << 9;
  uint32_t i = 0U, n, k;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e = &view->vram[(table + i * 8U) & 0xFFF8U];
    const uint32_t attr = (uint32_t)(e[4] << 8 | e[5]);
    const int y0 = (int)(((e[0] << 8) | e[1]) & 0x3FF) - 128, x0 = (int)(((e[6] << 8) | e[7]) & 0x1FF) - 128, w = 8 * (((e[2] >> 2) & 3) + 1), h = 8 * ((e[2] & 3) + 1);
    for (k = 0U; k < gone_count && gone[k] != i; ++k) {}
    if (k == gone_count && x0 != -128 && (x0 < 0 || x0 + w > PICTURE_W)) {
      int x, y;
      for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x) {
          const int px = x0 + x, py = y0 + y, at = px < 0 ? px + ART_W : px - PICTURE_W + ART_W;
          const int sx = (attr & 0x0800U) != 0U ? w - 1 - x : x, sy = (attr & 0x1000U) != 0U ? h - 1 - y : y;
          const uint32_t tile = ((attr & 0x7FFU) + (uint32_t)(sx / 8 * (h / 8) + sy / 8)) & 0x7FFU;
          if (py < 0 || py >= PICTURE_H || (px >= 0 && px < PICTURE_W) || at < 0 || at >= 2 * ART_W) continue;
          if ((view->vram[tile * 32U + (uint32_t)(sy % 8) * 4U + (uint32_t)(sx % 8) / 2U] >> ((sx & 1) != 0 ? 0 : 4) & 15U) != 0U) g_cover[py][at] = 1U;
        }
    }
    i = e[3] & 0x7FU;
    if (i == 0U || i >= 80U) break;
  }
}

/* A tile of one dark colour: the empty sky's filler, which the art may cover (a platform has tiles of one light colour, and keeps them). */
static int flat(const SegaGenesisFrameView *view, uint16_t word) {
  const uint8_t *tile = &view->vram[(word & 0x7FFU) * 32U];
  uint32_t i;
  if ((tile[0] >> 4) != (tile[0] & 15U)) return 0;
  for (i = 1U; i < 32U; ++i)
    if (tile[i] != tile[0]) return 0;
  if ((tile[0] & 15U) == 0U) return 1;
  i = 2U * (((word >> 13) & 3U) * 16U + (tile[0] & 15U));
  i = (uint32_t)view->lines[0].cram[i] << 8 | view->lines[0].cram[i + 1U];
  return (i >> 1 & 7U) + (i >> 5 & 7U) + (i >> 9 & 7U) <= 3U;
}

/* Submits the two panels of `scene`. `full` is the palette brightness the screen has when it is not fading (0: the art never fades). */
static void draw_art(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *view, int scene, uint32_t full) {
  uint32_t sum = 0U, i, count = 0U, used = 0U;
  int side, sx, sy, x, y;
  if (r->virtual_sprites == NULL) return;
  for (i = 0U; i < 64U; ++i) {
    const uint32_t c = (uint32_t)view->lines[0].cram[2U * i] << 8 | view->lines[0].cram[2U * i + 1U];
    sum += (c >> 1 & 7U) + (c >> 5 & 7U) + (c >> 9 & 7U);
  }
  if (full == 0U || sum > full) sum = full = 1U;
  g_set.budget_mode = (uint8_t)GENESIS_VSPRITE_BUDGET_EXTENDED; /* these are not the console's sprites: no per-line limit */
  g_set.space = (uint8_t)GENESIS_VSPRITE_SPACE_PRESENTATION;
  for (side = 0; side < 2; ++side) {
    const int panel = 2 * scene + side;
    for (i = 0U; i < 16U; ++i) {
      const uint32_t c = ewj_art_cram[panel][i];
      const uint32_t faded = ((c >> 1 & 7U) * sum / full) << 1 | ((c >> 5 & 7U) * sum / full) << 5 | ((c >> 9 & 7U) * sum / full) << 9;
      g_set.authored_cram[side * 32 + 2 * (int)i] = (uint8_t)(faded >> 8);
      g_set.authored_cram[side * 32 + 2 * (int)i + 1] = (uint8_t)faded;
    }
    for (sx = 0; sx < ART_W; sx += 32)
      for (sy = 0; sy < PICTURE_H; sy += 32) {
        uint32_t any = 0U;
        for (x = 0; x < 32; ++x)
          for (y = 0; y < 32; ++y) {
            /* the four cells of a column follow each other, then the next column */
            const uint32_t at = (used + (uint32_t)(x / 8 * 4 + y / 8)) * 32U + (uint32_t)(y % 8) * 4U + (uint32_t)(x % 8) / 2U;
            uint32_t ci = 0U;
            if (sy + y < PICTURE_H && g_cover[sy + y][side * ART_W + sx + x] == 0U) {
              const int row = scene == ART_SKY && sy + y >= SKY_ROWS ? 2 * SKY_ROWS - 1 - (sy + y) : sy + y;
              const uint8_t two = ewj_art_pixels[panel][row * 32 + (sx + x) / 2];
              ci = (x & 1) != 0 ? two & 15U : (uint32_t)two >> 4U;
            }
            if ((x & 1) == 0) g_set.authored_vram[at] = (uint8_t)(ci << 4);
            else g_set.authored_vram[at] = (uint8_t)(g_set.authored_vram[at] | ci);
            any |= ci;
          }
        if (any != 0U) {
          GenesisVirtualSprite *v = &g_set.sprites[count++];
          v->provenance = (uint8_t)GENESIS_VSPRITE_MOD_AUTHORED;
          v->layer = (uint8_t)GENESIS_VSPRITE_LAYER_ABOVE_ALL;
          v->width_cells = v->height_cells = 4U;
          v->palette = (uint8_t)side;
          v->tile_index = (uint16_t)used;
          v->x = (int16_t)((side == 0 ? -ART_W : PICTURE_W) + sx);
          v->y = (int16_t)sy;
          used += 16U;
        }
      }
  }
  g_set.count = count;
  if (count != 0U) (void)r->virtual_sprites(&g_set);
}

static void cover_clear(void) {
  int x, y;
  for (y = 0; y < PICTURE_H; ++y)
    for (x = 0; x < 2 * ART_W; ++x) g_cover[y][x] = 0U;
}

static void render(const SegaModHost *host, const SegaCdFeatures *f) {
  const SegaGenesisRenderApi *api = f->render;
  const SegaGenesisFrameView *view = f->frame;
  const SegaGenesisVdpHelpers *vdp = f->vdp;
  const int side = (int)view->side;
  Level level;
  int vs[COLUMNS], l, x, y, i, approximate = 0, cam_x, cam_y, vs_ref, raise_y, origin_x = 0, left, right, delta0 = 0, first_col, last_col, first_row, last_row, rows, cols, c, r, columns = 0;
  uint32_t plane_base = 0U, total = 0U, wrong = 0U, masked;
  uint8_t mask[MASK_PARTS];
  int sky = 0;
  uint32_t entry = 0U;

  if (side <= 0 || side > SIDE_GROUPS * 16 || view->width != PICTURE_W || view->height != PICTURE_H || view->line_count < PICTURE_H) goto decline;
  entry = mem(host, VAR_LEVEL, 1U);
  sky = entry == SKY_LEVEL && st.no_art == 0U;
  if (!open_level(&level, host)) goto decline;
  cam_x = (int)rd(&level, SEGA_SCD_SPACE_SUB_PRG_RAM, VAR_CAMERA_X);
  cam_y = (int)rd(&level, SEGA_SCD_SPACE_SUB_PRG_RAM, VAR_CAMERA_Y);

  for (l = 0; l < PICTURE_H; ++l) {
    const uint16_t *reg = view->lines[l].registers;
    int32_t hs = 0, v = 0;
    int delta, per_column;
    /* display on, H40, no interlace, 64 x 32 planes, no window on the picture (the game parks it below the last line) */
    if ((reg[1] & 0x40U) == 0U || (reg[12] & 0x87U) != 0x81U || (reg[16] & 0x33U) != 0x01U || window_shows(reg[17], 20) || window_shows(reg[18], PICTURE_H / 8)) goto decline;
    per_column = vdp->vscroll_is_per_column(reg);
    if (vdp->read_hscroll(view->vram, reg, 0U, (unsigned)l, &hs) != 0) goto decline;
    for (i = 0; i < COLUMNS; ++i) {
      if (vdp->read_vscroll(view->lines[l].vsram, reg, 0U, per_column ? (unsigned)(2 * i) : 0U, &v) != 0) goto decline;
      if (l == 0) vs[i] = (int)v;
      else if ((int)v != vs[i]) goto decline; /* vertical scroll changed within the frame */
    }
    g_hs[l] = (int)hs;
    delta = unwrap(-(int)hs, cam_x, 512) + (int)hs;
    if (l == 0) {
      plane_base = (uint32_t)(reg[2] & 0x38U) << 10;
      columns = per_column;
      delta0 = delta;
    } else if (((uint32_t)(reg[2] & 0x38U) << 10) != plane_base || per_column != columns || (delta - delta0) % 8 != 0) {
      goto decline;
    }
    g_delta[l] = (int16_t)((delta - delta0) / 8);
    if (l == REFERENCE_LINE) {
      origin_x = delta - (int)hs;
      if (origin_x - cam_x > CAMERA_SLACK || cam_x - origin_x > CAMERA_SLACK) goto decline;
    }
  }
  /* The level row is the plane row plus one offset for the whole frame (a multiple of the plane's height). */
  vs_ref = vs[COLUMNS / 2];
  raise_y = unwrap(vs_ref, cam_y, 256) - vs_ref;
  if (raise_y + vs_ref - cam_y > CAMERA_SLACK || cam_y - raise_y - vs_ref > CAMERA_SLACK) goto decline;

  /* The proof: the picture's own plane A cells are the level's. The outermost blocks may still be being drawn, so they are not asked. */
  for (y = 16; y < PICTURE_H - 16; y += 8) {
    const int hs = g_hs[y], fine = ((hs % 16) + 16) % 16, ox = delta0 + g_delta[y] * 8 - hs;
    for (x = 16; x < PICTURE_W - 16; x += 8) {
      const int group = floor_div(x - fine, 16), sy = y + vs[group < 0 ? 0 : group];
      const int px = floor_div(x - hs, 8), py = floor_div(sy, 8);
      const uint32_t at = plane_base + (uint32_t)(((py % 32 + 32) % 32) * 64 + ((px % 64 + 64) % 64)) * 2U;
      const uint16_t shown = (uint16_t)((view->vram[at & 0xFFFFU] << 8) | view->vram[(at + 1U) & 0xFFFFU]);
      ++total;
      /* a cell cut by a column or line boundary is compared at the same pixel in both */
      if (shown != level_cell(&level, floor_div(ox + x, 8), floor_div(raise_y + sy, 8))) ++wrong;
    }
  }
  if (level.failed || wrong * 100U > total) goto decline;

  /* Centred, but never showing past the first or last column of the level. */
  left = side;
  right = side;
  if (st.no_art == 0U && (sky != 0 || (entry >= 16U && entry <= 22U))) { /* the art covers both sides: the picture stays in the middle */ }
  else if (origin_x < left) left = origin_x > 0 ? origin_x : 0, right = 2 * side - left;
  else if ((int)level.width * 16 - (origin_x + PICTURE_W) < right) {
    right = (int)level.width * 16 - (origin_x + PICTURE_W);
    if (right < 0) right = 0;
    left = 2 * side - right;
    if (left > SIDE_GROUPS * 16) left = SIDE_GROUPS * 16;
  }

  /* Vertical scroll of the column groups beside the picture: the slope of the two outermost groups, continued. */
  first_row = vs[0];
  last_row = vs[0];
  for (i = 0; i < COLUMNS + 2 * SIDE_GROUPS; ++i) {
    const int group = i - SIDE_GROUPS;
    int v;
    if (group < 0) v = vs[0] + group * (vs[1] - vs[0]);
    else if (group >= COLUMNS) v = vs[COLUMNS - 1] + (group - COLUMNS + 1) * (vs[COLUMNS - 1] - vs[COLUMNS - 2]);
    else v = vs[group];
    g_columns[i] = (int16_t)v;
    if (v < first_row) first_row = v;
    if (v > last_row) last_row = v;
  }
  first_row = floor_div(first_row, 8);
  last_row = floor_div(last_row + PICTURE_H - 1, 8);

  first_col = 1 << 30;
  last_col = -(1 << 30);
  for (l = 0; l < PICTURE_H; ++l) {
    const int from = floor_div(-left - g_hs[l], 8) + g_delta[l] - 1, to = floor_div(PICTURE_W - 1 + (2 * side - left) - g_hs[l], 8) + g_delta[l] + 1;
    if (from < first_col) first_col = from;
    if (to > last_col) last_col = to;
  }
  rows = last_row - first_row + 1;
  cols = last_col - first_col + 1;
  if (cols > MAX_COLS || rows > MAX_ROWS || cols * rows > 4096) goto decline;
  for (r = 0; r < rows; ++r)
    for (c = 0; c < cols; ++c)
      /* plane cell -> level cell: the two differ by a whole number of cells */
      g_words[r * cols + c] = level_cell(&level, first_col + c + floor_div(delta0, 8), first_row + r + floor_div(raise_y, 8));
  /* A band the game holds still while the playfield scrolls (a sky picture one screen wide) has nothing beside it in the level: empty cells there get the picture's own, mirrored at its edges, and
   * those rows are reported as approximate. */
  for (i = 0; i < PICTURE_H / 8; ++i) g_approximate[i] = 0U;
  for (l = 0; l < PICTURE_H; ++l) {
    const int row = floor_div(l + vs_ref, 8) - first_row, offset = g_delta[l], left_col = floor_div(-g_hs[l], 8) + offset, right_col = floor_div(PICTURE_W - 1 - g_hs[l], 8) + offset;
    if (g_hs[l] != 0 || g_hs[REFERENCE_LINE] == 0 || row < 0 || row >= rows || (sky != 0 && l < SKY_ROWS)) continue;
    for (c = first_col; c <= last_col; ++c) {
      const int from = c < left_col ? 2 * left_col - 1 - c : c > right_col ? 2 * right_col + 1 - c : c;
      uint16_t *word = &g_words[row * cols + c - first_col];
      if (from == c || from < left_col || from > right_col || !blank(view, *word) || blank(view, g_words[row * cols + from - first_col])) continue;
      *word = (uint16_t)(g_words[row * cols + from - first_col] ^ 0x0800U);
      g_approximate[l >> 3] |= (uint8_t)(1U << (l & 7));
      approximate = 1;
    }
    /* the other lines of a row already filled are approximate too */
    if (l > 0 && floor_div(l - 1 + vs_ref, 8) - first_row == row && (g_approximate[(l - 1) >> 3] & 1U << ((l - 1) & 7)) != 0U) g_approximate[l >> 3] |= (uint8_t)(1U << (l & 7));
  }
  if (level.failed) goto decline;

  (void)api->scene("level", 5U);
  (void)api->scenery_window(0U, first_col, first_row, (uint32_t)cols, (uint32_t)rows, g_words);
  (void)api->scenery_row_origin(0U, g_delta, PICTURE_H, (uint32_t)sizeof g_delta);
  if (columns) (void)api->scenery_column_scroll(0U, -SIDE_GROUPS, g_columns, COLUMNS + 2 * SIDE_GROUPS);
  if (approximate) (void)api->scenery_approximate(0U, g_approximate, PICTURE_H, (uint32_t)sizeof g_approximate);
  (void)api->view_left((uint32_t)left, (uint32_t)side);
  if (st.classic == 0U) draw_status(api, view, vdp, mem(host, VAR_LEVEL, 1U));
  masked = find_mask(view, mask);
  if (masked != 0U) {
    (void)api->overlay_target(0U), (void)api->overlay_rect(0, 0, 1, 1, 0x00000000U); /* the sprites are left out only together with drawn output: a transparent pixel */
    (void)api->suppress_sprites(mask, masked);
    (void)api->view_bound(SEGA_GEN_COMPONENT_HUD);
  }
  if (st.no_art == 0U && (sky != 0 || (entry >= 16U && entry <= 22U))) {
    static uint8_t gone[80];
    uint32_t n = st.classic == 0U ? status_sprites(view, entry) : 0U, k;
    for (k = 0U; k < n; ++k) gone[k] = g_piece[k].entry;
    for (i = 0; i < (int)masked; ++i) gone[n++] = mask[i];
    cover_clear();
    cover_sprites(view, gone, n);
    if (sky != 0) {
      /* the level's own cells in the sky's margins (platforms) keep in front of the art */
      for (l = 0; l < PICTURE_H; ++l)
        for (x = 0; x < 2 * ART_W; ++x) {
          const int px = x < ART_W ? x - ART_W : x - ART_W + PICTURE_W;
          int group = floor_div(px - (((g_hs[l] % 16) + 16) % 16), 16) + SIDE_GROUPS, sy, col, row;
          uint16_t word;
          uint32_t tx, ty;
          if (l >= SKY_REACH) { g_cover[l][x] = 1U; continue; }
          if (group < 0) group = 0;
          if (group >= COLUMNS + 2 * SIDE_GROUPS) group = COLUMNS + 2 * SIDE_GROUPS - 1;
          sy = l + (columns ? g_columns[group] : vs_ref);
          col = floor_div(px - g_hs[l], 8) + g_delta[l] - first_col;
          row = floor_div(sy, 8) - first_row;
          if (col < 0 || col >= cols || row < 0 || row >= rows) continue;
          word = g_words[row * cols + col];
          if (flat(view, word) != 0) continue;
          tx = (uint32_t)(((px - g_hs[l]) % 8 + 8) % 8);
          ty = (uint32_t)(((sy % 8) + 8) % 8);
          if ((word & 0x0800U) != 0U) tx = 7U - tx;
          if ((word & 0x1000U) != 0U) ty = 7U - ty;
          if ((view->vram[(word & 0x7FFU) * 32U + ty * 4U + tx / 2U] >> ((tx & 1U) != 0U ? 0 : 4) & 15U) != 0U) g_cover[l][x] = 1U;
        }
    }
    draw_art(api, view, sky != 0 ? ART_SKY : ART_ASTEROIDS, sky != 0 ? 548U : 420U);
  }
  return;
decline:
  {
    const int screen = st.no_art == 0U && side > 0 && view->width == PICTURE_W && view->height == PICTURE_H && view->line_count >= PICTURE_H ? loading_screen(view) : -1;
    if (screen >= 0) {
      cover_clear();
      draw_art(api, view, screen, screen == ART_CARD ? 529U : 342U);
    }
  }
  (void)api->decline(SEGA_GEN_COMPONENT_SCENERY, SEGA_GEN_REASON_UNSUPPORTED_SCENE);
}

static void draw(const SegaModHost *host, const SegaCdFeatures *f) {
  g_layers = 0U;
  g_layer_px = 0U;
  if (st.menu != 0U) draw_menu(host, f->render);
  else if ((mem(host, PROGRAM, 2U) << 16U | mem(host, PROGRAM + 2U, 2U)) == PROGRAM_TITLE && (f->frame->line_count == 0U || loading_screen(f->frame) < 0))
    draw_pick(f->render); /* the title's program also shows the second loading picture: no hint there */
  render(host, f);
}

static void phase(void *state, const SegaModHost *host) {
  const SegaCdFeatures *f = (const SegaCdFeatures *)host->platform_features;
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) state_reset();
  else if (host->phase == SEGA_MOD_PHASE_INPUT) input(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  if (host->phase != SEGA_MOD_PHASE_RENDER || f == NULL || f->size < sizeof(SegaCdFeatures) || f->render == NULL || f->frame == NULL || f->vdp == NULL) return;
  draw(host, f);
}

/* The mod state as big-endian words. */
static int save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  const uint32_t *w = (const uint32_t *)&st;
  uint32_t i;
  (void)state;
  if (cap < STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS * 4U; ++i) out[i] = (uint8_t)(w[i / 4U] >> (24U - 8U * (i % 4U)));
  *len = STATE_WORDS * 4U;
  return 0;
}

static int load(void *state, const uint8_t *in, uint32_t len) {
  struct State next;
  uint32_t *w = (uint32_t *)&next, i;
  (void)state;
  if (len != STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS; ++i) w[i] = (uint32_t)in[4U * i] << 24U | (uint32_t)in[4U * i + 1U] << 16U | (uint32_t)in[4U * i + 2U] << 8U | in[4U * i + 3U];
  if (next.cursor >= MENU_ITEMS || next.level >= LEVELS || next.start > LEVELS || next.go > GO_ANSWER || next.menu > 1U) return 1;
  st = next;
  g_prev_energy = g_prev_lives = g_prev_ammo = 0xFFFFU;
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 8U, SEGA_MOD_PLATFORM, "earthworm-jim-se-widescreen", 1U, NULL, phase, NULL, save, load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
