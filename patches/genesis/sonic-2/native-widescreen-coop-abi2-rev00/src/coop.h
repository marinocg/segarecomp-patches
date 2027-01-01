/* Two players apart. From the first button of controller 2 in an act on, the partner is the second player's: they stay in play outside of the first player's picture and have a camera of their own. The game loads its
 * objects from left of the left camera to right of the right one, builds a second sprite table for the second camera and keeps the second player's rings (src/two_views.asm, edits/two_views.edits). coop_rules
 * (POST_INPUT) moves that camera; coop_picture (RENDER) only draws what it sees, as wide as the player's view. The host puts that picture in the second player's window online, else beside the first one or in its corner.
 * Included by provider.c, whose level and planes it draws with. Without a second player nothing here writes to the game. */
#ifndef SONIC2_COOP_H
#define SONIC2_COOP_H
#include <segarecomp_mod_view.h>

#define R_PARTNER 0xB040U
#define R_DUST2 0xD140U      /* the partner's dust */
#define R_TABLE 0xDD00U      /* the second sprite table */
#define R_COOP 0xE7F0U       /* the words of src/two_views.asm */
#define R_RINGS2 0xE7F6U
#define R_VIEW2 0xE7F8U
#define R_SLEEP 0xE7FCU
#define R_BOUNDS 0xEEC8U     /* left, right, top, bottom of the camera */
#define R_BOUNDS2 0xEEF8U    /* the partner's own, in the same order */
#define R_CONTROL 0xF702U    /* frames left to the second controller, then frames out of the picture */
#define R_AI 0xF708U
#define R_WATER 0xF730U      /* the act has water, its surface is at this row, and these are its colours above and below */
#define R_SURFACE 0xF646U
#define R_COLOURS 0xFB00U
#define R_COLOURS_WET 0xF080U
#define O_X 0x08U
#define O_Y 0x0CU
#define AI_WAITS 2U          /* out of play until the first player is on the ground */
#define AI_FOLLOWS 6U
#define AI_LOST 8U
#define CONTROL_FRAMES 600U
#define P_SPEED 0x10U
#define P_GROUND_SPEED 0x14U
#define P_ANIMATION 0x1CU
#define P_HELD 0x2AU         /* something else moves them */
#define SPRITES_BESIDE 64    /* the game builds sprites this far beside the first player's picture */
#define VIEW_MOST ((int)SEGA_MOD_PLAYERS_VIEW_MAX_WIDTH)

static int s16(uint32_t v) { return v >= 0x8000U ? (int)v - 0x10000 : (int)v; }
static void put16(const SegaModHost *h, uint32_t at, int v) { (void)wr(h, at, 2U, (uint32_t)v & 0xFFFFU); }
static int between(int v, int low, int high) { return high < low ? v : v < low ? low : v > high ? high : v; }
#include "src/backdrop.h"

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

/* Sky Chase, Wing Fortress and Death Egg begin without the partner. Online, or when the second player asks for it with a button, they are made as the game makes them in every other act: beside the first player under
 * the title card, in the same place as the first player later on. */
static int coop_alone(uint32_t zone) { return zone == 0x06U || zone == 0x0EU || zone == 0x10U ? 1 : 0; }
static void coop_bring(const SegaModHost *h) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)h->platform_features;
  const uint32_t begins = get(h, R_STARTED, 1U) == 0U ? 1U : 0U;
  uint32_t pad = 0U, i;
  if ((mode_of(h) & 0x7FU) != MODE_LEVEL || get(h, R_WHO, 2U) != 0U || get(h, R_TWO_PLAYERS, 2U) != 0U || get(h, R_PARTNER, 1U) != 0U || coop_alone(get(h, R_ZONE, 1U)) == 0) return;
  if (get(h, R_PLAYER, 1U) != 1U || get(h, R_PLAYER + P_ROUTINE, 1U) != 2U || paused(h) != 0U) return;   /* before the act, or the first player is lost */
  if (f->players->online() == 0U && (h->input_get(2U, &pad) != 0 || pad == 0U)) return;
  for (i = 0U; i < 64U; i += 4U) (void)wr(h, R_PARTNER + i, 4U, 0U);
  put16(h, R_PARTNER + O_X, (int)get(h, R_PLAYER + O_X, 2U) - (begins != 0U ? 32 : 0));
  put16(h, R_PARTNER + O_Y, s16(get(h, R_PLAYER + O_Y, 2U)) + 4);
  (void)wr(h, R_PARTNER, 1U, 2U);
  (void)wr(h, R_DUST2, 1U, 8U);
}

/* A boss or the end of an act has closed the world around the first player: a partner left outside is not put at its edge, wherever that is, or lost at its bottom. The game takes them out of play as it does after a
 * long absence, and they fly in. Those who fall down a hole meet its bottom first. */
