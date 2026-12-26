/* Mickey Mania (USA, Sega CD): widescreen levels. A native ABI 2 minor 8 provider (product ADRs 0358 and 0405); it writes no guest memory.
 *
 * In the scrolling levels plane A is drawn from Word RAM: a table of 256 blocks of 4 x 4 name-table words, a map of one byte per 32 x 32 pixel block,
 * 128 blocks a row, and the camera in map pixels. The provider builds the cells beside the picture from them, aligned with the scroll the VDP applies to
 * the frame. A frame is served only when the map reproduces the plane A cells the picture itself shows; every other scene is declined.
 * Strict C11, SDK headers only. */
#include <segarecomp_mod_scd.h>

#define PICTURE_W 320
#define PICTURE_H 224
#define BLOCKS 0x2FC0U
#define MAP 0x4FC0U
#define MAP_STRIDE 128
#define MAP_ROWS 64
#define CAMERA_X 0x5A4U
#define CAMERA_Y 0x5AAU
#define CAMERA_SLACK 48
#define LIMIT_MIN_X 0x5DCU      /* the camera's limits in the current area: minimum X, minimum Y, maximum X, maximum Y */
#define LIMIT_MAX_X 0x5E0U
#define MAX_COLS 64
#define MAX_ROWS 32
#define SIDE_MAX 128

static uint16_t g_words[MAX_COLS * MAX_ROWS];
static int16_t g_delta[PICTURE_H];
static int g_hs[PICTURE_H];

typedef struct {
  const SegaModHost *host;
  int failed;
} Level;

static uint32_t rd(Level *v, uint32_t offset, uint32_t width) {
  uint32_t value = 0U;
  if (v->host->read(SEGA_SCD_SPACE_SUB_WORD_RAM, offset, width, &value) != SEGA_MOD_OK) v->failed = 1;
  return value;
}

