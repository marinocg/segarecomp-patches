/* The parts that the widescreen packages of Kid Chameleon, Sonic Spinball, Gunstar Heroes and Sonic 3D Blast have in common, byte for byte (tests/test_side_kit.py): the pause menu over the game's own pause, the chooser
 * on the title, the options, the text, the layers, the gamepad's rumble, the frame's pixels, the game's sprites drawn again at the ends of the view, the side pictures and the saved state.
 *
 * A provider defines the names below, includes this file once, and then defines the functions declared under "the game". */
#ifndef SIDE_KIT_H
#define SIDE_KIT_H
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#if !defined MENU_TITLE || !defined MOD_ID || !defined GO_CHOICES
#error "MENU_TITLE, MOD_ID, GO_CHOICES and the rows of the menu come from the provider"
#endif

#ifndef GO_PAUSED
#define GO_PAUSED 0             /* 1: GO TO is done on the Start press that ends the pause, else as soon as the game runs */
#endif
#define PICTURE_W 320
#define PICTURE_H 224
#define SIDE_MAX 64           /* the margin of a 2:1 view */
#define SIDE_256 96           /* the same view around a 256-pixel picture */
#define COVER_MAX 128         /* the most columns of a side picture */

#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define BTN_START 0x80U

#define PENDING_FRAMES 12U    /* a Start press opens the menu only if the game's own pause is seen within this many frames */
#define RESUME_FRAMES 30U
#define GO_FRAMES 240U        /* how long GO TO waits for a game that runs again */
#define OPTION_MAX 63U
#define GAME_WORDS 8U

/* A row of the menu. */
enum { ROW_RESUME, ROW_ACTION, ROW_CHOICE, ROW_GIVE, ROW_GO };
typedef struct Row {
  const char *label;
  uint32_t kind;               /* ROW_ACTION: A does it. ROW_CHOICE: Left, Right and A change it. ROW_GIVE: Left and Right choose, A does it. ROW_GO: the same, and the game is resumed */
  const char *const *names;    /* what a choice shows */
  uint32_t count, first;       /* how many choices, and the one after a reset */
} Row;
static const char *const k_off_on[2] = {"OFF", "ON"};
static const char *const k_hud_names[3] = {"WIDE", "CLASSIC", "OFF"};
#define HUD_WIDE 0U
#define HUD_CLASSIC 1U
#define HUD_OFF 2U

/* The mod state (saved with save states, rewind and replay; reset with the game). */
typedef struct ModState {
  uint32_t menu;               /* 1 while the pause menu is open */
  uint32_t cursor;             /* 0..MENU_ITEMS-1 */
  uint32_t prev;               /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;           /* buttons kept from the game until released */
  uint32_t pending;            /* 1..PENDING_FRAMES: a Start press in play waits for the game's pause */
  uint32_t resume_wait;        /* 1..RESUME_FRAMES: Start was sent, waiting for the game to run */
  uint32_t fire;               /* the rows whose action waits for the next post-input, one bit each */
  uint32_t done;               /* the rows whose action was done since the menu opened */
  uint32_t go;                 /* 1..GO_FRAMES: go there as soon as the game runs, 0 = no */
  uint32_t pick;               /* 1 while the title's chooser is open */
  uint32_t start;              /* the choice + 1 the next new game starts with, 0 = the game's own start */
  uint32_t held;               /* frames Left or Right has been held on a long list of choices */
  uint32_t in_play;            /* 1 while a player plays (paused or not) */
  uint32_t option[MENU_ITEMS]; /* what each row shows */
  uint32_t game[GAME_WORDS];   /* the provider's own */
} ModState;
#define STATE_WORDS (13U + MENU_ITEMS + GAME_WORDS)
static ModState st;

/* ------------------------------------------------------------------------------------------------------------ the game (defined by the provider) */
static const Row k_rows[MENU_ITEMS];
static uint32_t game_in_play(const SegaModHost *h);        /* a player plays, paused or not */
static uint32_t game_paused(const SegaModHost *h);
static uint32_t game_title(const SegaModHost *h);          /* the title waits for a button: C opens the chooser */
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap);
static uint32_t game_here(const SegaModHost *h);           /* the choice of the GO row that is played now */
static uint32_t game_go(const SegaModHost *h, uint32_t n); /* 1 = done */
static void game_start(const SegaModHost *h, uint32_t n);  /* every frame once a start was chosen on the title */
static uint32_t game_act(const SegaModHost *h, uint32_t row);   /* 1 = done */
static void game_keep(const SegaModHost *h);               /* every frame of play: the options that hold something */
static void game_events(const SegaModHost *h, uint32_t quiet);  /* the rumble; every frame */
static void game_forget(void);                             /* a reset or a loaded state: what was remembered belongs to another moment */
#ifdef GAME_EVERY_FRAME
static void GAME_EVERY_FRAME(const SegaModHost *h);        /* before each frame, in play or not */
#endif
static uint32_t game_word_max(uint32_t i);                 /* the largest valid st.game[i] */

