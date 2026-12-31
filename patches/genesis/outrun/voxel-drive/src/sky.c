#include "src/sky.h"

typedef struct {
  int e;
  uint32_t c;
} Stop; /* the colour at so many squares above the horizon; a screen shows about a hundred */
enum { CLEAR, CUMULUS, PUFFS, STREAKS, STORM };
enum { FLAT, TREES, ROUND, PEAKS, SNOWY, SAND, CRAGS, TOWN };
typedef struct {
  Stop band[7];
  int cloud, low, high;
  float cover;
  uint32_t cloud_c[3]; /* lit, body, underside */
  int ridge, tall, base;
  uint32_t ridge_c[4]; /* lit, middle, dark, foot */
  uint32_t ground;
} Sky;
#define END                                                                                                                                \
  { 999, 0 }
static const Sky SKY[SKY_STAGES] = {
    /* 0 the coast: deep blue, great white clouds standing on the sea */
    {{{0, 0x7C8CFF}, {10, 0x5F66FF}, {40, 0x4848FF}, {110, 0x3A38F4}, {200, 0x2A28D8}, END},
     CUMULUS,
     0,
     92,
     0.62f,
     {0xFFFFFF, 0xDDF6FF, 0xA9CCFF},
     TREES,
     7,
     0,
     {0x2FA63A, 0x0F7A28, 0x064A1C, 0x5AA0F0},
     0x5A78F0},
    /* 1 the desert: amber, with red clouds torn along the horizon */
    {{{0, 0xFF8A12}, {14, 0xFF9E18}, {40, 0xFFB422}, {120, 0xFFB824}, {220, 0xF59A14}, END},
     STREAKS,
     7,
     46,
     0.42f,
     {0xFF9A3C, 0xF87A18, 0xE05A08},
     CRAGS,
     9,
     2,
     {0xB4560E, 0x8E3C08, 0x5E2404, 0x9A4404},
     0xA84408},
    /* 2 the oaks: violet, small white clouds in rows */
    {{{0, 0xF0DCFF}, {12, 0xD6B8FF}, {30, 0xB692FF}, {54, 0x9270FF}, {90, 0x7048FF}, {200, 0x5A36E6}, END},
     PUFFS,
     26,
     104,
     0.55f,
     {0xFFFFFF, 0xF0E6FF, 0xC4B0F4},
     ROUND,
     15,
     4,
     {0x6CDC94, 0x32B070, 0x147848, 0x4CB868},
     0x8ED878},
    /* 3 the dunes: a pale clear blue */
    {{{0, 0xC4DCFF}, {12, 0xA4C4FF}, {34, 0x88ACFF}, {80, 0x6C90FF}, {200, 0x5478EC}, END},
     CLEAR,
     0,
     0,
     0,
     {0, 0, 0},
     SAND,
     17,
     4,
     {0xFFE4AE, 0xDCB27C, 0xA87C50, 0xF2C894},
     0xF0C898},
    /* 4 the alps: the deepest blue, white peaks */
    {{{0, 0x4C64FF}, {30, 0x3038FF}, {90, 0x2422FF}, {200, 0x1816D2}, END},
     CLEAR,
     0,
     0,
     0,
     {0, 0, 0},
     PEAKS,
     92,
     14,
     {0xFFFFFF, 0x9AD8FF, 0x2F92FF, 0x74E04C},
     0x84E868},
    /* 5 the cliffs: light blue, brown rock along the horizon */
    {{{0, 0xD6F4FF}, {16, 0xB0E6FF}, {50, 0x90DAFF}, {120, 0x78CCFF}, {220, 0x5AB4F8}, END},
     CLEAR,
     0,
     0,
     0,
     {0, 0, 0},
     CRAGS,
     14,
     5,
     {0xD0A078, 0x8E6040, 0x3C2416, 0x5E9A44},
     0xA8E088},
    /* 6 the thorn land: a sky of sand */
    {{{0, 0xFFEDC0}, {20, 0xFFE2A4}, {80, 0xFFDA90}, {200, 0xF4C46E}, END},
     CLEAR,
     0,
     0,
     0,
     {0, 0, 0},
     TREES,
     10,
     4,
     {0xC89858, 0x7C7448, 0x2C5450, 0xB08C5C},
     0xCCA272},
    /* 7 the town after sunset: indigo night, a thin line of dawn, roofs before it */
    {{{0, 0xFFC247}, {7, 0xFF9A30}, {13, 0xF46A34}, {19, 0xB0488C}, {25, 0x6B47B5}, {38, 0x4521B5}, {200, 0x2E169A}},
     STREAKS,
     5,
     20,
     0.34f,
     {0xFF9848, 0xB43A54, 0x5C2070},
     TOWN,
     9,
     1,
     {0x7A1810, 0x480808, 0x240406, 0x380606},
     0x340A08},
    /* 8 the arches: cyan, rose above green hills */
    {{{0, 0xFFD2F4}, {14, 0xF6DCFC}, {26, 0xC4F0FF}, {46, 0x9CFCFF}, {120, 0x86F2FF}, {220, 0x62DCF4}, END},
     CLEAR,
     0,
     0,
     0,
     {0, 0, 0},
     ROUND,
     24,
     8,
     {0x3CC08C, 0x1E9470, 0x10604C, 0xA8C848},
     0xA2C84E},
    /* 9 the sea road: one strong blue */
    {{{0, 0x3CA0F4}, {14, 0x1C84EA}, {40, 0x006CDC}, {120, 0x0062CC}, {220, 0x004CA8}, END},
     CLEAR,
     0,
     0,
     0,
     {0, 0, 0},
     ROUND,
     13,
     3,
     {0x3CC878, 0x149068, 0x0A5C5C, 0x18848C},
     0x2A8CE0},
    /* 10 the vineyards: bright blue, round mountains under snow */
    {{{0, 0x7CC8FF}, {24, 0x44A6FF}, {60, 0x2490FF}, {200, 0x1470E4}, END},
     CLEAR,
     0,
     0,
     0,
     {0, 0, 0},
     SNOWY,
     66,
     10,
     {0xFFFFFF, 0xA6E2F8, 0x4A98C4, 0x9CDC54},
     0xA4EC58},
    /* 11 the farms: blue, long thin clouds */
    {{{0, 0x7AA8FF}, {14, 0x5C6CFF}, {40, 0x4848FF}, {120, 0x3C3AF4}, {220, 0x2A28D0}, END},
     STREAKS,
     8,
     50,
     0.35f,
     {0xF0FCFF, 0x8CDCFF, 0x3C90FF},
     TREES,
     5,
     1,
     {0x3CB07C, 0x2C8060, 0x6C3C28, 0xA45C38},
     0xB06844},
    /* 12 the rocks: a storm: light grey above, black where it comes from */
    {{{0, 0x141418}, {7, 0x2A2A30}, {16, 0x55555C}, {30, 0x86868C}, {44, 0xB2B2B6}, {62, 0xD8D8DA}, {200, 0xDADADC}},
     STORM,
     0,
     90,
     0.7f,
     {0xEEEEF0, 0x9A9AA0, 0x3C3C44},
     SAND,
     13,
     3,
     {0xF2C68E, 0xC89464, 0x7C5638, 0xE8BC88},
     0xECC494},
    /* 13 the evening: violet to rose, golden clouds */
    {{{0, 0xFF9CC0}, {8, 0xFF70BC}, {17, 0xF068DC}, {28, 0xD468FF}, {42, 0xB046FF}, {60, 0x9022FF}, {200, 0x7A18E8}},
     STREAKS,
     12,
     50,
     0.31f,
     {0xFFE070, 0xFF9C8C, 0xE05CC8},
     ROUND,
     22,
     7,
     {0x74C474, 0x3C9078, 0x3C5C7C, 0x8CB44C},
     0xA0C258},
    /* 14 the savanna: orange to a yellow horizon */
    {{{0, 0xFFF040}, {7, 0xFFD420}, {16, 0xFFB420}, {27, 0xFF9020}, {42, 0xFF6C20}, {200, 0xFA5C14}, END},
     STREAKS,
     12,
     44,
     0.24f,
     {0xFFC840, 0xFF7C18, 0xE85410},
     CRAGS,
     24,
     8,
     {0xDC9C30, 0x8A7030, 0x403C1C, 0xC89C50},
     0xEEC290}};

