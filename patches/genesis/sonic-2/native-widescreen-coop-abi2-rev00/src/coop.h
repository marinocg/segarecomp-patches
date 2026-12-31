/* Two players apart. From the first button of controller 2 in an act on, the partner is the second player's: they stay in play outside of the first player's picture and have a camera of their own. The game loads its
 * objects from left of the left camera to right of the right one, builds a second sprite table for the second camera and keeps the second player's rings (src/two_views.asm, edits/two_views.edits). coop_rules
 * (POST_INPUT) moves that camera; coop_picture (RENDER) only draws what it sees, as wide as the player's view. The host puts that picture in the second player's window online, else beside the first one or in its corner.
 * Included by provider.c, whose level and planes it draws with. Without a second player nothing here writes to the game. */
#ifndef SONIC2_COOP_H
#define SONIC2_COOP_H
#include <segarecomp_mod_view.h>

#define R_PARTNER 0xB040U
#define R_TABLE 0xDD00U      /* the second sprite table */
#define R_COOP 0xE7F0U       /* the words of src/two_views.asm */
#define R_RINGS2 0xE7F6U
#define R_VIEW2 0xE7F8U
#define R_SLEEP 0xE7FCU
#define R_BOUNDS 0xEEC8U     /* left, right, top, bottom of the camera */
#define R_CONTROL 0xF702U    /* frames left to the second controller, then frames out of the picture */
#define R_AI 0xF708U
#define O_X 0x08U
#define O_Y 0x0CU
#define AI_WAITS 2U          /* out of play until the first player is on the ground */
#define AI_FOLLOWS 6U
#define AI_LOST 8U
#define CONTROL_FRAMES 600U
#define SPRITES_BESIDE 64    /* the game builds sprites this far beside the picture */
#define VIEW_MOST ((int)SEGA_MOD_PLAYERS_VIEW_MAX_WIDTH)

static int s16(uint32_t v) { return v >= 0x8000U ? (int)v - 0x10000 : (int)v; }
static void put16(const SegaModHost *h, uint32_t at, int v) { (void)wr(h, at, 2U, (uint32_t)v & 0xFFFFU); }
static int between(int v, int low, int high) { return high < low ? v : v < low ? low : v > high ? high : v; }

/* An act with a partner the computer leads, in one picture. */
static int coop_can(uint32_t mode, uint32_t who, uint32_t split, uint32_t partner) { return mode == MODE_LEVEL && who == 0U && split == 0U && partner == 2U ? 1 : 0; }

/* The second camera follows as the game's own does: some room to the sides, more height while in the air, at most 16 pixels a frame; at once when the partner is somewhere else. */
static void coop_follow(const SegaModHost *h, int started) {
  const int camx = (int)get(h, R_CAMX, 2U), camy = s16(get(h, R_CAMY, 2U)), tx = (int)get(h, R_PARTNER + O_X, 2U), ty = s16(get(h, R_PARTNER + O_Y, 2U));
  const int air = (get(h, R_PARTNER + P_STATUS, 1U) & 2U) != 0U ? 1 : 0;
  int x = started != 0 ? camx : (int)get(h, R_CAM2X, 2U), y = started != 0 ? camy : s16(get(h, R_CAM2Y, 2U)), dx, dy;
  if (get(h, R_AI, 2U) <= AI_WAITS) { x = camx; y = camy; }
  else {
    dx = tx - x < 144 ? tx - x - 144 : tx - x > 160 ? tx - x - 160 : 0;
    dy = air == 0 ? ty - y - 96 : ty - y < 64 ? ty - y - 64 : ty - y > 128 ? ty - y - 128 : 0;
    if (dx < -400 || dx > 400 || dy < -400 || dy > 400) { x += dx; y += dy; }
    else { x += between(dx, -16, 16); y += between(dy, -16, 16); }
    x = between(x, (int)get(h, R_BOUNDS, 2U), (int)get(h, R_BOUNDS + 2U, 2U));
    y = between(y, s16(get(h, R_BOUNDS + 4U, 2U)), s16(get(h, R_BOUNDS + 6U, 2U)));
  }
  put16(h, R_CAM2X, x);
  put16(h, R_CAM2Y, y);
}

/* `wanted`: the player's choice in the menu. The rules use the game and the saved state only: they come out alike on both computers. */
static void coop_rules(const SegaModHost *h, uint32_t *joined, uint32_t wanted) {
  const uint32_t was = *joined;
  uint32_t pad = 0U, ai;
  if (wanted == 0U || coop_can(mode_of(h), get(h, R_WHO, 2U), get(h, R_TWO_PLAYERS, 2U), get(h, R_PARTNER, 1U)) == 0) *joined = 0U;
  else if (was == 0U && h->input_get(2U, &pad) == 0 && pad != 0U) *joined = 1U;
  if (*joined == 0U) {
    if (get(h, R_COOP, 2U) != 0U) { put16(h, R_COOP, 0); put16(h, R_RINGS2, get(h, R_TWO_PLAYERS, 2U) != 0U ? 1 : 0); put16(h, R_SLEEP + 2U, 0); }   /* the second player has gone */
    return;
  }
  if (was == 0U) { put16(h, R_COOP, 1); put16(h, R_RINGS2, 1); }
  if (paused(h) != 0U) return;
  coop_follow(h, was == 0U ? 1 : 0);
  {   /* what lies between the two players and out of reach of both stands still: the console could not run it all at full speed */
    const int a = (int)get(h, R_CAMX, 2U), b = (int)get(h, R_CAM2X, 2U), from = (a < b ? a : b) + 0x240, to = (a < b ? b : a) - 0x100;
    put16(h, R_SLEEP, from);
    put16(h, R_SLEEP + 2U, to > from ? to - from : 0);
  }
  ai = get(h, R_AI, 2U);
  if (ai != AI_FOLLOWS && ai != AI_LOST) return;
  put16(h, R_CONTROL, (int)CONTROL_FRAMES);
  put16(h, R_CONTROL + 2U, 0);
}

