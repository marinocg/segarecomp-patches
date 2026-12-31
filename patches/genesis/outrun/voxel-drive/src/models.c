#include "src/models.h"
#include "src/cars.h"

static uint32_t parts[M_COUNT];
static int next_model;
_Static_assert(MODEL_ID + M_ONE * LODS * PARTS + (M_SOLO - M_ONE) * LODS + 2 * LIDS + FRONT_MODELS <= WORLD_ID,
               "the models' meshes run into those of the world");
uint32_t model_id(int m, int level, int part) { /* from M_ONE on: one part */
  if (m >= M_SOLO) return MODEL_ID + (uint32_t)(M_ONE * LODS * PARTS + (M_SOLO - M_ONE) * LODS + (m - M_SOLO));
  return MODEL_ID + (uint32_t)(m < M_ONE ? (m * LODS + level) * PARTS + part : M_ONE * LODS * PARTS + (m - M_ONE) * LODS + level);
}
int model_has(int m, int level, int part) { return (int)(parts[m] >> (unsigned)(level * PARTS + part) & 1U); }
int models_total(void) { return M_COUNT; }
void models_forget(void) { next_model = 0; }

static void disc(int x0, int x1, int cy, int cz, int r, int c) {
  int x, y, z;
  for (z = -r; z <= r; ++z)
    for (y = -r; y <= r; ++y)
      if (z * z + y * y <= r * r + r / 2)
        for (x = x0; x <= x1; ++x) vx_put(x, cy + y, cz + z, c);
}

/* ---- the lorry; the other vehicles are in cars.c ---- */
static int stroke(int letter, int x, int r) { /* seen from behind: N, I, R, I, B the wrong way round, 15 rows each */
  if (letter == 0) return x < 3 || x > 5 || (x - 8 + r * 8 / 14 <= 1 && x - 8 + r * 8 / 14 >= -1);
  if (letter == 1 || letter == 3) return 1;
  if (x > 4) return 1;
  if (r < 3 || (r > 5 && r < 9)) return x > (r == 0 ? 1 : 0) - (r > 6) || r == 1;
  if (r < 6 || letter == 4) return r < 12 ? x < 3 : x > (r == 14 ? 1 : -1);
  return x >= (14 - r) / 3 && x < (14 - r) / 3 + 3;
}
static void haulier(void) { /* the haulier's name, as on the original's lorries */
  static const int WIDE[5] = {9, 3, 8, 3, 8};
  int pass, k, r, x;
  for (pass = 0; pass < 2; ++pass) { /* its shadow first */
    int at = 8;
    for (k = 0; k < 5; ++k) {
      for (r = 0; r < 15; ++r)
        for (x = 0; x < WIDE[k]; ++x)
          if (stroke(k, x, r)) vx_put(at + x - (pass == 0), 49 - r, 0, pass ? K_CYAN : K_DRED);
      at += WIDE[k] + 1;
    }
  }
}
static void truck(void) {
  int z, side, k, y;
  vx_new(50, 66, 108);
  for (y = 11; y <= 60; ++y) /* a grey container, darker towards the road */
    vx_box(2, y, 0, 47, y, 78, y > 46 ? K_SILVER : y > 24 ? K_GREY : K_DGREY);
  for (z = 0; z <= 78; z += 6) {
    vx_box(1, 11, z, 1, 60, z + 1, K_DGREY);
    vx_box(48, 11, z, 48, 60, z + 1, K_DGREY);
  }
  vx_box(1, 60, 0, 48, 61, 78, K_SILVER);
  vx_box(1, 10, 0, 48, 11, 78, K_BLACK);
  for (k = 0; k < 5; ++k) vx_box(k * 23 / 2 + (k < 3), 13, 0, k * 23 / 2 + 1 + (k < 3), 59, 0, k == 2 ? K_BLACK : K_DGREY);
  vx_box(3, 62, 1, 7, 63, 3, K_TAIL);
  vx_box(42, 62, 1, 46, 63, 3, K_TAIL);
  haulier();
  vx_box(2, 11, 0, 47, 14, 0, K_CYAN); /* the bar at the back */
  vx_box(4, 8, 0, 45, 10, 104, K_BLACK);
  vx_box(3, 11, 82, 46, 42, 104, K_PAINT);
  vx_box(5, 28, 96, 44, 40, 105, K_WINDOW);
  vx_box(2, 28, 88, 47, 39, 96, K_WINDOW);
  vx_box(3, 42, 82, 46, 50, 96, K_PAINT);
  for (side = 0; side < 2; ++side) {
    const int a = side ? 40 : 2;
    vx_box(side ? 40 : 3, 7, 0, side ? 46 : 9, 9, 0, K_TAIL);
    vx_box(side ? 38 : 5, 14, 105, side ? 44 : 11, 17, 105, K_HEAD);
    for (k = 0; k < 3; ++k) {
      const int cz = k == 0 ? 12 : k == 1 ? 27 : 90;
      disc(a, a + 7, 7, cz, 8, 0);
      disc(a, a + 7, 7, cz, 7, K_BLACK);
      disc(side ? a + 7 : a, side ? a + 7 : a, 7, cz, 3, K_SILVER);
    }
  }
}

