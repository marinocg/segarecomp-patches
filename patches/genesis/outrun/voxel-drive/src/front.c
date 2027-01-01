#include "src/front.h"
#include "src/voxel.h"

/* ---- letters ---- */
static const char NAMES[FRONT_GLYPHS + 1] = "ABCDEGHILMNOPRSTUVWZ~> ";
static const uint8_t LETTER[FRONT_GLYPHS][7] = {
    {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
    {31, 16, 16, 30, 16, 16, 31}, {14, 17, 16, 23, 17, 17, 14}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14},
    {16, 16, 16, 16, 16, 16, 31}, {17, 27, 21, 21, 17, 17, 17}, {17, 25, 25, 21, 19, 19, 17}, {14, 17, 17, 17, 17, 17, 14},
    {30, 17, 17, 30, 16, 16, 16}, {30, 17, 17, 30, 20, 18, 17}, {14, 17, 16, 14, 1, 17, 14},  {31, 4, 4, 4, 4, 4, 4},
    {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},  {17, 17, 17, 21, 21, 27, 17}, {31, 1, 2, 4, 8, 16, 31},
    {4, 6, 5, 4, 12, 28, 8},      {4, 6, 31, 31, 6, 4, 0},      {0, 0, 0, 0, 0, 0, 0}};
int front_letter(char c) {
  int k;
  for (k = 0; k < FRONT_GLYPHS - 1; ++k)
    if (NAMES[k] == c) return FRONT_LETTERS + k;
  return -1;
}
static void letter(int k) { /* 3 x 4 blocks a dot, with a black edge behind it */
  int row, dot, x, y, a, b;
  vx_new(19, 32, 6);
  for (row = 0; row < 7; ++row)
    for (dot = 0; dot < 5; ++dot)
      if ((LETTER[k][row] >> (4 - dot)) & 1) vx_box(2 + dot * 3, 26 - row * 4, 0, 4 + dot * 3, 29 - row * 4, 3, K_WHITE);
  for (row = 0; row < 6; ++row) /* steps that touch only at a corner are filled a little */
    for (dot = 0; dot < 4; ++dot) {
      const int p = (LETTER[k][row] >> (4 - dot)) & 1, q = (LETTER[k][row] >> (3 - dot)) & 1, r = (LETTER[k][row + 1] >> (4 - dot)) & 1,
                s = (LETTER[k][row + 1] >> (3 - dot)) & 1, cx = 5 + dot * 3, cy = 25 - row * 4;
      if (p && s && !q && !r) {
        vx_box(cx, cy + 1, 0, cx, cy + 1, 3, K_WHITE);
        vx_box(cx - 1, cy, 0, cx - 1, cy, 3, K_WHITE);
      }
      if (q && r && !p && !s) {
        vx_box(cx - 1, cy + 1, 0, cx - 1, cy + 1, 3, K_WHITE);
        vx_box(cx, cy, 0, cx, cy, 3, K_WHITE);
      }
    }
  for (y = 0; y < 32; ++y)
    for (x = 0; x < 19; ++x) {
      int near_ = 0;
      for (b = -2; b <= 2; ++b)
        for (a = -2; a <= 2; ++a) near_ |= a * a + b * b < 7 && vx_at(x + a, y + b, 0) == K_WHITE;
      if (near_) vx_box(x, y, 2, x, y, 5, K_BLACK);
    }
  for (y = 0; y < 32; ++y)
    for (x = 0; x < 19; ++x)
      if (vx_at(x, y, 0) == K_WHITE) vx_box(x, y, 2, x, y, 3, K_WHITE);
}