static uint8_t row_px[SKY_W * SKY_H * 4];
static int painting = -1, painted;
typedef struct {
  short x, y, r;
} Blob;
static Blob blob[400];
static int blobs;
static float n1_(float x, int cells, float seed) { return vx_noise_wrap(seed, x * (float)cells / (float)SKY_W, cells); }
static float n2_(float x, float e, int cells, float tall, float seed) {
  return vx_noise_wrap(e / tall + seed, x * (float)cells / (float)SKY_W, cells);
}
static void mixed(float *o, uint32_t a, uint32_t b, float t) {
  int k;
  for (k = 0; k < 3; ++k) {
    const float p = (float)((a >> (unsigned)(16 - 8 * k)) & 255U), q = (float)((b >> (unsigned)(16 - 8 * k)) & 255U);
    o[k] = p + (q - p) * t;
  }
}
static void band(const Sky *s, float e, float *o) {
  int k = 0;
  e = vx_clamp(e, 0.0f, 900.0f);
  while (k < 5 && s->band[k + 1].e < 999 && e > (float)s->band[k + 1].e) ++k;
  if (s->band[k + 1].e >= 999) mixed(o, s->band[k].c, s->band[k].c, 0.0f);
  else mixed(o, s->band[k].c, s->band[k + 1].c, vx_clamp((e - (float)s->band[k].e) / (float)(s->band[k + 1].e - s->band[k].e), 0.0f, 1.0f));
}
static void clouds_of(const Sky *s) { /* heaps of balls: wide below, narrow above */
  int b, k;
  blobs = 0;
  if (s->cloud != CUMULUS && s->cloud != PUFFS) return;
  for (b = 0; b < (s->cloud == CUMULUS ? 13 : 26); ++b) {
    const int big = s->cloud == CUMULUS, x0 = (int)(((float)b + 0.7f * vx_rnd(b, 201)) * (float)SKY_W / (big ? 13.0f : 26.0f)),
              tall = big ? 22 + (int)(66.0f * vx_rnd(b, 202) * vx_rnd(b, 207)) + (b % 3 == 0 ? 22 : 0) : 7 + (int)(8.0f * vx_rnd(b, 202)),
              y0 = big ? 0 : s->low + (int)((float)(s->high - s->low) * vx_rnd(b, 203)), n = big ? 26 : 11;
    for (k = 0; k < n; ++k) {
      const float up = (float)(n - 1 - k) / (float)(n - 1), wide = (float)tall * (big ? 1.55f : 2.1f) * (1.0f - 0.80f * up);
      Blob *q = &blob[blobs++];
      q->x = (short)((float)x0 + (vx_rnd(b * 40 + k, 204) * 2.0f - 1.0f) * wide);
      q->y = (short)((float)y0 + up * (float)tall * 0.86f);
      q->r = (short)((float)tall * (big ? 0.15f + 0.14f * vx_rnd(b * 40 + k, 205) : 0.30f + 0.20f * vx_rnd(b * 40 + k, 205)) + 2.0f);
    }
  }
}
static float ridge_at(const Sky *s, int x, int back) {
  const float f = (float)(x & (SKY_W - 1)), k = back ? 31.0f : 0.0f, t = (float)s->tall, b = (float)s->base;
  switch (s->ridge) {
  case PEAKS: {
    const float a = 1.0f - vx_abs(2.0f * n1_(f, 22, 3.3f + k) - 1.0f), c = 1.0f - vx_abs(2.0f * n1_(f, 60, 9.1f + k) - 1.0f),
                n = n1_(f, 240, 5.0f + k), m = 0.42f + 0.58f * n1_(f, 9, 1.0f + k);
    return b * 0.6f + t * m * (0.72f * a * a + 0.24f * c + 0.08f * n) * (back ? 0.85f : 1.0f);
  }
  case SNOWY:
    return b + t * (0.75f * n1_(f, 20, 2.0f + k) * n1_(f, 11, 6.0f + k) * 1.5f + 0.18f * n1_(f, 64, 4.0f + k));
  case ROUND:
    return b + t * (0.55f * n1_(f, 34, 2.5f + k) + 0.30f * n1_(f, 90, 7.0f + k) + 0.08f * n1_(f, 400, 8.0f)) * (back ? 1.0f : 0.72f);
  case SAND: {
    const float a = 1.0f - vx_abs(2.0f * n1_(f, 40, 2.0f + k) - 1.0f);
    return b + t * (0.62f * a * n1_(f, 26, 5.0f + k) + 0.30f * n1_(f, 70, 6.0f + k));
  }
  case CRAGS: {
    const float a = n1_(f, 44, 2.0f + k), c = n1_(f, 150, 4.0f + k);
    return b + t * (0.65f * vx_smooth(0.35f, 0.8f, a) + 0.30f * c) * (back ? 1.1f : 0.8f);
  }
  case TREES: {
    const float a = n1_(f, 40, 2.0f + k), c = n1_(f, 260, 4.0f + k);
    return b + (a > 0.42f || back ? t * (0.35f + 0.45f * a + 0.45f * c) * vx_smooth(0.36f, 0.52f, a + (back ? 0.1f : 0.0f)) : 0.0f);
  }
  case TOWN: {
    const int house = (x & (SKY_W - 1)) / 7, h = (int)(vx_hash(house, 311) % 100U);
    return b + t * (h > 93 ? 1.25f : h > 60 ? 0.62f : h > 30 ? 0.42f : 0.18f) * (back ? 0.9f : 0.62f) + (back ? 2.0f : 0.0f);
  }
  default:
    return -100.0f;
  }
}
static int hill_px(const Sky *s, int x, int e, float *o) {
  int back;
  for (back = 0; back < 2; ++back) { /* the nearer one first */
    const float h = ridge_at(s, x, back), fe = (float)e;
    if (fe > h) continue;
    {
      const float d = ridge_at(s, x + 3, back) - ridge_at(s, x - 3, back),
                  n = n2_((float)x + fe * (d > 0.0f ? -0.9f : 0.9f), fe, 220, 9.0f, 40.0f + (float)back),
                  fine = n2_((float)x, fe, 700, 2.2f, 50.0f);
      float v = 0.5f + 0.09f * d + (n - 0.5f) * 1.3f + (fine - 0.5f) * 0.4f; /* the light comes from the right */
      int c;
      if (s->ridge == PEAKS || s->ridge == SNOWY) {
        const float cap = s->ridge == PEAKS ? h * 0.42f : h * 0.30f;
        if (fe < (s->ridge == PEAKS ? 7.0f : 6.0f) + 4.0f * n1_((float)x, 180, 12.0f)) {
          mixed(o, s->ridge_c[3], 0x2E8A34, fine * 0.7f);
          return 1;
        }
        v += (fe - cap) / (h + 1.0f) * 0.9f - 0.12f;
      } else if (s->ridge == TOWN) {
        if (!back && e > 1 && e < (int)h - 1 && (x % 7) % 3 == 1 && e % 3 == 0 && vx_hash(x, e) % 7U == 0U) {
          mixed(o, 0xFFD060, 0, 0.0f);
          return 1;
        }
        v = back ? 0.62f : 0.2f;
      } else if (e < 2 && s->ridge != TREES) v = 0.4f;
      if (s->ridge == TREES || s->ridge == ROUND) v += (fe / (h + 1.0f) - 0.5f) * 0.5f;
      c = v > 0.62f ? 0 : v > 0.34f ? 1 : 2;
      mixed(o, s->ridge_c[c], s->band[0].c, back ? 0.22f : 0.0f);
      return 1;
    }
  }
  return 0;
}
static void sky_px(const Sky *s, int x, int e, const Blob *const *near_, int count, float *o) {
  const float fx = (float)x, step = (float)(e / 3 * 3) + ((x ^ e) & 1 ? 0.8f : 0.0f);
  int k;
  if (s->cloud == STORM) { /* rolls of cloud, one behind the other: each lit at its upper edge and black below, darker towards the ground */
    int roll;
    for (roll = 0; roll < 6; ++roll) {
      const float seed = (float)roll * 7.0f,
                  top = 9.0f + (float)roll * 9.5f + 15.0f * (n1_(fx, 14 + roll * 3, 60.0f + seed) - 0.4f) +
                        10.0f * (vx_abs(n1_(fx, 46, 61.0f + seed) - 0.5f) * -2.0f + 1.0f) +
                        5.0f * (1.0f - 2.0f * vx_abs(n1_(fx, 130, 62.0f + seed) - 0.5f)),
                  in = top - (float)e;
      if (in < 0.0f) continue;
      {
        const float n = n2_(fx, (float)e, 90, 7.0f, 63.0f + seed) - 0.5f, high = vx_clamp((float)(roll + 1) / 6.0f, 0.0f, 1.0f),
                    v = (30.0f + 168.0f * high) * (1.0f - 0.62f * vx_smooth(0.0f, 17.0f, in + n * 16.0f)) + 12.0f,
                    g = (float)((int)(v / 14.0f + (((x ^ e) & 1) ? 0.4f : 0.0f)) * 14);
        o[0] = o[1] = g;
        o[2] = g + 5.0f;
      }
      return;
    }
    band(s, step, o);
    return;
  }
  band(s, step, o);
  if (s->cloud == STREAKS && e >= s->low - 4 && e <= s->high + 8) {
    const float in = vx_smooth((float)s->low - 4.0f, (float)s->low + 5.0f, (float)e) *
                     (1.0f - vx_smooth((float)s->high - 24.0f, (float)s->high + 8.0f, (float)e)),
                n = n2_(fx, (float)e, 34, 7.0f, 21.0f) * 0.62f + n2_(fx, (float)e, 120, 3.2f, 27.0f) * 0.38f,
                v = n - (1.0f - s->cover * in) * 0.92f + 0.10f;
    if (v > 0.0f) {
      const float up = n2_(fx, (float)e + 2.0f, 34, 7.0f, 21.0f) * 0.62f + n2_(fx, (float)e + 2.0f, 120, 3.2f, 27.0f) * 0.38f,
                  lit = (n - up) * 6.0f + v * 1.6f;
      const uint32_t c = v < 0.03f && ((x + e) & 1) ? 0U : lit > 0.42f ? 1U : lit > 0.10f ? 2U : 3U;
      if (c != 0U) mixed(o, s->cloud_c[c - 1U], 0, 0.0f);
    }
  }
  for (k = count - 1; k >= 0; --k) {
    const Blob *q = near_[k];
    int dx = ((x - q->x) % SKY_W + SKY_W + SKY_W / 2) % SKY_W - SKY_W / 2;
    const int dy = e - q->y;
    if (dx * dx + dy * dy <= q->r * q->r) {
      const float r = (float)q->r, l = ((float)dx * 0.45f + (float)dy * 0.85f) / r + (n2_(fx, (float)e, 500, 3.0f, 33.0f) - 0.5f) * 0.9f +
                                       (n2_(fx, (float)e, 70, 18.0f, 35.0f) - 0.5f) * 0.9f + vx_clamp((float)q->y / 90.0f, 0.0f, 0.5f);
      mixed(o, s->cloud_c[l > 0.42f ? 0 : l > -0.12f ? 1 : 2], 0, 0.0f);
      if (s->cloud == CUMULUS && e < 12) {
        float under[3];
        mixed(under, s->cloud_c[1], s->band[0].c, 0.35f);
        for (dx = 0; dx < 3; ++dx) o[dx] = vx_mix(under[dx], o[dx], (float)e / 12.0f);
      }
      break;
    }
  }
  if (s->ridge == TOWN && e > 30 && vx_hash(x, e + 7000) % 1100U == 0U) mixed(o, 0xFFF4FF, 0x8060D0, vx_rnd(x, e)); /* the first stars */
}
static void paint_row(const Sky *s, int row) {
  const Blob *near_[400];
  const int e = SKY_H - 1 - SKY_FOOT - row;
  uint8_t *p = &row_px[row * SKY_W * 4];
  int x, k, count = 0;
  for (k = 0; k < blobs; ++k)
    if (blob[k].y - blob[k].r <= e && blob[k].y + blob[k].r >= e) near_[count++] = &blob[k];
  for (x = 0; x < SKY_W; ++x, p += 4) {
    float c[3];
    if (e < 0) mixed(c, s->ground, 0, 0.0f);
    else if (e > 125 || !hill_px(s, x, e, c)) sky_px(s, x, e, near_, count, c);
    for (k = 0; k < 3; ++k) p[k] = (uint8_t)vx_clamp(c[k] + 0.5f, 0.0f, 255.0f);
    p[3] = 255U;
  }
}
int sky_ready(const SegaModCanvasApi *c, int stage) { return c->revision_of(1U, SKY_TEXTURE + (uint32_t)stage) != 0U; }
int sky_step(const SegaModCanvasApi *c, int stage, int rows) {
  if (sky_ready(c, stage)) return 1;
  if (painting != stage) {
    painting = stage;
    painted = 0;
    clouds_of(&SKY[stage]);
  }
  for (; rows > 0 && painted < SKY_H; --rows) paint_row(&SKY[stage], painted++);
  if (painted < SKY_H) return 0;
  painting = -1;
  return c->texture(SKY_TEXTURE + (uint32_t)stage, 1U, SKY_W, SKY_H, row_px) == SEGA_MOD_OK;
}
void sky_forget(void) { painting = -1; }
uint32_t sky_haze(int stage) {
  float o[3];
  band(&SKY[stage], 5.0f, o);
  return (uint32_t)o[0] << 16U | (uint32_t)o[1] << 8U | (uint32_t)o[2];
}
int sky_dome(const SegaModCanvasApi *c, uint32_t id) {
  static const float up[3] = {0, 1, 0};
  const float one = 6.2831853f / (float)SKY_W;
  int i, j;
  vx_begin();
  for (j = 0; j < 14; ++j)
    for (i = 0; i < 64; ++i) {
      const float r0 = (float)(j * SKY_H) / 13.0f, r1 = (float)((j + 1) * SKY_H) / 13.0f,
                  e0 = j == 13 ? 1.5707f : ((float)(SKY_H - SKY_FOOT) - r0) * one * -1.0f, e1 = ((float)(SKY_H - SKY_FOOT) - r1) * one;
      const float lo = j == 13 ? (float)(SKY_H - SKY_FOOT) * one : e1, hi = j == 13 ? 1.5707f : -e0, a0 = (float)i * 6.2831853f / 64.0f,
                  a1 = (float)(i + 1) * 6.2831853f / 64.0f;
      const float v0 = j == 13 ? 0.0005f : r1 / (float)SKY_H, v1 = j == 13 ? 0.0005f : r0 / (float)SKY_H, u0 = (float)i / 64.0f,
                  u1 = (float)(i + 1) / 64.0f;
      const float az[4] = {a0, a1, a1, a0}, el[4] = {lo, lo, hi, hi}, u[4] = {u0, u1, u1, u0}, v[4] = {v0, v0, v1, v1};
      float p[4][3];
      static const float white[3] = {1, 1, 1}, flat[4] = {1, 1, 1, 1};
      int k;
      for (k = 0; k < 4; ++k) {
        p[k][0] = vx_sin(az[k]) * vx_cos(el[k]);
        p[k][1] = vx_sin(el[k]);
        p[k][2] = -vx_cos(az[k]) * vx_cos(el[k]);
      }
      vx_face((const float(*)[3])p, up, white, flat);
      for (k = 0; k < 4; ++k) {
        vx_vertex[vx_vertices - 4U + (uint32_t)k].uv[0] = u[k];
        vx_vertex[vx_vertices - 4U + (uint32_t)k].uv[1] = v[k];
      }
    }
  return vx_give(c, id);
}