static int coop_shut_out(const SegaModHost *h) {
  const int x = (int)get(h, R_PARTNER + O_X, 2U), y = s16(get(h, R_PARTNER + O_Y, 2U));
  return x < (int)get(h, R_BOUNDS2, 2U) + 16 - 64 || x > (int)get(h, R_BOUNDS2 + 2U, 2U) + 296 + 64 || y > s16(get(h, R_BOUNDS2 + 6U, 2U)) + 224 + 48 ? 1 : 0;
}
static void coop_fetch(const SegaModHost *h) {
  put16(h, R_CONTROL, 0);
  put16(h, R_CONTROL + 2U, 0);
  put16(h, R_AI, (int)AI_WAITS);
  (void)wr(h, R_PARTNER + P_HELD, 1U, 0x81U);
  (void)wr(h, R_PARTNER + P_STATUS, 1U, 2U);
  put16(h, R_PARTNER + O_X, 0x4000);
  put16(h, R_PARTNER + O_Y, 0);
  (void)wr(h, R_PARTNER + P_ANIMATION, 1U, 0x20U);
}

/* Death Egg is two fights in one corridor, and what happens in it follows the first player's camera: the second player stays within reach of it instead of meeting the second one alone. */
static void coop_near(const SegaModHost *h) {
  const int most = (int)get(h, R_CAMX, 2U) + 320 + 96;
  if (get(h, R_ZONE, 1U) != 0xEU || (int)get(h, R_PARTNER + O_X, 2U) <= most) return;
  put16(h, R_PARTNER + O_X, most);
  if (s16(get(h, R_PARTNER + P_SPEED, 2U)) > 0) put16(h, R_PARTNER + P_SPEED, 0);
  if (s16(get(h, R_PARTNER + P_GROUND_SPEED, 2U)) > 0) put16(h, R_PARTNER + P_GROUND_SPEED, 0);
}

/* `wanted`: the player's choice in the menu. The rules use the game and the saved state only: they come out alike on both computers. */
static void coop_rules(const SegaModHost *h, uint32_t *joined, uint32_t wanted) {
  const uint32_t was = *joined;
  uint32_t pad = 0U, ai;
  if (wanted != 0U) coop_bring(h);
  if (wanted == 0U || coop_can(mode_of(h), get(h, R_WHO, 2U), get(h, R_TWO_PLAYERS, 2U), get(h, R_PARTNER, 1U)) == 0) *joined = 0U;
  else if (was == 0U && h->input_get(2U, &pad) == 0 && pad != 0U) *joined = 1U;
  if (*joined == 0U) {
    if (get(h, R_COOP, 2U) != 0U) { put16(h, R_COOP, 0); put16(h, R_RINGS2, get(h, R_TWO_PLAYERS, 2U) != 0U ? 1 : 0); put16(h, R_SLEEP + 2U, 0); }   /* the second player has gone */
    return;
  }
  if (was == 0U) { put16(h, R_COOP, 1); put16(h, R_RINGS2, 1); }
  if (paused(h) != 0U) return;
  ai = get(h, R_AI, 2U);
  if (coop_alone(get(h, R_ZONE, 1U)) != 0) {   /* the events of these acts know of one player: their fights are to hold the second one too */
    uint32_t i;
    for (i = 0U; i < 8U; i += 2U) put16(h, R_BOUNDS2 + i, (int)get(h, R_BOUNDS + i, 2U));
  }
  if (ai == AI_FOLLOWS && get(h, R_PARTNER + P_ROUTINE, 1U) == 2U && get(h, R_PLAYER + P_ROUTINE, 1U) < 6U && coop_shut_out(h) != 0) { coop_fetch(h); ai = AI_WAITS; }
  if (ai == AI_FOLLOWS) coop_near(h);
  coop_follow(h, was == 0U ? 1 : 0);
  {   /* what lies between the two players and out of reach of both stands still: the console could not run it all at full speed */
    const int a = (int)get(h, R_CAMX, 2U), b = (int)get(h, R_CAM2X, 2U), from = (a < b ? a : b) + 0x240, to = (a < b ? b : a) - 0x100;
    put16(h, R_SLEEP, from);
    put16(h, R_SLEEP + 2U, to > from ? to - from : 0);
  }
  if (ai != AI_FOLLOWS && ai != AI_LOST) return;
  put16(h, R_CONTROL, (int)CONTROL_FRAMES);
  put16(h, R_CONTROL + 2U, 0);
}

/* ============================================================================================================ the second player's picture */
static uint8_t g_two[VIEW_MOST * (int)LINES * 4];
static uint8_t g_small[320 * (int)LINES * 4];
static Backdrop g_scroll;
static uint16_t g_back[LINES][VIEW_MOST / 8 + 2];   /* the backdrop's words by line and cell; a line starts up to seven columns before the view */

static int g_top;   /* the line of the picture that the part being drawn begins with: under water the colours are others */
static void coop_level(SegaModView *v, int cx, int cy, unsigned priority) {
  int x, y;
  for (y = -(cy & 7); y < v->height; y += 8)
    for (x = -(cx & 7); x < v->width; x += 8) {
      const int word = world_cell(0U, floor_div(cx + x, 8), floor_div(cy + y, 8));
      if (word > 0 && ((unsigned)word >> 15) == priority && ((unsigned)word & 0x7FFU) != 0U) sega_mod_view_cell(v, (uint32_t)word, x, y);
    }
}

