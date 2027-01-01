/* How the game scrolls an act's backdrop for a camera, so that the second player's moves with theirs. For each line of the picture: the same words the game would put into its scroll table for that camera. What moves with
 * time (clouds, ripples) is where the running game has it. Included by src/coop.h; only reads work RAM. */
#ifndef SONIC2_BACKDROP_H
#define SONIC2_BACKDROP_H

#define R_BANDS 0xA800U      /* the game's scratch words for its scrolling: counters stay in here from frame to frame */
#define R_BACK 0xEE08U       /* the backdrop's camera, 16.16 */
#define R_BACK_Y 0xEE0CU
#define R_BACK2 0xEE10U      /* a second one, for the lower part of Chemical Plant's */
#define R_BACK_FINE 0xF672U  /* Aquatic Ruin's, before it is rounded */
#define R_SHAKING 0xEEBCU    /* the ground moves: the backdrop is part of it */
#define R_FRAMES 0xFE0FU

typedef struct Backdrop { int y; int16_t hs[LINES]; } Backdrop;   /* the backdrop's first row, and each line's scroll */

static int back_ripple(int i) {
  static const uint8_t k[32] = {1, 2, 1, 3, 1, 2, 2, 1, 2, 3, 1, 2, 1, 2, 0, 0, 2, 0, 3, 2, 2, 3, 2, 2, 1, 3, 0, 0, 1, 0, 1, 3};
  return k[i & 31];
}
static int back_asr(int v, int n) { return floor_div(v, 1 << n); }
static int back_word(int v) { return s16((uint32_t)v & 0xFFFFU); }
static void back_lines(Backdrop *b, int *at, int count, int v) { while (count-- > 0 && *at < (int)LINES) b->hs[(*at)++] = (int16_t)back_word(v); }
/* A step of 1/256 pixel, as the game's word division leaves it. */
static int back_step(int distance, int parts) { return distance * 256 / parts * 256; }

/* Bands one below the other, `heights` from the backdrop's first row; `of` = the band's word, `ripple` = the band that moves like water. */
static void back_bands(Backdrop *b, const uint8_t *heights, int n, const int *of, int ripple) {
  int i = 0, left = b->y, l;
  while (i + 1 < n && left >= (int)heights[i]) left -= (int)heights[i++];
  left = (int)heights[i] - left;
  for (l = 0; l < (int)LINES; ++l) {
    if (left <= 0) { if (i + 1 < n) ++i; left = (int)heights[i]; }
    b->hs[l] = (int16_t)back_word(-of[i] + (i == ripple ? back_ripple(-(int)(g_ram[R_FRAMES] >> 3) + (int)heights[i] - left) : 0));
    --left;
  }
}