/* The game's memory, and the words of the frame being shown. */
static int rd(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }
static int wr(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }
static uint32_t get(const SegaModHost *h, uint32_t offset, uint32_t width) { uint32_t v = 0U; return rd(h, offset, width, &v) == 0 ? v : 0U; }
static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }
static uint32_t ram16(const SegaGenesisFrameView *v, uint32_t at) { return rd16(v->work_ram + at); }
static int32_t s16(uint32_t v) { return (int32_t)(v & 0x7FFFU) - (int32_t)(v & 0x8000U); }

static uint32_t row_of(uint32_t kind) { uint32_t i; for (i = 0U; i < MENU_ITEMS && k_rows[i].kind != kind; ++i) { } return i; }
#define GO_ROW row_of(ROW_GO)

static void state_reset(void) {
  uint8_t *p = (uint8_t *)&st;
  uint32_t i;
  for (i = 0U; i < (uint32_t)sizeof st; ++i) p[i] = 0U;
  for (i = 0U; i < MENU_ITEMS; ++i) st.option[i] = k_rows[i].first;
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
/* Presentation only: the requests change nothing in the game and are not part of the mod state (the option is). */
#define UNKNOWN 0xFFFFFFFFUL
static uint32_t g_rumble_cue;     /* 1: the confirmation buzz of RUMBLE ON, sent at the next frame end */
static uint32_t g_rumbling;       /* 1 while a non-zero request may still be running */
static uint32_t g_strong;         /* frames a strong event still lasts: a light one does not cut it short */

static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}
/* An event that is always felt, and one that is felt only while nothing stronger is. */
static void feel(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) { rumble(h, low, high, ms); g_strong = ms * 60U / 1000U; }
static void feel_lightly(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) { if (g_strong == 0U) rumble(h, low, high, ms); }

