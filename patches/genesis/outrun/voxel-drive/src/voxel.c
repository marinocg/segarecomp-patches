#include "src/voxel.h"

/* ---- maths ---- */
float vx_min(float a, float b) { return a < b ? a : b; }
float vx_max(float a, float b) { return a > b ? a : b; }
float vx_abs(float a) { return a < 0.0f ? -a : a; }
float vx_clamp(float a, float lo, float hi) { return a < lo ? lo : a > hi ? hi : a; }
float vx_mix(float a, float b, float t) { return a + (b - a) * t; }
float vx_smooth(float lo, float hi, float a) {
  const float t = vx_clamp((a - lo) / (hi - lo), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}
int vx_floor(float a) {
  const int i = (int)a;
  return (float)i > a ? i - 1 : i;
}
float vx_sin(float a) {
  float x = a / 6.2831853f, y;
  x -= (float)vx_floor(x + 0.5f); /* -0.5..0.5 of a turn */
  if (x > 0.25f) x = 0.5f - x;
  else if (x < -0.25f) x = -0.5f - x;
  x *= 6.2831853f;
  y = x * x;
  return x * (1.0f - y * (1.0f / 6.0f - y * (1.0f / 120.0f - y / 5040.0f)));
}
float vx_cos(float a) { return vx_sin(a + 1.5707963f); }
float vx_exp(float a) { /* 2^n * e^r */
  const float k = a * 1.4426950f;
  const int n = vx_floor(k + 0.5f);
  const float r = a - (float)n * 0.69314718f;
  float v = 1.0f + r * (1.0f + r * (0.5f + r * (1.0f / 6.0f + r * (1.0f / 24.0f + r / 120.0f))));
  int i;
  for (i = 0; i < n && i < 60; ++i) v *= 2.0f;
  for (i = 0; i > n && i > -60; --i) v *= 0.5f;
  return v;
}
float vx_log(float a) { /* a = m * 2^n; log m by atanh */
  int n = 0;
  float t, u;
  while (a > 1.4142136f && n < 60) {
    a *= 0.5f;
    ++n;
  }
  while (a < 0.7071068f && n > -60) {
    a *= 2.0f;
    --n;
  }
  t = (a - 1.0f) / (a + 1.0f);
  u = t * t;
  return (float)n * 0.69314718f + 2.0f * t * (1.0f + u * (1.0f / 3.0f + u * (0.2f + u / 7.0f)));
}
float vx_sqrt(float a) {
  float r = a > 1.0f ? a * 0.5f : 1.0f;
  int i;
  if (!(a > 0.0f)) return 0.0f;
  for (i = 0; i < 18; ++i) r = 0.5f * (r + a / r);
  return r;
}
float vx_atan(float a) {
  const float b = vx_abs(a), x = b > 1.0f ? 1.0f / b : b, y = x * x;
  float r = x * (0.9998660f + y * (-0.3302995f + y * (0.1801410f + y * (-0.0851330f + y * 0.0208351f))));
  if (b > 1.0f) r = 1.5707963f - r;
  return a < 0.0f ? -r : r;
}
uint32_t vx_hash(int a, int b) {
  uint32_t h = (uint32_t)a * 0x9E3779B1U ^ ((uint32_t)b * 0x85EBCA77U + 0x1234567U);
  h ^= h >> 15U;
  h *= 0x2C1B3C6DU;
  h ^= h >> 12U;
  h *= 0x297A2D39U;
  h ^= h >> 15U;
  return h;
}
float vx_rnd(int a, int b) { return (float)(vx_hash(a, b) & 0xFFFFU) / 65535.0f; }
float vx_noise_wrap(float x, float y, int wrap) {
  const int xi = vx_floor(x), yi = vx_floor(y);
  const float fx = x - (float)xi, fy = y - (float)yi, u = fx * fx * (3.0f - 2.0f * fx), v = fy * fy * (3.0f - 2.0f * fy);
  int y0 = yi, y1 = yi + 1;
  float a, b, c, d;
  if (wrap > 0) {
    y0 = ((y0 % wrap) + wrap) % wrap;
    y1 = ((y1 % wrap) + wrap) % wrap;
  }
  a = vx_rnd(xi, y0);
  b = vx_rnd(xi + 1, y0);
  c = vx_rnd(xi, y1);
  d = vx_rnd(xi + 1, y1);
  return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
float vx_noise(float x, float y) { return vx_noise_wrap(x, y, 0); }

/* ---- colours ---- */
static const uint8_t PAL[K_COUNT][4] = {{0, 0, 0, 0},
                                        {255, 255, 255, PART_PAINT},
                                        {150, 150, 150, PART_PAINT},
                                        {30, 30, 36, 0},
                                        {66, 68, 76, 0},
                                        {120, 122, 130, 0},
                                        {192, 196, 204, 0},
                                        {246, 246, 244, 0},
                                        {150, 205, 232, PART_GLASS},
                                        {240, 184, 140, 0},
                                        {74, 44, 28, 0},
                                        {252, 216, 84, 0},
                                        {40, 60, 130, 0},
                                        {158, 110, 66, 0},
                                        {126, 84, 50, 0},
                                        {52, 168, 58, 0},
                                        {30, 128, 50, 0},
                                        {128, 206, 66, 0},
                                        {96, 60, 34, 0},
                                        {255, 214, 52, 0},
                                        {250, 128, 40, 0},
                                        {246, 110, 170, 0},
                                        {40, 96, 220, 0},
                                        {60, 206, 230, 0},
                                        {222, 40, 40, 0},
                                        {150, 20, 28, 0},
                                        {170, 110, 64, 0},
                                        {134, 82, 48, 0},
                                        {60, 160, 120, 0},
                                        {44, 126, 98, 0},
                                        {246, 214, 150, 0},
                                        {130, 70, 190, 0},
                                        {250, 232, 196, 0},
                                        {178, 104, 76, 0},
                                        {146, 82, 62, 0},
                                        {206, 134, 98, 0},
                                        {204, 180, 146, 0},
                                        {176, 150, 118, 0},
                                        {226, 206, 174, 0},
                                        {104, 70, 50, 0},
                                        {80, 52, 38, 0},
                                        {214, 178, 134, 0},
                                        {180, 142, 100, 0},
                                        {70, 150, 80, 0},
                                        {255, 70, 52, PART_TAIL},
                                        {255, 246, 214, PART_HEAD},
                                        {48, 66, 88, 0},
                                        {255, 214, 140, PART_HEAD},
                                        {70, 108, 144, 0},
                                        {118, 118, 118, PART_PAINT},
                                        {206, 244, 252, 0},
                                        {146, 184, 250, 0},
                                        {252, 244, 74, 0},
                                        {132, 34, 18, 0},
                                        {214, 28, 128, 0},
                                        {144, 144, 216, 0},
                                        {108, 106, 184, 0},
                                        {216, 216, 250, 0},
                                        {104, 180, 244, 0},
                                        {252, 214, 236, 0},
                                        {250, 184, 240, 0},
                                        {240, 150, 236, 0},
                                        {222, 120, 226, 0},
                                        {222, 184, 112, 0},
                                        {40, 150, 240, 0},
                                        {28, 122, 226, 0},
                                        {140, 214, 252, 0},
                                        {226, 40, 170, 0},
                                        {244, 110, 204, 0},
                                        {252, 190, 232, 0},
                                        {190, 250, 200, 0},
                                        {90, 226, 110, 0},
                                        {20, 206, 50, 0},
                                        {172, 130, 90, 0}};

/* ---- the grid ---- */
uint8_t vx_grid[VX_L][VX_H][VX_W];
static uint8_t spare[VX_L][VX_H][VX_W];
int vx_sleek, vx_w, vx_h, vx_l;
void vx_new(int w, int h, int l) {
  int x, y, z;
  vx_w = w;
  vx_h = h;
  vx_l = l;
  vx_sleek = 0;
  for (z = 0; z < l; ++z)
    for (y = 0; y < h; ++y)
      for (x = 0; x < w; ++x) vx_grid[z][y][x] = 0U;
}
void vx_put(int x, int y, int z, int c) {
  if (x >= 0 && y >= 0 && z >= 0 && x < vx_w && y < vx_h && z < vx_l) vx_grid[z][y][x] = (uint8_t)c;
}
int vx_at(int x, int y, int z) { return x >= 0 && y >= 0 && z >= 0 && x < vx_w && y < vx_h && z < vx_l ? vx_grid[z][y][x] : 0; }
void vx_box(int x0, int y0, int z0, int x1, int y1, int z1, int c) {
  int x, y, z;
  for (z = z0; z <= z1; ++z)
    for (y = y0; y <= y1; ++y)
      for (x = x0; x <= x1; ++x) vx_put(x, y, z, c);
}
void vx_limb(float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1, int c) { /* round, from joint to joint */
  const float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0, len = dx * dx + dy * dy + dz * dz + 0.001f;
  const float most = vx_max(r0, r1);
  int x, y, z;
  for (z = vx_floor(vx_max(vx_min(z0, z1) - most, 0.0f)); z < vx_l && (float)z < vx_max(z0, z1) + most; ++z)
    for (y = vx_floor(vx_max(vx_min(y0, y1) - most, 0.0f)); y < vx_h && (float)y < vx_max(y0, y1) + most; ++y)
      for (x = vx_floor(vx_max(vx_min(x0, x1) - most, 0.0f)); x < vx_w && (float)x < vx_max(x0, x1) + most; ++x) {
        const float a = (float)x + 0.5f - x0, b = (float)y + 0.5f - y0, e = (float)z + 0.5f - z0,
                    t = vx_clamp((a * dx + b * dy + e * dz) / len, 0.0f, 1.0f), p = a - dx * t, q = b - dy * t, s = e - dz * t,
                    r = vx_mix(r0, r1, t);
        if (p * p + q * q + s * s <= r * r) vx_put(x, y, z, c);
      }
}
static uint32_t glyph(char c) { /* 3x5, rows top to bottom, bit 14 = top left */
  static const uint16_t dig[10] = {075557, 026227, 071747, 071717, 055711, 074717, 074757, 071122, 075757, 075717};
  static const uint16_t let[26] = {075755, 065656, 074447, 065556, 074647, 074644, 074557, 055755, 072227, 011157, 055655, 044447, 057755,
                                   065555, 075557, 075744, 075571, 065655, 074717, 072222, 055557, 055552, 055775, 055255, 055222, 071247};
  return c >= '0' && c <= '9' ? dig[c - '0'] : c >= 'A' && c <= 'Z' ? let[c - 'A'] : c == '!' ? 022202U : 0U;
}
void vx_text(int x, int y, int z, const char *s, int scale, int c) {
  for (; *s != 0; ++s, x += 4 * scale) {
    const uint32_t g = glyph(*s);
    int r, k;
    for (r = 0; r < 5; ++r)
      for (k = 0; k < 3; ++k)
        if ((g >> (unsigned)(14 - r * 3 - k)) & 1U)
          vx_box(x + k * scale, y - r * scale - scale + 1, z, x + k * scale + scale - 1, y - r * scale, z, c);
  }
}
static int broad(const uint8_t *g, int x, int y) { return x >= 0 && y >= 0 && x < 8 && y < 9 && ((g[y] >> (unsigned)(7 - x)) & 1U); }
void vx_sign(int x, int y, int z, const char *s, int c) { /* broad letters, their steps halved */
  static const char NAME[] = "START CHEKGOL";
  static const uint8_t G[13][9] = {{0x7E, 0xFF, 0xC3, 0xC0, 0xFE, 0x7F, 0x03, 0xFF, 0x7E},
                                   {0xFF, 0xFF, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x3C},
                                   {0x18, 0x3C, 0x3C, 0x66, 0x66, 0x7E, 0xFF, 0xC3, 0xC3},
                                   {0xFE, 0xFF, 0xC3, 0xC3, 0xFF, 0xFE, 0xCC, 0xC6, 0xC3},
                                   {0},
                                   {0},
                                   {0x3E, 0x7F, 0xC3, 0xC0, 0xC0, 0xC0, 0xC3, 0x7F, 0x3E},
                                   {0xC3, 0xC3, 0xC3, 0xFF, 0xFF, 0xC3, 0xC3, 0xC3, 0xC3},
                                   {0xFF, 0xFF, 0xC0, 0xFC, 0xFC, 0xC0, 0xC0, 0xFF, 0xFF},
                                   {0xC3, 0xC6, 0xCC, 0xF8, 0xF8, 0xCC, 0xC6, 0xC3, 0xC3},
                                   {0x3E, 0x7F, 0xC3, 0xC0, 0xCF, 0xCF, 0xC3, 0x7F, 0x3E},
                                   {0x3C, 0x7E, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0x7E, 0x3C},
                                   {0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xFF, 0xFF}};
  for (; *s != 0; ++s, x += 18) {
    int i, r, k;
    const uint8_t *g;
    for (i = 0; NAME[i] != 0 && NAME[i] != *s; ++i) {
    }
    if (NAME[i] == 0) continue;
    g = G[i];
    for (r = 0; r < 9; ++r)
      for (k = 0; k < 8; ++k) {
        const int p = broad(g, k, r), a = broad(g, k, r - 1), b = broad(g, k + 1, r), l = broad(g, k - 1, r), d = broad(g, k, r + 1);
        const int q[4] = {l == a && l != d && a != b ? a : p, a == b && a != l && b != d ? b : p, d == l && d != b && l != a ? l : p,
                          b == d && b != a && d != l ? d : p};
        for (i = 0; i < 4; ++i)
          if (q[i]) vx_put(x + 2 * k + (i & 1), y - 2 * r - (i >> 1), z, c);
      }
  }
}
static int below(int x, int y, int z) { return y < 0 ? 1 : vx_at(x, y, z) != 0; } /* the ground counts as solid */
void vx_refine(void) {
  int x, y, z;
  if (vx_w * 2 > VX_W || vx_h * 2 > VX_H || vx_l * 2 > VX_L) return;
  for (z = 0; z < 2 * vx_l; ++z)
    for (y = 0; y < 2 * vx_h; ++y)
      for (x = 0; x < 2 * vx_w; ++x) {
        const int X = x >> 1, Y = y >> 1, Z = z >> 1, dx = (x & 1) ? 1 : -1, dy = (y & 1) ? 1 : -1, dz = (z & 1) ? 1 : -1;
        int c = vx_grid[Z][Y][X];
        if (c != 0) { /* an outer edge loses its outermost cell, where the thing is thick enough to keep the rest */
          const int ex = !vx_at(X + dx, Y, Z) && vx_at(X - dx, Y, Z), ey = !below(X, Y + dy, Z) && below(X, Y - dy, Z),
                    ez = !vx_at(X, Y, Z + dz) && vx_at(X, Y, Z - dz);
          if (ex + ey + ez >= 2) c = 0;
        }
        spare[z][y][x] = (uint8_t)c;
      }
  vx_w *= 2;
  vx_h *= 2;
  vx_l *= 2;
  for (z = 0; z < vx_l; ++z)
    for (y = 0; y < vx_h; ++y)
      for (x = 0; x < vx_w; ++x) vx_grid[z][y][x] = spare[z][y][x];
}
static void coarser(void) { /* each block of eight keeps its most frequent colour if at least a quarter of it is full */
  int x, y, z, i, j, k;
  const int w = (vx_w + 1) / 2, h = (vx_h + 1) / 2, l = (vx_l + 1) / 2;
  for (z = 0; z < l; ++z)
    for (y = 0; y < h; ++y)
      for (x = 0; x < w; ++x) {
        int count[8], color[8], n = 0, all = 0, best = 0;
        for (i = 0; i < 2; ++i)
          for (j = 0; j < 2; ++j)
            for (k = 0; k < 2; ++k) {
              const int c = vx_at(2 * x + k, 2 * y + j, 2 * z + i);
              int q;
              if (c == 0) continue;
              ++all;
              for (q = 0; q < n && color[q] != c; ++q) {
              }
              if (q == n) {
                color[n] = c;
                count[n++] = 0;
              }
              ++count[q];
            }
        for (i = 1; i < n; ++i)
          if (count[i] > count[best]) best = i;
        spare[z][y][x] = (uint8_t)(all >= 2 ? color[best] : 0);
      }
  vx_w = w;
  vx_h = h;
  vx_l = l;
  for (z = 0; z < l; ++z)
    for (y = 0; y < h; ++y)
      for (x = 0; x < w; ++x) vx_grid[z][y][x] = spare[z][y][x];
}

/* ---- meshes ---- */
#define VERTICES 262144U
#define INDICES 393216U
SegaModCanvasVertex vx_vertex[VERTICES];
uint32_t vx_index[INDICES], vx_vertices, vx_indices;
void vx_begin(void) { vx_vertices = vx_indices = 0U; }
static uint8_t byte(float v) { return (uint8_t)(vx_clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); }
static void corners(const float p[4][3], const float n[3], const float uv[4][2], const float rgb[3], const float shade[4]) {
  static const uint32_t even[6] = {0U, 1U, 2U, 0U, 2U, 3U}, odd[6] = {1U, 2U, 3U, 1U, 3U, 0U};
  const uint32_t *order =
      shade[0] + shade[2] >= shade[1] + shade[3] ? even : odd; /* the diagonal between the brighter corners keeps the shade smooth */
  uint32_t i, k;
  if (vx_vertices + 4U > VERTICES || vx_indices + 6U > INDICES) return;
  for (i = 0U; i < 6U; ++i) vx_index[vx_indices++] = vx_vertices + order[i];
  for (i = 0U; i < 4U; ++i) {
    SegaModCanvasVertex *v = &vx_vertex[vx_vertices++];
    for (k = 0U; k < 3U; ++k) {
      v->position[k] = p[i][k];
      v->normal[k] = n[k];
      v->color[k] = byte(rgb[k] * shade[i]);
    }
    v->uv[0] = uv[i][0];
    v->uv[1] = uv[i][1];
    v->color[3] = 255U;
  }
}
void vx_face(const float p[4][3], const float n[3], const float rgb[3], const float shade[4]) {
  static const float uv[4][2] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
  corners(p, n, uv, rgb, shade);
}
void vx_block(float x0, float y0, float z0, float x1, float y1, float z1, const float rgb[3],
              unsigned sides) { /* z0 < z1; the foot is darker */
  static const float up[3] = {0, 1, 0}, near_[3] = {0, 0, 1}, far_[3] = {0, 0, -1}, left[3] = {-1, 0, 0}, right[3] = {1, 0, 0},
                     flat[4] = {1, 1, 1, 1}, foot[4] = {0.62f, 0.62f, 0.92f, 0.92f};
  if (sides & 2U) {
    const float p[4][3] = {{x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}};
    vx_face(p, up, rgb, flat);
  }
  if (sides & 1U) {
    const float p[4][3] = {{x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}};
    vx_face(p, near_, rgb, foot);
  }
  if (sides & 16U) {
    const float p[4][3] = {{x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}};
    vx_face(p, far_, rgb, foot);
  }
  if (sides & 4U) {
    const float p[4][3] = {{x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}};
    vx_face(p, left, rgb, foot);
  }
  if (sides & 8U) {
    const float p[4][3] = {{x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}};
    vx_face(p, right, rgb, foot);
  }
}
int vx_give(const SegaModCanvasApi *c, uint32_t id) {
  return vx_indices != 0U && c->mesh(id, 1U, vx_vertex, vx_vertices, vx_index, vx_indices, 0U) == SEGA_MOD_OK;
}

/* Which way the body faces about a block, from what is full around it, and how open it lies there: 3 x 5 bits, then 3. */
static struct {
  int by;
  int8_t x, y, z;
} ball[300];
static int balls, reach;
static void make_ball(void) {
  int i, j, k;
  reach = vx_w > 60 ? 4 : 2;
  balls = 0;
  for (i = -reach; i <= reach; ++i)
    for (j = -reach; j <= reach; ++j)
      for (k = -reach; k <= reach; ++k) {
        if (i * i + j * j + k * k > reach * reach + 1 || balls >= 300) continue;
        ball[balls].by = (i * VX_H + j) * VX_W + k;
        ball[balls].x = (int8_t)k;
        ball[balls].y = (int8_t)j;
        ball[balls++].z = (int8_t)i;
      }
}
static uint32_t round_about(int x, int y, int z, int axis, int sign) {
  float n[3], len, open;
  int k, full = 0, sum[3] = {0, 0, 0};
  uint32_t code = 0U;
  x += axis == 0 ? sign : 0; /* the block before the face */
  y += axis == 1 ? sign : 0;
  z += axis == 2 ? sign : 0;
  if (x >= reach && y >= reach && z >= reach && x < VX_W - reach && y < VX_H - reach && z < VX_L - reach && x < vx_w - reach &&
      y < vx_h - reach && z < vx_l - reach) {
    const uint8_t *g = &vx_grid[0][0][0] + ((z * VX_H + y) * VX_W + x);
    for (k = 0; k < balls; ++k)
      if (g[ball[k].by]) {
        ++full;
        sum[0] += ball[k].x;
        sum[1] += ball[k].y;
        sum[2] += ball[k].z;
      }
  } else
    for (k = 0; k < balls; ++k)
      if (vx_at(x + ball[k].x, y + ball[k].y, z + ball[k].z)) {
        ++full;
        sum[0] += ball[k].x;
        sum[1] += ball[k].y;
        sum[2] += ball[k].z;
      }
  for (k = 0; k < 3; ++k) n[k] = -(float)sum[k];
  n[axis] += (float)(sign * balls) * 0.10f; /* never away from the face itself */
  len = vx_sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
  if (len <= 0.0f) len = 1.0f;
  for (k = 0; k < 3; ++k) code |= (uint32_t)(vx_floor(n[k] / len * 15.0f + 0.5f) + 15) << (unsigned)(5 * k);
  open = 7.0f * (1.0f - vx_clamp(((float)full / (float)balls - 0.44f) * 2.2f, 0.0f, 1.0f)); /* a flat place: a little under a half */
  return code | (uint32_t)(int)(open + 0.5f) << 15U;
}

/* One part of the grid. Faces of one colour and one shade are joined; the corners between blocks are darker (ambient occlusion). */
static void part_mesh(int part, float unit) {
  static uint64_t mask[VX_L][VX_L];
  static const float SHADE[4] = {0.50f, 0.70f, 0.86f, 1.0f};
  const int size[3] = {vx_w, vx_h, vx_l};
  int axis, sign, s, u, v;
  for (axis = 0; axis < 3; ++axis)
    for (sign = -1; sign <= 1; sign += 2) {
      const int a = (axis + 1) % 3, b = (axis + 2) % 3;
      if (axis == 1 && sign < 0 && part != PART_PLAIN && part != PART_PAINT) continue;
      for (s = 0; s < size[axis]; ++s) {
        int any = 0;
        for (v = 0; v < size[b]; ++v)
          for (u = 0; u < size[a]; ++u) {
            int at[3], c, k;
            unsigned code;
            mask[v][u] = 0U;
            at[axis] = s;
            at[a] = u;
            at[b] = v;
            c = vx_at(at[0], at[1], at[2]);
            if (c == 0 || PAL[c][3] != part) continue;
            at[axis] = s + sign;
            k = vx_at(at[0], at[1], at[2]);
            if (at[1] < 0 || (k != 0 && (PAL[k][3] != PART_GLASS || part == PART_GLASS))) continue;
            code = (unsigned)c << 8U;
            for (k = 0; k < 4; ++k) { /* the corners: (-,-) (+,-) (+,+) (-,+) */
              const int du = k == 1 || k == 2 ? 1 : -1, dv = k >= 2 ? 1 : -1;
              int p[3], s1, s2, s3;
              p[axis] = s + sign;
              p[a] = u + du;
              p[b] = v;
              s1 = below(p[0], p[1], p[2]);
              p[a] = u;
              p[b] = v + dv;
              s2 = below(p[0], p[1], p[2]);
              p[a] = u + du;
              s3 = below(p[0], p[1], p[2]);
              code |= (unsigned)(s1 && s2 ? 0 : 3 - s1 - s2 - s3) << (unsigned)(2 * k);
            }
            if (vx_sleek && part < PART_TAIL)
              mask[v][u] = (uint64_t)((unsigned)c << 8U | 255U) | (uint64_t)round_about(at[0], at[1], at[2], axis, sign) << 16U;
            else mask[v][u] = code;
            any = 1;
          }
        if (!any) continue;
        for (v = 0; v < size[b]; ++v)
          for (u = 0; u < size[a]; ++u) {
            const uint64_t m = mask[v][u];
            int w = 1, h = 1, i, j, k;
            float p[4][3], uv[4][2], n[3] = {0, 0, 0}, rgb[3], shade[4];
            const unsigned ao = (unsigned)(m & 255U);
            if (m == 0U) continue;
            if (ao == 255U || ao == 170U || ao == 85U || ao == 0U) { /* one shade at all corners: join */
              while (u + w < size[a] && mask[v][u + w] == m) ++w;
              for (;;) {
                int same = v + h < size[b];
                for (i = 0; same && i < w; ++i) same = mask[v + h][u + i] == m;
                if (!same) break;
                ++h;
              }
            }
            for (j = 0; j < h; ++j)
              for (i = 0; i < w; ++i) mask[v + j][u + i] = 0U;
            for (k = 0; k < 4; ++k) {
              const int q = sign > 0 ? k : 3 - k, uu = q == 1 || q == 2 ? u + w : u, vv = q >= 2 ? v + h : v;
              float g[3];
              g[axis] = (float)(s + (sign > 0 ? 1 : 0));
              g[a] = (float)uu;
              g[b] = (float)vv;
              p[k][0] = (g[0] - (float)vx_w * 0.5f) * unit;
              p[k][1] = g[1] * unit;
              p[k][2] = -g[2] * unit;
              uv[k][0] = (float)uu * 0.25f;
              uv[k][1] = (float)vv * 0.25f;
              shade[k] = part >= PART_TAIL ? 1.0f : SHADE[(ao >> (unsigned)(2 * q)) & 3U];
            }
            {
              int t;
              for (t = 0; t < 2; ++t) {
                int e;
                const int o = 3 - t;
                for (e = 0; e < 3; ++e) {
                  const float x = p[t][e];
                  p[t][e] = p[o][e];
                  p[o][e] = x;
                }
                for (e = 0; e < 2; ++e) {
                  const float x = uv[t][e];
                  uv[t][e] = uv[o][e];
                  uv[o][e] = x;
                }
                {
                  const float x = shade[t];
                  shade[t] = shade[o];
                  shade[o] = x;
                }
              }
            } /* z is turned over, so is the winding */
            n[axis] = axis == 2 ? (float)-sign : (float)sign;
            for (k = 0; k < 3; ++k) rgb[k] = (float)PAL[m >> 8U & 255U][k] / 255.0f;
            if (m >> 16U) { /* sleek: its own direction and shade */
              float len = 0.0f;
              for (k = 0; k < 3; ++k) {
                n[k] = (float)(int)(m >> (unsigned)(16 + 5 * k) & 31U) - 15.0f;
                len += n[k] * n[k];
              }
              n[2] = -n[2];
              len = len > 0.0f ? 1.0f / vx_sqrt(len) : 0.0f;
              for (k = 0; k < 3; ++k) n[k] *= len;
              for (k = 0; k < 4; ++k) shade[k] = 1.0f - 0.085f * (float)(7U - (m >> 31U & 7U));
            }
            corners((const float(*)[3])p, n, (const float(*)[2])uv, rgb, shade);
          }
      }
    }
}
uint32_t vx_emit(const SegaModCanvasApi *c, uint32_t first_id, float unit, int levels, int apart) {
  uint32_t made = 0U;
  int level, part;
  for (level = 0; level < levels; ++level) {
    if (level > 0) {
      coarser();
      unit *= 2.0f;
    }
    if (vx_sleek) make_ball();
    for (part = 0; part < apart; ++part) {
      const uint32_t k = (uint32_t)(level * PARTS + part);
      vx_begin();
      part_mesh(part, unit);
      if (vx_give(c, first_id + (uint32_t)(level * apart + part))) made |= 1U << k;
    }
  }
  return made;
}
