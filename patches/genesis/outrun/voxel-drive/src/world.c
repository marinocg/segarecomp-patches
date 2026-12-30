#include "src/world.h"
#include "src/models.h"
#include "src/course.h"

#define FIRST WORLD_ID
#define BAND_SLABS 3 /* the two bands together */
enum {
  AT_ROAD = 0,
  AT_MARK = ROAD_SLABS * 3,
  AT_LAND = AT_MARK + MARKS * BAND_SLABS * 3,
  AT_FAR = AT_LAND + LAND_SLABS * 4,
  AT_LITTER = AT_FAR + LAND_SLABS / FAR_SLABS * 4,
  AT_CROP = AT_LITTER + LITTERS * LITTER_SLABS * 2,
  AT_HILLS = AT_CROP + CROP_SLABS * 4,
  AT_WATER = AT_HILLS + HILLS,
  AT_CUBE,
  AT_CARD,
  WORLD_MESHES
};
uint32_t road_mesh(int slab, int kerbs) { return FIRST + (uint32_t)(AT_ROAD + slab * 3 + kerbs); }
uint32_t mark_mesh(int mark, int slab, int kerbs) {
  return FIRST + (uint32_t)(AT_MARK + (mark * BAND_SLABS + slab % BAND_SLABS) * 3 + kerbs);
}
uint32_t land_mesh(int slab, int left, int shore) { return FIRST + (uint32_t)(AT_LAND + slab * 4 + left * 2 + shore); }
uint32_t far_land_mesh(int slab, int left, int shore) {
  return FIRST + (uint32_t)(AT_FAR + slab / FAR_SLABS * 4 + left * 2 + shore);
}
uint32_t litter_mesh(int kind, int slab, int left) { return FIRST + (uint32_t)(AT_LITTER + (kind * LITTER_SLABS + slab) * 2 + left); }
uint32_t crop_mesh(int slab, int left, int blossom) { return FIRST + (uint32_t)(AT_CROP + slab * 4 + left * 2 + blossom); }
uint32_t hills_mesh(int kind) { return FIRST + (uint32_t)(AT_HILLS + kind); }
uint32_t water_mesh(void) { return FIRST + (uint32_t)AT_WATER; }
uint32_t cube_mesh(void) { return FIRST + (uint32_t)AT_CUBE; }
uint32_t card_mesh(void) { return FIRST + (uint32_t)AT_CARD; }
static int next_mesh;
int world_total(void) { return WORLD_MESHES; }
void world_forget(void) { next_mesh = 0; }

static void tone(float out[3], float r, float g, float b, float k) {
  out[0] = vx_clamp(r * k, 0.0f, 1.0f);
  out[1] = vx_clamp(g * k, 0.0f, 1.0f);
  out[2] = vx_clamp(b * k, 0.0f, 1.0f);
}

