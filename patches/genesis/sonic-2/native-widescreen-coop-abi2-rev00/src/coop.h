/* Two players apart. From the first button of controller 2 in an act on, the partner is the second player's: they stay in play outside of the first player's picture and have a camera of their own. The game loads its
 * objects from left of the left camera to right of the right one, builds a second sprite table for the second camera and keeps the second player's rings (src/two_views.asm, edits/two_views.edits). coop_rules
 * (POST_INPUT) moves that camera; coop_picture (RENDER) only draws what it sees, as wide as the player's view. The host puts that picture in the second player's window online, else beside the first one or in its corner.
 * Included by provider.c, whose level and planes it draws with. Without a second player nothing here writes to the game. */
#ifndef SONIC2_COOP_H
#define SONIC2_COOP_H
#include <segarecomp_mod_view.h>

#define R_PARTNER 0xB040U
#define R_DUST2 0xD140U      /* the partner's dust */
#define R_TABLE2 0xDD00U      /* the second one */
#define R_COOP 0xE7F0U       /* the words of src/two_views.asm */
#define R_RINGS2 0xE7F6U
#define R_VIEW2 0xE7F8U
#define R_SLEEP 0xE7FCU
#define R_SHOWN 0xDF88U      /* the planes' rows and the water's line of the last finished picture */
#define R_ROWS 0xF616U
#define R_LINE 0xF624U
#define R_WAITS 0xF62AU      /* what the next interrupt is to do; 0 = the game is still at work and that interrupt finds nothing finished */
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
#define BESIDE_MOST 128      /* the game's objects are there this far beside both cameras, and so are the sprites of the pictures made here */
#define COOP_APART 1U        /* R_COOP: two cameras */
#define COOP_SHARED 2U       /* and both pictures are on one screen and made here */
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

/* The world runs around two cameras, which the console's processor does not always finish in a frame: the game then skips one. 117 % is almost enough in the acts that skipped most, 140 % is. Both computers change it at
 * the same moment, and one player has the console's own. */
#define TWO_WORLDS 140U
static void coop_speed(const SegaModHost *h, uint32_t joined) {
  const SegaModPlayersApi *p = ((const SegaGenesisFeatures *)h->platform_features)->players;
  if (p->size >= offsetof(SegaModPlayersApi, processor) + sizeof p->processor) (void)p->processor(joined != 0U ? TWO_WORLDS : 100U);
}