/* ============================================================================================================ the second player's picture */
static uint8_t g_two[VIEW_MOST * (int)LINES * 4];
static uint8_t g_small[320 * (int)LINES * 4];
static uint16_t g_back[LINES][VIEW_MOST / 8 + 2];   /* the backdrop's words by line and cell; a line starts up to seven columns before the view */

static void coop_level(SegaModView *v, int cx, int cy, unsigned priority) {
  int x, y;
  for (y = -(cy & 7); y < v->height; y += 8)
    for (x = -(cx & 7); x < v->width; x += 8) {
      const int word = world_cell(0U, floor_div(cx + x, 8), floor_div(cy + y, 8));
      if (word > 0 && ((unsigned)word >> 15) == priority && ((unsigned)word & 0x7FFU) != 0U) sega_mod_view_cell(v, (uint32_t)word, x, y);
    }
}

/* The game's own backdrop, line by line, as its scrolling stands. `from`: the column of the first player's picture that the view begins with. Beside the console's picture its plane may hold anything: there the act's
 * own backdrop is asked, where the line is known to show it. */
static void coop_back_read(const SegaModView *v, int from, int wide) {
  int l, i;
  for (l = 0; l < v->height; ++l) {
    const int at = from - pl.hs[1][l], row = cell_row(1U, (unsigned)l), known = wide != 0 && g_ok[1][l] != 0U ? 1 : 0;
    const int first = floor_div(at, 8), shift = known != 0 ? world_key(1U, (unsigned)l) : 0;
    for (i = 0; i < v->width / 8 + 2; ++i) {
      const int word = known != 0 ? world_cell(1U, first + i + shift, row + g_wrow[1][0]) : -1;
      g_back[l][i] = (uint16_t)(word >= 0 ? (unsigned)word : plane_word(1U, (unsigned)l, first + i, row));
    }
  }
}
static void coop_back(SegaModView *v, int from, unsigned priority) {
  int l, i, c;
  for (l = 0; l < v->height; ++l) {
    const int at = from - pl.hs[1][l], fine = wrap_to(at, 8), y = wrap_to(l + pl.vs[1][l], 8);
    for (i = 0; i < v->width / 8 + 2; ++i) {
      const unsigned word = g_back[l][i];
      const uint8_t *cell = v->vram + (word & 0x7FFU) * 32U + (unsigned)((word & 0x1000U) != 0U ? 7 - y : y) * 4U;
      if ((word >> 15) != priority || (cell[0] | cell[1] | cell[2] | cell[3]) == 0U) continue;
      for (c = 0; c < 8; ++c) {
        const int x = i * 8 + c - fine, sx = (word & 0x800U) != 0U ? 7 - c : c;
        const unsigned index = (sx & 1) != 0 ? cell[sx >> 1] & 15U : (unsigned)cell[sx >> 1] >> 4;
        const uint8_t *k = v->colour[((word >> 13) & 3U) * 16U + index];
        uint8_t *p;
        if (index == 0U || x < 0 || x >= v->width) continue;
        p = v->rgba + ((size_t)l * (size_t)v->width + (size_t)x) * 4U;
        p[0] = k[0]; p[1] = k[1]; p[2] = k[2];
      }
    }
  }
}

/* The second sprite table; the first sprite is in front, so the chain is drawn from its end. `left`: the columns of the view left of the camera. */
static void coop_sprites(SegaModView *v, int left, unsigned priority) {
  uint8_t chain[80];
  unsigned n = 0U, link = 0U;
  do { chain[n++] = (uint8_t)link; link = g_ram[R_TABLE + link * 8U + 3U] & 0x7FU; } while (link != 0U && link < 80U && n < 80U);
  while (n-- > 0U) {
    const uint8_t *s = g_ram + R_TABLE + chain[n] * 8U;
    const unsigned word = u16(s, 4U);
    int x = (int)(u16(s, 6U) & 0x1FFU);
    if (x < 128 - SPRITES_BESIDE - 32) x += 512;   /* nine bits: far right of the picture they begin anew */
    if ((word >> 15) == priority) sega_mod_view_sprite(v, word, x - 128 + left, (int)(u16(s, 0U) & 0x3FFU) - 128, (uint32_t)((s[2] >> 2) & 3U) + 1U, (uint32_t)(s[2] & 3U) + 1U);
  }
}

