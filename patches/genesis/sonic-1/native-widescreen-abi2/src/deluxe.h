/* The part the Sonic widescreen packages of this repository share, byte for byte (tests/test_sonic_widescreen.py compares the copies): the scenery beside the picture, the sideways placement of the
 * picture, layers and text, the relocated HUD, the pause menu, rumble and the saved mod state. A package is one self-contained project, so each carries its own copy. Strict C11, no libc, no game data.
 * The including provider supplies the game's own facts through the DX_* names listed at each section. */
#ifndef SONIC_DELUXE_H
#define SONIC_DELUXE_H
#include <segarecomp_mod_genesis.h>

#include <stddef.h>

#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define BTN_START 0x80U
#define LINES 224U

static unsigned u16(const uint8_t *r, unsigned a) { return ((unsigned)r[a & 0xFFFFU] << 8) | r[(a + 1U) & 0xFFFFU]; }
static int floor_div(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int wrap_to(int v, int size) { const int m = v % size; return m < 0 ? m + size : m; }
static int rd(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }
static uint32_t get(const SegaModHost *h, uint32_t offset, uint32_t size) { uint32_t v = 0U; return rd(h, offset, size, &v) == 0 ? v : 0U; }
static int wr(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

/* ============================================================================================================ the planes of this frame */
/* What the VDP does with each plane on each row of the picture: read once, from the frame's own registers. `usable` is 0 for a display the package does not extend. In the double-resolution mode of a split screen
 * the picture has 448 rows (two per line) and cells are 16 rows high. */
#define ROWS_MAX 448
typedef struct Planes {
  const SegaGenesisFrameView *v;
  int usable, columns;                /* columns: the vertical scroll differs per 16-pixel column */
  int width, height;                  /* of the picture */
  int tall;                           /* the rows of a cell: 8 or 16 */
  int split;                          /* the first row of the lower screen of a split display (0 = one screen) */
  int hs[2][ROWS_MAX], vs[2][ROWS_MAX];     /* the scroll of each row (vs: of the first column) */
  unsigned base[2][ROWS_MAX];
  unsigned cols, rows;                /* the size of a plane in cells */
  int blank;                          /* the word of a tile without a pixel, -1 = none */
} Planes;
static Planes pl;

static void planes_read(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const unsigned size[4] = {32U, 64U, 32U, 128U};
  unsigned l, p, t;
  pl.v = v; pl.usable = 0; pl.columns = 0; pl.split = 0; pl.width = (int)v->width; pl.height = (int)v->height; pl.tall = v->height == 448U ? 16 : 8; pl.blank = -1;
  if ((v->height != LINES && v->height != 2U * LINES) || v->line_count < LINES || (v->width != 320U && v->width != 256U)) return;
  pl.cols = size[v->lines[LINES / 2U].registers[16] & 3U]; pl.rows = size[(v->lines[LINES / 2U].registers[16] >> 4) & 3U];
  for (l = 0U; l < v->height; ++l) {
    const unsigned raster = pl.tall == 16 ? l / 2U : l;
    const SegaGenesisFrameLine *line = &v->lines[raster];
    if ((line->registers[12] & 6U) != (pl.tall == 16 ? 6U : 0U)) return;
    if (vdp->vscroll_is_per_column(line->registers) != 0) pl.columns = 1;
    for (p = 0U; p < 2U; ++p) {
      int32_t hs = 0, vs = 0;
      if (vdp->read_hscroll(v->vram, line->registers, p, l, &hs) != 0 || vdp->read_vscroll(line->vsram, line->registers, p, 0U, &vs) != 0) return;
      pl.hs[p][l] = (int)hs; pl.vs[p][l] = (int)vs;
      pl.base[p][l] = p == 0U ? (unsigned)(line->registers[2] & 0x38U) << 10 : (unsigned)(line->registers[4] & 7U) << 13;
    }
    if (pl.split == 0 && pl.base[0][l] != pl.base[0][0]) pl.split = (int)l;
  }
  for (t = 0U; t < 0x600U && pl.blank < 0; ++t) {
    const uint8_t *b = v->vram + t * 32U;
    unsigned i = 0U;
    while (i < 32U && b[i] == 0U) ++i;
    if (i == 32U) pl.blank = (int)t;
  }
  pl.usable = 1;
}

/* The cell row of the plane that row `l` of the picture shows, and the word the VDP's own plane holds at cell (c, r). */
static int cell_row(unsigned p, unsigned l) { return floor_div((int)l + pl.vs[p][l], pl.tall); }
static unsigned plane_word(unsigned p, unsigned l, int c, int r) {
  const unsigned a = pl.base[p][l] + (((unsigned)r & (pl.rows - 1U)) * pl.cols + ((unsigned)c & (pl.cols - 1U))) * 2U;
  return u16(pl.v->vram, a);
}

/* ============================================================================================================ scenery beside the picture */
/* The host looks a column outside the picture up at plane cell p = floor((x - hscroll) / 8) of the row, plus a whole-cell shift the package may state per row, in at most two windows of words per plane. A source
 * says which word belongs there: `word(plane, row, p)` for the rows it serves, with `key` = a number that is equal exactly for the rows of one cell row whose answers for one p are the same. Rows of one cell row with
 * different keys (parallax bands) get different shifts, so that they never share a window cell. A row it does not serve (`serve` 0), or a group for which no room is left, shows the VDP's own plane. */
typedef struct Source {
  int (*serve)(unsigned plane, unsigned line);
  int (*key)(unsigned plane, unsigned line);
  unsigned (*word)(unsigned plane, unsigned line, int p);
} Source;

#define WIN_ROWS 32
#define WIN_COLS 256
#define GROUPS 14
static int32_t g_cell[WIN_ROWS][WIN_COLS];
static uint16_t g_words[128 * WIN_ROWS];
static int16_t g_delta[ROWS_MAX];
static uint8_t g_mask[ROWS_MAX / 8];

/* The asked cells of a row: [0] .. [1] left of the picture, [2] .. [3] right of it. */
static void asked(unsigned plane, unsigned l, int left_px, int right_px, int a[4]) {
  const int hs = pl.hs[plane][l];
  a[0] = floor_div(-left_px - hs, 8); a[1] = left_px > 0 ? floor_div(-1 - hs, 8) : a[0] - 1;
  a[2] = floor_div(pl.width - hs, 8); a[3] = right_px > 0 ? floor_div(pl.width - 1 + right_px - hs, 8) : a[2] - 1;
}

/* The rows [from, to) of one plane in windows of at most `room` columns together, the first at column `away` + its natural place. */
static void fill_rows(const SegaGenesisRenderApi *r, const Source *src, unsigned plane, int left_px, int right_px, unsigned from, unsigned to, int room, int away) {
  static int8_t row_of[ROWS_MAX], group_of[ROWS_MAX];
  int rmin = 0, rmax = 0, have = 0, w1 = 0, used = -1, rows, rr, a[4], w;
  int count[WIN_ROWS], key[WIN_ROWS][GROUPS], shift[WIN_ROWS][GROUPS];
  unsigned l;
  for (l = from; l < to; ++l) {
    const int row = floor_div((int)l + pl.vs[plane][l], 8);
    row_of[l] = -1; group_of[l] = -1;
    if (src->serve(plane, l) == 0) continue;
    if (have == 0 || row < rmin) rmin = row;
    if (have == 0 || row > rmax) rmax = row;
    have = 1;
  }
  rows = have != 0 ? rmax - rmin + 1 : 0;
  if (rows > WIN_ROWS) rows = 0;   /* a display split into scroll regions far apart: the VDP's own plane */
  for (rr = 0; rr < rows; ++rr) count[rr] = 0;
  if (rows != 0)
    for (l = from; l < to; ++l) {
      int row, k, g;
      if (src->serve(plane, l) == 0) continue;
      row = floor_div((int)l + pl.vs[plane][l], 8) - rmin; k = src->key(plane, l);
      for (g = 0; g < count[row] && key[row][g] != k; ++g) { }
      if (g == GROUPS) continue;
      if (g == count[row]) { key[row][g] = k; shift[row][g] = away + floor_div(pl.hs[plane][l], 8); count[row] = g + 1; }   /* the natural place: window columns are screen columns */
      row_of[l] = (int8_t)row; group_of[l] = (int8_t)g;
    }
  have = 0;
  for (l = from; l < to; ++l) if (row_of[l] >= 0) {
    asked(plane, l, left_px, right_px, a);
    if (have == 0 || a[0] + shift[row_of[l]][group_of[l]] < w1) w1 = a[0] + shift[row_of[l]][group_of[l]];
    have = 1;
  }
  for (rr = 0; rr < rows; ++rr) for (int c = 0; c < WIN_COLS; ++c) g_cell[rr][c] = -1;
  for (rr = 0; rr < rows; ++rr) {
    int g;
    for (g = 0; g < count[rr]; ++g) {
      int step, placed = 0;
      for (step = 0; step <= 2 * room && placed == 0; ++step) {
        const int d = shift[rr][g] + ((step & 1) != 0 ? (step + 1) / 2 : -(step / 2));
        int pass, ok = 1;
        for (pass = 0; pass < 2 && ok != 0; ++pass)
          for (l = from; l < to && ok != 0; ++l) {
            int side, p;
            if (row_of[l] != rr || group_of[l] != g) continue;
            asked(plane, l, left_px, right_px, a);
            for (side = 0; side < 4 && ok != 0; side += 2)
              for (p = a[side]; p <= a[side + 1] && ok != 0; ++p) {
                const int col = p + d - w1;
                if (pass == 0) { if (col < 0 || col >= room || (g_cell[rr][col] >= 0 && (g_cell[rr][col] >> 16) != g)) ok = 0; }
                else if (g_cell[rr][col] < 0) { g_cell[rr][col] = (int32_t)((uint32_t)src->word(plane, l, p) | ((uint32_t)g << 16)); if (col > used) used = col; }
              }
          }
        if (ok != 0) { shift[rr][g] = d; placed = 1; }
      }
      if (placed == 0) for (l = from; l < to; ++l) if (row_of[l] == rr && group_of[l] == g) row_of[l] = -1;
    }
  }
  for (l = from; l < to; ++l) {
    if (row_of[l] < 0) g_mask[l >> 3] = (uint8_t)(g_mask[l >> 3] | (1U << (l & 7U)));
    else g_delta[l] = (int16_t)shift[row_of[l]][group_of[l]];
  }
  for (w = 0; used >= 0 && w <= used / 128; ++w) {
    const int cols = used + 1 - w * 128 > 128 ? 128 : used + 1 - w * 128;
    for (rr = 0; rr < rows; ++rr) for (int c = 0; c < cols; ++c) g_words[rr * cols + c] = (uint16_t)(g_cell[rr][w * 128 + c] < 0 ? 0 : g_cell[rr][w * 128 + c] & 0xFFFF);
    (void)r->scenery_window(plane, w1 + w * 128, rmin, (uint32_t)cols, (uint32_t)rows, g_words);
  }
}

static void fill_plane(const SegaGenesisRenderApi *r, const Source *src, unsigned plane, int left_px, int right_px) {
  const uint32_t n = (uint32_t)pl.height;
  unsigned l, any_mask = 0U, any_delta = 0U;
  for (l = 0U; l < ROWS_MAX / 8U; ++l) g_mask[l] = 0U;
  for (l = 0U; l < ROWS_MAX; ++l) g_delta[l] = 0;
  if (pl.split == 0 && pl.height == (int)LINES) fill_rows(r, src, plane, left_px, right_px, 0U, n, WIN_COLS, 0);
  else {   /* two screens, one window each; the lower one's lies far to the side */
    const unsigned at = pl.split != 0 ? (unsigned)pl.split : n / 2U;
    const int most = (WIN_COLS / 2 - pl.width / 8) / 2 * 8 - 8;   /* one window holds this much beside a double-resolution picture (21:9 all but a sliver); farther out the VDP's plane repeats */
    if (left_px > most) left_px = most;
    if (right_px > most) right_px = most;
    fill_rows(r, src, plane, left_px, right_px, 0U, at, WIN_COLS / 2, 0);
    fill_rows(r, src, plane, left_px, right_px, at, n, WIN_COLS / 2, 1024);
  }
  for (l = 0U; l < n; ++l) { if (g_mask[l >> 3] != 0U) any_mask = 1U; if (g_delta[l] != 0) any_delta = 1U; }
  if (any_delta != 0U) (void)r->scenery_row_origin(plane, g_delta, n, n * 2U);
  if (any_mask != 0U) (void)r->scenery_generic_rows(plane, g_mask, n, n / 8U);
}

/* The sources that need no knowledge of a level. OWN: the VDP's own plane, which repeats. BLANK: nothing. EDGE: the picture's outermost cell goes on (flat colours, stripes). MIRROR: the picture reflected at its edge.
 * REPEAT: a wallpaper goes on with the period the picture shows (EDGE where it shows none). */
enum { FILL_OWN, FILL_BLANK, FILL_EDGE, FILL_MIRROR, FILL_REPEAT };
static int g_fill, g_period, g_bounce = 64;   /* FILL_MIRROR: how many cells next to the edge are turned round, back and forth */
static int fill_serve(unsigned plane, unsigned l) { (void)plane; (void)l; return g_fill == FILL_OWN || (g_fill == FILL_BLANK && pl.blank < 0) ? 0 : 1; }
static int fill_key(unsigned plane, unsigned l) { return g_fill == FILL_BLANK ? 0 : pl.hs[plane][l]; }
static unsigned fill_word(unsigned plane, unsigned l, int p) {
  const int first = floor_div(-pl.hs[plane][l], 8), last = floor_div(pl.width - 1 - pl.hs[plane][l], 8), row = cell_row(plane, l);
  if (g_fill == FILL_BLANK) return (unsigned)pl.blank;
  if (p >= first && p <= last) return plane_word(plane, l, p, row);
  if (g_fill == FILL_REPEAT && g_period > 0) return plane_word(plane, l, first + wrap_to(p - first, g_period), row);
  if (g_fill != FILL_MIRROR) return plane_word(plane, l, p < first ? first : last, row);
  {
    const int out = p < first ? first - 1 - p : p - last - 1, at = out % (2 * g_bounce), in = at < g_bounce ? at : 2 * g_bounce - 1 - at;
    return plane_word(plane, l, p < first ? first + in : last - in, row) ^ (at < g_bounce ? 0x0800U : 0U);
  }
}
static const Source k_fill = {fill_serve, fill_key, fill_word};
static void fill(const SegaGenesisRenderApi *r, unsigned plane, int how, int left_px, int right_px) {
  g_fill = how; g_period = 0;
  if (how == FILL_REPEAT) {
    const int cells = pl.width / 8;
    int k, c, l;
    for (k = 1; k <= cells / 2 && g_period == 0; ++k) {
      int bad = 0;
      for (l = 4; l < pl.height; l += 8) {
        const int first = floor_div(7 - pl.hs[plane][l], 8), row = cell_row(plane, (unsigned)l);
        for (c = 0; c + k < cells; ++c) if (plane_word(plane, (unsigned)l, first + c, row) != plane_word(plane, (unsigned)l, first + c + k, row)) ++bad;
      }
      if (bad * 50 <= (cells - k) * pl.height / 8) g_period = k;
    }
  }
  fill_plane(r, &k_fill, plane, left_px, right_px);
}

/* Where the picture sits in the 2 x `margin` extra columns: how many of them lie left of it. A pure function of the camera (`cam`, from the first column of the level's world) and of the camera's last value `range`: at the
 * level's start the picture is at the left edge of the view, at its end at the right edge, in between centred, and it moves there slowly (one pixel per RAMP of the camera, so that the backgrounds do not visibly drift). */
#define RAMP 6
static int placement(int cam, int range, int margin) {
  int zone, lo, hi;
  if (cam < 0) cam = 0;
  if (cam > range) cam = range;
  if (range < 2 * margin) return range <= 0 ? margin : cam * 2 * margin / range;
  zone = range / 2 < RAMP * margin ? range / 2 : RAMP * margin;
  lo = cam < zone ? cam : zone; hi = range - cam < zone ? range - cam : zone;
  return margin * lo / zone + margin - margin * hi / zone;
}

/* ============================================================================================================ layers and text */
#define LAYER_HUD 1U        /* at most four layers a frame, sharing 65536 pixels */
#define LAYER_MENU 4U
static uint32_t g_layer_px;
static uint32_t layer_open(const SegaGenesisRenderApi *r, uint32_t index, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {
  if (g_layer_px + w * h > 65536U) return 0U;
  if (r->overlay_layer_bitmap(index, anchor, ref, dx, dy, w, h, z) != 0 || r->overlay_target(index) != 0) return 0U;
  g_layer_px += w * h;
  return 1U;
}

#define MENU_W 200
#define MENU_H 192   /* with the HUD: 38400 + 24192 layer pixels */
static uint8_t g_menu[MENU_W * MENU_H * 4];
static uint8_t *g_buf = g_menu;
static int32_t g_bw = MENU_W, g_bh = MENU_H;

/* A 5 x 7 pixel font (this package's own), one byte per row, bit 4 = the left column. */
static const char k_glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789<>/-:.+'&";
static const uint8_t k_glyphs[][7] = {
  {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
  {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 2, 18, 12}, {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
  {17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
  {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4}, {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4}, {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
  {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}, {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14}, {14, 17, 1, 2, 4, 8, 31}, {31, 2, 4, 2, 1, 17, 14},
  {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14}, {6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8}, {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
  {2, 4, 8, 16, 8, 4, 2}, {8, 4, 2, 1, 2, 4, 8}, {1, 2, 2, 4, 8, 8, 16}, {0, 0, 0, 31, 0, 0, 0}, {0, 12, 12, 0, 12, 12, 0}, {0, 0, 0, 0, 0, 12, 12}, {0, 4, 4, 31, 4, 4, 0}, {4, 4, 8, 0, 0, 0, 0}, {8, 20, 20, 8, 21, 18, 13}};

static void put(int32_t x, int32_t y, uint32_t rgba) {
  uint8_t *d;
  if (x < 0 || y < 0 || x >= g_bw || y >= g_bh) return;
  d = g_buf + ((size_t)y * (size_t)g_bw + (size_t)x) * 4U;
  d[0] = (uint8_t)(rgba >> 24); d[1] = (uint8_t)(rgba >> 16); d[2] = (uint8_t)(rgba >> 8); d[3] = (uint8_t)rgba;
}
static void box(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) { int32_t i, j; for (j = 0; j < h; ++j) for (i = 0; i < w; ++i) put(x + i, y + j, rgba); }
static int32_t text_w(const char *s, int32_t scale) { int32_t n = 0; while (s[n] != 0) ++n; return n == 0 ? 0 : (n * 6 - 1) * scale; }

/* Draws `s`, slanted by one pixel per `slant` rows (0 = upright), with a shadow one pixel down and right. */
static void text(int32_t x, int32_t y, const char *s, int32_t scale, int32_t slant, uint32_t rgba, uint32_t shadow) {
  int32_t pass;
  for (pass = shadow != 0U ? 0 : 1; pass < 2; ++pass) {
    int32_t cx = x + (pass == 0 ? 1 : 0);
    const char *t;
    for (t = s; *t != 0; ++t, cx += 6 * scale) {
      uint32_t gi = 0U;
      int32_t row, c;
      while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *t) ++gi;
      if (k_glyph_chars[gi] == 0) continue;   /* space and anything else: blank */
      for (row = 0; row < 7 * scale; ++row)
        for (c = 0; c < 5; ++c)
          if (((k_glyphs[gi][row / scale] >> (4 - c)) & 1U) != 0U) box(cx + c * scale + (slant != 0 ? (7 * scale - row) / slant : 0), y + row + (pass == 0 ? 1 : 0), scale, 1, pass == 0 ? shadow : rgba);
    }
  }
}
static void text_center(int32_t y, const char *s, int32_t scale, int32_t slant, uint32_t rgba, uint32_t shadow) { text((g_bw - text_w(s, scale)) / 2, y, s, scale, slant, rgba, shadow); }

/* Leaves out the game's sprites that lie wholly beside the picture, for screens where the game parks sprites there that a television never showed. The host does so only with some output of the same callback: `carrier` 1
 * makes a small empty layer for it. */
static inline void park_out(const SegaGenesisRenderApi *r, uint32_t carrier) {
  static const uint8_t k_empty[8 * 8 * 4];
  const uint16_t *reg = pl.v->lines[0].registers;
  const unsigned base = (reg[5] & (pl.width == 320 ? 0x7EU : 0x7FU)) << 9, most = pl.width == 320 ? 80U : 64U;
  uint8_t out[80];
  unsigned link = 0U, seen = 0U, n = 0U;
  do {
    const uint8_t *e = pl.v->vram + ((base + link * 8U) & 0xFFFFU);
    const int raw = (int)(u16(e, 6U) & 0x1FFU), x = raw - 128, w = (int)(((e[2] >> 2) & 3U) + 1U) * 8;
    if (raw != 0 && (x + w <= 0 || x >= pl.width)) out[n++] = (uint8_t)link;
    link = e[3] & 0x7FU;
  } while (link != 0U && link < most && ++seen < most);
  if (n == 0U) return;
  if (carrier != 0U && (layer_open(r, LAYER_HUD, 0U, 0U, 0, 0, 8U, 8U, 0U) == 0U || r->overlay_bitmap(0, 0, 8U, 8U, k_empty, 32U) != 0)) return;
  (void)r->suppress_sprites(out, n);
}

/* The look of the menu: each game's own colours (0xRRGGBBAA). DX: `static const Theme k_theme`. */
typedef struct Theme { const char *title; uint32_t top, bottom, rim, rim_dark, check_a, check_b, title_col, title_shade, item, chosen, dim; } Theme;

static uint32_t blend(uint32_t a, uint32_t b, int32_t n, int32_t d) {
  uint32_t out = 0U;
  int s;
  for (s = 0; s < 32; s += 8) out |= ((((a >> s) & 0xFFU) * (uint32_t)(d - n) + ((b >> s) & 0xFFU) * (uint32_t)n) / (uint32_t)d) << s;
  return out;
}

/* A board: a sky that gets lighter towards a checkered ground, cut corners, a ring-gold rim. `ground` is the height of the ground. */
static void board(const Theme *t, int32_t ground, uint32_t phase) {
  int32_t x, y;
  for (y = 0; y < g_bh; ++y)
    for (x = 0; x < g_bw; ++x) {
      const int32_t ex = x < g_bw - 1 - x ? x : g_bw - 1 - x, ey = y < g_bh - 1 - y ? y : g_bh - 1 - y, up = g_bh - 3 - y;
      uint32_t c = blend(t->top, t->bottom, y, g_bh);
      if (up < ground) c = ((((x + (int32_t)phase) >> 3) + (up >> 3)) & 1) != 0 ? t->check_a : t->check_b;
      else if (up == ground) c = t->rim;
      if (ex + ey < 5) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 5) c = t->rim_dark;
      else if (ex <= 2 || ey <= 2 || ex + ey <= 7) c = t->rim;
      else if (ex == 3 || ey == 3 || ex + ey == 8) c = t->rim_dark;
      put(x, y, c);
    }
}

/* A ring (8 x 8) that turns: four widths. */
static void ring(int32_t x, int32_t y, uint32_t frame) {
  static const uint8_t k[4][8] = {{0x3C, 0x7E, 0xE7, 0xC3, 0xC3, 0xE7, 0x7E, 0x3C}, {0x18, 0x3C, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18}, {0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18}, {0x18, 0x3C, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18}};
  int32_t i, j;
  for (j = 0; j < 8; ++j) for (i = 0; i < 8; ++i) if (((k[frame & 3U][j] >> (7 - i)) & 1U) != 0U) put(x + i, y + j, i + j < 6 ? 0xFFF0A0FFU : i + j < 9 ? 0xF8C020FFU : 0xB07008FFU);
}

/* ============================================================================================================ the relocated HUD */
/* A piece of the game's own HUD: `x` from the HUD's left edge, `y` on the screen, the first tile, the palette line. */
typedef struct HudPiece { uint8_t x, y, w, h; uint16_t tile; uint8_t line; } HudPiece;
#define HUD_W 112
#define HUD_H 216
#define HUD_PAD 8     /* keeps the HUD off the very edge of the view */
static uint8_t g_hud[HUD_W * HUD_H * 4];
enum { HUD_WIDE, HUD_CLASSIC, HUD_OFF };

static void hud_clear(void) { uint32_t i; for (i = 0U; i < (uint32_t)sizeof g_hud; ++i) g_hud[i] = 0U; }
static void hud_piece(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const HudPiece *pc, int shift) {
  int x, y;
  for (y = 0; y < pc->h * 8; ++y)
    for (x = 0; x < pc->w * 8; ++x) {
      const unsigned tile = (unsigned)pc->tile + (unsigned)(x / 8) * pc->h + (unsigned)(y / 8);
      const uint8_t b = v->vram[(tile * 32U + (unsigned)(y & 7) * 4U + (unsigned)(x & 7) / 2U) & 0xFFFFU];
      const unsigned c = (x & 1) != 0 ? b & 15U : (unsigned)(b >> 4);
      const int dx = HUD_PAD + pc->x + x + shift, dy = pc->y + y;
      uint8_t rgb[3], *d;
      if (c == 0U || dx < 0 || dx >= HUD_W || dy >= HUD_H || vdp->cram_rgb(v->lines[dy].cram, pc->line * 16U + c, rgb) != 0) continue;
      d = g_hud + ((size_t)dy * HUD_W + (size_t)dx) * 4U;
      d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
    }
}
/* `classic_x`: the picture column of the HUD's left edge in the original. */
static void hud_show(const SegaGenesisRenderApi *r, uint32_t layout, int classic_x) {
  if (layout == HUD_OFF) return;
  if (layer_open(r, LAYER_HUD, 0U, layout == HUD_WIDE ? 1U : 0U, layout == HUD_WIDE ? 0 : classic_x - HUD_PAD, 0, HUD_W, HUD_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, HUD_W, HUD_H, g_hud, HUD_W * 4U);
}

/* ============================================================================================================ the mod state */
/* Saved with save states, rewind and replay; reset with the game. `opt` are the menu's values, `game` words of the including provider (DX_GAME_WORDS of them, each at most DX_GAME_MAX). */
#define OPTS 12U
#define GAME_WORDS 8U
typedef struct ModState {
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in play waits for the game's pause flag */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
  uint32_t fire;         /* the menu row + 1 whose action runs at the next post-input */
  uint32_t done;         /* the rows whose action was done since the menu opened (bits) */
  uint32_t lives_hold;   /* the lives kept + 1, 0 = none yet */
  uint32_t seq;          /* 1..SEQ_FRAMES: the way to the stage select runs */
  uint32_t opt[OPTS];
  uint32_t game[GAME_WORDS];
} ModState;
#define STATE_WORDS (10U + OPTS + GAME_WORDS)
#define PENDING_FRAMES 8U
#define RESUME_FRAMES 12U
#define SEQ_FRAMES 90U
static ModState st;

/* A row of the menu. CHOICE: Left and Right step through `values`; TOGGLE: off / on; ACTION: A does it (`values`, if any, are chosen with Left and Right); LEAVE: A does it and resumes. DX: k_rows, ROWS, and the rows' numbers; row 0 resumes. */
enum { ROW_RESUME, ROW_CHOICE, ROW_TOGGLE, ROW_ACTION, ROW_LEAVE };
typedef struct Row { const char *label; uint8_t kind, count, start; const char *const *values; } Row;

static void state_words(uint32_t *w, int out) { uint32_t *p = (uint32_t *)&st, i; for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = p[i]; else p[i] = w[i]; } }
static uint32_t opt_max(const Row *rows, uint32_t n, uint32_t i) { return i >= n || rows[i].kind == ROW_RESUME ? 0U : rows[i].kind == ROW_TOGGLE ? 1U : rows[i].count != 0U ? rows[i].count - 1U : 0U; }
static void state_reset(const Row *rows, uint32_t n) { uint32_t i, *p = (uint32_t *)&st; for (i = 0U; i < STATE_WORDS; ++i) p[i] = 0U; for (i = 0U; i < n; ++i) st.opt[i] = rows[i].start; }

static int state_save(uint8_t *out, uint32_t cap, uint32_t *len) {
  uint32_t v[STATE_WORDS], i;
  if (cap < STATE_WORDS * 4U) return 1;
  state_words(v, 1);
  for (i = 0U; i < STATE_WORDS * 4U; ++i) out[i] = (uint8_t)(v[i / 4U] >> (24U - 8U * (i % 4U)));
  *len = STATE_WORDS * 4U;
  return 0;
}
static int state_load(const Row *rows, uint32_t n, const uint32_t *game_max, const uint8_t *in, uint32_t len) {
  uint32_t v[STATE_WORDS], i;
  const uint32_t max[10] = {1U, n - 1U, 0xFFU, 0xFFU, PENDING_FRAMES, RESUME_FRAMES, n, (1U << n) - 1U, 100U, SEQ_FRAMES};
  if (len != STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS; ++i) {
    v[i] = ((uint32_t)in[4U * i] << 24) | ((uint32_t)in[4U * i + 1U] << 16) | ((uint32_t)in[4U * i + 2U] << 8) | in[4U * i + 3U];
    if (v[i] > (i < 10U ? max[i] : i < 10U + OPTS ? opt_max(rows, n, i - 10U) : game_max[i - 10U - OPTS])) return 1;
  }
  state_words(v, 0);
  return 0;
}

/* ============================================================================================================ rumble */
/* Presentation only: requests change nothing in the game and are not part of the mod state (the option is). */
static uint32_t g_rumbling, g_cue;   /* g_cue: 1 = the buzz of RUMBLE ON */
static void rumble(const SegaModHost *h, uint32_t low, uint32_t high, uint32_t ms) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->rumble == NULL) return;
  if (f->rumble(1U, low, high, ms) == SEGA_MOD_OK) g_rumbling = low != 0U || high != 0U ? 1U : 0U;
}
/* Every frame: 1 when the game's events may rumble now. */
static uint32_t rumble_gate(const SegaModHost *h, uint32_t on, uint32_t paused) {
  uint32_t go = 1U;
  if (on == 0U || st.menu != 0U || paused != 0U) {
    if (g_rumbling != 0U) rumble(h, 0U, 0U, 0U);
    if (g_cue != 0U && on != 0U) { rumble(h, 22000U, 30000U, 90U); g_rumbling = 0U; }
    go = 0U;
  }
  g_cue = 0U;
  return go;
}

/* ============================================================================================================ the pause menu */
static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

static uint32_t menu_input(const Row *rows, uint32_t n, uint32_t rumble_row, uint32_t pad, uint32_t edge) {
  const Row *row;
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + n - 1U) % n;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % n;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  row = &rows[st.cursor];
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) != 0U) {
    const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U, count = row->kind == ROW_TOGGLE ? 2U : row->count, i = st.cursor;
    if (row->kind == ROW_RESUME) { if (confirm != 0U) return menu_resume(pad); }
    else if (row->kind == ROW_LEAVE && confirm != 0U) { st.fire = i + 1U; return menu_resume(pad); }
    else if (row->kind == ROW_ACTION && confirm != 0U) st.fire = i + 1U;
    else if (count != 0U) {
      st.opt[i] = (edge & BTN_LEFT) != 0U ? (st.opt[i] + count - 1U) % count : (st.opt[i] + 1U) % count;
      st.done &= ~(1U << i);
      if (i == rumble_row && st.opt[i] != 0U) g_cue = 1U;
    }
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The pad of this frame: the menu, the released buttons, a Start press that may open the menu. Returns the pad the game gets. */
static uint32_t menu_pad(const Row *rows, uint32_t n, uint32_t rumble_row, uint32_t pad, uint32_t edge, uint32_t in_play) {
  uint32_t out = pad;
  if (st.menu != 0U) return menu_input(rows, n, rumble_row, pad, edge);
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if ((edge & BTN_START) != 0U && in_play != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  return out;
}

/* At the frame's end: opens the menu when the game has paused, closes it when it runs again. */
static void menu_follow(uint32_t in_play, uint32_t paused) {
  if (st.menu != 0U) { if (paused == 0U || in_play == 0U) st.menu = 0U; return; }
  if (st.pending != 0U) {
    if (paused != 0U && in_play != 0U) { st.menu = 1U; st.cursor = 0U; st.done = 0U; st.pending = 0U; }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (paused == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* INFINITE LIVES: the highest count seen is kept (two at least, so that the next loss is never the last); a loss is written back. */
static void hold_lives(const SegaModHost *h, uint32_t on, uint32_t address) {
  uint32_t v = 0U;
  if (on == 0U || rd(h, address, 1U, &v) != 0 || v > 99U) { if (on == 0U) st.lives_hold = 0U; return; }
  if (v + 1U > st.lives_hold) st.lives_hold = v + 1U;
  if (st.lives_hold < 4U) st.lives_hold = 4U;
  if (v + 1U < st.lives_hold) (void)wr(h, address, 1U, st.lives_hold - 1U);
}

/* `where`: the line below the title (the act's name). */
static void menu_draw(const SegaModHost *h, const SegaGenesisRenderApi *r, const Theme *t, const Row *rows, uint32_t n, const char *where) {
  const int32_t pitch = 11;
  uint32_t i;
  g_buf = g_menu; g_bw = MENU_W; g_bh = 46 + (int32_t)n * pitch + 24;
  if (g_bh > MENU_H) g_bh = MENU_H;
  board(t, 16, 0U);
  text_center(9, t->title, 2, 4, t->title_col, t->title_shade);
  text_center(28, where, 1, 0, t->dim, 0U);
  box(14, 39, MENU_W - 28, 1, t->rim);
  for (i = 0U; i < n; ++i) {
    const int32_t y = 46 + (int32_t)i * pitch;
    const uint32_t col = i == st.cursor ? t->chosen : t->item;
    const Row *row = &rows[i];
    const char *value = row->kind == ROW_TOGGLE ? (st.opt[i] != 0U ? "ON" : "OFF") : (row->kind == ROW_ACTION && ((st.done >> i) & 1U) != 0U) ? "DONE" : row->count != 0U ? row->values[st.opt[i]] : "";
    const int32_t vw = text_w(value, 1);
    if (i == st.cursor) { box(20, y - 2, MENU_W - 32, 11, t->rim_dark); ring(9, y - 1, (uint32_t)(h->frame >> 3)); }
    text(24, y, row->label, 1, 0, col, 0x000000C0U);
    if (vw != 0) {
      const int32_t arrows = (row->kind == ROW_TOGGLE || row->count > 1U) && ((st.done >> i) & 1U) == 0U ? 12 : 0;
      text(MENU_W - 16 - arrows - vw, y, value, 1, 0, col, 0x000000C0U);
      if (arrows != 0) { text(MENU_W - 16 - 5, y, ">", 1, 0, col, 0x000000C0U); text(MENU_W - 16 - arrows - vw - 12, y, "<", 1, 0, col, 0x000000C0U); }
    }
  }
  if (layer_open(r, LAYER_MENU, 4U, 1U, 0, 0, MENU_W, (uint32_t)g_bh, 3U) != 0U) (void)r->overlay_bitmap(0, 0, MENU_W, (uint32_t)g_bh, g_menu, MENU_W * 4U);
}

/* A one-line sign for the title screen, `y` lines down the picture. */
#define SIGN_W 112
#define SIGN_H 15
static void sign_draw(const SegaGenesisRenderApi *r, const Theme *t, const char *s, int32_t y) {
  g_buf = g_menu; g_bw = SIGN_W; g_bh = SIGN_H;
  board(t, 0, 0U);
  text_center(4, s, 1, 0, t->item, 0x000000C0U);
  if (layer_open(r, LAYER_MENU, 1U, 0U, 0, y, SIGN_W, SIGN_H, 2U) != 0U) (void)r->overlay_bitmap(0, 0, SIGN_W, SIGN_H, g_menu, SIGN_W * 4U);
}

#endif
