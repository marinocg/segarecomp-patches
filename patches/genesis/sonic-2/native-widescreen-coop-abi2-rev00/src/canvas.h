/* A drawn margin: a picture of colour numbers beside the game's own, shared byte for byte by the packages whose special stage needs one (tests/test_sonic_widescreen.py compares the copies). The 128 columns next to the
 * picture go to the host as virtual sprites of 32 x 32 pixels, which the game's own high-priority sprites cover as they cover its planes; the columns farther out as one layer a side. Strict C11, no libc, no game data. */
#ifndef SONIC_CANVAS_H
#define SONIC_CANVAS_H
#include "src/deluxe.h"

#define CANVAS_SIDE 272
#define CANVAS_BLOCK 32
#define CANVAS_NEAR 128
#define CANVAS_INNER 16
#define CANVAS_LAYER 1U   /* and 2: no HUD and no menu are up in a special stage */
static uint8_t g_canvas[2][LINES][CANVAS_SIDE];   /* [side][line][columns from the picture's edge outwards]: colour 0 .. 63 of the game's palette, 0 = the game's own background shows */
static uint8_t g_inner[2][2][LINES][CANVAS_INNER];   /* [behind, in front of the foreground][side][line][columns inwards]: what the game leaves out at the very edge of its picture */
static uint8_t g_inner_used;                         /* set by what draws there, for one frame */
static GenesisVirtualSpriteSet g_blocks;

/* The colours of one block in one of four palettes of 15; a colour that has no room any more is drawn in the block's nearest one. */
static uint16_t g_pal[4][16];
static unsigned g_pal_n[4];
static unsigned canvas_cram(unsigned c) { return u16(pl.v->lines[LINES / 2U].cram, c * 2U) & 0xEEEU; }
static unsigned canvas_far(unsigned a, unsigned b) {
  unsigned s, d = 0U;
  for (s = 1U; s <= 9U; s += 4U) { const int e = (int)((a >> s) & 7U) - (int)((b >> s) & 7U); d += (unsigned)(e * e); }
  return d;
}
static unsigned canvas_palette(const uint8_t used[64], uint8_t map[64]) {
  unsigned p, c, i, best = 0U, least = 1000U;
  for (p = 0U; p < 4U; ++p) {   /* the palette that needs the fewest new colours */
    unsigned missing = 0U;
    for (c = 1U; c < 64U; ++c) if (used[c] != 0U) {
      for (i = 1U; i <= g_pal_n[p] && g_pal[p][i] != canvas_cram(c); ++i) { }
      if (i > g_pal_n[p]) ++missing;
    }
    if (g_pal_n[p] + missing > 15U) missing += 100U;
    if (missing < least) { least = missing; best = p; }
  }
  for (c = 1U; c < 64U; ++c) if (used[c] != 0U) {
    const unsigned w = canvas_cram(c);
    for (i = 1U; i <= g_pal_n[best] && g_pal[best][i] != w; ++i) { }
    if (i > g_pal_n[best]) {
      if (i <= 15U) { g_pal[best][i] = (uint16_t)w; g_pal_n[best] = i; }
      else { unsigned k, d = 1000U; for (k = 1U; k <= 15U; ++k) if (canvas_far(g_pal[best][k], w) < d) { d = canvas_far(g_pal[best][k], w); i = k; } }
    }
    map[c] = (uint8_t)i;
  }
  return best;
}

/* One block of `wide` columns: the picture column of its left edge is `x`, `at` its first pixel, `step` 1 or -1 the way from one column to the next. */
static void canvas_block(const uint8_t *at, int step, int stride, int x, int y, int wide, uint8_t layer) {
  uint8_t used[64], map[64];
  const unsigned n = g_blocks.count, tile = n * 16U;
  uint8_t *art = g_blocks.authored_vram + tile * 32U;
  unsigned c, any = 0U, p;
  int i, j;
  GenesisVirtualSprite *s;
  if (n >= GENESIS_VSPRITE_MAX) return;
  s = &g_blocks.sprites[n];
  for (c = 0U; c < 64U; ++c) { used[c] = 0U; map[c] = 0U; }
  for (j = 0; j < CANVAS_BLOCK; ++j) { const uint8_t *row = at + j * stride; for (i = 0; i < wide; ++i, row += step) used[*row] = 1U; }
  for (c = 1U; c < 64U; ++c) any |= used[c];
  if (any == 0U) return;
  p = canvas_palette(used, map);
  for (j = 0; j < CANVAS_BLOCK; ++j) {
    const uint8_t *row = at + j * stride;
    uint8_t *d = art + (unsigned)(j >> 3) * 32U + (unsigned)(j & 7) * 4U;
    for (i = 0; i < wide; i += 2, row += 2 * step) d[((unsigned)i >> 3) * 128U + (((unsigned)i & 7U) >> 1)] = (uint8_t)((map[row[0]] << 4) | map[row[step]]);
  }
  s->provenance = GENESIS_VSPRITE_MOD_AUTHORED; s->layer = layer; s->width_cells = (uint8_t)(wide / 8); s->height_cells = 4U; s->palette = (uint8_t)p; s->h_flip = 0U; s->v_flip = 0U;
  s->has_clip = 0U; s->flags = 0U; s->tile_index = (uint16_t)tile;
  s->x = (int16_t)x; s->y = (int16_t)y; s->clip_x = 0; s->clip_y = 0; s->clip_w = 0U; s->clip_h = 0U;
  g_blocks.count = n + 1U;
}

