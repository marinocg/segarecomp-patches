#include "src/cars.h"

typedef struct {
  float z, y;
} Point;
static float line_(const Point *p, float z) {
  while (p[1].z >= 0.0f && z > p[1].z) ++p;
  if (p[1].z < 0.0f || z <= p[0].z) return p[0].y;
  return p[0].y + (p[1].y - p[0].y) * (z - p[0].z) / (p[1].z - p[0].z);
}
static float curve(const Point *p, float z, float soft) { /* the line through the points, its bends rounded */
  float s = 0.0f;
  int k;
  for (k = -3; k <= 3; ++k) s += line_(p, z + (float)k * soft / 3.0f);
  return s / 7.0f;
}
static float hump(float z, float at, float reach) {
  const float t = (z - at) / reach;
  return t > -1.0f && t < 1.0f ? (1.0f - t * t) * (1.0f - t * t) : 0.0f;
}
static float over(float v) { return v > 0.0f ? v : 0.0f; }
static void round_(int x0, int x1, float cy, float cz, float r, float hole, int c) { /* a disc across the car, or a ring */
  int x, y, z;
  for (z = (int)(cz - r) - 1; z <= (int)(cz + r) + 1; ++z)
    for (y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; ++y) {
      const float a = (float)y + 0.5f - cy, b = (float)z + 0.5f - cz, d = a * a + b * b;
      if (d <= r * r && d >= hole * hole)
        for (x = x0; x <= x1; ++x) vx_put(x, y, z, c);
    }
}
static void face_disc(float cx, float cy, int z, float r, int c) { /* on the tail or the nose, on whatever is there first */
  int x, y;
  for (y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; ++y)
    for (x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; ++x) {
      const float a = (float)x + 0.5f - cx, b = (float)y + 0.5f - cy;
      if (a * a + b * b <= r * r) {
        const int step = z < vx_l / 2 ? 1 : -1;
        int k, i;
        for (k = z, i = 0; i < 24 && !vx_at(x, y, k); ++i) k += step;
        for (i = i < 24 ? 0 : 5; i < 5; ++i)
          if (vx_at(x, y, k + i * step)) vx_put(x, y, k + i * step, c); /* some way in, for where the face slopes */
      }
    }
}
static void pipe_(float cx, float cy, float r, int c) { /* an exhaust, open at its end */
  int x, y, z;
  for (y = (int)(cy - r); y <= (int)(cy + r); ++y)
    for (x = (int)(cx - r); x <= (int)(cx + r); ++x) {
      const float a = (float)x + 0.5f - cx, b = (float)y + 0.5f - cy, d = a * a + b * b;
      if (d <= r * r)
        for (z = 1; z < 8; ++z) vx_put(x, y, z, d > (r - 1.0f) * (r - 1.0f) ? c : z < 3 ? 0 : K_BLACK);
    }
}
static void on_face(int x0, int y0, int x1, int y1, int nose, int deep, int c) { /* paints the outermost blocks of the tail or the nose */
  int x, y, k, i;
  for (y = y0; y <= y1; ++y)
    for (x = x0; x <= x1; ++x) {
      const int step = nose ? -1 : 1;
      for (k = nose ? vx_l - 1 : 0, i = 0; i < 40 && !vx_at(x, y, k); ++i) k += step;
      if (i < 40)
        for (i = 0; i < deep + 4; ++i)
          if (i + 1 < deep || vx_at(x, y, k + i * step)) vx_put(x, y, k + i * step, i + 1 < deep ? 0 : c);
    }
}
static void both(int x0, int y0, int x1, int y1, int nose, int deep, int c) { /* and its mirror image */
  on_face(x0, y0, x1, y1, nose, deep, c);
  on_face(vx_w - 1 - x1, y0, vx_w - 1 - x0, y1, nose, deep, c);
}
static void on_top(int x, int z, int deep, int c) { /* the uppermost block; deep = how many above it go */
  int y = vx_h - 1, i;
  while (y > 0 && !vx_at(x, y, z)) --y;
  if (y == 0) return;
  for (i = 0; i < deep; ++i) vx_put(x, y - i, z, 0);
  vx_put(x, y - deep, z, c);
}
static void on_side(int y, int z, int deep, int c) { /* the outermost block on both sides */
  int side, i;
  for (side = 0; side < 2; ++side) {
    int x = side ? vx_w - 1 : 0;
    const int step = side ? -1 : 1;
    for (i = 0; i < vx_w / 2 && !vx_at(x, y, z); ++i) x += step;
    if (i >= vx_w / 2) continue;
    for (i = 0; i < deep; ++i, x += step) vx_put(x, y, z, 0);
    vx_put(x, y, z, c);
  }
}
static void tyres(float z0, float z1, float r, int thick, int hub) { /* the wheels of traffic, in black arches */
  int side, k;
  for (side = 0; side < 2; ++side)
    for (k = 0; k < 2; ++k) {
      const float cz = k ? z1 : z0;
      const int a = side ? vx_w - thick - 3 : 3, o = side ? vx_w - 4 : 3, in = side ? -1 : 1;
      round_(side ? vx_w - thick - 4 : 0, side ? vx_w - 1 : thick + 3, r, cz, r + 2.5f, 0.0f, 0);
      round_(side ? vx_w - thick - 5 : thick + 3, side ? vx_w - thick - 4 : thick + 4, r, cz, r + 2.5f, 0.0f, K_BLACK);
      round_(a, a + thick - 1, r, cz, r, 0.0f, K_BLACK);
      round_(o, o, r, cz, r * 0.66f, 0.0f, 0);
      round_(o + in, o + in, r, cz, r * 0.66f, 0.0f, hub);
      round_(o + in, o + in, r, cz, r * 0.50f, r * 0.38f, K_GREY);
      round_(o, o, r, cz, r * 0.20f, 0.0f, K_SILVER);
    }
}
static void person(int cx, int y, int z, int shirt, int hair) { /* seen from the shoulders up */
  int a, b, c;
  vx_box(cx - 8, y, z, cx + 7, y + 12, z + 8, shirt);
  vx_box(cx - 9, y, z + 1, cx + 8, y + 9, z + 7, shirt);
  vx_box(cx - 3, y + 13, z + 2, cx + 2, y + 15, z + 6, K_SKIN);
  for (c = -8; c < 7; ++c)
    for (b = -9; b < 8; ++b)
      for (a = -7; a < 7; ++a) {
        const float p = ((float)a + 0.5f) / 6.0f, q = ((float)b + 0.5f) / 8.0f, s = ((float)c + 0.5f) / 7.0f;
        const float d = p * p + q * q + s * s;
        if (d > 1.05f && d < 1.45f && hair == K_BLOND && c < 2 && b < 7)
          vx_put(cx + a, y + 23 + b, z + 4 + c, hair); /* long hair, about the head */
        if (d <= 1.05f) vx_put(cx + a, y + 23 + b, z + 4 + c, b > 3 || (c < 1 && b > -5) || (c < 4 && b > 1) ? hair : K_SKIN);
      }
}