/* The status display as the first player chose it, made by hud() for this frame. */
static void coop_hud(SegaModView *v, int at) {
  int x, y;
  for (y = 0; y < HUD_H; ++y)
    for (x = 0; x < HUD_W; ++x) {
      const uint8_t *s = g_hud + ((size_t)y * HUD_W + (size_t)x) * 4U;
      uint8_t *p = v->rgba + ((size_t)y * (size_t)v->width + (size_t)(x + at)) * 4U;
      if (s[3] == 0U || x + at < 0 || x + at >= v->width) continue;
      p[0] = s[0]; p[1] = s[1]; p[2] = s[2];
    }
}

/* The small picture in the first player's corner: the 320 columns around the second player, without status display and arrow, which nobody could read there. */
static void coop_small(const SegaGenesisFeatures *f, const SegaModView *v, int x) {
  const int from = between(x - 160, 0, v->width - 320);
  int l, i;
  for (l = 0; l < v->height; ++l) {
    const uint8_t *s = v->rgba + ((size_t)l * (size_t)v->width + (size_t)from) * 4U;
    uint8_t *d = g_small + (size_t)l * 320U * 4U;
    for (i = 0; i < 320 * 4; ++i) d[i] = s[i];
  }
  (void)f->players->view(2U, 320U, LINES, g_small, SEGA_MOD_PLAYERS_SMALL);
}

/* An arrow at the edge towards the first player; at the left it keeps below the status display. */
static void coop_arrow(const SegaModView *whole, int x, int y) {
  static const uint8_t arrow[3] = {60U, 110U, 240U};
  SegaModView v = *whole;
  const int top = x < 120 ? 56 : 0, bottom = x < 120 ? 24 : 0;
  if (x >= 0 && x < v.width && y >= 0 && y < v.height) return;
  y = y < 0 ? -1 : y >= v.height ? v.height : between(y - top, 0, v.height - top - bottom - 1);
  v.rgba += (size_t)top * (size_t)v.width * 4U;
  v.height -= top + bottom;
  sega_mod_view_pointer(&v, x, y, arrow);
}

/* `margin`: the columns shown on each side of the picture, `left`: those left of it now, `range`: the camera's last place in this act (0 = centred), `layout`: the choice of status display. */
static void coop_picture(const SegaGenesisFeatures *f, int margin, int left, int range, uint32_t layout) {
  const SegaGenesisFrameView *frame = f->frame;
  const int online = f->players->online() != 0U ? 1 : 0, side = online != 0 ? margin : 0;   /* on one screen the two pictures share it: 4:3 each */
  const int tx = (int)u16(g_ram, R_PARTNER + O_X), ty = s16(u16(g_ram, R_PARTNER + O_Y)), camx = (int)u16(g_ram, R_CAMX), camy = s16(u16(g_ram, R_CAMY));
  const int cx = (int)u16(g_ram, R_VIEW2), cy = s16(u16(g_ram, R_VIEW2 + 2U));
  const int near_l = between(left, 0, SPRITES_BESIDE - 24), near_r = between(2 * margin - left, 0, SPRITES_BESIDE - 24);
  int at, from;
  unsigned p;
  SegaModView v;
  if (coop_can(g_ram[R_MODE], u16(g_ram, R_WHO), u16(g_ram, R_TWO_PLAYERS), g_ram[R_PARTNER]) == 0 || u16(g_ram, R_COOP) == 0U || pl.usable == 0 || pl.width != 320 || pl.height != (int)LINES) return;
  if (online == 0 && tx > camx - near_l + 16 && tx < camx + 320 + near_r - 16 && ty > camy && ty < camy + (int)LINES) return;   /* on one screen: one picture while both are in it */
  at = side > 0 && range > 0 ? placement(cx, range, side) : side;
  from = (g_ram[R_ZONE] == 0U ? (cx - camx) / 16 : 0) - at;   /* the first zone's backdrop repeats and is loaded whole; elsewhere it stays where the first player's is */
  v.rgba = g_two; v.width = 320 + 2 * side; v.height = (int)LINES; v.vram = frame->vram;
  sega_mod_view_colours(&v, frame->lines[0].cram);
  sega_mod_view_rect(&v, 0, 0, v.width, v.height, v.colour[frame->lines[0].registers[7] & 0x3FU]);
  coop_back_read(&v, from, margin > 0 ? 1 : 0);
  for (p = 0U; p < 2U; ++p) { coop_back(&v, from, p); coop_level(&v, cx - at, cy, p); coop_sprites(&v, at, p); }
  coop_small(f, &v, tx - cx + at);
  if (layout != HUD_OFF) coop_hud(&v, layout == HUD_WIDE ? 0 : at + 16 - HUD_PAD);
  coop_arrow(&v, (int)u16(g_ram, R_PLAYER + O_X) - cx + at, s16(u16(g_ram, R_PLAYER + O_Y)) - cy);
  (void)f->players->view(2U, (uint32_t)v.width, LINES, g_two, 0U);
}
#endif