/* The act's backdrop, line by line, as the game would scroll it for the second camera (src/backdrop.h). `at`: the columns of the view left of that camera. */
static void coop_back_read(const SegaModView *v, int at) {
  int l, i;
  for (l = 0; l < v->height; ++l) {
    const int first = floor_div(-at - (int)g_scroll.hs[l], 8), row = floor_div(g_scroll.y + l, 8);
    for (i = 0; i < v->width / 8 + 2; ++i) {
      const int word = world_cell(1U, first + i, row);
      g_back[l][i] = (uint16_t)(word >= 0 ? word : 0);
    }
  }
}
static void coop_back(SegaModView *v, int at, unsigned priority) {
  int l, i, c;
  for (l = 0; l < v->height; ++l) {
    const int fine = wrap_to(-at - (int)g_scroll.hs[l + g_top], 8), y = wrap_to(g_scroll.y + l + g_top, 8);
    for (i = 0; i < v->width / 8 + 2; ++i) {
      const unsigned word = g_back[l + g_top][i];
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
    int x = (int)(u16(s, 6U) & 0x7FFU);   /* eleven bits: up to 128 pixels beside the picture */
    if (x >= 0x600) x -= 0x800;
    if (x < 128 - 192 || x > 128 + 480) x &= 0x1FF;   /* nothing is built that far out: a column of the picture that went round, as the console's nine bits let it */
    if ((word >> 15) == priority) sega_mod_view_sprite(v, word, x - 128 + left, (int)(u16(s, 0U) & 0x3FFU) - 128 - g_top, (uint32_t)((s[2] >> 2) & 3U) + 1U, (uint32_t)(s[2] & 3U) + 1U);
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
  const int online = f->players->online() != 0U ? 1 : 0, side = margin;
  const int tx = (int)u16(g_ram, R_PARTNER + O_X), ty = s16(u16(g_ram, R_PARTNER + O_Y)), camx = (int)u16(g_ram, R_CAMX), camy = s16(u16(g_ram, R_CAMY));
  const int cx = (int)u16(g_ram, R_VIEW2), cy = s16(u16(g_ram, R_VIEW2 + 2U));
  const int near_l = between(left, 0, SPRITES_BESIDE - 24), near_r = between(2 * margin - left, 0, SPRITES_BESIDE - 24);
  const int wet = g_ram[R_WATER] != 0U ? 1 : 0, surface = wet != 0 ? between(s16(u16(g_ram, R_SURFACE)) - cy, 0, (int)LINES) : (int)LINES;
  int at, part;
  unsigned p;
  SegaModView v;
  if (coop_can(g_ram[R_MODE], u16(g_ram, R_WHO), u16(g_ram, R_TWO_PLAYERS), g_ram[R_PARTNER]) == 0 || u16(g_ram, R_COOP) == 0U || pl.usable == 0 || pl.width != 320 || pl.height != (int)LINES) return;
  if (online == 0 && tx > camx - near_l + 16 && tx < camx + 320 + near_r - 16 && ty > camy && ty < camy + (int)LINES) return;   /* on one screen: one picture while both are in it */
  at = side > 0 && range > 0 ? placement(cx, range, side) : side;
  v.rgba = g_two; v.width = 320 + 2 * side; v.height = (int)LINES; v.vram = frame->vram;
  backdrop(&g_scroll, cx, cy);
  coop_back_read(&v, at);
  for (part = 0; part < 2; ++part) {   /* above the water's surface and below */
    const int from = part == 0 ? 0 : surface, to = part == 0 ? surface : (int)LINES;
    if (to <= from) continue;
    g_top = from; v.rgba = g_two + (size_t)from * (size_t)v.width * 4U; v.height = to - from;
    sega_mod_view_colours(&v, wet == 0 ? frame->lines[0].cram : g_ram + (part == 0 ? R_COLOURS : R_COLOURS_WET));
    sega_mod_view_rect(&v, 0, 0, v.width, v.height, v.colour[frame->lines[0].registers[7] & 0x3FU]);
    for (p = 0U; p < 2U; ++p) { coop_back(&v, at, p); coop_level(&v, cx - at, cy + from, p); coop_sprites(&v, at, p); }
  }
  v.rgba = g_two; v.height = (int)LINES;
  coop_small(f, &v, tx - cx + at);
  if (layout != HUD_OFF) coop_hud(&v, layout == HUD_WIDE ? 0 : at + 16 - HUD_PAD);
  coop_arrow(&v, (int)u16(g_ram, R_PLAYER + O_X) - cx + at, s16(u16(g_ram, R_PLAYER + O_Y)) - cy);
  (void)f->players->view(2U, (uint32_t)v.width, LINES, g_two, 0U);
}
#endif
