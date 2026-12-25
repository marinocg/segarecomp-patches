/* Earthworm Jim Special Edition (USA, Sega CD): widescreen levels. A native ABI 2 minor 8 provider (product ADRs 0358 and 0405). Presentation only: it writes nothing of the guest.
 *
 * In the game's scrolling levels, plane A is drawn from a map of 16 x 16 pixel blocks in sub-CPU PRG RAM and a table of four name-table words per block in Word RAM. The provider builds the
 * cells beside the picture from the same two tables (frame.sub_ram), aligned with the scroll the VDP applies to the frame. A frame is served only when the level tables reproduce the plane A
 * cells the picture itself shows; every other scene (menus, cut scenes, levels drawn another way) is declined and presented as without this package.
 * Strict C11, SDK headers only. */
#include <segarecomp_mod_scd.h>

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
  if (at + 2U > SUB_WORD_END - SUB_WORD_RAM) { v->failed = 1; return 0U; }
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

static void render(const SegaModHost *host, const SegaCdFeatures *f) {
  const SegaGenesisRenderApi *api = f->render;
  const SegaGenesisFrameView *view = f->frame;
  const SegaGenesisVdpHelpers *vdp = f->vdp;
  const int side = (int)view->side;
  Level level;
  int vs[COLUMNS], l, x, y, i, approximate = 0, cam_x, cam_y, vs_ref, raise_y, origin_x = 0, left, right, delta0 = 0, first_col, last_col, first_row, last_row, rows, cols, c, r, columns = 0;
  uint32_t plane_base = 0U, total = 0U, wrong = 0U, masked;
  uint8_t mask[MASK_PARTS];

  if (side <= 0 || side > SIDE_GROUPS * 16 || view->width != PICTURE_W || view->height != PICTURE_H || view->line_count < PICTURE_H) goto decline;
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
  if (origin_x < left) left = origin_x > 0 ? origin_x : 0, right = 2 * side - left;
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
    if (v < 0) v = 0;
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
    if (g_hs[l] != 0 || g_hs[REFERENCE_LINE] == 0 || row < 0 || row >= rows) continue;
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
  masked = find_mask(view, mask);
  if (masked != 0U) {
    (void)api->overlay_rect(0, 0, 1, 1, 0x00000000U); /* the sprites are left out only together with drawn output: a transparent pixel */
    (void)api->suppress_sprites(mask, masked);
    (void)api->view_bound(SEGA_GEN_COMPONENT_HUD);
  }
  return;
decline:
  (void)api->decline(SEGA_GEN_COMPONENT_SCENERY, SEGA_GEN_REASON_UNSUPPORTED_SCENE);
}

static void phase(void *state, const SegaModHost *host) {
  const SegaCdFeatures *f = (const SegaCdFeatures *)host->platform_features;
  (void)state;
  if (host->phase != SEGA_MOD_PHASE_RENDER || f == NULL || f->size < sizeof(SegaCdFeatures) || f->render == NULL || f->frame == NULL || f->vdp == NULL) return;
  render(host, f);
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 8U, SEGA_MOD_PLATFORM, "earthworm-jim-se-widescreen", 1U, NULL, phase, NULL, NULL, NULL,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = NULL;
  return &provider;
}