static int floor_div(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

/* The value congruent to `residue` modulo `period` that lies nearest `near`. */
static int unwrap(int residue, int near, int period) {
  int v = near + ((residue - near) % period + period) % period;
  return v - near > period / 2 ? v - period : v;
}

static uint32_t map_block(Level *v, int bx, int by) {
  if (bx < 0 || bx >= MAP_STRIDE || by < 0 || by >= MAP_ROWS) return 0U;
  return rd(v, MAP + (uint32_t)(by * MAP_STRIDE + bx), 1U);
}

/* The name-table word of level cell (cx, cy), in 8 x 8 cells. Outside the map: the empty word. */
static uint16_t level_cell(Level *v, int cx, int cy) {
  if (cx < 0 || cx >= MAP_STRIDE * 4 || cy < 0 || cy >= MAP_ROWS * 4) return 0U;
  return (uint16_t)rd(v, BLOCKS + map_block(v, cx / 4, cy / 4) * 32U + (uint32_t)((cy % 4) * 4 + cx % 4) * 2U, 2U);
}

/* ---------------------------------------------------------------------------------- sprites that belong to the screen's edges */
#define GROUPS 4            /* the two counters, and the film-reel frame the level intro lays over the two edges */
#define GROUP_W 72
#define PARTS 40
static uint8_t g_bitmap[GROUPS][GROUP_W * PICTURE_H * 4];
static const int k_origin_x[GROUPS] = {0, 0, PICTURE_W - 16, PICTURE_W - GROUP_W};
static const int k_width[GROUPS] = {GROUP_W, 16, 16, GROUP_W};
static const int k_height[GROUPS] = {40, PICTURE_H, PICTURE_H, 40};

static int group_of(int x, int y, int w, int h, uint32_t tile) {
  if (w == 16 && h == 32 && tile == 0x382U) return x == 0 ? 1 : x == PICTURE_W - 16 ? 2 : -1;
  if (tile >= 0x680U && y >= 0 && y + h <= 40) return x >= 0 && x + w <= GROUP_W ? 0 : x >= PICTURE_W - GROUP_W && x + w <= PICTURE_W ? 3 : -1;
  return -1;
}

static void move_edges(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *view, const SegaGenesisVdpHelpers *vdp) {
  const uint32_t table = (uint32_t)(view->lines[0].registers[5] & 0x7EU) << 9;
  uint8_t part[PARTS], owner[PARTS], gone[PARTS];
  uint32_t i = 0U, n, found = 0U, k, count = 0U, layer = 0U;
  int g;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e = &view->vram[(table + i * 8U) & 0xFFF8U];
    const int y = (int)(((e[0] << 8) | e[1]) & 0x3FF) - 128, x = (int)(((e[6] << 8) | e[7]) & 0x1FF) - 128, w = 8 * (((e[2] >> 2) & 3) + 1), h = 8 * ((e[2] & 3) + 1);
    g = group_of(x, y, w, h, (uint32_t)(e[4] << 8 | e[5]) & 0x7FFU);
    if (g >= 0 && found < PARTS) part[found] = (uint8_t)i, owner[found++] = (uint8_t)g;
    i = e[3] & 0x7FU;
    if (i == 0U || i >= 80U) break;
  }
  for (g = 0; g < GROUPS; ++g) {
    const int gw = k_width[g], gh = k_height[g];
    uint8_t *out = g_bitmap[g];
    int any = 0, x, y;
    for (x = 0; x < gw * gh * 4; ++x) out[x] = 0U;
    for (k = found; k-- > 0U;) { /* the first sprite of the table lies on top */
      const uint8_t *e = &view->vram[(table + part[k] * 8U) & 0xFFF8U];
      const uint32_t attr = (uint32_t)(e[4] << 8 | e[5]);
      const int sy0 = (int)(((e[0] << 8) | e[1]) & 0x3FF) - 128, sx0 = (int)(((e[6] << 8) | e[7]) & 0x1FF) - 128, w = 8 * (((e[2] >> 2) & 3) + 1), h = 8 * ((e[2] & 3) + 1);
      if (owner[k] != g) continue;
      any = 1;
      for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x) {
          const int px = sx0 + x - k_origin_x[g], py = sy0 + y;
          const int sx = (attr & 0x0800U) != 0U ? w - 1 - x : x, sy = (attr & 0x1000U) != 0U ? h - 1 - y : y;
          const uint32_t tile = ((attr & 0x7FFU) + (uint32_t)(sx / 8 * (h / 8) + sy / 8)) & 0x7FFU;
          const uint8_t two = view->vram[tile * 32U + (uint32_t)(sy % 8) * 4U + (uint32_t)(sx % 8) / 2U];
          const uint32_t ci = (sx & 1) != 0 ? two & 15U : (uint32_t)two >> 4U;
          uint8_t rgb[3];
          if (px < 0 || px >= gw || py < 0 || py >= gh || ci == 0U || vdp->cram_rgb(view->lines[py].cram, ((attr >> 13) & 3U) * 16U + ci, rgb) != 0) continue;
          out[(py * gw + px) * 4] = rgb[0], out[(py * gw + px) * 4 + 1] = rgb[1], out[(py * gw + px) * 4 + 2] = rgb[2], out[(py * gw + px) * 4 + 3] = 0xFFU;
        }
    }
    if (any == 0) continue;
    /* anchor 0 = top left, 2 = top right of the whole view */
    if (r->overlay_layer_bitmap(layer + 1U, g >= 2 ? 2U : 0U, 1U, 0, 0, (uint32_t)gw, (uint32_t)gh, 1U) != 0 || r->overlay_target(layer + 1U) != 0) continue;
    ++layer;
    if (r->overlay_bitmap(0, 0, (uint32_t)gw, (uint32_t)gh, out, (uint32_t)gw * 4U) != 0) continue;
    for (k = 0U; k < found; ++k)
      if (owner[k] == g) gone[count++] = part[k];
  }
  if (count != 0U) (void)r->suppress_sprites(gone, count);
}

