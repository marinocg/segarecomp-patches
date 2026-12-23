/* Authored side panels. A scene is recognised from THIS frame only: the 64-bit FNV-1a hash of the planes' colour indices (palette line * 16 + colour, backdrop included, sprites ignored) on
 * the picture's 4 outer columns of each side, over all 224 lines, must equal the scene's hash. Colour indices do not change when the game fades its palette, so a fading scene is still recognised, and the
 * panel itself is CRAM-indexed: every pixel is recoloured from this frame's own per-line CRAM, so it fades exactly with the picture. The panels are 64 pixels wide (a 2:1 view's margin); a narrower margin
 * shows their inner part (the part next to the picture; a layer must lie inside the view), a wider one leaves the rest to the host's side style.
 * The run-length panels are the package's data asset assets/panels.aldart (format ALP1, src/panels_data.h), read through SegaGenesisFeatures::asset the first time a recognised screen needs
 * them; before that nothing is loaded, and the recognition itself needs only the hashes compiled here. A missing or malformed asset leaves every panel out for the session (the host's side style
 * fills the margins), never a fault. */
#include <stddef.h>
#include "src/panels.h"
#include "src/panels_data.h"

static uint8_t g_panel[2][PANEL_W * PANEL_H * 4];
static uint32_t g_asset;          /* 0 = not requested yet, 1 = loaded and its header and chunk table are valid, 2 = unavailable for this session */
static const uint8_t *g_blob;
static uint32_t g_blob_size;
#define HEAD_BYTES 12U

static uint32_t rd32(const uint8_t *p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3]; }

/* host.log is optional: a diagnostic only when it was granted. */
static void note(const SegaModHost *h, const char *text) {
  uint32_t n = 0U;
  if (sega_mod_is_granted(h, SEGA_MOD_CAP_HOST_LOG) == 0) return;
  while (text[n] != 0) ++n;
  h->log(text, n);
}

uint32_t aladdin_panels_load(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  uint32_t k;
  if (g_asset != 0U) return g_asset == 1U ? 1U : 0U;
  g_asset = 2U;
  if (f == NULL || f->size < sizeof(SegaGenesisFeatures) || f->asset == NULL) { note(h, "aladdin: side panels unavailable (no asset support)"); return 0U; }
  if (f->asset(PANEL_ASSET, &g_blob, &g_blob_size) != SEGA_MOD_OK || g_blob == NULL) { note(h, "aladdin: side panels unavailable (the panel asset could not be loaded)"); return 0U; }
  if (g_blob_size != PANEL_ASSET_SIZE || g_blob[0] != 'A' || g_blob[1] != 'L' || g_blob[2] != 'P' || g_blob[3] != '1' || ((uint32_t)g_blob[4] << 8 | g_blob[5]) != (uint32_t)PANEL_W ||
      ((uint32_t)g_blob[6] << 8 | g_blob[7]) != (uint32_t)PANEL_H || rd32(g_blob + 8U) != PANEL_SCENES) { note(h, "aladdin: side panels unavailable (the panel asset is not ALP1 with the expected header)"); return 0U; }
  for (k = 0U; k < 2U * PANEL_SCENES; ++k) {
    const uint32_t off = rd32(g_blob + HEAD_BYTES + 8U * k), len = rd32(g_blob + HEAD_BYTES + 8U * k + 4U);
    if (off < HEAD_BYTES + 16U * PANEL_SCENES || off > g_blob_size || len > g_blob_size - off) { note(h, "aladdin: side panels unavailable (a chunk lies outside the panel asset)"); return 0U; }
  }
  g_asset = 1U;
  return 1U;
}

/* chunk 2 * scene + side of the loaded asset (bounds checked at load) */
static const uint8_t *chunk(int32_t s, uint32_t side, uint32_t *len) {
  const uint32_t at = HEAD_BYTES + 8U * (2U * (uint32_t)s + side);
  *len = rd32(g_blob + at + 4U);
  return g_blob + rd32(g_blob + at);
}

static uint32_t plane_index(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t pl, int32_t x, uint32_t y, uint32_t *pri) {
  const uint16_t *r = v->lines[y].registers;
  const uint32_t nt = pl != 0U ? ((uint32_t)r[4] & 7U) << 13U : ((uint32_t)r[2] & 0x38U) << 10U, sz = r[16];
  static const uint32_t dim[4] = {32U, 64U, 32U, 128U};
  const int32_t pw = (int32_t)dim[sz & 3U], ph = (int32_t)dim[(sz >> 4) & 3U];
  int32_t hs = 0, vs = 0, px, py, cx, cy;
  uint32_t a, w, t, b;
  if (vdp->read_hscroll(v->vram, r, pl, y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, r, pl, 0U, &vs) != 0) { *pri = 0U; return 0U; }
  px = ((x - hs) % (pw * 8) + pw * 8) % (pw * 8);
  py = (((int32_t)y + (vs & 0x3FF)) % (ph * 8) + ph * 8) % (ph * 8);
  a = (nt + 2U * (uint32_t)((py >> 3) * pw + (px >> 3))) & 0xFFFFU;
  w = ((uint32_t)v->vram[a] << 8) | (uint32_t)v->vram[(a + 1U) & 0xFFFFU];
  t = w & 0x7FFU; cx = px & 7; cy = py & 7;
  if ((w & 0x800U) != 0U) cx = 7 - cx;
  if ((w & 0x1000U) != 0U) cy = 7 - cy;
  b = v->vram[(t * 32U + (uint32_t)cy * 4U + (uint32_t)cx / 2U) & 0xFFFFU];
  *pri = w >> 15;
  b = (cx & 1) == 0 ? b >> 4 : b & 15U;
  return b == 0U ? 0U : ((w >> 13) & 3U) * 16U + b;
}