static void rumble_step(const SegaModHost *h, uint32_t paused) {
  const uint32_t on = st.option[ITEM_RUMBLE], quiet = on == 0U || st.menu != 0U || paused != 0U || st.in_play == 0U ? 1U : 0U;
  if (g_strong != 0U) --g_strong;
  if (quiet != 0U) {   /* silence; the events seen meanwhile are not replayed */
    if (g_rumbling != 0U) rumble(h, 0U, 0U, 0U);
    if (g_rumble_cue != 0U && on != 0U && st.menu != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }
    g_strong = 0U;
  }
  game_events(h, quiet);
  g_rumble_cue = 0U;
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

static void step_choice(uint32_t row, uint32_t back) {
  const uint32_t n = k_rows[row].count;
  if (n != 0U) st.option[row] = back != 0U ? (st.option[row] + n - 1U) % n : (st.option[row] + 1U) % n;
}

/* Left or Right held on a long list goes on by itself. */
#define LONG_LIST 12U
static uint32_t repeats(uint32_t pad, uint32_t edge, uint32_t row) {
  if ((edge & (BTN_LEFT | BTN_RIGHT)) != 0U || (pad & (BTN_LEFT | BTN_RIGHT)) == 0U || k_rows[row].count < LONG_LIST) { st.held = 0U; return edge; }
  if (++st.held < 24U) return edge;
  st.held -= 4U;
  return edge | (pad & (BTN_LEFT | BTN_RIGHT));
}

static uint32_t menu_input(uint32_t pad, uint32_t edge) {
  const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U, back = (edge & BTN_LEFT) != 0U ? 1U : 0U;
  uint32_t kind;
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) == 0U) return 0U;
  kind = k_rows[st.cursor].kind;
  if (kind == ROW_RESUME) { if (confirm != 0U) return menu_resume(pad); }
  else if (kind == ROW_CHOICE) { step_choice(st.cursor, back); if (st.cursor == ITEM_RUMBLE && st.option[ITEM_RUMBLE] != 0U) g_rumble_cue = 1U; }
  else if (confirm == 0U) { if (kind != ROW_ACTION) { step_choice(st.cursor, back); st.done &= ~(1U << st.cursor); } }
  else if (kind == ROW_GO) { st.go = 1U; return menu_resume(pad); }
  else st.fire |= 1U << st.cursor;
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The title's chooser: C opens it, Left and Right change it, A or C takes it, B leaves everything as it was. */
static uint32_t pick_input(uint32_t edge) {
  if ((edge & (BTN_LEFT | BTN_RIGHT)) != 0U) step_choice(GO_ROW, (edge & BTN_LEFT) != 0U ? 1U : 0U);
  if ((edge & (BTN_A | BTN_C | BTN_START)) != 0U) { st.pick = 0U; st.start = st.option[GO_ROW] + 1U; }
  else if ((edge & BTN_B) != 0U) st.pick = 0U;
  return 0U;
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  if (st.menu != 0U) { edge = repeats(pad, edge, st.cursor); (void)h->input_set(1U, menu_input(pad, edge)); return; }
  if (st.pick != 0U) { st.suppress = pad; edge = repeats(pad, edge, GO_ROW); (void)h->input_set(1U, pick_input(edge)); return; }
  out = pad;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if ((edge & BTN_C) != 0U && game_title(h) != 0U) { st.option[GO_ROW] = st.start != 0U ? st.start - 1U : 0U; st.pick = 1U; st.suppress |= BTN_C; out &= ~BTN_C; }
  if ((edge & BTN_START) != 0U && st.in_play != 0U && st.resume_wait == 0U && game_paused(h) == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its own pause is seen */
  if (out != pad) (void)h->input_set(1U, out);
}

static void post_input(const SegaModHost *h) {
  uint32_t i;
#ifdef GAME_EVERY_FRAME
  GAME_EVERY_FRAME(h);
#endif
  if (st.start != 0U) game_start(h, st.start - 1U);
  if (st.in_play != 0U && game_in_play(h) != 0U) {
    for (i = 0U; i < MENU_ITEMS; ++i) if ((st.fire >> i & 1U) != 0U && game_act(h, i) != 0U) st.done |= 1U << i;
    game_keep(h);
  }
  st.fire = 0U;
  if (st.go == 0U) return;
  if (GO_PAUSED != 0) { (void)game_go(h, st.option[GO_ROW]); st.go = 0U; }
  else if (st.menu == 0U && st.resume_wait == 0U && game_paused(h) == 0U) {
    if (st.in_play == 0U || game_in_play(h) == 0U || game_go(h, st.option[GO_ROW]) != 0U) st.go = 0U;
    else if (++st.go > GO_FRAMES) st.go = 0U;   /* something the game must finish first */
  } else if (++st.go > GO_FRAMES) st.go = 0U;
}

static void frame_end(const SegaModHost *h) {
  const uint32_t paused = game_paused(h);
  st.in_play = game_in_play(h);
  if (game_title(h) == 0U) st.pick = 0U;
  rumble_step(h, paused);
  if (st.menu != 0U) { if (paused == 0U || st.in_play == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (paused != 0U && st.in_play != 0U) { st.menu = 1U; st.cursor = 0U; st.done = 0U; st.pending = 0U; st.option[GO_ROW] = game_here(h); }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (paused == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ layers and text */
static uint32_t g_layers, g_layer_px;   /* at most four layers a frame, sharing 65536 pixels: the menu or the chooser first, then the rest */

static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (g_layers >= 4U || g_layer_px + w * h > 65536U) return 0U;
  if (r->overlay_layer_bitmap(g_layers + 1U, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(g_layers + 1U) != 0) return 0U;
  g_layer_px += w * h;
  return ++g_layers;
}

#define MENU_W 208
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
  char line[32];
  uint32_t i, n;
  g_buf = g_menu; g_bw = MENU_W; g_bh = MENU_H;
  board();
  text_center(9, MENU_TITLE, 1, BRIGHT, SHADE);
  line[0] = 0; game_subtitle(h, line, sizeof line); text_center(20, line, 1, DIM, 0U);
  fill(16, 31, MENU_W - 32, 1, RULE);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 38 + (int32_t)i * 13;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? BRIGHT : WHITE, done = st.done >> i & 1U;
    line[0] = 0;
    if (k_rows[i].count != 0U && done == 0U) { n = append(line, 0U, sizeof line, "< "); n = append(line, n, sizeof line, k_rows[i].names[st.option[i]]); (void)append(line, n, sizeof line, " >"); }
    else if (done != 0U) (void)append(line, 0U, sizeof line, "DONE");
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, CURSOR); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, BRIGHT, SHADE); }
    text(24, iy, k_rows[i].label, 1, col, SHADE);
    text(MENU_W - 14 - text_w(line, 1), iy, line, 1, col, SHADE);
  }
  fill(16, MENU_H - 17, MENU_W - 32, 1, RULE);
  text_center(MENU_H - 12, k_rows[st.cursor].kind == ROW_GO ? "A GO THERE   B RESUME" : k_rows[st.cursor].kind == ROW_GIVE ? "A TAKE IT   B RESUME" : "A SELECT   B RESUME", 1, DIM, 0U);
  if (layer_open(r, 4U, 0U, 0, 0, MENU_W, MENU_H, 3U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* The title's chooser: a hint while it is closed. `up` pixels above the bottom of the picture. */
#define PICK_W 236
#define PICK_H 15
static uint8_t g_pick[PICK_W * PICK_H * 4];

static void draw_pick(const SegaGenesisRenderApi *r, int32_t up) {
  char line[40];
  const char *const *names = k_rows[GO_ROW].names;
  uint32_t n = 0U;
  if (st.pick != 0U) { n = append(line, 0U, sizeof line, "< "); n = append(line, n, sizeof line, names[st.option[GO_ROW]]); (void)append(line, n, sizeof line, " >  A OK  B NO"); }
  else if (st.start != 0U) { n = append(line, 0U, sizeof line, "START AT "); n = append(line, n, sizeof line, names[st.start - 1U]); (void)append(line, n, sizeof line, "  C CHANGE"); }
  else (void)append(line, 0U, sizeof line, PICK_HINT);
  g_buf = g_pick; g_bw = text_w(line, 1) + 14; g_bh = PICK_H;
  if (g_bw > PICK_W) g_bw = PICK_W;
  board();
  text_center(4, line, 1, st.pick != 0U ? BRIGHT : WHITE, SHADE);
  if (layer_open(r, 7U, 0U, 0, -up, (uint32_t)g_bw, PICK_H, 2U) == 0U) return;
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
static uint32_t plane_cols(const uint16_t *reg) { return ((uint32_t)reg[16] & 3U) == 0U ? 32U : ((uint32_t)reg[16] & 3U) == 1U ? 64U : 128U; }
static uint32_t plane_rows(const uint16_t *reg) { return ((uint32_t)reg[16] >> 4U & 3U) == 0U ? 32U : ((uint32_t)reg[16] >> 4U & 3U) == 1U ? 64U : 128U; }
/* The word of a cell of a plane, by its own column and row. */
static uint32_t cell_word(const SegaGenesisFrameView *v, uint32_t plane, int32_t row, int32_t c) {
  const uint16_t *reg = v->lines[0].registers;
  const uint32_t w = plane_cols(reg), hh = plane_rows(reg);
  return rd16(v->vram + ((plane_base(reg, plane) + (((uint32_t)row & (hh - 1U)) * w + ((uint32_t)c & (w - 1U))) * 2U) & 0xFFFEU));
}
/* The pixel of a plane at (x, y) of the picture; bit 8: it has priority. */
static uint32_t plane_pixel(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane, int32_t x, int32_t y) {
  const uint16_t *reg = v->lines[y].registers;
  const uint32_t w = plane_cols(reg), hh = plane_rows(reg);
  int32_t hs = 0, vs = 0;
  uint32_t px, py, word, c;
  if (vdp->read_hscroll(v->vram, reg, plane, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, reg, plane, (reg[11] & 4U) != 0U ? (uint32_t)x / 16U : 0U, &vs) != 0) return 0U;
  px = (uint32_t)(x - hs) & (w * 8U - 1U); py = (uint32_t)(y + vs) & (hh * 8U - 1U);
  word = rd16(v->vram + ((plane_base(reg, plane) + ((py >> 3U) * w + (px >> 3U)) * 2U) & 0xFFFEU));
  c = tile_pixel(v->vram, word, px & 7U, py & 7U);
  return c == 0U ? 0U : c | ((word & 0x8000U) != 0U ? 0x100U : 0U);
}

static const uint8_t k_all_rows[PICTURE_H / 8] = {255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U};
/* The VDP's own words beside the picture. */
static void serve_plane(const SegaGenesisRenderApi *r, uint32_t plane) { (void)r->scenery_generic_rows(plane, k_all_rows, PICTURE_H, PICTURE_H / 8U); }

/* How bright the frame is, 0 .. 255: its brightest colour while more than a few of its cells show something, else 0 (black between two scenes, a page of text). */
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
  for (y = 4; y < PICTURE_H; y += 8)
    for (x = 4; x < (int32_t)v->width; x += 8) {
      const uint32_t a = plane_pixel(v, vdp, 0U, x, y) & 63U, b = plane_pixel(v, vdp, 1U, x, y) & 63U;
      seen += (a != 0U && shines[a] != 0U) || (b != 0U && shines[b] != 0U) || (a == 0U && b == 0U && shines[reg[7] & 63U] != 0U) ? 1U : 0U;
    }
  return seen >= LIT_CELLS ? best : 0U;
}

/* ------------------------------------------------------------------------------------------------------------ the game's sprites */
typedef struct Piece { uint32_t entry, word; int32_t x, y, w, h; } Piece;   /* in the picture's own pixels */
/* The sprite table's entries in the order they are drawn; returns how many. */
static uint32_t sprites(const SegaGenesisFrameView *v, Piece out[80]) {
  const uint16_t *reg = v->lines[0].registers;
  const uint32_t sat = ((uint32_t)reg[5] & ((reg[12] & 1U) != 0U ? 0x7EU : 0x7FU)) << 9U, most = (reg[12] & 1U) != 0U ? 80U : 64U;
  uint32_t n, idx = 0U;
  for (n = 0U; n < most; ++n) {
    const uint8_t *e = v->vram + ((sat + idx * 8U) & 0xFFF8U);
    out[n].entry = idx; out[n].word = rd16(e + 4);
    out[n].x = (int32_t)(rd16(e + 6) & 0x1FFU) - 128; out[n].y = (int32_t)(rd16(e) & 0x3FFU) - 128;
    out[n].w = (int32_t)(((uint32_t)e[2] >> 2 & 3U) + 1U) * 8; out[n].h = (int32_t)(((uint32_t)e[2] & 3U) + 1U) * 8;
    idx = e[3] & 0x7FU;
    if (idx == 0U || idx >= most) { ++n; break; }
  }
  return n;
}
static uint32_t piece_pixel(const SegaGenesisFrameView *v, const Piece *p, int32_t px, int32_t py) {
  if (px < 0 || py < 0 || px >= p->w || py >= p->h) return 0U;
  if ((p->word & 0x0800U) != 0U) px = p->w - 1 - px;
  if ((p->word & 0x1000U) != 0U) py = p->h - 1 - py;
  return tile_pixel(v->vram, (p->word & 0xF800U & ~0x1800U) | ((p->word + (uint32_t)(px / 8 * (p->h / 8) + py / 8)) & 0x7FFU), (uint32_t)px & 7U, (uint32_t)py & 7U);
}

/* The HUD is made of sprites: those of `list` leave the picture and stand again at the two ends of the view, or nowhere. `right` of a piece: 0 = the left end, 1 = the right one. All of it is shown moved, or nothing is. */
#define HUD_PX_W 200
static uint8_t g_hud[2][HUD_PX_W * 64 * 4];
typedef struct HudPiece { Piece p; uint32_t right; } HudPiece;
static uint32_t hud_can_move(const SegaGenesisRenderApi *r) { return r->size >= offsetof(SegaGenesisRenderApi, suppress_sprites) + sizeof r->suppress_sprites && r->suppress_sprites != NULL ? 1U : 0U; }
static void hud_leave_out(const SegaGenesisRenderApi *r, const HudPiece *list, uint32_t n) {
  uint8_t entry[80];
  uint32_t i;
  for (i = 0U; i < n && i < 80U; ++i) entry[i] = (uint8_t)list[i].p.entry;
  if (i != 0U) (void)r->suppress_sprites(entry, i);
}
static void hud_move(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const HudPiece *list, uint32_t n) {
  int32_t x0[2] = {PICTURE_W, PICTURE_W}, x1[2] = {0, 0}, y0[2] = {PICTURE_H, PICTURE_H}, y1[2] = {0, 0}, px, py;
  uint32_t i, k, layers = 0U, area = 0U;
  for (i = 0U; i < n; ++i) {
    const Piece *p = &list[i].p;
    k = list[i].right;
    if (p->x < 0 || p->y < 0 || p->x + p->w > PICTURE_W || p->y + p->h > PICTURE_H) return;
    if (p->x < x0[k]) x0[k] = p->x;
    if (p->x + p->w > x1[k]) x1[k] = p->x + p->w;
    if (p->y < y0[k]) y0[k] = p->y;
    if (p->y + p->h > y1[k]) y1[k] = p->y + p->h;
  }
  for (k = 0U; k < 2U; ++k) if (x1[k] > x0[k]) {
    if (x1[k] - x0[k] > HUD_PX_W || y1[k] - y0[k] > 64) return;
    ++layers; area += (uint32_t)((x1[k] - x0[k]) * (y1[k] - y0[k]));
  }
  if (layers == 0U || g_layers + layers > 4U || g_layer_px + area > 65536U) return;   /* no room beside the menu: the game's own stays */
  for (k = 0U; k < 2U; ++k) {
    const int32_t w = x1[k] - x0[k], hh = y1[k] - y0[k];
    int32_t b;
    if (w <= 0) continue;
    for (b = 0; b < w * hh * 4; ++b) g_hud[k][b] = 0U;
    for (i = n; i-- > 0U;) {   /* the first of the list is the nearest */
      const Piece *p = &list[i].p;
      if (list[i].right != k) continue;
      for (py = 0; py < p->h; ++py) for (px = 0; px < p->w; ++px) {
        const uint32_t c = piece_pixel(v, p, px, py);
        uint8_t *d = g_hud[k] + ((size_t)(p->y - y0[k] + py) * (size_t)w + (size_t)(p->x - x0[k] + px)) * 4U;
        if (c != 0U && vdp->cram_rgb(v->lines[p->y + py].cram, c, d) == 0) d[3] = 0xFFU;
      }
    }
    if (layer_open(r, k != 0U ? 2U : 0U, 1U, k != 0U ? -(PICTURE_W - x1[k]) : x0[k], y0[k], (uint32_t)w, (uint32_t)hh, 2U) == 0U) return;
    (void)r->overlay_bitmap(0, 0, (uint32_t)w, (uint32_t)hh, g_hud[k], (uint32_t)w * 4U);
  }
  hud_leave_out(r, list, n);
}

/* ------------------------------------------------------------------------------------------------------------ the side pictures */
/* A side picture is this package's own drawing: `u` columns away from the picture, line `y`, 0 or 1 for the left or the right side. It is as bright as the game's palette. */
typedef uint32_t (*Painter)(int32_t u, int32_t y, uint32_t right);
static uint8_t g_side[2][COVER_MAX * PICTURE_H * 4];
static uint32_t g_art[2][COVER_MAX * PICTURE_H];
static Painter g_art_of[2];

static void draw_side(const SegaGenesisRenderApi *r, Painter paint, uint32_t right, int32_t cover, uint32_t lit) {
  int32_t u, y;
  if (cover <= 0) return;
  if (cover > COVER_MAX) cover = COVER_MAX;
  if (g_art_of[right] != paint) { for (y = 0; y < PICTURE_H; ++y) for (u = 0; u < COVER_MAX; ++u) g_art[right][y * COVER_MAX + u] = paint(u, y, right); g_art_of[right] = paint; }
  for (y = 0; y < PICTURE_H; ++y)
    for (u = 0; u < cover; ++u) {
      const uint32_t c = g_art[right][y * COVER_MAX + u];
      uint8_t *d = g_side[right] + ((size_t)y * (size_t)cover + (size_t)(right == 0U ? cover - 1 - u : u)) * 4U;
      d[0] = (uint8_t)((c >> 24) * lit / 255U); d[1] = (uint8_t)(((c >> 16) & 255U) * lit / 255U); d[2] = (uint8_t)(((c >> 8) & 255U) * lit / 255U); d[3] = 0xFFU;
    }
  if (layer_open(r, right != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)cover, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)cover, PICTURE_H, g_side[right], (uint32_t)cover * 4U);
}
static void draw_sides(const SegaGenesisRenderApi *r, Painter paint, int32_t m, uint32_t lit) { draw_side(r, paint, 0U, m, lit); draw_side(r, paint, 1U, m, lit); }
static uint32_t rgba_of(int32_t red, int32_t green, int32_t blue) {
  const int32_t a = red < 0 ? 0 : red > 255 ? 255 : red, b = green < 0 ? 0 : green > 255 ? 255 : green, c = blue < 0 ? 0 : blue > 255 ? 255 : blue;
  return (uint32_t)a << 24 | (uint32_t)b << 16 | (uint32_t)c << 8 | 0xFFU;
}

/* How many of the 2 x margin extra columns lie left of the picture: centred, moved so that the view stays inside the room. A room narrower than the view stands in its middle. */
static int32_t placement(int32_t margin, int32_t cam, int32_t room_from, int32_t room_to) {
  int32_t left = margin;
  const int32_t room_left = cam - room_from, room_right = room_to - (cam + PICTURE_W);
  if (room_left + room_right < 2 * margin) left = room_left + (2 * margin - room_left - room_right) / 2;
  else {
    if (left < 2 * margin - room_right) left = 2 * margin - room_right;
    if (left > room_left) left = room_left;
  }
  return left < 0 ? 0 : left > 2 * margin ? 2 * margin : left;
}
static int32_t clamp0(int32_t v, int32_t top) { return v < 0 ? 0 : v > top ? top : v; }

/* The margin this very frame is produced with; 0 at the original aspect, or when the frame cannot be read. */
static int32_t frame_open(const SegaModHost *h, const SegaGenesisFeatures **features) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisFrameView *v;
  *features = NULL;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->render == NULL || f->vdp == NULL || (v = f->frame) == NULL) return 0;
  if (v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count < (uint32_t)PICTURE_H) return 0;
  *features = f;
  g_layers = 0U; g_layer_px = 0U;
  return (v->width == (uint32_t)PICTURE_W && v->side <= SIDE_MAX) || (v->width == 256U && v->side <= SIDE_256) ? (int32_t)v->side : 0;
}