/* ---- the player's: a low, wide, open two-seater, 112 x 66 x 224 ---- */
static float hero_deck(float z) {
  static const Point P[] = {{0, 37.0f},   {8, 40.0f},   {60, 39.5f},  {74, 37.0f},  {124, 36.0f},
                            {140, 35.0f}, {180, 30.0f}, {212, 23.0f}, {224, 19.0f}, {-1, 0}};
  return curve(P, z, 6.0f);
}
void car_hero(void) {
  const int W = 112, L = 224;
  int x, y, z, k, side;
  vx_new(W, 68, L);
  vx_sleek = 1;
  for (z = 0; z < L; ++z) {
    const float f = (float)z + 0.5f, deck = hero_deck(f), rear = hump(f, (float)HERO_REAR, 52.0f),
                front = hump(f, (float)HERO_FRONT, 44.0f);
    const float tail = over(16.0f - f), nose = over(f - 176.0f) / 48.0f,
                plan = 52.6f + 3.2f * rear + 1.8f * front - tail * tail * 0.030f - nose * nose * 13.0f;
    for (y = 6; y < 48; ++y)
      for (x = 0; x < W; ++x) {
        const float ax = vx_abs((float)x + 0.5f - 56.0f), fy = (float)y + 0.5f,
                    wing = vx_smooth(20.0f, 38.0f, ax) * (1.0f - vx_smooth(48.0f, 58.0f, ax)),
                    top =
                        deck + (2.6f * rear + 5.0f * front) * wing - over(ax - 30.0f) * over(ax - 30.0f) * 0.0035f * (1.0f - 0.5f * front),
                    high = over(fy - 21.0f) / (deck - 20.0f), low = over(13.0f - fy), edge = over(fy - top + 5.0f);
        const float half = plan - high * high * 3.6f - low * low * 0.055f - edge * edge * 0.10f;
        if (fy > top || ax > half) continue;
        if (nose > 0.0f && f > 223.5f - (fy - 14.0f) * (fy - 14.0f) * 0.055f) continue; /* the nose, rounded from bumper to bonnet */
        if (f < over(22.0f - fy) * 0.35f) continue;                                     /* the tail leans in below */
        vx_put(x, y, z, y < 9 ? K_BLACK : K_PAINT);
      }
  }
  /* underneath: the engine and its pipes, the tunnel, ribs across the floor */
  for (z = 72; z < 150; z += 13) vx_box(24, 6, z, 87, 6, z + 4, K_DGREY);
  vx_box(34, 5, 40, 77, 6, 68, K_GREY);
  for (z = 42; z < 66; z += 5) vx_box(37, 5, z, 74, 5, z + 1, K_DGREY);
  vx_box(44, 4, 46, 67, 5, 62, K_SILVER);
  vx_box(30, 5, 14, 81, 6, 26, K_SILVER);
  vx_box(36, 5, 27, 40, 6, 39, K_SILVER);
  vx_box(71, 5, 27, 75, 6, 39, K_SILVER);
  vx_box(52, 5, 69, 59, 6, 170, K_GREY);
  vx_box(26, 5, 172, 85, 6, 184, K_GREY);
  vx_box(30, 5, 198, 81, 6, 206, K_DGREY);
  for (z = 62; z < 152; ++z) { /* the strakes: they deepen along the door into the intake ahead of the rear wheel */
    const float t = (152.0f - (float)z) / 90.0f;
    const int deep = z < 70 ? 6 : 1; /* shallow, so that they show from above as well */
    for (y = 15; y <= 30; ++y)
      if ((float)y < 21.0f + 10.0f * t && (float)y > 17.5f - 3.0f * t && (y - 15) % 3 != 0) on_side(y, z, deep, K_BLACK);
  }
  for (side = 0; side < 2; ++side) { /* the arches; the wheels are models of their own */
    round_(side ? 90 : 0, side ? 111 : 21, 14.0f, (float)HERO_REAR + 0.5f, 17.0f, 0.0f, 0);
    round_(side ? 90 : 0, side ? 111 : 21, 14.0f, (float)HERO_FRONT + 0.5f, 17.0f, 0.0f, 0);
    round_(side ? 88 : 22, side ? 89 : 23, 14.0f, (float)HERO_REAR + 0.5f, 17.0f, 0.0f, K_BLACK);
    round_(side ? 88 : 22, side ? 89 : 23, 14.0f, (float)HERO_FRONT + 0.5f, 17.0f, 0.0f, K_BLACK);
  }
  for (z = 72; z < 153; ++z) on_side(9, z, 0, K_DGREY);
  for (y = 11; y < 36; ++y) { /* the doors */
    on_side(y, 74, 0, K_DRED2);
    on_side(y, 136 - (y > 30 ? (y - 30) : 0), 0, K_DRED2);
  }
  for (z = 12; z < 66; ++z) /* the slatted lid over the engine */
    for (x = 26; x < 86; ++x) {
      if (z % 6 < 3 && z > 14 && z < 62 && x > 27 && x < 84) on_top(x, z, 0, K_BLACK);
      else if (x == 26 || x == 85 || z == 12) on_top(x, z, 0, K_DRED2);
    }
  for (side = 0; side < 2; ++side) /* the fins from the seats back to the deck */
    for (z = 26; z < 76; ++z) {
      const int a = side ? 86 : 18, h = (int)(8.5f * vx_smooth(22.0f, 72.0f, (float)z));
      for (x = 0; x < 8; ++x)
        for (y = 0; y <= h - (x == 0 || x == 7 ? 2 : x == 1 || x == 6 ? 1 : 0); ++y) vx_put(a + x, 38 + y, z, K_PAINT);
    }
  /* the cockpit */
  for (z = 76; z < 130; ++z) {
    const int in = z < 82 ? 82 - z : 0;
    vx_box(13 + in, 18, z, 98 - in, 60, z, 0);
    vx_box(13 + in, 16, z, 98 - in, 17, z, K_BLACK);
    for (y = 18; y < 36; ++y) {
      vx_put(12, y, z, K_LEATHER2);
      vx_put(99, y, z, K_LEATHER2);
    }
  }
  vx_box(13, 18, 75, 98, 38, 75, K_LEATHER2);
  for (z = 120; z < 132; ++z) vx_box(13, 18, z, 98, 35 - (z < 124 ? 124 - z : 0), z, K_BLACK); /* the dashboard */
  vx_box(51, 18, 78, 60, 24, 120, K_LEATHER2);
  vx_box(54, 25, 104, 57, 30, 107, K_BLACK);
  for (side = 0; side < 2; ++side) {
    const int a = side ? 63 : 22, m = a + 13;
    for (y = 18; y < 46; ++y) { /* the seat's back, its head rest */
      const int w = y > 40 ? 7 : y > 37 ? 11 : 13;
      if (y > 38 && y < 41) continue;
      vx_box(m - w, y, 76, m + w - 1, y, 81, K_LEATHER);
      if (y < 38) {
        vx_box(m - w, y, 82, m - w + 2, y, 84, K_LEATHER);
        vx_box(m + w - 3, y, 82, m + w - 1, y, 84, K_LEATHER);
      }
    }
    vx_box(a, 18, 82, a + 25, 22, 102, K_LEATHER);
  }
  for (y = 26; y < 45; ++y) /* the steering wheel */
    for (x = 26; x < 45; ++x) {
      const float a = (float)x - 35.0f, b = (float)y - 35.0f, d = a * a + b * b;
      if ((d < 88.0f && d > 54.0f) || (d < 88.0f && (y == 35 || y == 34))) vx_put(x, y, 111, K_BLACK);
    }
  for (y = 34; y < 58; ++y) /* the windscreen, raked and bowed */
    for (x = 12; x < 100; ++x) {
      const float ax = vx_abs((float)x + 0.5f - 56.0f), up = (float)y - 34.0f, half = 45.0f - up * 0.26f, bow = ax * ax / (half * half);
      const int zz = (int)(140.0f - up * 1.05f - 11.0f * bow);
      const int rim = ax > half - 3.0f || y > 55 || y < 36;
      if (ax > half) continue;
      vx_put(x, y, zz, rim ? K_BLACK : K_GLASS);
      if (rim) vx_put(x, y, zz - 1, K_BLACK);
    }
  vx_box(51, 50, 117, 60, 54, 119, K_BLACK);
  for (side = 0; side < 2; ++side) { /* the mirrors, on stalks */
    const int a = side ? 101 : 1;
    vx_box(side ? 97 : 9, 37, 121, side ? 102 : 14, 38, 123, K_PAINT);
    for (z = 120; z < 126; ++z) vx_box(a + (z > 123), 38 + (z > 124), z, a + 9 - (z > 123), 44 - (z > 124), z, K_PAINT);
    vx_box(a + 1, 39, 119, a + 8, 43, 119, K_BLACK);
    vx_box(a + 2, 40, 119, a + 7, 42, 119, K_SILVER);
  }
  /* the tail: from side to side a black grille, the lamps behind its bars */
  both(5, 23, 55, 34, 0, 3, K_BLACK);
  both(9, 24, 29, 33, 0, 1, K_TAIL);
  both(30, 24, 35, 33, 0, 1, K_ORANGE);
  for (y = 23; y <= 34; ++y)
    if (y % 3 == 2)
      for (x = 5; x < 107; ++x) {
        int q = 0;
        while (q < 20 && !vx_at(x, y, q)) ++q;
        if (q > 0 && q < 20) vx_put(x, y, q - 1, K_BLACK);
      }
  both(4, 21, 55, 21, 0, 1, K_BLACK);
  for (y = 8; y < 22; ++y)
    for (x = 40; x < 72; ++x) vx_put(x, y, 1, x == 40 || x == 71 || y == 8 || y == 21 ? K_GREY : K_WHITE);
  for (side = 0; side < 2; ++side) { /* the corners are cut away before the tyres; black between them */
    for (z = 0; z < 32; ++z) vx_box(side ? 88 : 0, 0, z, side ? 111 : 23, 14, z, 0);
    vx_box(side ? 87 : 24, 6, 6, side ? 87 : 24, 13, 32, K_BLACK);
  }
  both(24, 6, 55, 11, 0, 3, K_BLACK);
  for (y = 8; y < 12; ++y)
    for (x = 40; x < 72; ++x) vx_put(x, y, 1, x == 40 || x == 71 || y == 8 ? K_GREY : K_WHITE);
  for (k = 0; k < 2; ++k) { /* two pipes on each side */
    pipe_(27.0f + 6.0f * (float)k, 8.5f, 2.6f, K_GREY);
    pipe_(85.0f - 6.0f * (float)k, 8.5f, 2.6f, K_GREY);
  }
  for (k = 0; k < 3; ++k) { /* the letters, 8 x 10 */
    static const uint8_t ORV[3][10] = {{0x7E, 0xFF, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xFF, 0x7E},
                                       {0xFE, 0xFF, 0xC3, 0xC3, 0xFF, 0xFE, 0xCC, 0xC6, 0xC3, 0xC3},
                                       {0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0x66, 0x66, 0x66, 0x3C, 0x18}};
    for (y = 0; y < 10; ++y)
      for (x = 0; x < 8; ++x)
        if (ORV[k][y] >> (unsigned)(7 - x) & 1U) vx_put(42 + 10 * k + x, 19 - y, 1, K_NAVY);
  }
  /* the nose: a low grille between the lamps, the pop-up lids in the bonnet */
  both(30, 11, 55, 17, 1, 3, K_BLACK);
  both(16, 12, 28, 17, 1, 1, K_HEAD);
  both(11, 12, 15, 17, 1, 1, K_ORANGE);
  both(20, 7, 55, 9, 1, 1, K_BLACK);
  for (side = 0; side < 2; ++side) {
    const int a = side ? 72 : 20;
    for (x = 0; x < 20; ++x) {
      on_top(a + x, 190, 0, K_DRED2);
      on_top(a + x, 206, 0, K_DRED2);
    }
    for (z = 190; z < 207; ++z) {
      on_top(a, z, 0, K_DRED2);
      on_top(a + 19, z, 0, K_DRED2);
    }
  }
  for (z = 142; z < 214; ++z) {
    on_top(44 + (z - 142) / 24, z, 0, K_DRED2);
    on_top(67 - (z - 142) / 24, z, 0, K_DRED2);
  }
  for (x = 46; x < 66; ++x)
    for (z = 146; z < 154; z += 3) on_top(x, z, 1, K_BLACK);
}
void car_wreck(void) {
  int x, y, z, k;
  car_hero();
  for (z = 146; z < 210; ++z) /* under the bonnet */
    for (x = 23; x < 89; ++x) {
      const int bed = 13 + (x < 26 || x > 85 || z < 149 || z > 206 ? 3 : 0);
      for (y = bed; y < 48; ++y) vx_put(x, y, z, 0);
      vx_put(x, bed - 1, z, K_DGREY);
    }
  vx_box(30, 13, 152, 48, 20, 164, K_BLACK);
  vx_box(32, 21, 154, 35, 22, 157, K_RED);
  vx_box(42, 21, 154, 45, 22, 157, K_SILVER);
  vx_box(58, 13, 154, 82, 17, 200, K_LEATHER2); /* a bag */
  vx_box(66, 18, 170, 74, 19, 172, K_BLACK);
  vx_box(66, 18, 182, 74, 19, 184, K_BLACK);
  vx_box(30, 13, 172, 46, 16, 200, K_GREY);
  for (z = 13; z < 66; ++z) /* the engine */
    for (x = 25; x < 87; ++x) {
      for (y = 19; y < 48; ++y) vx_put(x, y, z, 0);
      vx_put(x, 18, z, K_BLACK);
    }
  vx_box(34, 18, 18, 77, 25, 60, K_DGREY);
  for (k = 0; k < 2; ++k) {
    const int a = k ? 60 : 38;
    vx_box(a, 26, 18, a + 13, 29, 60, K_DRED);
    vx_box(a + 1, 30, 19, a + 12, 30, 59, K_RED);
    for (z = 22; z < 60; z += 7) vx_box(a + 4, 31, z, a + 9, 31, z + 3, K_BLACK);
  }
  for (z = 20; z < 58; z += 7) vx_box(52, 26, z, 59, 28, z + 3, K_SILVER);
  vx_box(27, 19, 22, 31, 27, 34, K_SILVER);
  vx_box(80, 19, 40, 84, 26, 56, K_GREY);
  for (z = 76; z < 135; ++z) { /* where his door was */
    for (y = 12; y < 40; ++y)
      for (x = 0; x < 13; ++x) vx_put(x, y, z, 0);
    vx_box(3, 11, z, 12, 11, z, K_LEATHER2);
    vx_put(12, 12, z, K_GREY);
  }
}
void car_lid(int lid, int inside) { /* it lies: across is x, away from its hinge z */
  static const int SIZE[LIDS][2] = {{66, 64}, {62, 53}, {24, 59}};
  const int w = SIZE[lid][0], l = SIZE[lid][1];
  int x, z;
  vx_new(w, 5, l);
  vx_sleek = 1;
  if (inside) {
    vx_box(1, 1, 1, w - 2, 1, l - 2, lid == LID_DOOR ? K_LEATHER2 : K_GREY);
    vx_box(1, 0, 1, w - 2, 0, 3, K_DGREY);
    vx_box(1, 0, l - 4, w - 2, 0, l - 2, K_DGREY);
    for (z = 4; z < l - 4; ++z) { /* its ribs, crosswise */
      const int at = 2 + (z - 2) * (w - 8) / (l - 4);
      vx_box(at, 0, z, at + 3, 0, z, lid == LID_DOOR ? K_LEATHER : K_DGREY);
      if (lid != LID_DOOR) vx_box(w - 4 - at, 0, z, w - 1 - at, 0, z, K_DGREY);
    }
    if (lid == LID_DOOR) vx_box(14, 0, 34, 17, 0, 46, K_BLACK);
    return;
  }
  vx_box(0, 2, 0, w - 1, 2, l - 1, K_WHITE);
  vx_box(1, 3, 1, w - 2, 3, l - 2, K_WHITE);
  if (lid == LID_ENGINE)
    for (z = 6; z < l - 6; ++z)
      if (z % 6 < 3) vx_box(3, 3, z, w - 4, 3, z, K_BLACK);
  if (lid == LID_DOOR)
    for (x = 5; x < 15; x += 3) vx_box(x, 3, 4, x + 1, 3, l - 4, K_BLACK); /* its strakes */
}
void car_crew(void) { /* the two of them, in the car's own grid: they do not always stay in it */
  int side, z;
  vx_new(112, 68, 224);
  vx_sleek = 1;
  for (side = 0; side < 2; ++side) {
    const int m = side ? 76 : 35;
    person(m, 23, 87, side ? K_WHITE : K_NAVY, side ? K_BLOND : K_HAIR);
    vx_box(m - 7, 23, 92, m - 2, 27, 114, side ? K_PINK : K_NAVY);
    vx_box(m + 1, 23, 92, m + 6, 27, 114, side ? K_PINK : K_NAVY);
    if (!side)
      for (z = 88; z < 110; ++z) { /* his hands at the wheel */
        const int h = z > 104 ? K_SKIN : K_NAVY, up = 31 + (z - 88) / 5, in = (z - 88) / 7;
        vx_box(m - 11 + in, up, z, m - 8 + in, up + 3, z, h);
        vx_box(m + 7 - in, up, z, m + 10 - in, up + 3, z, h);
      }
  }
}
void car_figure(int woman, int sits) { /* one of the two on their own: in the air, or on the ground; they look away from the viewer */
  const int shirt = woman ? K_PINK : K_NAVY, legs = woman ? K_SKIN : K_WHITE, shoe = woman ? K_RED : K_DRED, hair = woman ? K_BLOND : K_HAIR;
  const float low = sits ? (woman ? 8.0f : 4.5f) : 24.0f, z0 = sits ? (woman ? 16.0f : 14.0f) : 20.0f, lean = sits && !woman ? -5.0f : 1.0f,
              ny = low + 14.0f, nz = z0 + lean, hy = ny + 8.0f, hz = nz + (sits && !woman ? 1.0f : 1.5f);
  int side;
  vx_new(48, 56, 44);
  vx_sleek = 1;
  for (side = -1; side < 2; side += 2) {
    const float s = (float)side, x = 24.0f + 3.6f * s;
    if (!sits) { /* arms and legs all over the place */
      vx_limb(x, low, z0, x + 5.0f * s, low - 8.0f, z0 + 7.0f * s + 3.0f, 4.0f, 3.2f, legs);
      vx_limb(x + 5.0f * s, low - 8.0f, z0 + 7.0f * s + 3.0f, x + 7.0f * s, low - 18.0f, z0 + 2.0f * s, 3.2f, 2.4f, legs);
      vx_limb(x + 7.0f * s, low - 19.0f, z0 + 2.0f * s, x + 7.0f * s, low - 20.0f, z0 + 2.0f * s + 3.0f, 2.6f, 2.4f, shoe);
      vx_limb(24.0f + 6.5f * s, ny - 1.0f, nz, 24.0f + 13.0f * s, ny + 4.0f, nz + 4.0f, 2.8f, 2.4f, woman ? K_SKIN : shirt);
      vx_limb(24.0f + 13.0f * s, ny + 4.0f, nz + 4.0f, 24.0f + 17.0f * s, ny + 13.0f, nz + 3.0f, 2.3f, 2.2f, K_SKIN);
    } else if (woman) { /* she kneels, her hands in her lap */
      vx_limb(x, low - 1.0f, z0, x + 1.5f * s, 4.0f, z0 + 12.0f, 4.0f, 3.2f, legs);
      vx_limb(x + 1.5f * s, 3.4f, z0 + 12.0f, x + 3.0f * s, 3.0f, z0 - 4.0f, 3.0f, 2.4f, legs);
      vx_limb(x + 3.0f * s, 2.8f, z0 - 5.0f, x + 3.0f * s, 2.8f, z0 - 8.0f, 2.4f, 2.0f, shoe);
      vx_limb(24.0f + 6.5f * s, ny - 1.0f, nz, 24.0f + 8.0f * s, ny - 9.0f, nz + 2.0f, 2.7f, 2.2f, K_SKIN);
      vx_limb(24.0f + 8.0f * s, ny - 9.0f, nz + 2.0f, 24.0f + 3.0f * s, low + 2.0f, z0 + 8.0f, 2.2f, 2.0f, K_SKIN);
    } else { /* he sits, leaning back on his hands, his knees up */
      vx_limb(x, low, z0, x + 2.0f * s, 14.0f - 2.0f * s, z0 + 13.0f, 4.0f, 3.2f, legs);
      vx_limb(x + 2.0f * s, 14.0f - 2.0f * s, z0 + 13.0f, x + 2.5f * s, 3.0f, z0 + 21.0f, 3.2f, 2.4f, legs);
      vx_limb(x + 2.5f * s, 2.4f, z0 + 21.0f, x + 3.0f * s, 2.4f, z0 + 25.0f, 2.4f, 2.0f, shoe);
      vx_limb(24.0f + 6.5f * s, ny - 1.0f, nz, 24.0f + 10.0f * s, ny - 8.0f, nz - 3.0f, 2.8f, 2.4f, shirt);
      vx_limb(24.0f + 10.0f * s, ny - 8.0f, nz - 3.0f, 24.0f + 11.0f * s, 2.2f, nz - 3.0f, 2.2f, 2.0f, K_SKIN);
    }
  }
  vx_limb(24.0f, low, z0, 24.0f, low + 3.0f, z0, 6.2f, 5.6f, woman ? K_NAVY : legs);
  vx_limb(21.0f, low + 5.0f, z0 + 0.3f * lean, 21.5f, ny - 1.0f, nz, 4.4f, 5.0f, shirt);
  vx_limb(27.0f, low + 5.0f, z0 + 0.3f * lean, 26.5f, ny - 1.0f, nz, 4.4f, 5.0f, shirt);
  vx_limb(24.0f, ny, nz, 24.0f, ny + 4.0f, nz + 0.5f, 2.4f, 2.4f, K_SKIN);
  vx_limb(24.0f, hy + 0.8f, hz - 0.8f, 24.0f, hy + 1.6f, hz - 0.8f, 6.0f, 6.0f, hair);
  if (woman) vx_limb(24.0f, hy, hz - 3.0f, 24.0f, hy - 9.0f, hz - 4.5f, 5.2f, 3.4f, hair);
  vx_limb(24.0f, hy - 0.8f, hz + 1.6f, 24.0f, hy, hz + 1.6f, 4.9f, 4.9f, K_SKIN);
}
void car_wheel(void) { /* five broad spokes, the hub in the middle */
  int side, y, z;
  vx_new(16, 38, 38);
  vx_sleek = 1;
  round_(1, 14, 19.0f, 19.0f, 18.9f, 0.0f, K_BLACK);
  round_(0, 15, 19.0f, 19.0f, 17.8f, 0.0f, K_BLACK);
  for (side = 0; side < 2; ++side) {
    const int o = side ? 15 : 0, in = side ? -1 : 1;
    round_(o, o, 19.0f, 19.0f, 13.6f, 0.0f, 0);
    round_(o + in, o + in, 19.0f, 19.0f, 13.6f, 0.0f, K_DGREY);
    for (y = 0; y < 38; ++y)
      for (z = 0; z < 38; ++z) {
        const float a = (float)y - 18.5f, b = (float)z - 18.5f, d = vx_sqrt(a * a + b * b);
        int k, spoke = d > 11.6f || d < 4.6f;
        if (d > 13.6f) continue;
        for (k = 0; k < 5; ++k) {
          const float t = (float)k * 1.2566371f, along = a * vx_cos(t) + b * vx_sin(t), off = vx_abs(b * vx_cos(t) - a * vx_sin(t));
          if (along > 0.0f && off < 2.9f) spoke = 1;
        }
        if (spoke) vx_put(o, y, z, d < 2.4f ? K_YELLOW : K_SILVER);
      }
  }
}
void car_hair(int k) { /* what the wind does with it; three locks */
  int i, j, x, y;
  vx_new(26, 26, 24);
  vx_sleek = 1;
  for (j = 0; j < 3; ++j)
    for (i = 0; i < 22; ++i) {
      const float t = (float)i / 22.0f, w = (3.9f - 2.7f * t) * (j == 1 ? 1.1f : 0.95f),
                  cx = 9.0f + 4.0f * (float)j + 1.2f * t * vx_sin(t * 5.0f + (float)(k * 3 + j * 2)),
                  cy = 12.0f + (j == 1 ? 1.0f : 0.0f) - t * t * (k ? 1.5f : 3.5f) +
                       1.6f * t * vx_sin(t * 6.0f + (float)(j + k * 2)); /* over the head rest */
      for (y = 0; y < 26; ++y)
        for (x = 0; x < 26; ++x) {
          const float a = ((float)x + 0.5f - cx) / w, b = ((float)y + 0.5f - cy) / (w * 0.9f);
          if (a * a + b * b < 1.0f) vx_put(x, y, 23 - i, K_BLOND);
        }
    }
}