uint32_t aladdin_panels_index(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t x, uint32_t y) {
  uint32_t pa, pb;
  const uint32_t a = plane_index(v, vdp, 0U, x, y, &pa), b = plane_index(v, vdp, 1U, x, y, &pb);
  if (a != 0U && (b == 0U || pa >= pb)) return a;   /* plane A wins a priority tie */
  if (b != 0U) return b;
  return (uint32_t)v->lines[y].registers[7] & 0x3FU;
}

/* As above for plane A alone (0 where it is transparent): a scene whose other plane moves behind it. */
static uint32_t front_index(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t x, uint32_t y) { uint32_t p; return plane_index(v, vdp, 0U, x, y, &p); }

static int32_t recognise(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const int32_t edge[8] = {0, 1, 2, 3, 316, 317, 318, 319};
  uint64_t h = 0xcbf29ce484222325ULL, f = 0xcbf29ce484222325ULL;
  uint32_t y, k;
  if (v->line_count != PANEL_H || v->height != PANEL_H || v->width != 320U) return -1;
  for (y = 0U; y < PANEL_H; ++y)
    for (k = 0U; k < 8U; ++k) {
      h = (h ^ (uint64_t)aladdin_panels_index(v, vdp, edge[k], y)) * 0x100000001b3ULL;
      f = (f ^ (uint64_t)front_index(v, vdp, edge[k], y)) * 0x100000001b3ULL;
    }
  for (k = 0U; k < PANEL_SCENES; ++k)
    if ((k == PANEL_FRONT_SCENE ? f : h) == k_panel_hash[k] && k_panel_name[k][0] != '\0') return (int32_t)k;
  return -1;
}

/* On a plain screen the margins already show each line's one colour, with the game's sprites on it: the panel leaves that colour out, so only what the screen lacks there (its stars) is drawn over it. */
static uint8_t g_plain_row[PANEL_H];
void aladdin_panels_plain(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t on) {
  uint32_t y;
  for (y = 0U; y < PANEL_H; ++y) g_plain_row[y] = on != 0U && y < v->line_count ? (uint8_t)aladdin_panels_index(v, vdp, 0, y) : 0xFFU;
}

/* Expands one run-length panel into RGBA from the frame's per-line CRAM. 0 when the data is malformed. */
static uint32_t expand(const uint8_t *rle, uint32_t len, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint8_t *out) {
  uint32_t i, p = 0U;
  for (i = 0U; i + 1U < len; i += 2U) {
    uint32_t n = rle[i];
    const uint32_t idx = rle[i + 1U] & 0x3FU, clear = rle[i + 1U] & 0x40U;   /* 0x40: a transparent run (the presentation's own picture shows there) */
    while (n-- > 0U) {
      uint8_t rgb[3] = {0U, 0U, 0U};
      if (p >= (uint32_t)(PANEL_W * PANEL_H)) return 0U;
      if (clear != 0U || idx == g_plain_row[p / PANEL_W]) { out[p * 4U] = out[p * 4U + 1U] = out[p * 4U + 2U] = out[p * 4U + 3U] = 0U; ++p; continue; }
      (void)vdp->cram_rgb(v->lines[p / PANEL_W].cram, idx, rgb);
      out[p * 4U] = rgb[0]; out[p * 4U + 1U] = rgb[1]; out[p * 4U + 2U] = rgb[2]; out[p * 4U + 3U] = 0xFFU;
      ++p;
    }
  }
  return p == (uint32_t)(PANEL_W * PANEL_H) ? 1U : 0U;
}

int32_t aladdin_panels_scene(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  if (v->side == 0U || v->side > 672U) return -1;
  return recognise(v, vdp);
}

/* the panel columns a margin of v->side shows: its inner min(side, 64) columns, next to the picture */
static int32_t shown(const SegaGenesisFrameView *v) { return (int32_t)v->side < PANEL_W ? (int32_t)v->side : PANEL_W; }

uint32_t aladdin_panels_left(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t s, uint8_t *buf, uint32_t buf_w) {
  const int32_t w = shown(v), x0 = (int32_t)v->side - w;
  uint32_t y;
  int32_t c;
  const uint8_t *rle;
  uint32_t len;
  if (g_asset != 1U || s < 0 || s >= (int32_t)PANEL_SCENES || (int32_t)buf_w < (int32_t)v->side) return 0U;
  rle = chunk(s, 0U, &len);
  if (expand(rle, len, v, vdp, g_panel[0]) == 0U) return 0U;
  for (y = 0U; y < PANEL_H; ++y)
    for (c = 0; c < w; ++c) {
      const uint8_t *src = g_panel[0] + ((size_t)y * PANEL_W + (size_t)(PANEL_W - w + c)) * 4U;
      uint8_t *dst = buf + ((size_t)y * buf_w + (size_t)(x0 + c)) * 4U;
      dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3];
    }
  return 1U;
}

uint32_t aladdin_panels_right(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t s, uint32_t layer) {
  const int32_t w = shown(v), side = (int32_t)v->side;
  const uint8_t *rle;
  uint32_t len;
  if (g_asset != 1U || s < 0 || s >= (int32_t)PANEL_SCENES) return 0U;
  rle = chunk(s, 1U, &len);
  if (expand(rle, len, v, vdp, g_panel[1]) == 0U) return 0U;
  /* anchored to the presentation's middle right: the layer's left edge touches the centred picture */
  if (r->overlay_layer_bitmap(layer, 5U, 1U, w - side, 0, (uint32_t)w, PANEL_H, 0U) != 0 || r->overlay_target(layer) != 0) return 0U;
  (void)r->overlay_bitmap(0, 0, (uint32_t)w, PANEL_H, g_panel[1], PANEL_W * 4U);
  return 1U;
}