/* ---- plants and stones ---- */
static void palm(int lean, unsigned seed) {
  int y, a, cx = 23, k;
  const int cz = 23, tall = 37 + (int)(seed % 5U);
  vx_new(46, 54, 46);
  for (y = 0; y < tall; ++y) {
    cx = 23 - lean / 2 + (y * y * lean) / (tall * tall);
    k = (y % 4 == 0) ? K_TRUNK2 : K_TRUNK;
    vx_box(cx - 1, y, cz - 1, cx + (y < 12 ? 1 : 0), y, cz + (y < 12 ? 1 : 0), k);
    if (y < 2) vx_box(cx - 2, y, cz - 2, cx + 1, y, cz + 1, K_TRUNK2);
  }
  vx_box(cx - 2, tall - 2, cz - 2, cx - 1, tall - 1, cz - 1, K_COCO);
  vx_box(cx + 1, tall - 2, cz - 2, cx + 2, tall - 1, cz - 1, K_COCO);
  vx_box(cx, tall - 3, cz + 1, cx + 1, tall - 2, cz + 2, K_COCO);
  for (a = 0; a < 13; ++a) {
    const float an = (float)a * 0.4833f + (float)(seed % 7U) * 0.3f,
                up = (a % 3 == 0)   ? 9.0f
                     : (a % 3 == 1) ? 5.0f
                                    : 2.0f,
                len = 16.0f + (float)((seed + (unsigned)a * 5U) % 5U);
    float t;
    for (t = 0.0f; t <= 1.0f; t += 0.02f) {
      const float r = t * len, yy = (float)tall + up * 4.0f * t * (1.0f - t) * 0.8f - t * t * t * 13.0f,
                  px = (float)cx + 0.5f + vx_cos(an) * r, pz = (float)cz + 0.5f + vx_sin(an) * r;
      const int wd = t < 0.12f ? 0 : t < 0.75f ? 2 : 1;
      int s;
      for (s = -wd; s <= wd; ++s) {
        const int q = s < 0 ? -s : s;
        if (q == 2 && ((int)(t * 40.0f) & 1)) continue;
        vx_put(vx_floor(px - vx_sin(an) * (float)s), vx_floor(yy) - q, vx_floor(pz + vx_cos(an) * (float)s),
               s == 0 ? K_LEAF3 : (((int)(t * 24.0f) & 1) ? K_LEAF : K_LEAF2));
      }
    }
  }
}
static void bush(int flower) {
  int x, y, z;
  vx_new(24, 15, 18);
  for (z = 0; z < 18; ++z)
    for (y = 0; y < 15; ++y)
      for (x = 0; x < 24; ++x) {
        const float a = ((float)x - 11.5f) / 11.8f, b = ((float)y - 2.0f) / 11.5f, c = ((float)z - 8.5f) / 9.0f, r = a * a + b * b + c * c,
                    n = vx_noise((float)x * 0.35f + (float)y * 0.3f, (float)z * 0.35f + (float)y * 0.2f);
        const uint32_t h = vx_hash(x + 31 * y, z + 7);
        if (r < 0.52f + 0.6f * n)
          vx_put(x, y, z,
                 flower && h % 5U == 0U && y > 3 ? (h >> 12U) % 3U == 0U   ? K_WHITE
                                                   : (h >> 12U) % 3U == 1U ? K_PINK
                                                                           : K_YELLOW
                 : n > 0.62f                     ? K_LEAF3
                 : n > 0.4f                      ? K_LEAF
                                                 : K_LEAF2);
      }
}
static void twig(float x, float y, float z, float dx, float dy, float dz, int n, int c) {
  int i;
  for (i = 0; i < n; ++i) {
    vx_put(vx_floor(x), vx_floor(y), vx_floor(z), c);
    x += dx;
    y += dy;
    z += dz;
  }
}
static void dead(int seed) { /* a bare conifer */
  int y, k;
  vx_new(44, 104, 44);
  for (y = 0; y < 100; ++y) {
    const int r = y < 30 ? 2 : y < 70 ? 1 : 0;
    vx_box(22 - r, y, 22 - r, 21 + (r ? r : 1), y, 21 + (r ? r : 1), (y / 3) % 3 ? K_BARK : K_BARK2);
  }
  for (k = 0; k < 64; ++k) {
    const float an = (float)k * 2.399f + (float)seed, y0 = 14.0f + (float)k * 1.32f,
                reach = (1.0f - (y0 - 14.0f) / 92.0f) * (13.0f + 8.0f * vx_rnd(k, seed));
    const float c = vx_cos(an), s = vx_sin(an);
    const int n = (int)reach;
    twig(22.0f + c, y0, 22.0f + s, c, 0.42f, s, n, K_BARK2);
    twig(22.0f + c * reach * 0.5f, y0 + reach * 0.21f, 22.0f + s * reach * 0.5f, c * 0.5f - s * 0.6f, 0.8f, s * 0.5f + c * 0.6f, n / 3,
         K_BARK);
    twig(22.0f + c * reach * 0.7f, y0 + reach * 0.3f, 22.0f + s * reach * 0.7f, c * 0.5f + s * 0.6f, 0.7f, s * 0.5f - c * 0.6f, n / 3,
         K_BARK2);
  }
}
static void pine(void) {
  int y, x, z;
  vx_new(40, 64, 40);
  vx_box(18, 0, 18, 21, 14, 21, K_BARK);
  for (y = 8; y < 62; ++y) {
    const float r = (1.0f - (float)(y - 8) / 54.0f) * 18.0f * (0.72f + 0.28f * (float)((62 - y) % 9) / 8.0f) + 0.8f;
    for (z = 0; z < 40; ++z)
      for (x = 0; x < 40; ++x) {
        const float a = (float)x - 19.5f, b = (float)z - 19.5f;
        const uint32_t h = vx_hash(x + 57 * y, z);
        if (a * a + b * b < r * r * (0.8f + 0.3f * (float)(h & 255U) / 255.0f)) vx_put(x, y, z, h % 5U == 0U ? K_LEAF : K_LEAF2);
      }
  }
}
static void oak(int blossom) { /* a broad crown of a few round masses on a short trunk */
  static const float C[6][4] = {{24, 38, 24, 14}, {13, 32, 20, 10}, {35, 33, 27, 11}, {22, 33, 36, 11}, {27, 34, 12, 10}, {24, 47, 25, 9}};
  int x, y, z, k;
  vx_new(48, 58, 48);
  for (y = 0; y < 30; ++y) {
    const int r = y < 4 ? 4 : blossom ? 2 : 3;
    vx_box(24 - r, y, 24 - r, 23 + r, y, 23 + r, (y / 3) % 3 ? K_BARK : K_BARK2);
  }
  for (k = 0; k < 5; ++k) twig(24.0f, 16.0f, 24.0f, (C[k + 1][0] - 24.0f) * 0.07f, 1.0f, (C[k + 1][2] - 24.0f) * 0.07f, 17, K_BARK2);
  for (z = 0; z < 48; ++z)
    for (y = 18; y < 58; ++y)
      for (x = 0; x < 48; ++x) {
        const uint32_t h = vx_hash(x + 61 * y, z + 5);
        const float n = vx_noise((float)x * 0.3f + (float)y * 0.21f, (float)z * 0.3f + (float)y * 0.17f);
        float in = -1.0f;
        for (k = 0; k < 6; ++k) {
          const float a = (float)x - C[k][0], b = ((float)y - C[k][1]) * 1.25f, c = (float)z - C[k][2],
                      v = 1.0f - (a * a + b * b + c * c) / (C[k][3] * C[k][3]);
          if (v > in) in = v;
        }
        if (in + 0.5f * (n - 0.5f) < (blossom ? 0.16f : 0.0f)) continue;
        if (blossom && h % 7U < 3U) continue;
        vx_put(x, y, z, blossom && (h >> 8U) % 4U == 0U ? K_PINK : n > 0.62f ? K_LEAF3 : n > 0.38f ? K_LEAF : K_LEAF2);
      }
}
static void bare(void) { /* a small dry tree, forked low */
  int k;
  vx_new(40, 60, 40);
  vx_box(18, 0, 18, 21, 16, 21, K_BARK);
  for (k = 0; k < 7; ++k) {
    const float an = (float)k * 2.399f, c = vx_cos(an), s = vx_sin(an), lean = 0.35f + 0.25f * vx_rnd(k, 3);
    const int n = 22 + (int)(12.0f * vx_rnd(k, 4));
    twig(20.0f, 13.0f, 20.0f, c * lean, 1.0f, s * lean, n, K_BARK2);
    twig(21.0f, 13.0f, 20.0f, c * lean, 1.0f, s * lean, n / 2, K_BARK);
    twig(20.0f + c * lean * 12.0f, 25.0f, 20.0f + s * lean * 12.0f, c * 0.6f - s * 0.4f, 0.7f, s * 0.6f + c * 0.4f, 13, K_BARK);
    twig(20.0f + c * lean * 18.0f, 31.0f, 20.0f + s * lean * 18.0f, c * 0.4f + s * 0.6f, 0.8f, s * 0.4f - c * 0.6f, 10, K_BARK2);
  }
}
static void scrub(void) { /* a thorn bush: twigs from one root, a few leaves */
  int k;
  vx_new(36, 20, 36);
  for (k = 0; k < 46; ++k) {
    const float an = (float)k * 2.399f, c = vx_cos(an), s = vx_sin(an), up = 0.25f + 0.9f * vx_rnd(k, 5);
    const int n = 9 + (int)(8.0f * vx_rnd(k, 6));
    twig(18.0f + c * 2.0f, 0.0f, 18.0f + s * 2.0f, c, up, s, n, k % 3 == 0 ? K_BARK2 : k % 3 == 1 ? K_BARK : K_LEAF2);
  }
}
static void dune(void) { /* sand blown to a crest */
  int x, y, z;
  vx_new(76, 14, 44);
  for (z = 0; z < 44; ++z)
    for (x = 0; x < 76; ++x) {
      const float a = ((float)x - 37.5f) / 38.0f, c = ((float)z - 21.5f) / 22.0f, e = 1.0f - a * a - c * c,
                  crest = 6.0f + 4.0f * vx_sin((float)x * 0.09f), side = (float)z < 22.0f + crest ? 1.0f : 0.55f;
      const int top = e <= 0.0f ? 0 : (int)(13.0f * e * side * (0.75f + 0.4f * vx_noise((float)x * 0.08f, (float)z * 0.1f)) + 0.4f);
      for (y = 0; y < top; ++y) vx_put(x, y, z, K_SAND);
    }
}
static void cliff(int w, int h, int l, int a, int b, int c) { /* a wall of rock, split into columns */
  int x, y, z;
  vx_new(w, h, l);
  for (z = 0; z < l; ++z)
    for (x = 0; x < w; ++x) {
      const float n = vx_noise((float)x * 0.22f, (float)z * 0.22f + 3.0f), m = vx_noise((float)x * 0.6f, (float)z * 0.6f + 9.0f);
      const int edge = x < z ? x : z, far = w - 1 - x < l - 1 - z ? w - 1 - x : l - 1 - z, in = edge < far ? edge : far,
                top = (int)((float)h * (0.72f + 0.30f * n)) - (in < 3 ? (3 - in) * h / 9 : 0);
      if ((float)in < 3.2f * m - 0.6f) continue;
      for (y = 0; y < top && y < h; ++y) {
        const float s = vx_noise((float)x * 0.45f + (float)z * 0.45f, (float)y * 0.13f);
        if (in < 2 && s < 0.30f) continue; /* clefts */
        vx_put(x, y, z, s > 0.60f ? a : s > 0.36f ? b : c);
      }
    }
}
static void vine(void) { /* a row of old vines */
  int k, i;
  vx_new(100, 18, 12);
  for (k = 0; k < 9; ++k) {
    const int x = 5 + k * 11;
    vx_box(x, 0, 5, x + 1, 7, 6, K_BARK);
    for (i = 0; i < 12; ++i) {
      const float an = (float)(i + k * 5) * 2.399f, c = vx_cos(an), s = vx_sin(an);
      twig((float)x + 0.5f, 6.0f, 5.5f, c, 0.6f + 0.5f * vx_rnd(i, k), s * 0.6f, 5 + (int)(3.0f * vx_rnd(k, i)),
           i % 3 == 0   ? K_BARK2
           : i % 3 == 1 ? K_LEAF
                        : K_LEAF3);
    }
  }
}
static void rock(int w, int h, int l, int seed, float sharp) {
  int x, y, z;
  vx_new(w, h, l);
  for (z = 0; z < l; ++z)
    for (x = 0; x < w; ++x) {
      const float a = ((float)x - (float)w * 0.5f) / (float)w * 2.0f, c = ((float)z - (float)l * 0.5f) / (float)l * 2.0f,
                  e = 1.0f - a * a - c * c, n = vx_noise((float)x * 0.16f + (float)seed, (float)z * 0.16f),
                  m = vx_noise((float)x * 0.4f, (float)z * 0.4f + (float)seed);
      const int top =
          e <= 0.0f ? 0 : (int)((float)h * vx_clamp((sharp > 1.0f ? e : vx_sqrt(e)) * (0.35f + 0.75f * n + 0.2f * m), 0.0f, 1.0f));
      for (y = 0; y < top; ++y) {
        const float s = vx_noise((float)(x + z) * 0.12f, (float)y * 0.3f + (float)seed);
        vx_put(x, y, z, s > 0.62f ? K_ROCK3 : s > 0.34f ? K_ROCK : K_ROCK2);
      }
    }
}
static void cactus(void) {
  int y;
  vx_new(20, 34, 5);
  for (y = 0; y < 30; ++y) {
    vx_box(8, y, 1, 11, y, 3, (y % 5) ? K_LEAF2 : K_LEAF);
    vx_box(9, y, 0, 10, y, 4, (y % 5) ? K_LEAF : K_LEAF3);
  }
  vx_box(3, 13, 1, 8, 15, 3, K_LEAF2);
  vx_box(2, 13, 1, 4, 23, 3, K_LEAF);
  vx_box(11, 9, 1, 16, 11, 3, K_LEAF2);
  vx_box(15, 9, 1, 17, 20, 3, K_LEAF);
  vx_box(9, 30, 1, 10, 31, 3, K_PINK);
}