static void render(const SegaModHost *host, const SegaCdFeatures *f) {
  const SegaGenesisRenderApi *api = f->render;
  const SegaGenesisFrameView *view = f->frame;
  const SegaGenesisVdpHelpers *vdp = f->vdp;
  const int side = (int)view->side;
  Level level;
  int l, x, y, cam_x, cam_y, origin_x = 0, delta0 = 0, vs = 0, raise_y, left, right, first_col, last_col, first_row, last_row, rows, cols, c, r, min_x, max_x;
  uint32_t plane_base = 0U, total = 0U, wrong = 0U;

  if (side <= 0 || side > SIDE_MAX || view->width != PICTURE_W || view->height != PICTURE_H || view->line_count < PICTURE_H) goto decline;
  level.host = host;
  level.failed = 0;
  cam_x = (int)rd(&level, CAMERA_X, 2U);
  cam_y = (int)rd(&level, CAMERA_Y, 2U);
  for (l = 0; l < PICTURE_H; ++l) {
    const uint16_t *reg = view->lines[l].registers;
    int32_t hs = 0, v = 0;
    int delta;
    /* display on, H40, no interlace, 64 x 32 planes, one vertical scroll, no window */
    if ((reg[1] & 0x40U) == 0U || (reg[12] & 0x87U) != 0x81U || (reg[16] & 0x33U) != 0x01U || (reg[17] & 0x9FU) != 0U || (reg[18] & 0x9FU) != 0U) goto decline;
    if (vdp->read_hscroll(view->vram, reg, 0U, (unsigned)l, &hs) != 0 || vdp->read_vscroll(view->lines[l].vsram, reg, 0U, 0U, &v) != 0) goto decline;
    if (l == 0) vs = (int)v;
    else if ((int)v != vs) goto decline;
    if (vdp->vscroll_is_per_column(reg)) { /* some rooms use the column mode with every column equal: anything else is not a level picture */
      unsigned column;
      for (column = 1U; column < 20U; ++column) {
        int32_t other = 0;
        if (vdp->read_vscroll(view->lines[l].vsram, reg, 0U, 2U * column, &other) != 0 || other != v) goto decline;
      }
    }
    g_hs[l] = (int)hs;
    delta = unwrap(-(int)hs, cam_x, 512) + (int)hs;
    if (l == 0) {
      plane_base = (uint32_t)(reg[2] & 0x38U) << 10;
      delta0 = delta;
      origin_x = delta - (int)hs;
    } else if (((uint32_t)(reg[2] & 0x38U) << 10) != plane_base || (delta - delta0) % 8 != 0) {
      goto decline;
    }
    g_delta[l] = (int16_t)((delta - delta0) / 8);
  }
  if (origin_x - cam_x > CAMERA_SLACK || cam_x - origin_x > CAMERA_SLACK) goto decline;
  raise_y = unwrap(vs, cam_y, 256) - vs;
  if (raise_y + vs - cam_y > CAMERA_SLACK || cam_y - raise_y - vs > CAMERA_SLACK) goto decline;

  /* The proof: the picture's own plane A cells are the level's. */
  for (y = 8; y < PICTURE_H - 8; y += 8) {
    const int hs = g_hs[y], ox = delta0 + g_delta[y] * 8 - hs, sy = y + vs;
    for (x = 16; x < PICTURE_W - 16; x += 8) {
      const int px = floor_div(x - hs, 8), py = floor_div(sy, 8);
      const uint32_t at = plane_base + (uint32_t)(((py % 32 + 32) % 32) * 64 + ((px % 64 + 64) % 64)) * 2U;
      const uint16_t shown = (uint16_t)((view->vram[at & 0xFFFFU] << 8) | view->vram[(at + 1U) & 0xFFFFU]);
      ++total;
      if (shown != level_cell(&level, floor_div(ox + x, 8), floor_div(raise_y + sy, 8))) ++wrong;
    }
  }
  if (level.failed || wrong * 100U > total * 3U) goto decline;

  /* Centred, but never showing what the camera itself cannot reach. A room narrower than the wide view stays in the middle. */
  left = side;
  min_x = (int)rd(&level, LIMIT_MIN_X, 2U);
  max_x = (int)rd(&level, LIMIT_MAX_X, 2U);
  if (min_x <= max_x && cam_x >= min_x - CAMERA_SLACK && cam_x <= max_x + CAMERA_SLACK) {
    const int room_left = origin_x > min_x ? origin_x - min_x : 0, room_right = max_x > origin_x ? max_x - origin_x : 0;
    if (room_left + room_right < 2 * side) left = room_left + (2 * side - room_left - room_right) / 2;
    else if (room_left < side) left = room_left;
    else if (room_right < side) left = 2 * side - room_right;
    if (left > SIDE_MAX) left = SIDE_MAX;
  }
  right = 2 * side - left; /* the view runs from -left to PICTURE_W + right */

  first_row = floor_div(vs, 8);
  last_row = floor_div(vs + PICTURE_H - 1, 8);
  first_col = 1 << 30;
  last_col = -(1 << 30);
  for (l = 0; l < PICTURE_H; ++l) {
    const int from = floor_div(-left - g_hs[l], 8) + g_delta[l] - 1, to = floor_div(PICTURE_W - 1 + right - g_hs[l], 8) + g_delta[l] + 1;
    if (from < first_col) first_col = from;
    if (to > last_col) last_col = to;
  }
  rows = last_row - first_row + 1;
  cols = last_col - first_col + 1;
  if (cols > MAX_COLS || rows > MAX_ROWS) goto decline;
  for (r = 0; r < rows; ++r)
    for (c = 0; c < cols; ++c) g_words[r * cols + c] = level_cell(&level, first_col + c + floor_div(delta0, 8), first_row + r + floor_div(raise_y, 8));
  if (level.failed) goto decline;
  (void)api->scene("level", 5U);
  (void)api->scenery_window(0U, first_col, first_row, (uint32_t)cols, (uint32_t)rows, g_words);
  (void)api->scenery_row_origin(0U, g_delta, PICTURE_H, (uint32_t)sizeof g_delta);
  (void)api->view_left((uint32_t)left, (uint32_t)side);
  move_edges(api, view, vdp);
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

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 8U, SEGA_MOD_PLATFORM, "mickey-mania-widescreen", 1U, NULL, phase, NULL, NULL, NULL,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = NULL;
  return &provider;
}