/* a slab lies from z = 0 (near) to z = -1 (far), in two rows */
static int band_a(int row) { return row % 6 >= 3; }
static void road(int slab, int kerbs) {
  static const float LINE[] = {
      -ROAD_HALF - KERB, -208, -196, -170, -144, -118, -92, -71, -61, -40, -13, 13, 40, 61, 71, 92, 118, 144, 170, 196, 208,
      ROAD_HALF + KERB};
  int r, k;
  static const float up[3] = {0, 1, 0}, flat[4] = {1, 1, 1, 1};
  for (r = 0; r < 2; ++r) {
    const int row = slab * 2 + r;
    const float z1 = -(float)r * 0.5f, z0 = z1 - 0.5f;
    float rgb[3];
    for (k = 0; k < 21; ++k) {
      const float worn = (k >= 3 && k <= 5) || (k >= 9 && k <= 11) || (k >= 15 && k <= 17) ? 0.97f : 1.0f,
                  n = 0.94f + 0.12f * vx_rnd(k, row);
      const float p[4][3] = {{LINE[k], 0, z1}, {LINE[k + 1], 0, z1}, {LINE[k + 1], 0, z0}, {LINE[k], 0, z0}};
      if ((k == 0 && kerbs == 2) || (k == 20 && kerbs == 1)) continue;
      tone(rgb, 0.375f, 0.38f, 0.41f, n * worn * (band_a(row) ? 1.06f : 0.96f));
      vx_face(p, up, rgb, flat);
    }
  }
}
int mark_there(int mark, int slab) { return slab % BAND_SLABS != (mark == MARK_LINE_A || mark == MARK_SIDE_A ? 0 : 2); }
static void mark(int kind, int slab, int kerbs) {
  static const float up[3] = {0, 1, 0}, flat[4] = {1, 1, 1, 1}, white[3] = {1, 1, 1};
  int r, k;
  for (r = 0; r < 2; ++r) {
    const float z1 = -(float)r * 0.5f, z0 = z1 - 0.5f;
    const int a = band_a(slab * 2 + r);
    if (kind == MARK_LANES ? a : a != (kind == MARK_LINE_A || kind == MARK_SIDE_A)) continue;
    if (kind == MARK_LANES && kerbs == 2) { /* where this road begins on top of the other one there is one more line between two lanes */
      const float p[4][3] = {{-203.0f, 0.8f, z1}, {-193.0f, 0.8f, z1}, {-193.0f, 0.8f, z0}, {-203.0f, 0.8f, z0}};
      vx_face(p, up, white, flat);
    }
    for (k = 0; k < 2; ++k) {
      const float s = k ? 1.0f : -1.0f;
      if (kind != MARK_LANES && ((k == 0 && kerbs == 2) || (k == 1 && kerbs == 1))) continue;
      if (kind == MARK_SIDE_A || kind == MARK_SIDE_B) {
        const float in = s * ROAD_HALF, out = s * (ROAD_HALF + KERB);
        vx_block(k ? in : out, -8.0f, z0, k ? out : in, 1.0f, z1, white, 2U | 4U | 8U | 1U | 16U); /* the instance makes it higher */
      } else {
        /* the line steps to and fro from band to band */
        const float at = s * (kind == MARK_LANES ? 66.0f : kind == MARK_LINE_A ? 200.0f : 206.0f), h = kind == MARK_LANES ? 5.0f : 7.0f;
        const float p[4][3] = {{at - h, 0.8f, z1}, {at + h, 0.8f, z1}, {at + h, 0.8f, z0}, {at - h, 0.8f, z0}};
        vx_face(p, up, white, flat);
      }
    }
  }
}
#define COLUMNS 74
static float column(int c) {
  static float edge[COLUMNS + 1];
  static int known;
  int k;
  if (!known) {
    float at = 0.0f, w = 13.0f;
    for (k = 0; k <= COLUMNS; ++k) {
      edge[k] = at;
      at += w;
      if (k > 14) w *= 1.082f;
    }
    known = 1;
  }
  return edge[c];
}
static float level(float h, float step) { return step * (float)vx_floor(h / step + 0.5f); }
float land_height(float off, int row, int left) {
  const float s = (float)row * 0.25f;
  const int salt = left ? 40 : 0;
  float h, a, b, c;
  if (off < 34.0f) return 0.0f;
  a = vx_noise_wrap(off * 0.016f + (float)salt, s * 2.0f, 16);
  b = vx_noise_wrap(off * 0.0034f + (float)salt + 9.0f, s, 8);
  c = vx_noise_wrap(off * 0.0006f + (float)salt + 21.0f, s * 0.5f, 4);
  h = a * a * 20.0f * vx_smooth(30.0f, 260.0f, off) + b * b * 110.0f * vx_smooth(260.0f, 1500.0f, off) +
      c * c * 1100.0f * vx_smooth(1800.0f, 9000.0f, off);
  return level(h, off < 500.0f ? 4.0f : off < 2000.0f ? 8.0f : 24.0f);
}
static float shore_height(float off, int row, int left) {
  const float n = vx_noise_wrap(off * 0.02f + (left ? 50.0f : 0.0f), (float)row * 0.5f, 16);
  if (off < 40.0f) return 0.0f;
  return level(-(off - 40.0f) * 0.17f + (n - 0.5f) * 12.0f, 3.0f);
}
static float relief(float off, int row, int left, int shore) { return shore ? shore_height(off, row, left) : land_height(off, row, left); }
static void side_block(int left, float a, float b, float y0, float y1, float z0, float z1, const float rgb[3],
                       unsigned sides) { /* sides seen from the road: 4 = towards it, 8 = away from it */
  if (!left) {
    vx_block(a, y0, z0, b, y1, z1, rgb, sides);
    return;
  }
  vx_block(-b, y0, z0, -a, y1, z1, rgb, (sides & ~12U) | ((sides & 4U) << 1U) | ((sides & 8U) >> 1U));
}
static void land(int slab, int left, int shore) {
  int r, c;
  const int rows = LAND_SLABS * 2;
  for (r = 0; r < 2; ++r)
    for (c = 0; c < COLUMNS; ++c) {
      const int row = slab * 2 + r;
      const float a = column(c), b = column(c + 1), m = (a + b) * 0.5f, z1 = -(float)r * 0.5f, z0 = z1 - 0.5f,
                  h = relief(m, row, left, shore);
      const float in = c == 0 ? 0.0f : relief((column(c - 1) + a) * 0.5f, row, left, shore),
                  out = c + 1 == COLUMNS ? h : relief((b + column(c + 2)) * 0.5f, row, left, shore),
                  near_ = relief(m, (row + rows - 1) % rows, left, shore), far_ = relief(m, (row + 1) % rows, left, shore);
      float n = 0.90f + 0.08f * vx_rnd(c, row + (left ? 64 : 0)) + ((row >> 2) & 1 ? 0.015f : -0.015f), rgb[3];
      if (shore && m > 1900.0f) break;
      n *= 1.0f - 0.05f * (float)((in > h) + (out > h) + (near_ > h) + (far_ > h));
      if (shore && h < -14.0f) n *= 0.80f;
      tone(rgb, 1.0f, 1.0f, 1.0f, n);
      side_block(left, a, b, h - 8.0f, h, z0, z1, rgb, 2U);
      if (h > in) side_block(left, a, b, in, h, z0, z1, rgb, 4U);
      if (h > out) side_block(left, a, b, out, h, z0, z1, rgb, 8U);
      if (r == 0 || h > near_)
        side_block(left, a, b, r == 0 && near_ >= h ? h - 90.0f : near_ - (r == 0 ? 90.0f : 0.0f), h, z0, z1, rgb,
                   1U); /* the ends reach down: the neighbour may be of another kind */
      if (r == 1 || h > far_) side_block(left, a, b, r == 1 && far_ >= h ? h - 90.0f : far_ - (r == 1 ? 90.0f : 0.0f), h, z0, z1, rgb, 16U);
    }
}
static void far_land(int part, int left, int shore) { /* FAR_SLABS of them in one, coarser */
  const int rows = LAND_SLABS * 2, step = 2, count = FAR_SLABS * 2 / step;
  int r, c;
  for (r = 0; r < count; ++r)
    for (c = 0; c < COLUMNS; c += 2) {
      const int row = (part * FAR_SLABS * 2 + r * step) % rows;
      const float a = column(c), b = column(c + 2 > COLUMNS ? COLUMNS : c + 2), m = (a + b) * 0.5f, z1 = -(float)r / (float)count,
                  z0 = z1 - 1.0f / (float)count, h = relief(m, row, left, shore),
                  in = c == 0 ? 0.0f : relief((column(c - 2) + a) * 0.5f, row, left, shore),
                  out = c + 4 > COLUMNS ? h : relief((b + column(c + 4)) * 0.5f, row, left, shore),
                  near_ = relief(m, (row + rows - step) % rows, left, shore);
      float n = 0.93f + 0.05f * vx_rnd(c, row + (left ? 64 : 0)), rgb[3];
      if (shore && m > 1900.0f) break;
      tone(rgb, 1.0f, 1.0f, 1.0f, n * (shore && h < -14.0f ? 0.80f : 1.0f));
      side_block(left, a, b, h - 8.0f, h, z0, z1, rgb, 2U);
      if (h > in) side_block(left, a, b, in, h, z0, z1, rgb, 4U);
      if (h > out) side_block(left, a, b, out, h, z0, z1, rgb, 8U);
      side_block(left, a, b, vx_min(near_, h) - (r == 0 ? 90.0f : 0.0f), h, z0, z1, rgb, 1U);
      if (r == count - 1) side_block(left, a, b, h - 90.0f, h, z0, z1, rgb, 16U);
    }
}
static void litter(int kind, int slab, int left) { /* small things on the ground, thicker near the road */
  int k;
  for (k = 0; k < 26; ++k) {
    const int q = k + 40 * slab + 400 * kind + (left ? 2000 : 0);
    const float off = 42.0f + vx_rnd(q, 1) * (0.12f + 0.88f * vx_rnd(q, 7)) * 1500.0f, t = vx_rnd(q, 2) * 0.86f, y = 0.0f,
                big = 1.0f + off / 700.0f;
    const uint32_t h = vx_hash(q, 3);
    float rgb[3];
    int j;
    if (kind == LITTER_BEACH) {
      if (h % 4U == 0U) {
        tone(rgb, 0.96f, 0.93f, 0.90f, 1.0f);
        side_block(left, off, off + 5.0f * big, y, y + 3.0f * big, -t - 0.10f, -t, rgb, 31U);
      } else if (h % 4U == 1U) {
        tone(rgb, 0.62f, 0.54f, 0.44f, 1.0f);
        side_block(left, off, off + 9.0f * big, y, y + 6.0f * big, -t - 0.14f, -t, rgb, 31U);
      } else
        for (j = 0; j < 4; ++j) {
          const float o = off + (float)(j * 3) * big, hh = (7.0f + 9.0f * vx_rnd(q, 10 + j)) * big;
          tone(rgb, 0.42f, 0.62f, 0.26f, 0.8f + 0.3f * vx_rnd(q, 20 + j));
          side_block(left, o, o + 2.0f * big, y, y + hh, -t - 0.05f * (float)(j & 1) - 0.05f, -t - 0.05f * (float)(j & 1), rgb, 31U);
        }
    } else if (kind == LITTER_DESERT) {
      if (h % 3U == 0U)
        for (j = 0; j < 5; ++j) {
          const float o = off + (float)(j * 3) * big, hh = (6.0f + 12.0f * vx_rnd(q, 10 + j)) * big;
          tone(rgb, 0.60f, 0.42f, 0.20f, 0.8f + 0.4f * vx_rnd(q, 20 + j));
          side_block(left, o, o + 2.0f * big, y, y + hh, -t - 0.05f * (float)(j & 1) - 0.05f, -t - 0.05f * (float)(j & 1), rgb, 31U);
        }
      else {
        tone(rgb, 0.60f, 0.36f, 0.26f, 0.8f + 0.4f * vx_rnd(q, 4));
        side_block(left, off, off + 10.0f * big, y, y + 5.0f * big, -t - 0.14f, -t, rgb, 31U);
        side_block(left, off + 2.0f * big, off + 7.0f * big, y + 5.0f * big, y + 8.0f * big, -t - 0.11f, -t - 0.03f, rgb, 31U);
      }
    } else {
      static const float petal[4][3] = {{1.0f, 1.0f, 0.96f}, {1.0f, 0.84f, 0.2f}, {0.96f, 0.45f, 0.68f}, {0.72f, 0.5f, 0.95f}};
      for (j = 0; j < 4; ++j) {
        const float o = off + (float)(j * 3) * big, hh = (6.0f + 8.0f * vx_rnd(q, 10 + j)) * big;
        tone(rgb, 0.30f, 0.56f, 0.20f, 0.8f + 0.4f * vx_rnd(q, 20 + j));
        side_block(left, o, o + 2.0f * big, y, y + hh, -t - 0.05f * (float)(j & 1) - 0.05f, -t - 0.05f * (float)(j & 1), rgb, 31U);
        if (j == 1 && h % 3U != 0U)
          side_block(left, o - 1.0f * big, o + 3.0f * big, y + hh, y + hh + 3.0f * big, -t - 0.11f, -t - 0.04f, petal[(h >> 8U) & 3U], 31U);
      }
    }
  }
}
static void crop(int slab, int left, int blossom) {
  int r, c;
  for (r = 0; r < 4; ++r)
    for (c = 4; c < COLUMNS - 14; ++c) {
      const int q = c + 90 * (r + 4 * slab) + (left ? 5000 : 0);
      const float a = column(c), b = column(c + 1), z1 = -(float)r * 0.25f, z0 = z1 - 0.25f, grow = 1.0f + a / 5000.0f,
                  h = (17.0f + 15.0f * vx_rnd(q, 5)) * grow;
      float rgb[3];
      if (!blossom) {
        tone(rgb, 1.0f, 1.0f, 1.0f, 0.72f + 0.28f * vx_rnd(q, 6));
        side_block(left, a, b, -6.0f, h, z0, z1, rgb, 31U);
      } else if (vx_rnd(q, 7) < 0.72f) {
        const float w = b - a, x = a + w * 0.4f * vx_rnd(q, 8);
        tone(rgb, 1.0f, 1.0f, 1.0f, 0.86f + 0.14f * vx_rnd(q, 9));
        side_block(left, x, x + w * 0.6f, h - 3.0f, h + 5.0f * grow, z0 + 0.05f, z0 + 0.05f + 0.14f, rgb, 31U);
      }
    }
}
static float hill(int kind, int k, int ring) { /* k around, ring 0 = nearest; as a part of the distance */
  const float a = (float)k, n1 = vx_noise_wrap((float)ring * 3.7f, a * (16.0f / 240.0f), 16),
              n2 = vx_noise_wrap((float)ring * 5.1f + 30.0f, a * (48.0f / 240.0f), 48),
              n3 = vx_noise_wrap((float)ring + 70.0f, a * (120.0f / 240.0f), 120);
  if (kind == HILLS_ALPS) {
    const float ridge = 1.0f - vx_abs(n2 * 2.0f - 1.0f);
    return ring < 2 ? 0.018f + 0.022f * n2
                    : 0.03f + (0.02f + 0.13f * n1) * (0.15f + 0.85f * ridge * ridge) * (0.8f + 0.2f * n3) * (0.7f + 0.12f * (float)ring);
  }
  if (kind == HILLS_MESA) return 0.010f + (n1 > 0.60f ? 0.075f : n1 > 0.48f ? 0.040f : 0.008f) + 0.004f * n3;
  if (kind == HILLS_DUNES) return 0.008f + 0.040f * n1 * n1 + 0.012f * n2;
  return 0.012f + (0.018f + 0.012f * (float)ring) * (0.4f * n1 + 0.6f * n2) + 0.006f * n3;
}
static void hills(int kind) { /* a ring of blocks around the viewer, at distance 1 */
  const int rings = 6;
  int k, ring;
  for (ring = 0; ring < rings; ++ring)
    for (k = 0; k < 240; ++k) {
      const float a0 = (float)k * 6.2831853f / 240.0f, a1 = a0 + 6.2831853f / 240.0f, r0 = 0.84f + 0.035f * (float)ring, r1 = r0 + 0.036f,
                  step = 0.0045f, h = level(hill(kind, k, ring), step), hl = level(hill(kind, (k + 239) % 240, ring), step),
                  hr = level(hill(kind, (k + 1) % 240, ring), step);
      const float c0 = vx_cos(a0), s0 = vx_sin(a0), c1 = vx_cos(a1), s1 = vx_sin(a1), am = (a0 + a1) * 0.5f;
      int seg;
      float y = -0.06f;
      for (seg = 0; y < h && seg < 80; ++seg) { /* the face towards the viewer, in blocks with their own colour */
        const float y1 = y < -0.01f ? 0.0f : y + step * 2.0f < h ? y + step * 2.0f : h, n = vx_rnd(k * 7 + ring, seg);
        float rgb[3];
        const float p[4][3] = {{r0 * s0, y, -r0 * c0}, {r0 * s1, y, -r0 * c1}, {r0 * s1, y1, -r0 * c1}, {r0 * s0, y1, -r0 * c0}},
                    nn[3] = {-vx_sin(am), 0.25f, vx_cos(am)}, flat[4] = {1, 1, 1, 1};
        if (kind == HILLS_ALPS) {
          const float cap = 0.052f + 0.03f * vx_rnd(k / 2, ring);
          if (ring < 2) tone(rgb, 0.36f, 0.58f, 0.24f, 0.8f + 0.3f * n);
          else if (y1 > cap) tone(rgb, 0.95f, 0.97f, 1.0f, 0.93f + 0.07f * n);
          else tone(rgb, 0.42f, 0.52f, 0.64f, 0.8f + 0.3f * n);
        } else if (kind == HILLS_MESA)
          tone(rgb, 0.74f, 0.38f, 0.26f, ((vx_floor(y1 / step) / 3) & 1 ? 1.08f : 0.86f) * (0.92f + 0.12f * n));
        else if (kind == HILLS_DUNES) tone(rgb, 0.86f, 0.70f, 0.48f, 0.85f + 0.2f * n);
        else tone(rgb, 0.34f + 0.03f * (float)ring, 0.56f, 0.30f + 0.05f * (float)ring, 0.8f + 0.3f * n);
        vx_face(p, nn, rgb, flat);
        y = y1;
        if (y >= h) {
          const float t[4][3] = {{r0 * s0, h, -r0 * c0}, {r0 * s1, h, -r0 * c1}, {r1 * s1, h, -r1 * c1}, {r1 * s0, h, -r1 * c0}},
                      up[3] = {0, 1, 0};
          vx_face(t, up, rgb, flat);
        }
      }
      if (h > hl || h > hr) {
        float rgb[3];
        const float flat[4] = {0.9f, 0.9f, 1, 1};
        if (kind == HILLS_ALPS && ring > 1)
          tone(rgb, h > 0.075f ? 0.86f : 0.38f, h > 0.075f ? 0.90f : 0.47f, h > 0.075f ? 0.98f : 0.60f, 1.0f);
        else if (kind == HILLS_MESA) tone(rgb, 0.62f, 0.31f, 0.22f, 1.0f);
        else if (kind == HILLS_DUNES) tone(rgb, 0.76f, 0.60f, 0.40f, 1.0f);
        else tone(rgb, 0.32f, 0.50f, 0.26f, 1.0f);
        if (h > hl) {
          const float p[4][3] = {{r1 * s0, hl, -r1 * c0}, {r0 * s0, hl, -r0 * c0}, {r0 * s0, h, -r0 * c0}, {r1 * s0, h, -r1 * c0}},
                      nn[3] = {-c0, 0, -s0};
          vx_face(p, nn, rgb, flat);
        }
        if (h > hr) {
          const float p[4][3] = {{r0 * s1, hr, -r0 * c1}, {r1 * s1, hr, -r1 * c1}, {r1 * s1, h, -r1 * c1}, {r0 * s1, h, -r0 * c1}},
                      nn[3] = {c1, 0, s1};
          vx_face(p, nn, rgb, flat);
        }
      }
    }
}
int world_step(const SegaModCanvasApi *c) {
  const int k = next_mesh;
  static const float white[3] = {1, 1, 1}, flat[4] = {1, 1, 1, 1};
  if (k >= WORLD_MESHES) return 0;
  vx_begin();
  if (k < AT_MARK) road(k / 3, k % 3);
  else if (k < AT_LAND) {
    const int q = k - AT_MARK;
    mark(q / 3 / BAND_SLABS, q / 3 % BAND_SLABS, q % 3);
  } else if (k < AT_FAR) {
    const int q = k - AT_LAND;
    land(q / 4, (q >> 1) & 1, q & 1);
  } else if (k < AT_LITTER) {
    const int q = k - AT_FAR;
    far_land(q / 4, (q >> 1) & 1, q & 1);
  } else if (k < AT_CROP) {
    const int q = k - AT_LITTER;
    litter(q / 2 / LITTER_SLABS, q / 2 % LITTER_SLABS, q & 1);
  } else if (k < AT_HILLS) {
    const int q = k - AT_CROP;
    crop(q / 4, (q >> 1) & 1, q & 1);
  } else if (k < AT_WATER) hills(k - AT_HILLS);
  else if (k == AT_WATER) {
    static const float p[4][3] = {{-0.5f, 0, 0.5f}, {0.5f, 0, 0.5f}, {0.5f, 0, -0.5f}, {-0.5f, 0, -0.5f}}, up[3] = {0, 1, 0};
    vx_face(p, up, white, flat);
  } else if (k == AT_CUBE) {
    vx_block(-0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f, white, 31U);
    {
      static const float p[4][3] = {{-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, 0.5f}, {-0.5f, -0.5f, 0.5f}},
                         down[3] = {0, -1, 0};
      vx_face(p, down, white, flat);
    }
  } else {
    static const float p[4][3] = {{-0.5f, 0.5f, 0}, {-0.5f, -0.5f, 0}, {0.5f, -0.5f, 0}, {0.5f, 0.5f, 0}}, n[3] = {0, 0, 1};
    vx_face(p, n, white, flat);
    {
      const uint32_t v = vx_vertices - 4U;
      vx_vertex[v].uv[0] = 0;
      vx_vertex[v].uv[1] = 0;
      vx_vertex[v + 1U].uv[0] = 0;
      vx_vertex[v + 1U].uv[1] = 1;
      vx_vertex[v + 2U].uv[0] = 1;
      vx_vertex[v + 2U].uv[1] = 1;
      vx_vertex[v + 3U].uv[0] = 1;
      vx_vertex[v + 3U].uv[1] = 0;
    }
  }
  (void)vx_give(c, FIRST + (uint32_t)k);
  ++next_mesh;
  return next_mesh < WORLD_MESHES;
}