/* ------------------------------------------------------------------------------------------------------------ the provider */
static void provider_render(const SegaModHost *h);
static void kit_forget(void) { g_rumble_cue = 0U; g_strong = 0U; game_forget(); }

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  (void)s16; (void)cell_word; (void)serve_plane; (void)sprites; (void)hud_can_move; (void)hud_leave_out; (void)hud_move; (void)clamp0; (void)draw_side; (void)feel_lightly;   /* not every game needs all of them */
  if (host->platform != SEGA_MOD_PLATFORM || host->platform_features == NULL) return 1;
  state_reset();
  return 0;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  switch (host->phase) {
    case SEGA_MOD_PHASE_RESET: state_reset(); kit_forget(); break;
    case SEGA_MOD_PHASE_INPUT: intercept(host); break;
    case SEGA_MOD_PHASE_POST_INPUT: post_input(host); break;
    case SEGA_MOD_PHASE_FRAME_END: frame_end(host); break;
    case SEGA_MOD_PHASE_RENDER: provider_render(host); break;
    default: break;
  }
}

/* The mod state as big-endian words, each checked against its largest value on load. */
static uint32_t *state_word(uint32_t i, uint32_t *most) {
  uint32_t *const f[13] = {&st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.resume_wait, &st.fire, &st.done, &st.go, &st.pick, &st.start, &st.held, &st.in_play};
  static const uint32_t top[13] = {1U, MENU_ITEMS - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, (1U << MENU_ITEMS) - 1U, (1U << MENU_ITEMS) - 1U, GO_FRAMES, 1U, GO_CHOICES, 24U, 1U};
  if (i < 13U) { *most = top[i]; return f[i]; }
  i -= 13U;
  if (i < MENU_ITEMS) { *most = k_rows[i].count != 0U ? k_rows[i].count - 1U : 0U; return &st.option[i]; }
  i -= MENU_ITEMS;
  *most = game_word_max(i);
  return &st.game[i];
}

static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  uint32_t i, k, most;
  (void)state;
  if (cap < STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS; ++i) { const uint32_t w = *state_word(i, &most); for (k = 0U; k < 4U; ++k) out[i * 4U + k] = (uint8_t)(w >> (24U - 8U * k)); }
  *len = STATE_WORDS * 4U;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  uint32_t v[STATE_WORDS], i, most = 0U;
  (void)state;
  if (len != STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS; ++i) { v[i] = (rd16(in + 4U * i) << 16U) | rd16(in + 4U * i + 2U); (void)state_word(i, &most); if (v[i] > most) return 1; }
  for (i = 0U; i < STATE_WORDS; ++i) *state_word(i, &most) = v[i];
  kit_forget();
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, MOD_ID, 1U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
#endif