static void back_emerald(Backdrop *b, int cx) {
  const int n = -cx, step = back_step(back_word(back_asr(n, 1) - back_asr(n, 3)), 0x30);
  int at = 0, i, v = back_asr(n, 3) * 65536;
  b->y = 0;
  back_lines(b, &at, 22, 0);
  back_lines(b, &at, 58, back_asr(n, 6));
  for (i = 0; i < 21; ++i) back_lines(b, &at, 1, back_asr(n, 6) + back_ripple((int)u16(g_ram, R_BANDS) + i));
  back_lines(b, &at, 11, 0);
  back_lines(b, &at, 16, back_asr(n, 4));
  back_lines(b, &at, 16, back_asr(n, 4) + back_asr(n, 5));
  for (i = 0; i < 15; ++i, v += step) back_lines(b, &at, 1, back_asr(v, 16));
  for (i = 0; i < 9; ++i, v += 2 * step) back_lines(b, &at, 2, back_asr(v, 16));
  for (i = 0; i < 16; ++i, v += 3 * step) back_lines(b, &at, 3, back_asr(v, 16));
}
static void back_hill_top(Backdrop *b, int cx) {
  static const uint8_t lines[9] = {3, 5, 7, 8, 10, 15, 16, 16, 16}, steps[9] = {0, 4, 4, 8, 8, 12, 12, 16, 16};
  const int n = back_word(-cx - (int)u16(g_ram, R_BANDS + 0x22U)), step = back_step(back_word(back_asr(n, 1) - back_asr(n, 4)), 0x70);
  int at = 0, i, v = back_asr(n, 4) * 65536 + 17 * step;
  back_lines(b, &at, 128, back_asr(-cx, 3));
  for (i = 0; i < 9; ++i) { v += (int)steps[i] * step; back_lines(b, &at, (int)lines[i], back_asr(v, 16)); }
}
static void back_oil_ocean(Backdrop *b, int bx) {   /* the game builds it from the last line upwards */
  static const uint8_t lines[12] = {8, 8, 8, 7, 33, 8, 8, 8, 8, 8, 72, 0}, slow[12] = {3, 4, 2, 4, 16, 3, 4, 2, 4, 3, 0, 0};
  const int top = between(b->y - 0x50, 0, 0xB0);
  int l = (int)LINES, i, k;
  for (k = 0; k < (int)LINES - 0xB0 + top; ++k) b->hs[--l] = (int16_t)back_word(-bx);
  for (i = 0; lines[i] != 0U; ++i)
    for (k = 0; k < (int)lines[i] && l > 0; ++k) b->hs[--l] = (int16_t)back_word(slow[i] == 16U ? back_ripple((int)u16(g_ram, R_BANDS) + k) : back_asr(back_word(-bx), (int)slow[i]));
  while (l > 0) b->hs[--l] = (int16_t)back_word(-bx);
}
static void back_mystic_cave(Backdrop *b, int cx) {
  static const uint8_t k[24] = {37, 23, 18, 7, 7, 2, 2, 48, 13, 19, 32, 64, 32, 19, 13, 48, 2, 2, 7, 7, 32, 18, 23, 37}, tenths[24] = {9, 8, 7, 5, 4, 3, 2, 1, 5, 7, 8, 9, 8, 7, 5, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  int of[24], i;
  for (i = 0; i < 24; ++i) of[i] = back_asr(cx * 16 / 10 * 4096 * (int)tenths[i], 16);
  back_bands(b, k, 24, of, -1);
}
static void back_casino(Backdrop *b, int cx) {
  static const uint8_t k[10] = {16, 16, 16, 16, 16, 16, 16, 16, 16, 240};
  const int step = (back_asr(cx, 3) - cx) * 8192;
  int of[10], i;
  for (i = 0; i < 7; ++i) of[i] = cx + back_asr(step * i, 16);
  of[7] = of[8] = back_asr(cx, 4); of[9] = back_asr(cx, 3);
  back_bands(b, k, 10, of, 8);
}
static void back_chemical(Backdrop *b, int bx, int low) {
  int l, row = (b->y & 0x3F0) >> 4, in = b->y & 15, k = 0;
  for (l = 0; l < (int)LINES; ++l) {
    b->hs[l] = (int16_t)back_word(row < 18 ? -bx : row > 18 ? -low : -bx + back_ripple((int)u16(g_ram, R_BANDS) + k++));
    if (++in == 16) { in = 0; ++row; }
  }
}
static void back_death_egg(Backdrop *b, int cx) {   /* the stars go by themselves */
  uint8_t k[36];
  int of[36], i;
  for (i = 0; i < 36; ++i) { k[i] = i == 0 || i > 32 ? 128U : 8U; of[i] = i == 0 || i > 32 ? cx : (int)u16(g_ram, R_BANDS + (unsigned)i * 2U); }
  k[29] = 3U; k[30] = 5U; k[31] = 8U; k[32] = 16U;
  back_bands(b, k, 36, of, -1);
}
static void back_aquatic(Backdrop *b, int cx, int bx) {
  static const uint8_t k[16] = {176, 112, 48, 96, 21, 12, 14, 6, 12, 31, 48, 192, 240, 240, 240, 240}, tenths[16] = {0, 0, 0, 1, 3, 4, 5, 6, 7, 8, 9, 0, 0, 0, 0, 0};
  int of[16], i;
  for (i = 0; i < 16; ++i) of[i] = tenths[i] == 0U ? bx : back_asr(cx * 16 / 10 * 4096 * (int)tenths[i], 16);
  back_bands(b, k, 16, of, -1);
}
static void back_fortress(Backdrop *b, int cx, int bx) {   /* three layers of clouds behind the ship */
  static const uint8_t wing[12] = {0xC0, 0, 0xC0, 0, 0x80, 0, 0x20, 8, 0x30, 12, 0x30, 16};
  uint8_t k[40];
  int of[40], n = 0, i, j;
  for (i = 0; i < 6; i += 2) { k[n] = wing[i]; of[n++] = bx; }
  for (j = 0; j < (cx >= 0x2700 ? 10 : 11); ++j) {
    for (i = 6; i < 12; i += 2) { k[n] = wing[i]; of[n++] = (int)u16(g_ram, R_BANDS + (unsigned)wing[i + 1]); }
    if (cx >= 0x2700 && j == 6) for (i = 0; i < 2; ++i) { k[n] = 0x80U; of[n++] = (int)u16(g_ram, R_BANDS + 4U); }
  }
  for (i = 0; i < 3; ++i) { k[n] = i < 2 ? 0xC0U : 0x80U; of[n++] = bx; }
  back_bands(b, k, n, of, -1);
}

/* The backdrop of this act for a camera at (cx, cy); the first player's camera is the one the running game has worked it out for. */
static void backdrop(Backdrop *b, int cx, int cy) {
  const unsigned zone = g_ram[R_ZONE], act = g_ram[R_ACT];
  const int dx = cx - (int)u16(g_ram, R_CAMX), down = cy - s16(u16(g_ram, R_CAMY)), dy = zone == 4U || zone == 5U ? wrap_to(down + 1024, 2048) - 1024 : down;   /* Metropolis goes round and round */
  const int x = s16(u16(g_ram, R_BACK)) * 256 + (int)g_ram[R_BACK + 2U], y = s16(u16(g_ram, R_BACK_Y)) * 256 + (int)g_ram[R_BACK_Y + 2U];   /* 1/256 pixel */
  int at = 0;
  b->y = back_asr(y + (zone == 6U || zone == 14U || (zone == 15U && act == 0U) ? 256 : zone == 15U ? 128 : zone == 10U ? 32 : zone == 7U || zone == 16U ? 0 : 64) * dy, 8);
  if (zone == 0U) back_emerald(b, cx);
  else if (zone == 6U) { b->y &= 0x7FF; back_fortress(b, cx, back_asr(x + 256 * dx, 8)); }
  else if (zone == 7U && g_ram[R_SHAKING] == 0U) back_hill_top(b, cx);
  else if (zone == 7U) { b->y = back_asr(y, 8) + dy; back_lines(b, &at, (int)LINES, -(back_asr(x, 8) + dx)); }
  else if (zone == 10U) back_oil_ocean(b, back_asr(x + 32 * dx, 8));
  else if (zone == 11U) { b->y = act == 0U ? cy / 3 - 0x140 : cy / 6 - 0x10; back_mystic_cave(b, cx); }
  else if (zone == 12U) { b->y = (cy & 0xFFFF) >> 6; back_casino(b, cx); }
  else if (zone == 13U) back_chemical(b, back_asr(x + 32 * dx, 8), back_asr(s16(u16(g_ram, R_BACK2)) * 256 + (int)g_ram[R_BACK2 + 2U] + 128 * dx, 8));
  else if (zone == 14U) back_death_egg(b, cx);
  else if (zone == 15U) back_aquatic(b, cx, back_asr(s16(u16(g_ram, R_BACK_FINE)) * 256 + (int)g_ram[R_BACK_FINE + 2U] + 281 * dx, 8));
  else back_lines(b, &at, (int)LINES, -back_asr(x + (zone == 16U ? 0 : 32) * dx, 8));
}
#endif