/* ---- things people built ---- */
static void sign(int right) { /* 34 x 66: a bend, drawn as an arrow */
  int i, x, y;
  vx_new(36, 66, 5);
  vx_box(15, 0, 2, 18, 34, 3, K_SILVER);
  vx_box(0, 32, 1, 35, 65, 3, K_GREY);
  vx_box(0, 32, 0, 35, 65, 0, K_SILVER);
  vx_box(2, 34, 0, 33, 63, 0, K_WHITE);
  vx_box(1, 33, 0, 34, 33, 0, K_NAVY);
  vx_box(1, 64, 0, 34, 64, 0, K_NAVY);
  vx_box(1, 33, 0, 1, 64, 0, K_NAVY);
  vx_box(34, 33, 0, 34, 64, 0, K_NAVY);
  for (y = 37; y < 60; ++y)
    for (x = 6; x < 31; ++x) {
      const float a = (float)x - 20.0f, b = (float)y - 44.0f, r = a * a + b * b;
      const int on =
          (y <= 44 && x >= 9 && x <= 14) || (y > 43 && x <= 20 && r <= 121.0f && r >= 25.0f) || (x > 19 && x < 23 && y >= 49 && y <= 54);
      if (on) vx_put(right ? x : 35 - x, y, 0, K_DRED);
    }
  for (i = 0; i < 8; ++i) {
    x = 22 + i;
    vx_box(right ? x : 35 - x, 44 + i, 0, right ? x : 35 - x, 59 - i, 0, K_DRED);
  }
}
static void board(int art) { /* 78 x 58 with a frame of planks; the pictures are the author's own */
  int x, y, k;
  vx_new(80, 62, 5);
  for (k = 0; k < 3; ++k) vx_box(10 + k * 28, 0, 2, 13 + k * 28, 24, 4, K_WOOD2);
  vx_box(0, 18, 1, 79, 61, 3, K_WOOD2);
  vx_box(0, 18, 0, 79, 61, 0, K_WOOD);
  for (y = 22; y < 61; y += 6) vx_box(0, y, 0, 79, y, 0, K_WOOD2);
  if (art == 3) {
    vx_box(4, 22, 0, 75, 57, 0, 0);
    vx_box(4, 22, 1, 75, 57, 1, K_BLACK);
    return;
  } /* a frame for a screen */
  for (y = 21; y < 59; ++y)
    for (x = 3; x < 77; ++x) {
      int c = K_CREAM;
      if (art == 0) {
        const int dx = x - 54, dy = y - 38;
        c = y < 30                                           ? (vx_noise((float)x * 0.3f, (float)y * 0.8f) > 0.6f ? K_CYAN : K_BLUE)
            : dx * dx + dy * dy < 150 && (y > 38 || (y & 2)) ? K_YELLOW
            : y < 38                                         ? K_ORANGE
            : y < 47                                         ? K_PINK
                                                             : K_PURPLE;
      } else if (art == 1) {
        c = (x + y) / 6 % 2 ? K_WHITE : K_CREAM;
        if (y < 27) c = K_RED;
      } else {
        c = y > 50 ? K_NAVY : K_WHITE;
        if (y <= 50 && y > 24) {
          const int dx = x - 60, dy = y - 38, r = dx * dx + dy * dy;
          if (r < 90) c = r < 56 ? K_WHITE : K_RED;
        }
      }
      vx_put(x, y, 0, c);
    }
  if (art == 0) {
    vx_text(7, 57, 0, "VOXEL", 2, K_WHITE);
    vx_text(7, 43, 0, "COAST", 2, K_WHITE);
  } else if (art == 1) {
    vx_text(8, 53, 0, "TURBO", 2, K_DRED);
    vx_text(8, 36, 0, "COLA", 2, K_NAVY);
    vx_box(58, 30, 0, 68, 50, 0, K_RED);
    vx_box(60, 51, 0, 66, 53, 0, K_SILVER);
    vx_box(58, 38, 0, 68, 42, 0, K_WHITE);
  } else {
    vx_text(23, 57, 0, "THANK YOU", 1, K_WHITE);
    vx_text(9, 46, 0, "DRIVE", 2, K_NAVY);
    vx_text(9, 34, 0, "SAFELY", 2, K_NAVY);
    vx_text(56, 41, 0, "88", 1, K_BLACK);
  }
}
static void shack(void) {
  int x, y, z;
  vx_new(44, 40, 30);
  for (z = 3; z < 27; ++z)
    for (y = 0; y < 21; ++y)
      for (x = 3; x < 41; ++x)
        if (z == 3 || z == 26 || x == 3 || x == 40) vx_put(x, y, z, y % 4 == 3 ? K_WOOD2 : K_WOOD);
  vx_box(3, 0, 4, 40, 0, 25, K_WOOD2);
  vx_box(6, 0, 3, 13, 15, 3, K_DGREY);
  vx_box(7, 9, 3, 12, 14, 3, K_SCREEN);
  vx_box(18, 8, 3, 37, 15, 3, K_SCREEN);
  vx_box(17, 7, 1, 38, 7, 3, K_CREAM);
  for (x = 19; x < 37; x += 3) vx_box(x, 8, 2, x, 10, 2, (x / 3) % 2 ? K_RED : K_YELLOW);
  vx_box(27, 8, 2, 27, 15, 3, K_WOOD2);
  for (x = 17; x < 39; ++x) {
    vx_put(x, 18, 0, (x / 3) % 2 ? K_RED : K_WHITE);
    vx_put(x, 18, 1, (x / 3) % 2 ? K_RED : K_WHITE);
    vx_put(x, 19, 2, (x / 3) % 2 ? K_RED : K_WHITE);
  }
  for (z = 0; z < 30; ++z) {
    const int up = z < 15 ? z / 2 : (29 - z) / 2;
    for (x = 0; x < 44; ++x) vx_box(x, 21 + up, z, x, 22 + up, z, (x / 3 + z / 4) % 2 ? K_ROOF : K_ROOF2);
  }
  vx_box(3, 21, 4, 40, 21, 25, K_WOOD);
  vx_box(8, 26, 1, 33, 35, 2, K_CREAM);
  vx_text(13, 33, 0, "SURF", 1, K_BLUE);
  vx_box(41, 0, 5, 42, 18, 6, K_CYAN);
  vx_box(41, 0, 10, 42, 16, 11, K_PINK);
  vx_box(41, 0, 15, 42, 17, 16, K_YELLOW);
}
static void boat(void) {
  int y;
  vx_new(28, 46, 12);
  vx_box(4, 0, 2, 23, 1, 9, K_WHITE);
  vx_box(2, 2, 1, 25, 3, 10, K_WHITE);
  vx_box(1, 4, 0, 26, 4, 11, K_BLUE);
  vx_box(6, 5, 3, 11, 7, 8, K_CREAM);
  vx_box(13, 4, 5, 13, 45, 5, K_WOOD);
  for (y = 7; y < 44; ++y) {
    vx_box(14, y, 5, 14 + (44 - y) / 3, y, 5, (y / 6) % 2 ? K_RED : K_WHITE);
    if (y < 38) vx_box(12 - (38 - y) / 4, y, 5, 12, y, 5, K_WHITE);
  }
}
static const uint8_t SHIRT[8] = {K_RED, K_WHITE, K_BLUE, K_YELLOW, K_MAGENTA, K_CYAN, K_ORANGE, K_GREEN};
static void onlooker(int x, int y, int z, uint32_t h) { /* one of a crowd: 8 x 30 x 5 */
  const int shirt = SHIRT[h % 8U],
            legs = (h >> 3U) & 1U   ? K_NAVY
                   : (h >> 4U) & 1U ? K_BARK
                                    : K_GREEN,
            skin = (h >> 5U) % 4U ? K_SKIN : K_WOOD,
            hair_ = (h >> 7U) % 3U   ? K_HAIR
                    : (h >> 9U) & 1U ? K_BLOND
                                     : K_BLACK,
            up = (h >> 10U) % 8U, wave = (int)((h >> 13U) & 1U);
  vx_box(x + 1, y, z + 1, x + 3, y + 10, z + 3, legs);
  vx_box(x + 5, y, z + 1, x + 7, y + 10, z + 3, legs);
  vx_box(x + 1, y + 11, z + 1, x + 7, y + 13, z + 3, legs);
  vx_box(x + 1, y + 14, z + 1, x + 7, y + 21, z + 3, shirt);
  vx_box(x, y + 18, z + 1, x + 8, y + 21, z + 3, shirt);
  vx_box(x + 3, y + 22, z + 1, x + 5, y + 22, z + 3, skin);
  vx_box(x + 2, y + 23, z, x + 6, y + 28, z + 4, skin);
  vx_box(x + 2, y + 27, z, x + 6, y + 29, z + 4, hair_);
  vx_box(x + 2, y + 24, z + 3, x + 6, y + 28, z + 4, hair_);
  if ((h >> 14U) % 5U == 0U) { /* a cap */
    vx_box(x + 2, y + 28, z, x + 6, y + 30, z + 4, shirt);
    vx_box(x + 2, y + 28, z - 1, x + 6, y + 28, z - 1, shirt);
  }
  if (up < 3) {
    vx_box(x - 1, y + 20, z + 1, x, y + 29 + wave, z + 2, skin);
    if (up) vx_box(x + 8, y + 20, z + 1, x + 9, y + 30 - wave, z + 2, skin);
    else vx_box(x + 8, y + 11, z + 1, x + 9, y + 20, z + 2, skin);
  } else {
    vx_box(x - 1, y + 11, z + 1, x, y + 20, z + 2, skin);
    vx_box(x + 8, y + 11, z + 1, x + 9, y + 20, z + 2, skin);
  }
}
static void crowd(int i) { /* three rows, the ones behind a step higher */
  int k, r;
  vx_new(128, 56, 26);
  for (r = 2; r >= 0; --r)
    for (k = 0; k < 11; ++k)
      onlooker(3 + 11 * k + (int)(vx_hash(i * 9 + r, k) % 3U) - (r & 1), r * 11, 2 + r * 8 + (int)(vx_hash(k, i * 5 + r) % 3U),
               vx_hash(i * 31 + r * 7, k));
}
static void mound(void) { /* rows upon rows, highest in the middle */
  int k, r;
  vx_new(128, 136, 74);
  for (r = 7; r >= 0; --r)
    for (k = 0; k < 11; ++k) {
      const int out = vx_floor(vx_abs((float)k - 5.0f)), y = r * 14;
      if (r > 7 - out * out / 4) continue;
      if (y > 2) vx_box(2 + 11 * k, 0, 4 + r * 8, 14 + 11 * k, y - 1, 11 + r * 8, K_GREEN);
      onlooker(3 + 11 * k + (int)(vx_hash(r, k) % 3U), y, 3 + r * 8 + (int)(vx_hash(k, r) % 3U), vx_hash(r * 13 + 5, k));
    }
}
static void flag(int k) { /* its pole is the axis, held at the foot */
  int x, y;
  vx_new(44, 44, 7);
  vx_box(21, 0, 3, 22, 42, 3, K_WOOD);
  for (y = 18; y < 41; ++y)
    for (x = 23; x < 43; ++x) {
      const float w = vx_sin((float)x * 0.42f + (k ? 3.1f : 0.0f));
      const int d = (x - 23) / 7;
      vx_put(x, y - d + (int)(w > 0.3f), 3 + (int)(w * 2.4f + 3.0f) - 3, (((x - 23) / 4 + (y - 18) / 4) & 1) ? K_WHITE : K_BLACK);
    }
}
static void ring_text(int x, int y, const char *s, int w, int h, int frame_c, int back,
                      int ink) { /* a board: its frame, its face, what is on it */
  int n = 0;
  while (s[n] != 0) ++n;
  vx_box(x, y, 1, x + w - 1, y + h - 1, 4, frame_c);
  vx_box(x + 2, y + 2, 0, x + w - 3, y + h - 3, 1, back);
  vx_text(x + (w - 4 * n + 1) / 2, y + h / 2 + 2, 0, s, 1, ink);
}
static void ads(int right) { /* the boards one above the other at the start */
  int x, y;
  vx_new(50, 104, 8);
  vx_box(right ? 27 : 19, 0, 3, right ? 30 : 22, 98, 5, K_SILVER);
  if (right) {
    ring_text(6, 88, "MOR KAFE", 42, 14, K_GREY, K_SILVER, K_BLACK);
    ring_text(6, 72, "KOKO", 44, 14, K_RED, K_WHITE, K_BLACK);
    vx_box(35, 77, 0, 45, 79, 0, K_GREEN);
    vx_box(39, 80, 0, 43, 80, 0, K_GREEN);
    ring_text(6, 55, "MOR KAFE", 42, 14, K_GREY, K_SILVER, K_BLACK);
    ring_text(2, 26, "", 46, 27, K_RED, K_WHITE, K_BLACK); /* and a cow */
    for (y = 0; y < 4; ++y) vx_box(6, 47 - 4 * y, 0, 18 - 3 * (y & 1), 47 - 4 * y, 0, K_DGREY);
    vx_box(25, 38, 0, 39, 45, 0, K_BLACK);
    vx_box(40, 41, 0, 43, 47, 0, K_BLACK);
    vx_box(31, 40, 0, 34, 42, 0, K_WHITE);
    for (x = 26; x < 40; x += 5) vx_box(x, 31, 0, x + 1, 37, 0, K_BLACK);
    vx_box(20, 29, 0, 45, 30, 0, K_GREEN);
  } else {
    ring_text(1, 80, "", 40, 22, K_YELLOW, K_WHITE, K_BLACK);
    for (x = 3; x < 39; ++x) vx_box(x, 92 + (int)(3.0f * vx_sin((float)x * 0.16f)), 0, x, 99, 0, K_ROOF);
    vx_box(8, 83, 0, 16, 87, 0, K_NAVY);
    vx_box(10, 88, 0, 13, 89, 0, K_NAVY);
    vx_box(24, 84, 0, 26, 97, 0, K_DRED);
    vx_box(34, 84, 0, 36, 97, 0, K_DRED);
    for (y = 0; y < 14; ++y) vx_box(25 + (y * 9) / 14, 97 - y, 0, 27 + (y * 9) / 14, 97 - y, 0, K_DRED);
    ring_text(8, 60, "", 28, 18, K_SILVER, K_LEMON, K_DRED);
    vx_text(12, 73, 0, "HIZ", 2, K_DRED);
    ring_text(1, 43, "", 38, 15, K_RED, K_WHITE, K_BLACK);
    vx_box(5, 48, 0, 34, 50, 0, K_ROOF);
    vx_box(15, 46, 0, 24, 53, 0, K_CYAN);
    ring_text(0, 26, "", 40, 15, K_NAVY, K_WHITE, K_BLACK);
    vx_box(8, 31, 0, 13, 36, 0, K_BLUE);
    for (y = 0; y < 3; ++y) vx_box(17, 36 - 3 * y, 0, 34 - 4 * y, 36 - 3 * y, 0, K_DGREY);
  }
}
static void signal_(void) { /* three lamps in a blue case on an arm */
  int k, x, y;
  vx_new(26, 88, 12);
  vx_box(2, 34, 4, 23, 87, 10, K_NAVY);
  vx_box(4, 36, 3, 21, 85, 3, K_SILVER);
  for (k = 0; k < 3; ++k)
    for (y = -8; y <= 8; ++y)
      for (x = -8; x <= 8; ++x) {
        const int d = x * x + y * y;
        if (d <= 60) vx_put(12 + x + (x > 0), 77 - 17 * k + y, 3, d <= 38 ? K_BLACK : K_DGREY);
        if (d > 38 && d <= 60 && y > 3)
          vx_box(12 + x + (x > 0), 77 - 17 * k + y, 0, 12 + x + (x > 0), 77 - 17 * k + y, 2, K_DGREY); /* its hood */
      }
  vx_box(10, 0, 6, 15, 33, 8, K_SILVER);
}
static void camera_(void) { /* on three legs */
  vx_new(34, 66, 34);
  vx_sleek = 1;
  vx_limb(17, 46, 17, 4, 0, 6, 1.1f, 0.9f, K_DGREY);
  vx_limb(17, 46, 17, 30, 0, 6, 1.1f, 0.9f, K_DGREY);
  vx_limb(17, 46, 17, 17, 0, 32, 1.1f, 0.9f, K_DGREY);
  vx_limb(17, 44, 17, 17, 50, 17, 1.8f, 1.8f, K_BLACK);
  vx_box(12, 50, 13, 21, 58, 22, K_SILVER);
  vx_box(13, 59, 15, 17, 60, 20, K_BLACK);
  vx_limb(16.5f, 54, 22, 16.5f, 54, 30, 3.4f, 3.6f, K_BLACK); /* it looks away, as its owner does */
}
static void cooler(void) {
  vx_new(26, 17, 18);
  vx_box(0, 0, 0, 25, 12, 17, K_BLUE);
  vx_box(0, 13, 0, 25, 16, 17, K_WHITE);
  vx_box(1, 1, 0, 1, 12, 0, K_WHITE);
  vx_box(24, 1, 0, 24, 12, 0, K_WHITE);
  vx_box(4, 5, 0, 21, 5, 0, K_NAVY);
}
static void stand(void) {
  int s, x;
  vx_new(112, 50, 48);
  for (s = 0; s < 5; ++s) {
    vx_box(0, 0, s * 9, 111, s * 6 + 5, s * 9 + 8, s % 2 ? K_SILVER : K_GREY);
    for (x = 2; x < 106; x += 7) {
      const uint32_t h = vx_hash(x, s);
      vx_box(x, s * 6 + 6, s * 9 + 3, x + 4, s * 6 + 12, s * 9 + 5, SHIRT[h % 8U]);
      vx_box(x + 1, s * 6 + 13, s * 9 + 3, x + 3, s * 6 + 16, s * 9 + 5, K_SKIN);
      vx_box(x + 1, s * 6 + 16, s * 9 + 3, x + 3, s * 6 + 17, s * 9 + 5, (h & 256U) ? K_HAIR : K_BLOND);
      if ((h >> 10U) % 3U == 0U) {
        vx_box(x - 1, s * 6 + 11, s * 9 + 4, x - 1, s * 6 + 18, s * 9 + 4, K_SKIN);
        vx_box(x + 5, s * 6 + 11, s * 9 + 4, x + 5, s * 6 + 18, s * 9 + 4, K_SKIN);
      }
    }
  }
  for (x = 0; x < 112; ++x) vx_box(x, 0, 0, x, 5, 0, (x / 8) % 2 ? K_WHITE : K_RED);
}
static void start_banner(void) { /* a cloth with a sky on it from pole to pole, the picture of a car at its left */
  int x, y, k;
  vx_new(128, 60, 6);
  for (k = 0; k < 2; ++k) {
    vx_box(k ? 125 : 0, 0, 2, k ? 127 : 2, 59, 4, K_SILVER);
    vx_box(k ? 124 : 0, 0, 1, k ? 127 : 3, 1, 5, K_GREY);
  }
  for (x = 3; x < 125; ++x) {
    const float a = ((float)x - 63.5f) / 61.0f;
    const int sag = vx_floor(2.6f * a * a + 0.5f), fold = vx_floor(1.4f * vx_sin((float)x * 0.21f) + 1.5f);
    for (y = 28 + sag; y < 55 + sag; ++y) {
      const float n = vx_noise((float)x * 0.11f + 3.0f, (float)(y - x / 4) * 0.42f),
                  rim = vx_abs(a) * 0.42f + ((y > 52 + sag || y < 30 + sag) ? 0.16f : 0.0f);
      vx_box(x, y, 1 + fold, x, y, 2 + fold, n * 0.75f + rim > 0.72f ? K_MIST : K_ICE);
    }
  }
  for (y = -10; y <= 10; ++y)
    for (x = -10; x <= 10; ++x) {
      const int d = x * x + y * y;
      const float shore = -3.5f - 0.28f * (float)x;
      if (d <= 104)
        vx_box(20 + x, 41 + y, 0, 20 + x, 41 + y, 3,
               d > 84                    ? K_GREY
               : (float)y > shore        ? K_WHITE
               : (float)y > shore - 3.0f ? K_SAND
                                         : K_RED);
    }
  vx_box(14, 41, 0, 26, 43, 0, K_RED); /* that car, from the front */
  vx_box(16, 44, 0, 24, 45, 0, K_NAVY);
  vx_box(17, 46, 0, 23, 46, 0, K_RED);
  vx_box(15, 38, 0, 17, 40, 0, K_BLACK);
  vx_box(23, 38, 0, 25, 40, 0, K_BLACK);
  vx_box(15, 42, 0, 16, 42, 0, K_YELLOW);
  vx_box(24, 42, 0, 25, 42, 0, K_YELLOW);
  for (k = 0; k < 4; ++k) vx_sign(34, 50, k, "START", K_RED);
}
static void check(int left) { /* a yellow board held out over the road by a tower of steel at its edge */
  const int post = left ? 0 : 104;
  int x, y, k;
  vx_new(120, 126, 14);
  for (k = 0; k < 4; ++k) vx_box(post + ((k & 1) ? 13 : 0), 0, (k & 2) ? 11 : 0, post + ((k & 1) ? 15 : 2), 89, (k & 2) ? 13 : 2, K_SILVER);
  for (y = 0; y < 88; y += 16) {
    vx_box(post, y, 0, post + 15, y + 1, 1, K_WHITE);
    vx_box(post, y, 12, post + 15, y + 1, 13, K_WHITE);
    vx_box(post, y, 0, post + 1, y + 1, 13, K_WHITE);
    vx_box(post + 14, y, 0, post + 15, y + 1, 13, K_WHITE);
    for (k = 0; k < 14; ++k) {
      vx_box(post + 1 + k, y + 2 + k, 1, post + 2 + k, y + 2 + k, 1, K_GREY);
      vx_box(post + 14 - k, y + 2 + k, 1, post + 15 - k, y + 2 + k, 1, K_GREY);
      vx_box(post + 1 + k, y + 2 + k, 12, post + 2 + k, y + 2 + k, 12, K_GREY);
      vx_box(post + 1, y + 2 + k, 1 + (k * 11) / 13, post + 1, y + 2 + k, 2 + (k * 11) / 13, K_GREY);
      vx_box(post + 14, y + 2 + k, 1 + (k * 11) / 13, post + 14, y + 2 + k, 2 + (k * 11) / 13, K_GREY);
    }
  }
  vx_box(0, 90, 2, 119, 121, 11, K_GREY); /* the board and its boxes */
  vx_box(12, 92, 1, 107, 119, 2, K_LEMON);
  vx_box(1, 91, 1, 118, 91, 1, K_NAVY);
  vx_box(1, 120, 1, 118, 120, 1, K_NAVY);
  for (k = 0; k < 2; ++k) {
    const int a = k ? 109 : 1;
    vx_box(a, 92, 1, a + 9, 119, 1, K_DGREY);
    for (x = 0; x < 2; ++x) {
      vx_box(a + 1 + 5 * x, 113, 0, a + 3 + 5 * x, 118, 1, K_CREAM);
      vx_box(a + 1 + 5 * x, 93, 0, a + 3 + 5 * x, 98, 1, K_CREAM);
    }
    vx_box(a, 100, 0, a + 9, 111, 1, K_SILVER);
    for (x = 0; x < 10; ++x) {
      vx_put(a + x, 101 + x, 0, K_NAVY);
      vx_put(a + x, 110 - x, 0, K_NAVY);
    }
    vx_box(a + 3, 104, 0, a + 6, 107, 0, K_ORANGE);
  }
  vx_sign(16, 114, 1, "CHECK", K_BLACK);
  vx_sign(16, 114, 0, "CHECK", K_BLACK);
}
static void goal(void) { /* a white cloth tied between two trunks */
  int x, y, k, z;
  vx_new(128, 80, 10);
  for (k = 0; k < 2; ++k)
    for (y = 0; y < 80; ++y) {
      const int bow = vx_floor(1.6f * vx_sin((float)y * 0.05f + 0.6f) + 0.5f), mid = k ? 122 - bow : 5 + bow,
                r = y < 5    ? 5
                    : y > 73 ? 5
                             : 4;
      for (z = 0; z < 10; ++z)
        for (x = -5; x <= 5; ++x) {
          const float d = (float)(x * x) + ((float)z - 4.5f) * ((float)z - 4.5f);
          const uint32_t h = vx_hash(x + k * 40, y / 5);
          if (d <= (float)(r * r) + 1.0f)
            vx_put(mid + x, y, z, y == 79 ? K_SAND : y == 74 ? K_YELLOW : h % 9U == 0U ? K_YELLOW : h % 5U == 0U ? K_DRED : K_TOTEM);
        }
      if (y % 13 == 7 && y < 72) vx_box(mid + (y % 2 ? 4 : -6), y, 3, mid + (y % 2 ? 6 : -4), y + 2, 5, K_TOTEM); /* where a branch was */
    }
  for (x = 20; x < 108; ++x) {
    const float a = ((float)x - 63.5f) / 44.0f;
    const int up = vx_floor(1.8f * a * a + 0.5f), fold = vx_floor(1.2f + 1.2f * vx_sin((float)x * 0.17f));
    vx_box(x, 50 - up / 2, 2 + fold, x, 73 + up, 3 + fold, K_WHITE);
  }
  for (k = 0; k < 2; ++k)
    for (x = 0; x < 14; ++x) { /* the ropes */
      const int at = k ? 121 - x : 6 + x;
      vx_box(at, 74 + (x < 7), 4, at, 74 + (x < 7), 5, K_CREAM);
      vx_box(at, 50 - (x < 7), 4, at, 50 - (x < 7), 5, K_CREAM);
    }
  for (k = 0; k < 5; ++k) vx_sign(28, 71, k, "GOAL", K_RED);
}
static void fork(void) {
  int k;
  vx_new(80, 56, 4);
  for (k = 0; k < 2; ++k) vx_box(k ? 68 : 8, 0, 1, k ? 71 : 11, 24, 2, K_SILVER);
  vx_box(0, 22, 0, 79, 55, 2, K_GREEN);
  vx_box(0, 22, 0, 79, 22, 0, K_WHITE);
  vx_box(0, 55, 0, 79, 55, 0, K_WHITE);
  vx_box(39, 24, 0, 40, 53, 0, K_WHITE);
  for (k = 0; k < 9; ++k) {
    vx_box(8 + k, 38 - k, 0, 9 + k, 40 + k, 0, K_WHITE);
    vx_box(70 - k, 38 - k, 0, 71 - k, 40 + k, 0, K_WHITE);
  }
  vx_box(17, 37, 0, 32, 41, 0, K_WHITE);
  vx_box(47, 37, 0, 62, 41, 0, K_WHITE);
}
static int masonry(int x, int y) {
  const int row = y / 6, off = (x + (row & 1) * 6) % 12;
  return y % 6 == 0 || off == 0 ? K_STONE2 : vx_hash((x + (row & 1) * 6) / 12, row) % 3U == 0U ? K_STONE3 : K_STONE;
}
static void pillar(void) {
  int x, y, z;
  vx_new(48, 104, 48);
  for (y = 0; y < 104; ++y) {
    const float r = 18.0f + (y < 14 ? (14.0f - (float)y) * 0.35f : 0.0f) + (y > 92 ? ((float)y - 92.0f) * 0.4f : 0.0f);
    for (z = 0; z < 48; ++z)
      for (x = 0; x < 48; ++x) {
        const float a = (float)x - 23.5f, b = (float)z - 23.5f, d = a * a + b * b;
        if (d <= r * r && d > (r - 5.0f) * (r - 5.0f)) {
          const int round = (int)(vx_atan(b / (vx_abs(a) + 0.01f)) * 15.0f) + (a > 0 ? 100 : 40);
          const int c = masonry(round, y);
          vx_put(x, y, z, c == K_STONE2 && d > (r - 1.0f) * (r - 1.0f) ? 0 : c);
          if (d <= (r - 1.0f) * (r - 1.0f)) vx_put(x, y, z, c);
        }
      }
  }
}
static void beam(void) {
  int x, y, z;
  vx_new(120, 44, 40);
  for (z = 0; z < 40; ++z)
    for (y = 0; y < 44; ++y)
      for (x = 0; x < 120; ++x) {
        const int out = y >= 38 || y < 5;
        if (!out && (z < 2 || z > 37)) continue;
        if (z > 4 && z < 35 && y > 4 && y < 40) continue;
        vx_put(x, y, z, masonry(x, y) == K_STONE2 && !out ? K_STONE2 : masonry(x, y));
      }
  for (x = 0; x < 120; x += 20) vx_box(x, 5, 0, x + 3, 37, 39, K_STONE3);
}
static void mill(void) {
  int x, y, z;
  vx_new(44, 76, 44);
  for (y = 0; y < 60; ++y) {
    const float r = 19.0f - (float)y * 0.13f;
    for (z = 0; z < 44; ++z)
      for (x = 0; x < 44; ++x) {
        const float a = (float)x - 21.5f, b = (float)z - 21.5f, d = a * a + b * b;
        if (d <= r * r && d > (r - 4.0f) * (r - 4.0f)) vx_put(x, y, z, y < 10 ? masonry(x + z, y) : y % 14 == 0 ? K_WOOD2 : K_CREAM);
      }
  }
  for (y = 60; y < 74; ++y) {
    const float r = 13.0f - (float)(y - 60) * 0.9f;
    for (z = 0; z < 44; ++z)
      for (x = 0; x < 44; ++x) {
        const float a = (float)x - 21.5f, b = (float)z - 21.5f;
        if (a * a + b * b <= r * r) vx_put(x, y, z, K_RED);
      }
  }
  vx_box(18, 0, 2, 25, 14, 5, K_WOOD2);
  vx_box(19, 30, 5, 24, 36, 8, K_SCREEN);
  vx_box(20, 56, 0, 23, 59, 12, K_WOOD2);
}
static void sails(void) {
  int k, i, j;
  vx_new(100, 100, 3);
  for (k = 0; k < 4; ++k)
    for (i = 0; i < 48; ++i)
      for (j = -1; j < 9; ++j) {
        const int beam_ = j < 1, lath = i % 6 == 0;
        int a = i, b = j, t, q;
        if (i < 4 && !beam_) continue;
        for (q = 0; q < k; ++q) {
          t = a;
          a = -b;
          b = t;
        }
        vx_put(50 + a, 50 + b, beam_ ? 1 : 2, beam_ || lath ? K_WOOD2 : K_WHITE);
      }
  vx_box(47, 47, 0, 53, 53, 2, K_WOOD);
}
static void lamppost(void) {
  vx_new(30, 96, 5);
  vx_box(1, 0, 1, 3, 90, 3, K_DGREY);
  vx_box(0, 0, 0, 4, 5, 4, K_GREY);
  vx_box(2, 90, 1, 27, 92, 3, K_DGREY);
  vx_box(18, 87, 0, 28, 89, 4, K_HEAD);
  vx_box(17, 90, 0, 29, 91, 4, K_DGREY);
}
static void tent(int k) {
  int x, y, z;
  vx_new(34, 40, 34);
  vx_box(16, 0, 16, 17, 38, 17, K_WOOD);
  for (y = 28; y < 38; ++y) {
    const float r = (float)(38 - y) * 1.6f + 1.0f;
    for (z = 0; z < 34; ++z)
      for (x = 0; x < 34; ++x) {
        const float a = (float)x - 16.5f, b = (float)z - 16.5f, d = a * a + b * b;
        if (d <= r * r && d > (r - 2.6f) * (r - 2.6f))
          vx_put(x, y, z, ((a > 0) ^ (b > 0) ^ (vx_abs(a) > vx_abs(b))) ? K_WHITE : k ? K_BLUE : K_RED);
      }
  }
  vx_box(4, 0, 6, 10, 2, 26, K_CYAN);
  vx_box(4, 3, 22, 10, 6, 26, K_CYAN);
  vx_box(24, 0, 6, 30, 2, 26, K_YELLOW);
  vx_box(24, 3, 22, 30, 6, 26, K_YELLOW);
}
static void gull(int k) {
  int i;
  vx_new(19, 9, 6);
  vx_box(8, 3, 0, 10, 4, 5, K_WHITE);
  vx_put(9, 4, 5, K_ORANGE);
  for (i = 1; i < 9; ++i) {
    const int y = k ? 4 + i / 3 : 4 - i / 3;
    vx_box(8 - i, y, 2, 8 - i, y, 4 - i / 5, i > 6 ? K_DGREY : K_WHITE);
    vx_box(10 + i, y, 2, 10 + i, y, 4 - i / 5, i > 6 ? K_DGREY : K_WHITE);
  }
}
static void balloon(void) {
  int x, y, z;
  vx_new(48, 70, 48);
  for (y = 16; y < 70; ++y) {
    const float t = ((float)y - 46.0f) / (y > 46 ? 24.0f : 31.0f), r = 24.0f * vx_sqrt(vx_clamp(1.0f - t * t, 0.0f, 1.0f));
    for (z = 0; z < 48; ++z)
      for (x = 0; x < 48; ++x) {
        const float a = (float)x - 23.5f, b = (float)z - 23.5f, d = a * a + b * b;
        if (d <= r * r && d > (r - 3.0f) * (r - 3.0f)) {
          const int s = (int)((vx_atan(b / (vx_abs(a) + 0.01f)) + 1.6f) * 3.2f) + (a > 0 ? 0 : 1);
          vx_put(x, y, z, y > 42 && y < 48 ? K_WHITE : (s & 1) ? K_RED : K_YELLOW);
        }
      }
  }
  vx_box(20, 0, 20, 27, 6, 27, K_WOOD);
  vx_box(21, 5, 21, 26, 6, 26, 0);
  for (y = 7; y < 18; ++y) {
    vx_put(20, y, 20, K_WOOD2);
    vx_put(27, y, 20, K_WOOD2);
    vx_put(20, y, 27, K_WOOD2);
    vx_put(27, y, 27, K_WOOD2);
  }
}