/* ---- the badge of the title: a bay in the evening, in an oval ---- */
#define BADGE_W 176
#define BADGE_H 96
static void stem(const float *at, int n, float r, float z, int off, int c) { /* a stroke through points */
  int k;
  for (k = 0; k + 1 < n; ++k) vx_limb(at[2 * k] - (float)off, at[2 * k + 1], z, at[2 * k + 2] - (float)off, at[2 * k + 3], z, r, r, c);
}
static void badge(int right) {
  static const int SKY[5] = {K_ROSE, K_ROSE2, K_ROSE3, K_ROSE4, K_ROSE4};
  static const float TRUNK[] = {17, 13, 17, 26, 20, 40, 25, 52, 32, 64, 39, 73};
  const int off = right ? BADGE_W / 2 : 0;
  int x, y, k;
  vx_new(BADGE_W / 2, BADGE_H, 16);
  for (y = 0; y < BADGE_H; ++y)
    for (x = off; x < off + BADGE_W / 2; ++x) {
      const float dx = ((float)x + 0.5f - 88.0f) / 87.0f, dy = ((float)y + 0.5f - 48.0f) / 47.5f, e = dx * dx + dy * dy, fx = (float)x,
                  fy = (float)y;
      const float beach = 25.0f - (fx - 34.0f) * (fx - 34.0f) * 0.0030f + 1.5f * vx_sin(fx * 0.16f),
                  shore = fx > 60.0f ? 16.0f - (fx - 88.0f) * (fx - 88.0f) * 0.004f : -99.0f;
      int c, z = 9;
      if (e > 1.0f) continue;
      if (e > 0.945f) {
        vx_box(x - off, y, 5, x - off, y, 15, K_WHITE);
        continue;
      }
      if (fy < beach || fy < shore) {
        c = fy < beach - 7.0f || fy < shore - 6.0f ? K_DUNE : K_SAND;
        z = 7;
      } else if (fy < 56.0f) {
        const float w = vx_noise(fx * 0.09f, fy * 0.7f);
        c = fy > 54.0f ? K_WHITE : w > 0.63f ? K_FOAM : fy > 38.0f ? K_SEA1 : K_SEA2;
        z = w > 0.63f ? 8 : 9;
      } else { /* the evening, and a cloud over the water */
        const float a = (fx - 104.0f) / 24.0f, b = (fx - 118.0f) / 17.0f, d = (fx - 90.0f) / 20.0f;
        const float top =
            vx_max(vx_max(1.0f - a * a, 0.0f) * 26.0f, vx_max(vx_max(1.0f - b * b, 0.0f) * 19.0f, vx_max(1.0f - d * d, 0.0f) * 14.0f));
        c = SKY[(int)vx_clamp((fy - 56.0f + 2.0f * vx_sin(fx * 0.4f)) / 8.5f, 0.0f, 4.0f)];
        if (fy - 56.0f < top + 2.0f * vx_noise(fx * 0.3f, 3.0f)) {
          c = K_WHITE;
          z = 8;
        }
      }
      vx_box(x - off, y, z, x - off, y, 14, c);
    }
  if (right) return;
  stem(TRUNK, 6, 3.3f, 5.0f, 0, K_TRUNK);
  for (y = 13; y < 76; y += 4)
    for (x = 8; x < 50; ++x)
      for (k = 0; k < 9; ++k)
        if (vx_at(x, y, k) == K_TRUNK) vx_put(x, y, k, K_TRUNK2);
  for (k = 0; k < 11; ++k) {
    const float a = 0.25f + (float)k * 0.60f, len = 19.0f + 4.0f * vx_rnd(k, 5);
    float t;
    for (t = 0.0f; t < 1.0f; t += 0.02f) {
      const float px = 39.0f + vx_cos(a) * len * t * 1.15f, py = 75.0f + vx_sin(a) * len * t * 0.55f + 6.0f * t - 17.0f * t * t;
      const int w = t < 0.15f ? 1 : t < 0.8f ? 3 : 1;
      int s;
      for (s = 0; s <= w; ++s)
        vx_box(vx_floor(px), vx_floor(py) - s, 1 + k % 5, vx_floor(px) + 1, vx_floor(py) - s, 2 + k % 5,
               s == 0                   ? K_LEAF3
               : ((int)(t * 16.0f) & 1) ? K_LEAF
                                        : K_LEAF2);
    }
  }
}
/* the name in brush strokes, leaning forward */
#define LEAN 0.24f
static void stroke(const float *at, int n, float r) {
  int k, pass;
  for (pass = 0; pass < 2; ++pass)
    for (k = 0; k + 1 < n; ++k) {
      const float x0 = at[2 * k] + LEAN * at[2 * k + 1], x1 = at[2 * k + 2] + LEAN * at[2 * k + 3];
      if (pass == 0) vx_limb(x0 + 1.0f, at[2 * k + 1] - 1.0f, 11.0f, x1 + 1.0f, at[2 * k + 3] - 1.0f, 11.0f, r + 2.6f, r + 2.6f, K_BLACK);
      else vx_limb(x0, at[2 * k + 1], 6.0f, x1, at[2 * k + 3], 6.0f, r, r, K_WHITE);
    }
}
static void brush_colours(void) { /* green above, white, and the pink of the evening below */
  static const int C[8] = {K_BRUSH0, K_BRUSH1, K_BRUSH2, K_WHITE, K_BRUSH3, K_BRUSH4, K_LEAFY, K_LEAFY};
  int x, y, z;
  for (z = 0; z < vx_l; ++z)
    for (y = 0; y < vx_h; ++y)
      for (x = 0; x < vx_w; ++x)
        if (vx_grid[z][y][x] == K_WHITE)
          vx_grid[z][y][x] = (uint8_t)C[(int)vx_clamp(((float)y + 1.5f * vx_sin((float)x * 0.25f)) / 9.0f, 0.0f, 7.0f)];
}
static void name(int run) {
  static const float O[] = {27, 62, 15, 58, 8, 46, 7, 30, 11, 16, 20, 9, 31, 12, 39, 24, 41, 40, 36, 54, 27, 62, 38, 66, 48, 62},
                     U1[] = {54, 40, 52, 24, 54, 12, 61, 8, 69, 13, 73, 24}, U2[] = {74, 40, 73, 20, 76, 10, 82, 11},
                     T1[] = {92, 58, 89, 36, 88, 18, 92, 9, 100, 11}, T2[] = {80, 41, 104, 43}, R1[] = {14, 8, 17, 34, 18, 58},
                     R2[] = {5, 52, 14, 61, 30, 64, 42, 59, 44, 47, 37, 37, 20, 33}, R3[] = {29, 35, 38, 20, 47, 9, 55, 10},
                     V1[] = {61, 40, 59, 24, 61, 12, 67, 8, 74, 13, 78, 24}, V2[] = {79, 40, 78, 20, 81, 10, 86, 11},
                     N1[] = {92, 40, 91, 24, 91, 9}, N2[] = {92, 27, 98, 37, 105, 38, 108, 29, 107, 15, 111, 9, 117, 11};
  vx_new(128, 74, 18);
  if (run) {
    stroke(R1, 3, 5.2f);
    stroke(R2, 7, 4.4f);
    stroke(R3, 4, 5.0f);
    stroke(V1, 6, 3.9f);
    stroke(V2, 4, 3.9f);
    stroke(N1, 3, 3.9f);
    stroke(N2, 7, 3.9f);
  } else {
    stroke(O, 13, 4.8f);
    stroke(U1, 6, 3.9f);
    stroke(U2, 4, 3.9f);
    stroke(T1, 5, 4.0f);
    stroke(T2, 2, 3.0f);
  }
  brush_colours();
}