/* ---- the course ---- */
#define SCALE 13.0
#define CAR_AT 240.0 /* the car's depth, at 371 */
float track_distance(float z) { return 371.0f + 13.0f * (240.0f - z); }
static double at_x, at_y, at_turned, at_place, way_turned, over, over_v; /* over: what the view has still to turn after the car went over to another road */
static double knot(const double *v, double f) { /* Catmull-Rom */
  return v[1] + 0.5 * f * (v[2] - v[0] + f * (2.0 * v[0] - 5.0 * v[1] + 4.0 * v[2] - v[3] + f * (3.0 * (v[1] - v[2]) + v[3] - v[0])));
}
static double lie(double place, int what) { /* 0 the left road, 1 the right one, 2 the way of the drive, 3 the height */
  const int s = vx_floor((float)(place / (double)SLAB));
  const double f = vx_clamp((float)(place / (double)SLAB - (double)s), 0.0f, 1.0f);
  double v[4];
  int k, good = 0, mine = 1;
  for (k = 0; k < 4 && what < 2; ++k) { /* the road the way goes along needs no care where the other one begins or ends */
    const CourseSlab *q = course_slab(s - 1 + k);
    if (q != NULL && q->two && q->side != what) mine = 0;
  }
  if (what < 2 && mine) what = 2;
  for (k = 0; k < 4; ++k) {
    const CourseSlab *q = course_slab(s - 1 + k);
    v[k] = 0.0;
    if (q == NULL) continue;
    if (what == 3) v[k] = q->y;
    else if (what == 2 || !q->two) v[k] = q->x;
    else v[k] = q->x + (what > q->side ? q->wide : what < q->side ? -q->wide : 0.0);
    if (what == 2 || what == 3 || q->two) good |= 1 << k;
  }
  if (what < 2 && good != 15 && good != 0) { /* where another road begins or ends: no curve through the gap */
    if (!(good & 2) && !(good & 4)) return v[1] + (v[2] - v[1]) * f;
    if (!(good & 2)) return v[2];
    if (!(good & 4)) return v[1];
    return v[1] + (v[2] - v[1]) * f;
  }
  if (what == 2) /* the way may go over from one road to the other */
    for (k = 0; k < 4; k += 3)
      if (v[k] - v[k ? 2 : 1] > 100.0 * SCALE || v[k] - v[k ? 2 : 1] < -100.0 * SCALE) v[k] = v[k ? 2 : 1];
  return knot(v, f);
}
void track_make(Track *t, float pos) {
  const double place = (double)pos - CAR_AT;
  const int s = vx_floor((float)(place / (double)SLAB));
  const float f = (float)(place / (double)SLAB - (double)s);
  const CourseSlab *a = course_slab(s), *b = course_slab(s + 1);
  t->pos = pos;
  t->slope = t->turn = 0.0f;
  if (a == NULL || b == NULL) {
    at_x = at_y = at_turned = over = 0.0;
    at_place = place;
    return;
  }
  at_turned = a->turned + (b->turned - a->turned) * (double)f;
  {
    const double by = way_turned - at_turned;
    way_turned = at_turned;
    over_v = over_v * 0.84 - over * 0.007;
    over += over_v;
    if (by > 0.04 || by < -0.04) over += by; /* no bend does that: it is another way from here on */
    if (over > 0.6 || over < -0.6 || place < at_place || place > at_place + 64.0) over = over_v = 0.0;
    at_turned += over;
  }
  at_place = place;
  at_x = lie(place, 2);
  at_y = lie(place, 3);
  t->slope = vx_mix(a->slope, b->slope, f);
  t->turn = (float)((b->turned - a->turned) / (double)SLAB);
  t->heading = (float)(at_turned - 6.283185307179586 * (double)vx_floor((float)(at_turned / 6.283185307179586)));
}
float road_x(float z, int right) { return (float)(lie(at_place + CAR_AT - (double)z, right) - at_x - at_turned * SCALE * (CAR_AT - (double)z)); }
float track_x(float z) { return road_x(z, 2); }
float track_y(float z) { return (float)(lie(at_place + CAR_AT - (double)z, 3) - at_y); }
float track_level(double y) { return (float)(y - at_y); }