typedef struct {
  float x0, x1, z0, z1;
} Foot;
static struct {
  Foot low, all; /* the ground it covers: up to where a car or its driver would touch it, and in all */
} size_of[M_COUNT];
static void cover(Foot *f, float x0, float x1, float z0, float z1) {
  if (x0 < f->x0) f->x0 = x0;
  if (x1 > f->x1) f->x1 = x1;
  if (z0 < f->z0) f->z0 = z0;
  if (z1 > f->z1) f->z1 = z1;
}
static void measure(int m, float unit) { /* as vx_emit places it: about the middle from left to right, and away from its front */
  static const Foot none = {1.0e6f, -1.0e6f, 1.0e6f, -1.0e6f};
  int x, y, z;
  size_of[m].low = size_of[m].all = none;
  for (z = 0; z < vx_l; ++z)
    for (y = 0; y < vx_h; ++y)
      for (x = 0; x < vx_w; ++x)
        if (vx_grid[z][y][x] != 0U) {
          const float a = ((float)x - 0.5f * (float)vx_w) * unit, b = -(float)(z + 1) * unit;
          cover(&size_of[m].all, a, a + unit, b, b + unit);
          if ((float)y * unit < 170.0f) cover(&size_of[m].low, a, a + unit, b, b + unit);
        }
}
static float toward(const Foot *f, float yaw, float side) { /* how far it comes to that side when it is turned */
  const float c = side * vx_cos(yaw), s = -side * vx_sin(yaw);
  return f->x1 < f->x0 ? 0.0f : vx_max(c * f->x0, c * f->x1) + vx_max(s * f->z0, s * f->z1);
}
float model_reach(int m, float yaw, float side) {
  const float over = m >= M_PALM && m <= M_PALM3 ? 110.0f : 0.0f; /* only a palm leans over the road */
  return vx_max(toward(&size_of[m].low, yaw, side), toward(&size_of[m].all, yaw, side) - over);
}
int models_step(const SegaModCanvasApi *c) {
  const int m = next_model;
  float unit = 3.0f;
  int fine = 1, levels = LODS;
  if (m >= M_COUNT) return 0;
  switch (m) {
  case M_STAND:
    stand();
    unit = 2.6f;
    fine = 0;
    break;
  case M_START:
    start_banner();
    unit = 5.0f;
    fine = 0;
    break;
  case M_CHECK:
  case M_CHECK_L:
    check(m == M_CHECK_L);
    unit = 1.95f;
    fine = 0;
    break;
  case M_GOAL:
    goal();
    unit = 4.2f;
    fine = 0;
    break;
  case M_CROWD0:
  case M_CROWD1:
  case M_CROWD2:
    crowd(m - M_CROWD0);
    unit = 2.15f;
    fine = 0;
    break;
  case M_MOUND:
    mound();
    unit = 2.4f;
    fine = 0;
    break;
  case M_ADS_L:
  case M_ADS_R:
    ads(m == M_ADS_R);
    unit = 1.7f;
    fine = 0;
    break;
  case M_SIGNAL:
    signal_();
    unit = 1.7f;
    fine = 0;
    break;
  case M_DISC:
    vx_new(14, 14, 2);
    {
      int x, y;
      for (y = 0; y < 14; ++y)
        for (x = 0; x < 14; ++x)
          if ((2 * x - 13) * (2 * x - 13) + (2 * y - 13) * (2 * y - 13) < 170) vx_box(x, y, 0, x, y, 1, K_WHITE);
    }
    unit = 1.7f;
    fine = 0;
    levels = 1;
    break;
  case M_TRIPOD:
    camera_();
    unit = 1.0f;
    fine = 0;
    levels = 1;
    break;
  case M_COOLER:
    cooler();
    unit = 1.3f;
    fine = 0;
    levels = 1;
    break;
  case M_FLAG:
  case M_FLAG2:
    flag(m - M_FLAG);
    unit = 1.1f;
    fine = 0;
    levels = 1;
    break;
  case M_CAR:
    car_hero();
    unit = HERO_UNIT;
    fine = 0;
    levels = 2;
    break;
  case M_WRECK:
    car_wreck();
    unit = HERO_UNIT;
    fine = 0;
    levels = 1;
    break;
  case M_CREW:
    car_crew();
    unit = HERO_UNIT;
    fine = 0;
    levels = 1;
    break;
  case M_MAN:
  case M_MAN_SITS:
  case M_WOMAN:
  case M_WOMAN_SITS:
    car_figure(m >= M_WOMAN, (m - M_MAN) & 1);
    unit = FIGURE_UNIT;
    fine = 0;
    levels = 1;
    break;
  case M_WHEEL:
    car_wheel();
    unit = 0.575f;
    fine = 0;
    levels = 1;
    break;
  case M_HAIR0:
  case M_HAIR1:
    car_hair(m - M_HAIR0);
    unit = HERO_UNIT;
    fine = 0;
    levels = 1;
    break;
  case M_COUPE:
    car_coupe();
    unit = TRAFFIC_UNIT;
    fine = 0;
    break;
  case M_ROADSTER:
    car_roadster();
    unit = TRAFFIC_UNIT;
    fine = 0;
    break;
  case M_BEETLE:
    car_beetle();
    unit = TRAFFIC_UNIT;
    fine = 0;
    break;
  case M_FLATSIX:
    car_flatsix();
    unit = TRAFFIC_UNIT;
    fine = 0;
    break;
  case M_TRUCK:
    truck();
    unit = 2.35f;
    break;
  case M_PALM:
    palm(9, 3U);
    unit = 5.6f;
    break;
  case M_PALM2:
    palm(-8, 5U);
    unit = 5.6f;
    break;
  case M_PALM3:
    palm(3, 11U);
    unit = 5.2f;
    break;
  case M_BUSH:
    bush(0);
    unit = 5.0f;
    break;
  case M_FLOWER:
    bush(1);
    unit = 5.4f;
    break;
  case M_SIGNL:
    sign(0);
    unit = 2.3f;
    fine = 0;
    break;
  case M_SIGNR:
    sign(1);
    unit = 2.3f;
    fine = 0;
    break;
  case M_BOARD1:
  case M_BOARD2:
  case M_BOARD3:
    board(m - M_BOARD1);
    unit = 2.5f;
    fine = 0;
    break;
  case M_SCREEN:
    board(3);
    unit = 2.5f;
    fine = 0;
    break;
  case M_SHACK:
    shack();
    unit = 5.2f;
    break;
  case M_BOAT:
    boat();
    unit = 5.6f;
    break;
  case M_CLIFF:
    cliff(46, 62, 28, K_ROCK3, K_ROCK2, K_BARK2);
    unit = 5.4f;
    fine = 0;
    break;
  case M_BLUFF:
    cliff(56, 34, 28, K_ORANGE, K_ROCK, K_ROCK2);
    unit = 5.4f;
    fine = 0;
    break;
  case M_VINE:
    vine();
    unit = 3.4f;
    fine = 0;
    break;
  case M_FORK:
    fork();
    unit = 3.0f;
    fine = 0;
    break;
  case M_CACTUS:
    cactus();
    unit = 5.6f;
    break;
  case M_DEAD:
    dead(0);
    unit = 3.3f;
    fine = 0;
    break;
  case M_DEAD2:
    dead(3);
    unit = 2.6f;
    fine = 0;
    break;
  case M_ROCK:
    rock(56, 30, 34, 3, 0.0f);
    unit = 4.0f;
    fine = 0;
    break;
  case M_ROCK2:
    rock(30, 46, 26, 9, 0.0f);
    unit = 4.0f;
    fine = 0;
    break;
  case M_STONE:
    rock(24, 12, 20, 17, 0.0f);
    unit = 2.6f;
    fine = 0;
    levels = 2;
    break;
  case M_PILLAR:
    pillar();
    unit = 3.4f;
    fine = 0;
    break;
  case M_BEAM:
    beam();
    unit = 6.8f;
    fine = 0;
    break;
  case M_MILL:
    mill();
    unit = 4.6f;
    fine = 0;
    break;
  case M_SAILS:
    sails();
    unit = 3.6f;
    fine = 0;
    break;
  case M_LAMPPOST:
    lamppost();
    unit = 3.0f;
    fine = 0;
    levels = 2;
    break;
  case M_TENT:
    tent(0);
    unit = 3.4f;
    fine = 0;
    break;
  case M_PINE:
    pine();
    unit = 4.6f;
    fine = 0;
    break;
  case M_GULL0:
  case M_GULL1:
    gull(m - M_GULL0);
    unit = 2.4f;
    fine = 0;
    levels = 1;
    break;
  case M_BALLOON:
    balloon();
    unit = 14.0f;
    fine = 0;
    break;
  case M_OAK:
    oak(0);
    unit = 5.4f;
    fine = 0;
    break;
  case M_BLOSSOM:
    oak(1);
    unit = 4.2f;
    fine = 0;
    break;
  case M_BARE:
    bare();
    unit = 3.6f;
    fine = 0;
    break;
  case M_SCRUB:
    scrub();
    unit = 4.0f;
    fine = 0;
    break;
  case M_DUNE:
    dune();
    unit = 6.4f;
    fine = 0;
    break;
  default:
    vx_new(1, 1, 1);
    if (m >= M_LIDS && m < M_FRONT) {
      car_lid((m - M_LIDS) / 2, (m - M_LIDS) & 1);
      unit = HERO_UNIT;
      fine = 0;
      levels = 1;
    } else if (m >= M_FRONT) {
      unit = front_make(m - M_FRONT);
      fine = 0;
      levels = 1;
    } else if (m >= M_LIMBS && m <= M_LIMBS_END) {
      person_make(m - M_LIMBS);
      unit = PERSON_UNIT;
      fine = 0;
      levels = 1;
    }
    break;
  }
  measure(m, unit);
  if (fine) {
    vx_refine();
    unit *= 0.5f;
  }
  parts[m] = vx_emit(c, model_id(m, 0, 0), unit, levels, m < M_ONE ? PARTS : 1);
  if (levels < LODS) {
    int l;
    for (l = levels; l < LODS; ++l) parts[m] &= ~(31U << (unsigned)(l * PARTS));
  }
  ++next_model;
  return next_model < M_COUNT;
}