/* ---- the inside of the car, a block for each dot of the original: X to the right from the left of its picture, Y down ---- */
#define FLOOR 240
static int from_x;
static void part(int x0, int y0, int x1, int y1, int z0, int z1, int c) {
  vx_box(x0 - from_x, FLOOR - 1 - y1, z0, x1 - from_x, FLOOR - 1 - y0, z1, c);
}
static void dial(int cx, int cy, int r, int z, float needle) {
  int x, y, k;
  for (y = -r - 2; y <= r + 2; ++y)
    for (x = -r - 2; x <= r + 2; ++x) {
      const int e = x * x + y * y;
      if (e <= r * r) part(cx + x, cy + y, cx + x, cy + y, z, z + 1, K_BLACK);
      else if (e <= (r + 2) * (r + 2)) part(cx + x, cy + y, cx + x, cy + y, z - 2, z + 1, K_SILVER);
    }
  for (k = 0; k < 11; ++k) {
    const float a = 3.9f - (float)k * 0.47f;
    const int px = cx + vx_floor(vx_cos(a) * ((float)r - 1.5f) + 0.5f), py = cy - vx_floor(vx_sin(a) * ((float)r - 1.5f) + 0.5f);
    part(px, py, px, py, z - 1, z, k > 8 ? K_RED : K_WHITE);
  }
  for (k = 0; k < r - 2; ++k) {
    const int px = cx + vx_floor(vx_cos(needle) * (float)k + 0.5f), py = cy - vx_floor(vx_sin(needle) * (float)k + 0.5f);
    part(px, py, px, py, z - 1, z, K_RED);
  }
  part(cx - 1, cy - 1, cx + 1, cy + 1, z - 2, z, K_GREY);
}
static void dials(void) {
  int k;
  from_x = -20;
  vx_new(124, 84, 48);
  part(-20, 164, 103, 239, 22, 47, K_LILAC2);
  part(-20, 158, 103, 172, 2, 47, K_LILAC); /* the hood over them */
  part(-20, 158, 103, 158, 1, 3, K_EDGE);
  part(-20, 158, 103, 158, 4, 47, K_LILAC3);
  part(-20, 172, 100, 172, 1, 6, K_EDGE);
  part(101, 158, 103, 214, 1, 24, K_LILAC2);
  part(100, 159, 100, 214, 1, 4, K_EDGE);
  part(-20, 173, 99, 211, 20, 22, K_DGREY);
  part(-20, 212, 103, 213, 1, 24, K_EDGE);
  part(-20, 214, 103, 239, 3, 24, K_LILAC2);
  dial(10, 193, 17, 17, 1.2f);
  dial(66, 191, 16, 17, 2.6f);
  dial(90, 201, 9, 17, 1.3f);
  part(34, 179, 41, 182, 17, 20, K_DRED);
  part(80, 175, 97, 179, 17, 20, K_DRED);
  part(86, 182, 97, 186, 17, 20, K_GREEN);
  for (k = 0; k < 2; ++k) {
    part(34, 186 + k * 9, 41, 193 + k * 9, 17, 20, K_GREEN);
    part(36, 188 + k * 9, 39, 191 + k * 9, 16, 17, K_LEAFY);
  }
  part(20, 206, 25, 210, 17, 20, K_SILVER);
}
static void radio(void) {
  int k, y;
  from_x = 104;
  vx_new(128, 80, 48);
  for (k = 0; k < 22; ++k) { /* the slope between the dials and the radio */
    part(104 + k, 163 + k / 6, 104 + k, 239, 2 + k / 2, 47, K_LILAC2);
    part(104 + k, 162 + k / 6, 104 + k, 162 + k / 6, 1 + k / 2, 47, K_LILAC3);
  }
  part(126, 172, 231, 239, 12, 47, K_LILAC);
  part(126, 166, 231, 239, 26, 47, K_LILAC2);
  part(124, 172, 126, 239, 11, 13, K_BLACK);
  part(126, 171, 231, 171, 11, 40, K_LILAC3);
  part(138, 178, 231, 206, 11, 12, K_LILAC2); /* the radio */
  part(138, 178, 231, 178, 10, 12, K_EDGE);
  part(138, 206, 231, 206, 10, 12, K_LILAC3);
  part(141, 181, 187, 193, 10, 12, K_BLACK);
  part(140, 180, 188, 180, 9, 12, K_GREY);
  part(146, 196, 183, 201, 10, 12, K_BLACK);
  part(140, 196, 143, 199, 9, 12, K_DRED);
  for (k = 0; k < 3; ++k) part(191 + k * 6, 182, 195 + k * 6, 186, 9, 12, K_WHITE);
  for (k = 0; k < 3; ++k) part(191 + k * 6, 196, 195 + k * 6, 199, 9, 12, K_DGREY);
  for (y = 212; y < 240; y += 5) { /* the vents */
    part(146, y, 231, y + 2, 14, 30, K_BLACK);
    part(146, y + 3, 231, y + 4, 9, 14, K_LILAC2);
  }
}
static void gloves(void) {
  from_x = 232;
  vx_new(120, 80, 48);
  part(232, 172, 239, 239, 12, 47, K_LILAC);
  part(232, 171, 239, 171, 11, 40, K_LILAC3);
  part(232, 178, 238, 206, 11, 12, K_LILAC2);
  part(240, 172, 243, 239, 13, 47, K_BLACK);
  part(244, 170, 351, 239, 10, 47, K_LILAC);
  part(244, 169, 351, 169, 9, 40, K_LILAC3);
  part(246, 186, 351, 186, 9, 10, K_BLACK); /* the lid */
  part(246, 187, 351, 188, 9, 10, K_LILAC3);
  part(246, 189, 351, 222, 9, 10, K_LILAC2);
  part(246, 212, 351, 212, 9, 10, K_BLACK);
  part(290, 189, 309, 194, 6, 10, K_BLACK);
  part(292, 192, 307, 193, 5, 7, K_GREY);
}
static void panel(void) {
  from_x = 0;
  vx_new(64, 80, 48);
  part(0, 170, 63, 239, 10, 47, K_LILAC);
  part(0, 169, 63, 169, 9, 40, K_LILAC3);
  part(0, 186, 63, 186, 9, 10, K_BLACK);
  part(0, 187, 63, 188, 9, 10, K_LILAC3);
  part(0, 212, 63, 212, 9, 10, K_BLACK);
}
static void steering_wheel(void) {
  int k;
  vx_new(128, 128, 16);
  for (k = 0; k < 40; ++k) {
    const float a = (float)k * 0.15708f, b = a + 0.15708f;
    vx_limb(64.0f + 57.0f * vx_cos(a), 64.0f + 57.0f * vx_sin(a), 8.0f, 64.0f + 57.0f * vx_cos(b), 64.0f + 57.0f * vx_sin(b), 8.0f, 5.6f,
            5.6f, K_BLACK);
  }
  for (k = 0; k < 96; ++k) { /* its seam */
    const float a = (float)k * 0.06545f;
    vx_put(vx_floor(64.0f + 52.5f * vx_cos(a)), vx_floor(64.0f + 52.5f * vx_sin(a)), 4, K_GREY);
  }
  for (k = 0; k < 3; ++k) {
    const float a = k == 0 ? 0.10f : k == 1 ? 3.04f : 4.712f, c = vx_cos(a), s = vx_sin(a);
    vx_limb(64.0f, 64.0f, 10.0f, 64.0f + 53.0f * c, 64.0f + 53.0f * s, 9.0f, 9.0f, 5.0f, K_SILVER);
    vx_limb(64.0f + 25.0f * c, 64.0f + 25.0f * s, 3.0f, 64.0f + 41.0f * c, 64.0f + 41.0f * s, 4.0f, 3.0f, 2.2f, K_DGREY);
  }
  vx_limb(64.0f, 64.0f, 9.0f, 64.0f, 64.0f, 9.5f, 15.0f, 15.0f, K_GREY);
  vx_limb(64.0f, 64.0f, 4.0f, 64.0f, 64.0f, 5.0f, 8.0f, 8.0f, K_BLACK);
  vx_box(61, 59, 0, 66, 68, 0, K_YELLOW);
}
#define JOINT(a, b) (float)((a) - 110), (float)(FLOOR + 20 - (b))
static void hand(void) {
  static const float KNUCKLE[4][2] = {{206, 183}, {211, 190}, {209, 198}, {203, 205}},
                     MID[4][2] = {{221, 174}, {227, 185}, {224, 197}, {215, 207}},
                     TIP[4][2] = {{233, 180}, {235, 191}, {230, 202}, {221, 211}};
  int k, x, y, z;
  vx_new(128, 104, 46);
  vx_limb(JOINT(112, 262), 17.0f, JOINT(172, 207), 17.0f, 17.0f, 9.5f, K_SKIN);
  vx_limb(JOINT(172, 207), 17.0f, JOINT(184, 199), 17.0f, 9.5f, 9.0f, K_SKIN);
  for (k = 0; k < 4; ++k) {
    const float r = k == 3 ? 3.4f : 4.3f;
    vx_limb(JOINT(178, 203), 17.0f, JOINT(KNUCKLE[k][0], KNUCKLE[k][1]), 14.5f, 8.0f, r + 1.3f, K_SKIN);
    vx_limb(JOINT(KNUCKLE[k][0], KNUCKLE[k][1]), 14.5f, JOINT(MID[k][0], MID[k][1]), 20.0f, r + 0.9f, r, K_SKIN);
    vx_limb(JOINT(MID[k][0], MID[k][1]), 20.0f, JOINT(TIP[k][0], TIP[k][1]), 34.0f, r, r - 0.9f, K_SKIN);
  }
  vx_limb(JOINT(182, 197), 18.0f, JOINT(198, 180), 22.0f, 6.5f, 5.0f, K_SKIN); /* the thumb */
  vx_limb(JOINT(198, 180), 22.0f, JOINT(213, 176), 34.0f, 5.0f, 3.8f, K_SKIN);
  for (k = 0; k < 3; ++k) /* between the fingers */
    for (z = 0; z < 46; ++z)
      for (y = 0; y < 104; ++y)
        for (x = 0; x < 128; ++x) {
          const float a = vx_mix(KNUCKLE[k][0], KNUCKLE[k + 1][0], 0.5f) - 110.0f,
                      b = 260.0f - vx_mix(KNUCKLE[k][1], KNUCKLE[k + 1][1], 0.5f), c = vx_mix(MID[k][0], MID[k + 1][0], 0.5f) - 110.0f,
                      d = 260.0f - vx_mix(MID[k][1], MID[k + 1][1], 0.5f), t = ((float)x - a) / (c - a),
                      h = (float)y + 0.5f - vx_mix(b, d, t);
          if (t > -0.2f && t < 1.3f && h > -0.7f && h < 0.7f && vx_grid[z][y][x] == K_SKIN) vx_grid[z][y][x] = K_SKIN2;
        }
}
static void knob(void) {
  int x, y;
  vx_new(24, 24, 12);
  for (y = 0; y < 24; ++y)
    for (x = 0; x < 24; ++x) {
      const int e = (2 * x - 23) * (2 * x - 23) + (2 * y - 23) * (2 * y - 23);
      if (e < 23 * 23) vx_box(x, y, 9, x, y, 11, K_DGREY);
      if (e < 18 * 18) vx_box(x, y, 0, x, y, 9, ((x + y) & 1) && e > 15 * 15 ? K_GREY : K_SILVER);
    }
  vx_box(11, 14, 0, 12, 20, 0, K_RED);
}
float front_make(int k) {
  switch (k) {
  case FRONT_BADGE_L:
  case FRONT_BADGE_R:
    badge(k == FRONT_BADGE_R);
    return 2.3f;
  case FRONT_OUT:
  case FRONT_RUN:
    name(k == FRONT_RUN);
    vx_sleek = 1;
    return 1.3f;
  case FRONT_DIALS:
    dials();
    break;
  case FRONT_RADIO:
    radio();
    break;
  case FRONT_GLOVES:
    gloves();
    break;
  case FRONT_PANEL:
    panel();
    break;
  case FRONT_WHEEL:
    steering_wheel();
    vx_sleek = 1;
    break;
  case FRONT_HAND:
    hand();
    vx_sleek = 1;
    break;
  case FRONT_KNOB:
    knob();
    break;
  default:
    letter(k - FRONT_LETTERS);
    break;
  }
  return 1.0f;
}