/* The colour number plane `p` shows at (x, l) of the picture, 0 = none. */
static inline unsigned plane_pixel(unsigned p, int x, unsigned l) {
  const int wx = x - pl.hs[p][l], wy = (int)l + pl.vs[p][l];
  const unsigned w = plane_word(p, l, floor_div(wx, 8), floor_div(wy, 8));
  const unsigned tx = ((unsigned)wx ^ ((w & 0x800U) != 0U ? 7U : 0U)) & 7U, ty = ((unsigned)wy ^ ((w & 0x1000U) != 0U ? 7U : 0U)) & 7U;
  const uint8_t b = pl.v->vram[((w & 0x7FFU) * 32U + ty * 4U + (tx >> 1)) & 0xFFFFU];
  const unsigned c = (tx & 1U) != 0U ? b & 15U : (unsigned)b >> 4;
  return c != 0U ? ((w >> 13) & 3U) * 16U + c : 0U;
}

/* Under a drawn margin the foreground plane is empty; its cells keep their priority, or a stage with shadows would show the background darker there. */
static void canvas_clear(const SegaGenesisRenderApi *r, int margin) {
  const int blank = pl.blank;
  if (blank >= 0) pl.blank = blank | 0x8000;
  fill(r, 0U, FILL_BLANK, margin, margin);
  pl.blank = blank;
}

/* Shows `margin` columns of both sides. */
static void canvas_show(const SegaGenesisRenderApi *r, int margin) {
  static uint8_t rgba[(CANVAS_SIDE - CANVAS_NEAR) * (int)LINES * 4];
  uint8_t shade[64][4];
  const int far = margin - CANVAS_NEAR;
  unsigned c, side, p;
  int x, y, out;
  canvas_clear(r, margin);
  g_blocks.budget_mode = GENESIS_VSPRITE_BUDGET_EXTENDED; g_blocks.space = GENESIS_VSPRITE_SPACE_PRESENTATION; g_blocks.reserved[0] = 0U; g_blocks.reserved[1] = 0U; g_blocks.count = 0U;
  for (p = 0U; p < 4U; ++p) g_pal_n[p] = 0U;
  for (y = 0; y < (int)LINES; y += CANVAS_BLOCK) for (side = 0U; side < 2U; ++side) for (out = 0; out < margin && out < CANVAS_NEAR; out += CANVAS_BLOCK)
    canvas_block(&g_canvas[side][y][side == 0U ? out + CANVAS_BLOCK - 1 : out], side == 0U ? -1 : 1, CANVAS_SIDE, side == 0U ? -out - CANVAS_BLOCK : pl.width + out, y, CANVAS_BLOCK, GENESIS_VSPRITE_LAYER_BETWEEN);
  for (p = 0U; p < 2U && g_inner_used != 0U; ++p) for (y = 0; y < (int)LINES; y += CANVAS_BLOCK) for (side = 0U; side < 2U; ++side)
    canvas_block(&g_inner[p][side][y][side == 0U ? 0 : CANVAS_INNER - 1], side == 0U ? 1 : -1, CANVAS_INNER, side == 0U ? 0 : pl.width - CANVAS_INNER, y, CANVAS_INNER, p == 0U ? GENESIS_VSPRITE_LAYER_BETWEEN : GENESIS_VSPRITE_LAYER_ABOVE_ALL);
  for (p = 0U; p < 4U; ++p) for (c = 0U; c < 16U; ++c) {
    const unsigned w = c != 0U && c <= g_pal_n[p] ? g_pal[p][c] : 0U;
    g_blocks.authored_cram[(p * 16U + c) * 2U] = (uint8_t)(w >> 8); g_blocks.authored_cram[(p * 16U + c) * 2U + 1U] = (uint8_t)w;
  }
  if (g_blocks.count != 0U) (void)r->virtual_sprites(&g_blocks);
  if (far <= 0) return;
  for (c = 0U; c < 64U; ++c) {
    const unsigned w = canvas_cram(c);
    shade[c][0] = (uint8_t)(((w >> 1) & 7U) * 255U / 7U); shade[c][1] = (uint8_t)(((w >> 5) & 7U) * 255U / 7U); shade[c][2] = (uint8_t)(((w >> 9) & 7U) * 255U / 7U); shade[c][3] = c != 0U ? 255U : 0U;
  }
  for (side = 0U; side < 2U; ++side) {
    uint8_t *d = rgba;
    for (y = 0; y < (int)LINES; ++y) for (x = 0; x < far; ++x, d += 4) {
      const uint8_t *s = shade[g_canvas[side][y][side == 0U ? margin - 1 - x : CANVAS_NEAR + x]];
      d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
    }
    if (layer_open(r, CANVAS_LAYER + side, 0U, 1U, side == 0U ? 0 : margin + pl.width + CANVAS_NEAR, 0, (uint32_t)far, LINES, 0U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)far, LINES, rgba, (uint32_t)far * 4U);
  }
}
#endif