/* ---- traffic ---- */
typedef struct {
  int w, l, h;
  const Point *deck, *roof, *plan; /* the line of bonnet, belt and boot; that of the cabin above it; half the width */
  float lean;                      /* how much the cabin narrows for each block of height */
  float r1, r2;                    /* between these the roof; before and after them the rear window and the windscreen */
  float pane, foot;                /* half the rear window's width, where it begins */
  float wing, wing_at, wing_back;  /* the wings over the wheels rise so much, so far from the middle; the rear ones */
  float z0, z1, wheel;             /* the axles and the wheels' radius */
  float post;                      /* the door post */
} Form;
static void form(const Form *s) {
  int x, y, z;
  const float mid = (float)s->w * 0.5f;
  vx_new(s->w, s->h, s->l);
  vx_sleek = 1;
  for (z = 0; z < s->l; ++z) {
    const float f = (float)z + 0.5f, deck = curve(s->deck, f, 5.0f), roof = s->roof ? curve(s->roof, f, 6.0f) : 0.0f,
                plan = curve(s->plan, f, 5.0f), front = hump(f, s->z1, 40.0f), back = hump(f, s->z0, 40.0f), nose = f - (float)s->l + 8.0f,
                tail = 7.0f - f;
    for (y = 5; y < s->h; ++y)
      for (x = 0; x < s->w; ++x) {
        const float ax = vx_abs((float)x + 0.5f - mid), fy = (float)y + 0.5f, wing = 1.0f - vx_smooth(0.0f, 13.0f, vx_abs(ax - s->wing_at)),
                    top = deck + (s->wing * front + s->wing_back * back) * wing, high = over(fy - 18.0f) / (deck - 17.0f),
                    low = over(11.0f - fy), edge = over(fy - top + 4.5f), belt = plan - 2.6f;
        int c = 0;
        if (fy <= top && ax <= plan + 1.4f * (front + back) - high * high * 2.6f - low * low * 0.07f - edge * edge * 0.12f) {
          const float bulge = (fy - 20.0f) * (fy - 20.0f) * 0.012f;
          if (nose > 0.0f && nose > 8.0f - bulge) continue;
          if (tail > 0.0f && tail > 7.0f - bulge * 0.7f) continue;
          c = y < 9 ? K_BLACK : K_PAINT;
        } else if (fy > deck && fy <= roof) {
          const float up = fy - deck, crown = over(fy - roof + 6.0f), half = belt - up * s->lean - crown * crown * 0.13f, below = roof - fy;
          if (ax <= half) {
            const int slope = f < s->r1 || f > s->r2, high_ = fy > (float)s->h - 7.0f, flank = ax > half - 3.0f;
            c = K_PAINT;
            if (up > 1.5f && !high_) {
              if (slope && below < 5.0f && ax < half - 4.5f && (f > s->r2 || (ax < s->pane && fy > s->foot))) c = K_PANE;
              if (flank && below > 5.0f && vx_abs(f - s->post) > 1.6f && f > s->r1 - 34.0f) c = K_PANE;
            }
          }
        }
        if (c) vx_put(x, y, z, c);
      }
  }
}
static void seams(int z0, int z1, int y0, int y1) {
  int y;
  for (y = y0; y < y1; ++y) {
    if (vx_abs((float)z0) > 0.0f) on_side(y, z0, 0, K_PAINT2);
    on_side(y, z1, 0, K_PAINT2);
  }
}
static void plate(int y) {
  const int m = vx_w / 2;
  on_face(m - 10, y, m + 9, y + 6, 0, 1, K_WHITE);
  on_face(m - 7, y + 2, m + 6, y + 4, 0, 1, K_NAVY);
}
static void mirrors(int y, int z, int c) {
  vx_box(0, y, z, 5, y + 5, z + 3, c);
  vx_box(vx_w - 6, y, z, vx_w - 1, y + 5, z + 3, c);
}
void car_coupe(void) { /* low and long, a fastback with four round lamps */
  static const Point deck[] = {{0, 35}, {8, 38}, {60, 36}, {130, 34}, {160, 31}, {186, 22}, {196, 18}, {-1, 0}},
                     roof[] = {{0, 0}, {14, 34}, {30, 42}, {70, 56}, {98, 58}, {112, 54}, {136, 32}, {150, 10}, {196, 0}, {-1, 0}},
                     plan[] = {{0, 38}, {14, 41}, {50, 41}, {90, 39}, {150, 41}, {176, 39}, {196, 32}, {-1, 0}};
  static const Form s = {84, 196, 60, deck, roof, plan, 0.52f, 72.0f, 106.0f, 26.0f, 41.0f, 5.0f, 32.0f, 3.0f, 38.0f, 156.0f, 14.0f, 78.0f};
  int k;
  form(&s);
  tyres(38.0f, 156.0f, 14.0f, 13, K_SILVER);
  seams(72, 124, 12, 34);
  both(4, 22, 41, 31, 0, 2, K_BLACK);
  for (k = 0; k < 2; ++k) {
    face_disc(11.0f + 11.0f * (float)k, 26.5f, 0, 4.4f, K_TAIL);
    face_disc(73.0f - 11.0f * (float)k, 26.5f, 0, 4.4f, K_TAIL);
  }
  plate(13);
  both(3, 6, 41, 9, 0, 1, K_DGREY);
  both(12, 11, 41, 15, 1, 2, K_BLACK);
  both(9, 17, 20, 20, 1, 1, K_HEAD);
  for (k = 14; k < 26; k += 3) on_side(k, 60, 1, K_BLACK), on_side(k, 61, 1, K_BLACK), on_side(k, 62, 1, K_BLACK);
  mirrors(36, 120, K_PAINT);
}
void car_flatsix(void) { /* round, its engine behind the rear axle: a long slope, a wing on it, one red band of lamps */
  static const Point deck[] = {{0, 28}, {10, 34}, {40, 39}, {130, 38}, {160, 34}, {184, 25}, {194, 20}, {-1, 0}},
                     roof[] = {{0, 0}, {10, 32}, {34, 45}, {66, 61}, {92, 66}, {108, 63}, {134, 37}, {146, 10}, {194, 0}, {-1, 0}},
                     plan[] = {{0, 34}, {16, 41}, {50, 42}, {84, 38}, {150, 40}, {176, 37}, {194, 28}, {-1, 0}};
  static const Form s = {86, 194, 68, deck, roof, plan, 0.44f, 72.0f, 104.0f, 24.0f, 47.0f, 6.5f, 32.0f, 3.0f, 38.0f, 156.0f, 15.0f, 84.0f};
  int k, x, z;
  form(&s);
  tyres(38.0f, 156.0f, 15.0f, 15, K_SILVER);
  seams(74, 124, 12, 38);
  for (z = 4; z < 28; ++z) { /* the wing */
    const int in = z > 20 ? z - 20 : z < 7 ? 7 - z : 0, y = 39 + (28 - z) / 6;
    vx_box(17 + in, y, z, 68 - in, y + 2, z, z < 9 || in ? K_BLACK : K_PAINT);
  }
  for (z = 12; z < 25; z += 3)
    for (x = 31; x < 55; ++x) on_top(x, z, 1, K_BLACK);
  both(4, 24, 42, 30, 0, 1, K_TAIL);
  both(9, 24, 14, 30, 0, 1, K_ORANGE);
  both(3, 11, 42, 19, 0, 1, K_BLACK);
  plate(14);
  both(3, 6, 42, 9, 0, 1, K_DGREY);
  pipe_(62.0f, 7.5f, 2.6f, K_SILVER);
  both(5, 9, 42, 14, 1, 1, K_BLACK);
  for (k = 0; k < 2; ++k) { /* round lamps at the wings' ends */
    face_disc(k ? 69.0f : 17.0f, 24.0f, 193, 6.4f, K_SILVER);
    face_disc(k ? 69.0f : 17.0f, 24.0f, 193, 5.2f, K_HEAD);
  }
  mirrors(40, 120, K_PAINT);
}
void car_roadster(void) { /* open, with the hood folded down and two people in it */
  static const Point deck[] = {{0, 33}, {8, 37}, {50, 38}, {124, 36}, {160, 33}, {184, 25}, {194, 20}, {-1, 0}},
                     plan[] = {{0, 37}, {14, 41}, {50, 41}, {90, 38}, {150, 41}, {176, 38}, {194, 31}, {-1, 0}};
  static const Form s = {84, 194, 62, deck, NULL, plan, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 5.0f, 31.0f, 3.5f, 38.0f, 156.0f, 14.0f, 0.0f};
  int x, y, z, k;
  form(&s);
  tyres(38.0f, 156.0f, 14.0f, 13, K_SILVER);
  seams(66, 120, 12, 36);
  vx_box(11, 16, 64, 72, 60, 116, 0);
  vx_box(11, 14, 64, 72, 15, 116, K_BLACK);
  for (z = 50; z < 64; ++z) /* the folded hood */
    for (x = 12; x < 72; ++x) {
      const float a = vx_abs((float)x - 41.5f) / 30.0f, b = ((float)z - 57.0f) / 7.0f;
      for (y = 36; (float)y < 37.0f + 6.0f * (1.0f - b * b) * (1.0f - a * a * a * a); ++y) vx_put(x, y, z, K_CREAM);
    }
  vx_box(11, 16, 108, 72, 34, 118, K_BLACK);
  for (k = 0; k < 2; ++k) {
    const int m = k ? 57 : 26;
    vx_box(m - 11, 16, 66, m + 10, 40, 71, K_CREAM);
    vx_box(m - 11, 16, 72, m + 10, 20, 92, K_CREAM);
    person(m, 21, 73, k ? K_CREAM : K_ORANGE, k ? K_TRUNK2 : K_HAIR);
  }
  for (y = 34; y < 54; ++y)
    for (x = 8; x < 76; ++x) {
      const float ax = vx_abs((float)x + 0.5f - 42.0f), up = (float)y - 34.0f, half = 33.5f - up * 0.24f;
      const int zz = (int)(124.0f - up * 0.95f - 8.0f * ax * ax / (half * half)), rim = ax > half - 2.5f || y > 51 || y < 36;
      if (ax <= half) vx_put(x, y, zz, rim ? K_SILVER : K_GLASS);
    }
  both(5, 23, 20, 29, 0, 1, K_TAIL);
  both(21, 23, 25, 29, 0, 1, K_WHITE);
  both(2, 13, 42, 17, 0, 1, K_SILVER);
  plate(18);
  both(3, 6, 42, 9, 0, 1, K_DGREY);
  both(2, 11, 42, 14, 1, 1, K_SILVER);
  both(22, 15, 41, 20, 1, 2, K_BLACK);
  face_disc(13.0f, 21.0f, 193, 4.8f, K_HEAD);
  face_disc(71.0f, 21.0f, 193, 4.8f, K_HEAD);
  mirrors(37, 112, K_SILVER);
}
static float arch_(float f, float at, float reach, float high) { /* the round of a wing over its wheel */
  const float t = (f - at) / reach;
  return t > -1.0f && t < 1.0f ? high * vx_sqrt(1.0f - t * t) : 0.0f;
}
void car_beetle(void) { /* a dome, four round wings standing off it, running boards between them */
  static const Point top[] = {{0, 10},   {5, 24},   {16, 40},  {34, 55},  {60, 70},  {84, 77},  {104, 76},
                              {116, 70}, {134, 48}, {146, 45}, {164, 39}, {178, 27}, {184, 12}, {-1, 0}},
                     plan[] = {{0, 13}, {8, 21}, {30, 30}, {60, 33}, {120, 33}, {150, 26}, {172, 18}, {184, 11}, {-1, 0}};
  const int W = 84, L = 184;
  int x, y, z, k;
  vx_new(W, 80, L);
  vx_sleek = 1;
  for (z = 0; z < L; ++z) {
    const float f = (float)z + 0.5f, roof = curve(top, f, 5.0f), p = curve(plan, f, 5.0f),
                cabin = vx_smooth(20.0f, 60.0f, f) * (1.0f - vx_smooth(116.0f, 134.0f, f)), w0 = arch_(f, 36.0f, 31.0f, 36.0f),
                w1 = arch_(f, 148.0f, 30.0f, 35.0f), wing = vx_max(w0, w1);
    for (y = 6; y < 80; ++y)
      for (x = 0; x < W; ++x) {
        const float ax = vx_abs((float)x + 0.5f - 42.0f), fy = (float)y + 0.5f, up = over(fy - 40.0f), crown = over(fy - roof + 13.0f),
                    body = p + 1.5f - over(24.0f - fy) * 0.12f - up * 0.10f - up * up * 0.0085f - crown * crown * 0.055f -
                           (1.0f - cabin) * over(fy - 24.0f) * 0.12f;
        int c = 0;
        if (fy <= roof && ax <= body) {
          const float below = roof - fy;
          c = K_PAINT;
          if (fy > 47.0f && fy < 70.0f) {
            if (f > 114.0f && below < 6.0f && ax < body - 3.5f && fy < 68.0f && fy > 49.0f) c = K_PANE; /* before */
            if (f < 62.0f && below < 6.0f && ax < 15.0f && fy > 53.0f && fy < 67.0f) c = K_PANE;        /* behind */
            if (ax > body - 3.0f && below > 6.0f && f > 50.0f && f < 124.0f && vx_abs(f - 80.0f) > 1.8f && fy > 48.5f)
              c = K_PANE; /* beside */
          }
        } else if (ax > 14.0f) { /* a wing: round across as well as along */
          const float out = (ax - 26.0f) / 15.5f, h = wing * (out < 0.0f ? 1.0f : vx_sqrt(vx_max(1.0f - out * out * out * out, 0.0f)));
          if (fy <= h && ax < 41.6f && fy > 8.0f) c = K_PAINT;
          else if (f > 58.0f && f < 124.0f && fy > 9.0f && fy < 13.0f && ax < 39.0f) c = K_BLACK;
        }
        if (c) vx_put(x, y, z, c);
      }
  }
  tyres(36.0f, 148.0f, 15.0f, 11, K_CREAM);
  seams(80, 122, 14, 46);
  for (z = 5; z < 20; z += 2)
    for (x = 34; x < 50; ++x)
      if (z > 11) on_top(x, z + 14, 1, K_BLACK); /* the vents under the rear window */
  for (x = 25; x < 59; ++x) on_top(x, 27, 0, K_PAINT2);
  for (k = 0; k < 2; ++k) {
    const float a = k ? 73.0f : 11.0f;
    face_disc(a, 24.0f, 0, 4.6f, K_SILVER);
    face_disc(a, 24.0f, 0, 3.9f, K_TAIL);
    face_disc(k ? 68.0f : 16.0f, 27.0f, 183, 6.0f, K_SILVER);
    face_disc(k ? 68.0f : 16.0f, 27.0f, 183, 5.0f, K_HEAD);
  }
  for (x = 3; x < 81; ++x) { /* the bumpers, bowed */
    const float a = vx_abs((float)x - 41.5f) / 39.0f;
    const int q = (int)(7.0f * a * a);
    vx_box(x, 12, q, x, 15, q + 1, K_SILVER);
    vx_box(x, 12, 182 - q, x, 15, 183 - q, K_SILVER);
  }
  on_face(33, 21, 50, 27, 0, 1, K_WHITE);
  on_face(36, 23, 47, 25, 0, 1, K_NAVY);
  pipe_(35.0f, 8.5f, 2.3f, K_SILVER);
  pipe_(49.0f, 8.5f, 2.3f, K_SILVER);
  mirrors(46, 122, K_SILVER);
}