/* `wanted`: the player's choice in the menu. The rules use the game and the saved state only: they come out alike on both computers. */
static void coop_rules(const SegaModHost *h, uint32_t *joined, uint32_t *plays, uint32_t wanted) {
  const uint32_t was = *joined, mode = mode_of(h);
  uint32_t pad = 0U, ai;
  if (mode == MODE_SEGA || mode == MODE_TITLE) *plays = 0U;
  if (wanted != 0U) coop_bring(h);
  if (wanted == 0U || coop_can(mode_of(h), get(h, R_WHO, 2U), get(h, R_TWO_PLAYERS, 2U), get(h, R_PARTNER, 1U)) == 0) *joined = 0U;
  else if (was == 0U && *plays != 0U && get(h, R_STARTED, 1U) != 0U) *joined = 1U;   /* they played in the act before: no second picture that only comes with their first button */
  else if (was == 0U && h->input_get(2U, &pad) == 0 && pad != 0U) *joined = *plays = 1U;
  coop_speed(h, *joined);
  if (*joined == 0U) {
    if (get(h, R_COOP, 2U) != 0U) { put16(h, R_COOP, 0); put16(h, R_RINGS2, get(h, R_TWO_PLAYERS, 2U) != 0U ? 1 : 0); put16(h, R_SLEEP + 2U, 0); }   /* the second player has gone */
    return;
  }
  if (was == 0U) put16(h, R_RINGS2, 1);
  put16(h, R_COOP, ((const SegaGenesisFeatures *)h->platform_features)->players->online() != 0U ? (int)COOP_APART : (int)COOP_SHARED);
  if (was == 0U || get(h, R_WAITS, 1U) != 0U) { put16(h, R_SHOWN, (int)get(h, R_ROWS, 2U)); put16(h, R_SHOWN + 2U, (int)get(h, R_ROWS + 2U, 2U)); put16(h, R_SHOWN + 4U, (int)get(h, R_LINE, 2U)); }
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
static uint8_t g_framed[VIEW_MOST * (int)LINES * 4];
static uint8_t g_small[320 * (int)LINES * 4];
static Backdrop g_scroll;
static uint16_t g_back[LINES][VIEW_MOST / 8 + 2];   /* the backdrop's words by line and cell; a line starts up to seven columns before the view */

static int g_top;   /* the line of the picture that the part being drawn begins with: under water the colours are others */
static void coop_level(SegaModView *v, int cx, int cy, unsigned priority) {
  int x, y;
  for (y = -(cy & 7); y < v->height; y += 8)
    for (x = -(cx & 7); x < v->width; x += 8) {
      const int door = g_shut != 0U ? door_cell(floor_div(cx + x, 8), floor_div(cy + y, 8)) : -1, word = door >= 0 ? door : world_cell(0U, floor_div(cx + x, 8), floor_div(cy + y, 8));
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

/* The sprites of a table, as the VDP puts them together: of two that overlap the one nearer to the front of the chain is seen, whatever their priorities are, and only then its priority decides between it and the planes.
 * A pixel: its colour's number, its priority at bit 6, 0x80 for "there is one". `left`: the columns of the view left of the camera. */
static uint8_t g_sprites[VIEW_MOST * (int)LINES];
static void coop_sprite(const SegaModView *v, unsigned size, unsigned word, int x, int top) {
  const unsigned look = 0x80U | (word >> 15) << 6 | ((word >> 13) & 3U) << 4;
  const int wide = (int)((size >> 2) & 3U) * 8 + 8, high = (int)(size & 3U) * 8 + 8;
  int px, py;
  for (py = top < 0 ? -top : 0; py < high && top + py < (int)LINES; ++py)
    for (px = x < 0 ? -x : 0; px < wide && x + px < v->width; ++px) {
      const int fx = (word & 0x800U) != 0U ? wide - 1 - px : px, fy = (word & 0x1000U) != 0U ? high - 1 - py : py;
      const uint8_t pair = v->vram[((((word & 0x7FFU) + (unsigned)(fx >> 3) * (unsigned)(high >> 3) + (unsigned)(fy >> 3)) & 0x7FFU) * 32U) + (unsigned)(fy & 7) * 4U + (unsigned)((fx & 7) >> 1)];
      const unsigned index = (fx & 1) != 0 ? pair & 15U : (unsigned)pair >> 4;
      if (index != 0U) g_sprites[(top + py) * v->width + x + px] = (uint8_t)(look | index);
    }
}

/* Chemical Plant's tower in front of everything goes by three quarters as fast as the level, and the game places it for the first camera only. For the second one it is put where that camera has it, behind the other sprites as
 * in the game: one piece of four by four cells again and again, every second one upside down. */
#define TOWER 0x7CU
#define TOWER_ART 0x373U
static int is_tower(unsigned word) { return g_ram[R_ZONE] == 0xDU && (word & 0x7FFU) == TOWER_ART ? 1 : 0; }
static void coop_tower(const SegaModView *v, int cx, int cy, int left) {
  const int y = 0x100 - (floor_div(cy, 2) & 0x3F) - 128;
  int c = cx & 0x3FF, i;
  unsigned at;
  for (at = R_PLAYER; at < 0xD000U && g_ram[at] != TOWER; at += 64U) { }
  if (at >= 0xD000U || (c >= 0x2AA && c < 0x3AA)) return;
  if (c >= 0x3AA) c -= 0x400;
  for (i = 8; i >= 0; --i) coop_sprite(v, 0xFU, 0x6000U | TOWER_ART | ((i & 1) != 0 ? 0x1000U : 0U), 0x200 - floor_div(c, 2) - floor_div(c, 4) - 144 + left, y + i * 32 - 128);
}

static void coop_sprites_read(const SegaModView *v, uint32_t table, int cx, int cy, int left) {
  uint8_t chain[80];
  unsigned n = 0U, link = 0U;
  int i;
  for (i = 0; i < v->width * (int)LINES; ++i) g_sprites[i] = 0U;
  do { chain[n++] = (uint8_t)link; link = g_ram[table + link * 8U + 3U] & 0x7FU; } while (link != 0U && link < 80U && n < 80U);
  if (table == R_TABLE2 && g_ram[R_ZONE] == 0xDU) coop_tower(v, cx, cy, left);
  while (n-- > 0U) {
    const uint8_t *s = g_ram + table + chain[n] * 8U;
    int x = (int)(u16(s, 6U) & 0x7FFU);   /* eleven bits: objects are built up to 128 pixels beside the picture, and some are wide */
    if (x >= 0x600) x -= 0x800;
    if (g_shut != 0U && is_door(u16(s, 4U)) != 0) continue;   /* drawn shut, with the level */
    if (table != R_TABLE2 || is_tower(u16(s, 4U)) == 0) coop_sprite(v, s[2], u16(s, 4U), x + left - 128, (int)(u16(s, 0U) & 0x3FFU) - 128);
  }
}
static void coop_sprites(SegaModView *v, unsigned priority) {
  const uint8_t *s = g_sprites + (size_t)g_top * (size_t)v->width;
  int i;
  for (i = 0; i < v->width * v->height; ++i) if (s[i] != 0U && ((unsigned)(s[i] >> 6) & 1U) == priority) { const uint8_t *k = v->colour[s[i] & 0x3FU]; uint8_t *p = v->rgba + (size_t)i * 4U; p[0] = k[0]; p[1] = k[1]; p[2] = k[2]; }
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

/* The game's memory as it was for the picture on the screen. An interrupt that finds the game at work changes nothing in the picture (src/two_views.asm: hook_late), so the memory of that moment, half of it already the next
 * picture's, is not its memory: the one before is. */
static uint8_t g_kept[0x10000];
static const uint8_t *coop_ram(const uint8_t *now) {
  uint32_t i;
  if (now[R_WAITS] == 0U && g_kept[R_WAITS] != 0U && u16(g_kept, R_ZONE) == u16(now, R_ZONE) && g_kept[R_MODE] == now[R_MODE] && g_kept[R_STARTED] == now[R_STARTED] && u16(g_kept, R_COOP) != 0U) return g_kept;
  for (i = 0U; i < sizeof g_kept; ++i) g_kept[i] = now[i];
  return now;
}

/* One player's picture from a table of sprites: `cx`, `cy` the camera, `at` the columns of the view left of it; the backdrop is in g_scroll. From line `surface` on, under water, the colours are others. */
static void coop_draw(SegaModView *v, const SegaGenesisFrameView *frame, uint32_t table, int cx, int cy, int at, int surface) {
  const int wet = g_ram[R_WATER] != 0U ? 1 : 0;
  int part;
  unsigned p;
  v->rgba = g_two; v->height = (int)LINES; v->vram = frame->vram;
  coop_back_read(v, at);
  coop_sprites_read(v, table, cx, cy, at);
  for (part = 0; part < 2; ++part) {
    const int from = part == 0 ? 0 : surface, to = part == 0 ? surface : (int)LINES;
    if (to <= from) continue;
    g_top = from; v->rgba = g_two + (size_t)from * (size_t)v->width * 4U; v->height = to - from;
    sega_mod_view_colours(v, wet == 0 ? frame->lines[0].cram : g_ram + (part == 0 ? R_COLOURS : R_COLOURS_WET));
    sega_mod_view_rect(v, 0, 0, v->width, v->height, v->colour[frame->lines[0].registers[7] & 0x3FU]);
    for (p = 0U; p < 2U; ++p) { coop_back(v, at, p); coop_level(v, cx - at, cy + from, p); coop_sprites(v, p); }
  }
  v->rgba = g_two; v->height = (int)LINES;
}

/* The line from which the colours are those under water. `frame`: the picture on the screen, where the console has changed them; NULL: the second camera's. */
#define DIP 2   /* lines between the surface and that change */
static int coop_surface(const SegaGenesisFrameView *frame, int cy) {
  int l, i;
  if (g_ram[R_WATER] == 0U) return (int)LINES;
  if (frame != NULL) for (l = (int)LINES - 1; l > 0; --l) for (i = 0; i < 128; ++i) if (frame->lines[l].cram[i] != frame->lines[l - 1].cram[i]) return l;
  l = s16(u16(g_ram, R_SURFACE)) - cy;
  return l <= 0 ? 0 : between(l + DIP, 0, (int)LINES);
}

/* Hands the picture to the host, in the middle of `side` columns on each side: where a part of the window is wider than the game's objects reach, the rest of it stays black. */
static void coop_show(const SegaGenesisFeatures *f, uint32_t player, const SegaModView *v, int side) {
  const int width = 320 + 2 * side, edge = (width - v->width) / 2;
  int l, i;
  if (edge <= 0) { (void)f->players->view(player, (uint32_t)v->width, LINES, g_two, 0U); return; }
  for (l = 0; l < (int)LINES; ++l) {
    const uint8_t *s = g_two + (size_t)l * (size_t)v->width * 4U;
    uint8_t *d = g_framed + (size_t)l * (size_t)width * 4U;
    for (i = 0; i < edge * 4; ++i) d[i] = d[(width - edge) * 4 + i] = 0U;
    for (i = 0; i < v->width * 4; ++i) d[edge * 4 + i] = s[i];
  }
  (void)f->players->view(player, (uint32_t)width, LINES, g_framed, 0U);
}

/* The game's own picture, while the sprite table is as wide as a shared screen needs it (the menu, a title card): the table has more than the nine bits that the console reads of a sprite's column, so it says itself which ones
 * would come round. */
static int coop_wide(void) { return u16(g_ram, R_COOP) == COOP_SHARED ? 1 : 0; }
static unsigned coop_far(uint8_t *out, unsigned shut) {
  unsigned n = 0U, i;
  for (i = 0U; i < ENTRIES; ++i) {
    const uint8_t *s = g_ram + R_TABLE + i * 8U;
    if ((u16(s, 6U) & 0x7FFU) >= 512U || (shut != 0U && is_door(u16(s, 4U)) != 0)) out[n++] = (uint8_t)i;
  }
  return n;
}

/* `side`: the columns shown on each side of the picture, `range`: the camera's last place in this act (0 = centred), `layout`: the choice of status display, `join`: on one screen there is one picture while both are in it. 0: the game's own
 * picture is the only one. */
/* JOIN VIEW: one picture from when both are well inside of its middle 320 columns until one leaves it. The joined picture and the two halves are not equally wide, so one rule for both ways would go back and forth. */
static int g_together;
static int coop_together(int x, int y, int left, int right) {
  g_together = g_together != 0 ? (x > 16 - left && x < 304 + right && y > 0 && y < (int)LINES ? 1 : 0) : (x > 48 && x < 272 && y > 24 && y < (int)LINES - 24 ? 1 : 0);
  return g_together;
}
static int g_split;   /* the last picture that was rendered had one for the second player too: presentation only */
static int coop_picture(const SegaGenesisFeatures *f, int side, int range, uint32_t layout, uint32_t join) {
  const SegaGenesisFrameView *frame = f->frame;
  const int shared = f->players->online() == 0U && u16(g_ram, R_COOP) == COOP_SHARED ? 1 : 0, margin = shared == 0 || side < BESIDE_MOST ? side : BESIDE_MOST;   /* online each picture is as wide as the first player's own one */
  const int tx = (int)u16(g_ram, R_PARTNER + O_X), ty = s16(u16(g_ram, R_PARTNER + O_Y)), camx = (int)u16(g_ram, R_CAMX), camy = s16(u16(g_ram, R_CAMY));
  const int cx = (int)u16(g_ram, R_VIEW2), cy = s16(u16(g_ram, R_VIEW2 + 2U));
  const int before = g_split;
  int at, l;
  SegaModView v;
  g_split = 0;
  if (coop_can(g_ram[R_MODE], u16(g_ram, R_WHO), u16(g_ram, R_TWO_PLAYERS), g_ram[R_PARTNER]) == 0 || u16(g_ram, R_COOP) == 0U || pl.usable == 0 || pl.width != 320 || pl.height != (int)LINES) return 0;
  v.width = 320 + 2 * margin;
  at = view_at(camx, range, margin);
  if (shared == 0 || join == 0U) g_together = 0;
  else if (coop_together(tx - camx, ty - camy, at, 2 * margin - at) != 0) return 0;   /* both are in the game's own picture */
  g_split = 1;
  if (shared != 0 && before != 0) {   /* on a shared screen the first player's picture is made the same way: the console's own has no sprites farther than 64 pixels beside it. Not in the first one: the window is divided from the next on, and this one is still as wide as all of it */
    const int px = -s16(u16(g_ram, R_HSCROLL));
    g_scroll.y = s16(u16(g_ram, R_VSCROLL_BG));
    for (l = 0; l < (int)LINES; ++l) g_scroll.hs[l] = (int16_t)s16(u16(g_ram, R_HSCROLL + (uint32_t)l * 4U + 2U));
    coop_draw(&v, frame, R_TABLE, px, s16(u16(g_ram, R_ROWS)), at, coop_surface(frame, camy));
    if (layout != HUD_OFF) coop_hud(&v, layout == HUD_WIDE ? 0 : at + 16 - HUD_PAD);
    coop_show(f, 1U, &v, side);
  }
  at = view_at(cx, range, margin);
  backdrop(&g_scroll, cx, cy);
  coop_draw(&v, frame, R_TABLE2, cx, cy, at, coop_surface(NULL, cy));
  coop_small(f, &v, tx - cx + at);
  if (layout != HUD_OFF) coop_hud(&v, layout == HUD_WIDE ? 0 : at + 16 - HUD_PAD);
  coop_arrow(&v, (int)u16(g_ram, R_PLAYER + O_X) - cx + at, s16(u16(g_ram, R_PLAYER + O_Y)) - cy);
  coop_show(f, 2U, &v, side);
  return shared != 0 && before != 0 ? 1 : 0;
}
#endif
