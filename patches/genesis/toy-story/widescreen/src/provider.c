/* Toy Story (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest routines (src/widescreen.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the level: the game keeps only the columns under the picture in the plane, so the others are read from its own map of the level in work memory, line by line where a rug or a road lies in perspective;
 * (2) the backdrop: the plane comes around by itself, and the floor of a room, whose lines repeat after 96 to 143 pixels, goes on with the picture's own pixels;
 * (3) the lives, the stars and the hat at the ends of the view;
 * (4) the race's own road, houses and sky, with its hedges as in a mirror, and drawn art of this package beside pictures without scenery: a sky with clouds for the title, the story and the cards, a cabinet's posts for the maze;
 * (5) a pause menu over the game's own pause, and a level choice on the title.
 *
 * The work-RAM facts come from the ROM image and from watched work memory (0xFFxxxx, big-endian): 0x0498 = the level, 0x049A = its place in the order, 0x04A0/A2/A4 = the lives, the health and its picture, 0x05B4/B6 = the camera,
 * 0x05C2 = the width of the map in blocks of 32 pixels, 0x05EC..F2 = the camera's limits, 0x0636 = how the backdrop moves, 0x0650 = the pause, 0x38DC = the blocks (4 x 4 cells), 0x58DC = the map (a byte for each block). */
#define MENU_TITLE "TOY STORY"
#define MOD_ID "toy-story-widescreen"
#define PICK_HINT "C  CHOOSE A LEVEL"
#define GO_CHOICES 18U
#define LIT_CELLS 40U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_REFILL, MENU_ITEMS };

/* The panel: yellow letters with a red edge on blue. */
#define BRIGHT 0xFFE830FFU
#define WHITE 0xF8F8FFFFU
#define DIM 0xB0D8FFFFU
#define SHADE 0x501008FFU
#define RULE 0xE83028FFU
#define CURSOR 0xF0402880U
#define PANEL_TOP 0x2058C0U
#define PANEL_END 0x102058U
#define PANEL_LINE 0xFFE040FFU
#define PANEL_INNER 0x4088E8FFU
#include "src/kit.h"

#define FRAME_HOOK 0x400U      /* what the vertical interrupt does: it tells a level from a page */
#define LINE_HOOK 0x404U
#define START_AT 0x410U
#define DEMO 0x416U
#define LEVEL 0x498U
#define PLACE 0x49AU
#define STARS 0x49EU
#define LIVES 0x4A0U
#define HEALTH 0x4A2U
#define HEALTH_SHOWN 0x4A4U
#define CAMERA_X 0x5B4U
#define CAMERA_Y 0x5B6U
#define MAP_WIDE 0x5C2U
#define LIMIT_LEFT 0x5ECU
#define LIMIT_RIGHT 0x5F0U
#define LEVEL_OVER 0x61EU
#define SCENE 0x634U
#define DROP_KIND 0x636U
#define PAUSED 0x650U
#define BANNER 0x678U
#define TITLE_TIME 0x686U
#define TITLE_PAD 0x69AU
#define ROAD_PAUSED 0x774U
#define MAZE_PAUSED 0xB14U
#define DOG_TIME 0xADEU
#define DOG_REACH 0xAF4U         /* for hook_dog and hook_bite */
#define BLOCKS 0x38DCU
#define MAP 0x58DCU
#define MAP_BYTES 0x2000U
#define HOOK_PAGE 0x2392U
#define HOOK_PLAY 0x23DEU
#define LINE_NONE 0x23AEU
#define LEVEL_ROAD 0x32U
#define LEVEL_MAZE 0x3CU
#define LEVEL_CLAW 0x0EU
#define LEVEL_DOG 0x0CU
#define HEALTH_FULL 4U
#define HEALTH_SHOWN_FULL 0x4000U
#define LIVES_MAX 9U
#define GO_MARK 0x4000U        /* for hook_done: no count of the stars */

static const char *const k_level_names[GO_CHOICES] = {
  "THAT OLD ARMY GAME", "RED ALERT", "EGO CHECK", "NIGHTMARE BUZZ", "A BUZZ CLIP", "REVENGE OF TOYS", "RUN REX RUN", "BUZZ BATTLE", "FOOD AND DRINK", "INSIDE THE MACHINE", "THE MACHINE'S MAZE", "THE CLAW",
  "SID'S WORKBENCH", "MUTANT TOYS", "ROLLER BOB", "DAY-TOY-NA", "LIGHT MY FIRE", "ROCKET MAN"};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_level_names, GO_CHOICES, 0U}, {"STATUS SPRITES", ROW_CHOICE, k_hud_names, 3U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"INFINITE LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"INVINCIBLE", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL HEALTH", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t game_in_play(const SegaModHost *h) {
  const uint32_t place = get(h, PLACE, 2U) & 0xFFU, level = get(h, LEVEL, 2U), hook = get(h, FRAME_HOOK, 4U), lives = get(h, LIVES, 2U);
  if (get(h, DEMO, 2U) != 0U || place == 0U || place > GO_CHOICES || level == 0U || lives > LIVES_MAX) return 0U;
  return level == LEVEL_ROAD || level == LEVEL_MAZE ? (get(h, LINE_HOOK, 4U) != LINE_NONE ? 1U : 0U) : hook == HOOK_PLAY ? 1U : 0U;
}
static uint32_t game_paused(const SegaModHost *h) {
  const uint32_t level = get(h, LEVEL, 2U);
  return level == LEVEL_ROAD ? (get(h, ROAD_PAUSED, 2U) == 1U ? 1U : 0U) : level == LEVEL_MAZE ? (get(h, MAZE_PAUSED, 2U) == 1U ? 1U : 0U) : (get(h, PAUSED, 2U) & 0x8000U) != 0U ? 1U : 0U;
}
/* The title counts down to the demonstration and remembers the buttons it has seen. */
static uint32_t game_title(const SegaModHost *h) {
  const uint32_t time = get(h, TITLE_TIME, 2U);
  return get(h, FRAME_HOOK, 4U) == HOOK_PAGE && get(h, LINE_HOOK, 4U) == LINE_NONE && get(h, LEVEL, 4U) == 0U && get(h, LIVES, 2U) == 0U && time != 0U && time <= 0x258U && get(h, TITLE_PAD, 1U) == 0U && get(h, TITLE_PAD + 1U, 1U) != 0U ? 1U : 0U;
}
static uint32_t game_here(const SegaModHost *h) { const uint32_t place = get(h, PLACE, 2U) & 0xFFU; return place != 0U && place <= GO_CHOICES ? place - 1U : 0U; }
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) {   /* the game's own title where the row of GO TO has no room for it */
  const uint32_t n = game_here(h);
  (void)append(line, 0U, cap, n == 5U ? "REVENGE OF THE TOYS" : n == 9U ? "INSIDE THE CLAW MACHINE" : n == 13U ? "BATTLE OF THE MUTANT TOYS" : k_level_names[n]);
}
/* A level that is over leads to the next one: the place before the wanted one, and the end of this level. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (get(h, SCENE, 2U) != 0U) return 0U;
  if (wr(h, PLACE, 2U, GO_MARK | n) != 0) return 1U;
  (void)wr(h, LEVEL_OVER, 2U, 1U);
  return 1U;
}
/* A new game starts after the level of this word, which the game sets to 0 only when it is switched on. */
static void game_start(const SegaModHost *h, uint32_t n) {
  if (get(h, PLACE, 2U) == 0U && get(h, START_AT, 2U) != n) (void)wr(h, START_AT, 2U, n);
}
static uint32_t refill(const SegaModHost *h) {   /* never revives */
  const uint32_t now = get(h, HEALTH, 2U);
  if (now < HEALTH_FULL) { (void)wr(h, HEALTH, 2U, HEALTH_FULL); (void)wr(h, HEALTH_SHOWN, 2U, HEALTH_SHOWN_FULL); }
  return 1U;
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) { return row == ITEM_REFILL ? refill(h) : 0U; }
static uint32_t game_word_max(uint32_t i) { return i == 0U ? LIVES_MAX + 1U : 0U; }   /* st.game[0] = the lives kept + 1 */
static void game_keep(const SegaModHost *h) {
  const uint32_t lives = get(h, LIVES, 2U);
  if (st.option[ITEM_LIVES] == 0U) st.game[0] = 0U;
  else if (lives <= LIVES_MAX) {   /* the highest count seen is kept (one at least, so that a loss is never the last); a loss is written back */
    if (lives + 1U > st.game[0]) st.game[0] = lives + 1U;
    if (st.game[0] < 2U) st.game[0] = 2U;
    if (lives + 1U < st.game[0]) (void)wr(h, LIVES, 2U, st.game[0] - 1U);
  }
  if (st.option[ITEM_INVINCIBLE] != 0U) (void)refill(h);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_health = UNKNOWN, g_lives = UNKNOWN, g_stars = UNKNOWN, g_level = UNKNOWN;
static int32_t g_left = -1;
static uint32_t g_reach;   /* how far the view of the last frame reaches beyond the level's picture on the left */
static void game_forget(void) { g_health = g_lives = g_stars = g_level = UNKNOWN; g_left = -1; g_reach = 0U; }
/* The dog is drawn only from its shoulders on: it runs at the left edge of the view, not at the one of the picture. */
static void keep_dog(const SegaModHost *h) {
  const uint32_t reach = get(h, DOG_TIME, 2U) != 0U ? g_reach : 0U;
  if (get(h, DOG_REACH, 2U) != reach) (void)wr(h, DOG_REACH, 2U, reach);
}
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t play = game_in_play(h), health = get(h, HEALTH, 2U), lives = get(h, LIVES, 2U), stars = get(h, STARS, 2U), level = get(h, LEVEL, 2U);
  if (st.pick != 0U && game_title(h) != 0U) (void)wr(h, TITLE_TIME, 2U, 0x200U);   /* the title waits while the chooser is open */
  if (play == 0U) { g_health = g_stars = UNKNOWN; return; }
  if (level == LEVEL_DOG) keep_dog(h);
  if (quiet == 0U && g_health != UNKNOWN && level == g_level) {
    if (lives < g_lives || (health > HEALTH_FULL && g_health <= HEALTH_FULL)) feel(h, 65535U, 32000U, 700U);   /* a try is over */
    else if (health < g_health) feel(h, 42000U, 52000U, 220U);                                                 /* a hit */
    else if (lives > g_lives && st.option[ITEM_LIVES] == 0U) feel(h, 12000U, 40000U, 160U);                    /* a new life */
    else if (health > g_health && st.option[ITEM_INVINCIBLE] == 0U) feel_lightly(h, 8000U, 26000U, 100U);
    else if (stars > g_stars) feel_lightly(h, 0U, 18000U, 45U);                                                /* a star */
  }
  g_health = health; g_lives = lives; g_stars = stars; g_level = level;
}

/* ------------------------------------------------------------------------------------------------------------ the sky */
/* A blue wall with clouds: three round heads on a flat foot, each row of clouds half a step beside the one above. */
static uint32_t cloud_at(int32_t x, int32_t y) {   /* 0 = sky, 1 = the edge, 2 = white, 3 = the shaded foot */
  static const int32_t head[4][3] = {{-15, 3, 8}, {-3, -4, 13}, {12, 1, 10}, {22, 5, 6}};
  uint32_t seen = 0U;
  int32_t i;
  if (y > 9) return 0U;
  for (i = 0; i < 4; ++i) {
    const int32_t dx = x - head[i][0], dy = y - head[i][1], d = dx * dx + dy * dy, r = head[i][2];
    if (d <= (r - 2) * (r - 2)) seen = y > 6 ? 3U : 2U;
    else if (d <= r * r && seen == 0U) seen = 1U;
  }
  return seen;
}
static uint32_t sky(int32_t u, int32_t y, uint32_t right) {
  const int32_t row = (y + 20) / 56, in = (y + 20) % 56 - 28, step = 88, shift = (row & 1) != 0 ? 44 : 0, x = (right != 0U ? u + 30 : 220 - u) + shift;
  const uint32_t c = cloud_at(x % step - 44, in);
  if (u < 2) return u == 0 ? 0x081028FFU : 0xF0D038FFU;
  if (c == 1U) return rgba_of(150, 200, 244);
  if (c == 2U) return rgba_of(240, 246, 255);
  if (c == 3U) return rgba_of(196, 218, 246);
  return rgba_of(60 + y / 6, 130 + y / 5, 222);
}

/* The maze is 256 pixels wide: a post of the machine with a row of lamps on each side, and nothing beyond. The posts leave room for the menu in the shared 65536 pixels. */
#define POST_W 72
static uint32_t post(int32_t u, int32_t y) {
  const int32_t lamp_y = y % 32 - 16, lamp_x = u - 36, d = lamp_x * lamp_x + lamp_y * lamp_y;
  if (u < 2 || u >= POST_W - 2) return 0x0C0814FFU;
  if (u < 8 || u >= POST_W - 8) { const int32_t k = u < 8 ? u - 2 : POST_W - 3 - u; return rgba_of(90 + 26 * k, 40 + 12 * k, 130 + 22 * k); }
  if (d <= 81) {   /* a lamp: red and yellow in turn */
    const int32_t shine = (lamp_x + 3) * (lamp_x + 3) + (lamp_y + 3) * (lamp_y + 3) <= 6 ? 1 : 0, dim = d / 2;
    if (d > 64) return 0x30204CFFU;
    if (shine != 0) return 0xFFFFF0FFU;
    return (y / 32 & 1) != 0 ? rgba_of(240 - dim, 70 - dim, 50 - dim) : rgba_of(250 - dim, 210 - dim, 70 - dim);
  }
  if ((u == 14 || u == POST_W - 15) && y % 16 >= 6 && y % 16 < 9) return 0xB8A8D8FFU;   /* rivets */
  return rgba_of(66 - (u < 36 ? 36 - u : u - 36) / 2, 34, 108 - (u < 36 ? 36 - u : u - 36));
}

/* ------------------------------------------------------------------------------------------------------------ the level beside the picture */
static int32_t cell_of(int32_t v) { return v >= 0 ? v / 8 : -((7 - v) / 8); }

/* The word of a cell of the level from the game's own map. */
static uint32_t map_word(const SegaGenesisFrameView *v, int32_t wide, int32_t row, int32_t col) {
  const int32_t at = (row >> 2) * wide + (col >> 2);
  if (row < 0 || col < 0 || col >= wide * 4 || at >= (int32_t)MAP_BYTES) return 0U;
  return ram16(v, BLOCKS + (uint32_t)v->work_ram[MAP + (uint32_t)at] * 32U + (uint32_t)((row & 3) * 4 + (col & 3)) * 2U);
}

#define MAP_COLS 128
#define MAP_ROWS 30
static uint16_t g_map[MAP_COLS * MAP_ROWS];
/* Each line stands where its own scroll says, nearest to the camera. 0 = the plane is not the map (a picture that a level draws by itself). */
static uint32_t serve_level(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t m) {
  int16_t delta[PICTURE_H];
  const int32_t wide = (int32_t)ram16(v, MAP_WIDE), cx = s16(ram16(v, CAMERA_X)), cy = s16(ram16(v, CAMERA_Y));
  int32_t hs = 0, vs = 0, y, world, least = 0, most = 0, rows, row0, x0, c, same = 0, seen = 0;
  if (wide < 8 || wide > 1024 || vdp->read_vscroll(v->lines[0].vsram, v->lines[0].registers, 0U, 0U, &vs) != 0) return 0U;
  world = cy + ((((vs - cy) & 255) ^ 128) - 128);   /* the plane holds 256 lines of the level */
  rows = (world - vs) / 8; row0 = vs >> 3;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t at;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 0U, (uint32_t)y, &hs) != 0) return 0U;
    at = cx + ((((-hs - cx) & 511) ^ 256) - 256);
    delta[y] = (int16_t)((at + hs) / 8);
    if (y == 0 || at < least) least = at;
    if (y == 0 || at > most) most = at;
    if (y % 24 == 4)
      for (c = 20; c < PICTURE_W; c += 40, ++seen) same += map_word(v, wide, (y + world) >> 3, (at + c) >> 3) == cell_word(v, 0U, (y + vs) >> 3, (c - hs) >> 3) ? 1 : 0;
  }
  if (same * 8 < seen * 5) return 0U;
  x0 = cell_of(least - left) - 1;
  if (most - least > MAP_COLS * 8 - PICTURE_W - 2 * m - 24) x0 = cell_of((least + most) / 2 - left) - (MAP_COLS - (PICTURE_W + 2 * m) / 8) / 2;
  for (y = 0; y < MAP_ROWS; ++y) for (c = 0; c < MAP_COLS; ++c) g_map[y * MAP_COLS + c] = (uint16_t)map_word(v, wide, row0 + y + rows, x0 + c);
  (void)r->scenery_window(0U, x0, row0, MAP_COLS, MAP_ROWS, g_map);
  (void)r->scenery_row_origin(0U, delta, PICTURE_H, (uint32_t)sizeof delta);
  return 1U;
}

/* The floor of a room: line k of it moves by (camera modulo 128) x (3/4 + k/128), so it repeats after 96 + k pixels. Its plane has nothing for the columns beside the picture, and no words could move by such steps: the
 * picture's own pixels, one period further in, are drawn behind everything as patterns of this package. */
#define FLOOR_LINE 176
#define FLOOR_LINES 48
#define FLOOR_CELLS 16   /* on each side */
static GenesisVirtualSpriteSet g_floor;
static int32_t floor_first(const SegaGenesisFrameView *v) {   /* the first line of the floor; PICTURE_H = none */
  const uint32_t kind = ram16(v, DROP_KIND);
  if (kind == 1U) { const int32_t below = 0x320 - s16(ram16(v, CAMERA_Y)); return FLOOR_LINE + clamp0(below, FLOOR_LINES); }
  return kind == 5U ? FLOOR_LINE : PICTURE_H;
}
static void draw_floor(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t first, int32_t left, int32_t right) {
  uint32_t side, n = 0U, i;
  int32_t x, y, sx, sy;
  if (r->size < offsetof(SegaGenesisRenderApi, virtual_sprites) + sizeof r->virtual_sprites || r->virtual_sprites == NULL) return;
  for (i = 0U; i < 2U * FLOOR_CELLS * (FLOOR_LINES / 8) * 32U; ++i) g_floor.authored_vram[i] = 0U;
  for (i = 0U; i < 128U; ++i) g_floor.authored_cram[i] = v->lines[200].cram[i];
  g_floor.budget_mode = GENESIS_VSPRITE_BUDGET_EXTENDED; g_floor.space = GENESIS_VSPRITE_SPACE_PRESENTATION;
  for (side = 0U; side < 2U; ++side) {
    const int32_t wide = side == 0U ? left : right;
    for (sx = 0; sx < FLOOR_CELLS; sx += 4)
      for (sy = 0; sy < FLOOR_LINES / 8; sy += sy == 0 ? 4 : 2) {
        const int32_t tall = sy == 0 ? 4 : 2, x0 = side == 0U ? -8 * (sx + 4) : PICTURE_W + 8 * sx;
        const uint32_t tile = (side * FLOOR_CELLS * (FLOOR_LINES / 8)) + (uint32_t)(sx * (FLOOR_LINES / 8) + sy * 4);
        uint32_t hue[4] = {0U, 0U, 0U, 0U}, best = 0U;
        GenesisVirtualSprite *s;
        if (sx * 8 >= wide || n >= GENESIS_VSPRITE_MAX) continue;
        for (y = 0; y < tall * 8; ++y) {
          const int32_t line = FLOOR_LINE + sy * 8 + y, period = 96 + line - first;
          if (line < first) continue;
          for (x = 0; x < 32; ++x) {
            int32_t from = x0 + x;
            uint32_t c;
            while (from < 0) from += period;
            while (from >= PICTURE_W) from -= period;
            c = plane_pixel(v, vdp, 1U, from, line) & 63U;
            if (c == 0U) continue;
            ++hue[c >> 4];
            g_floor.authored_vram[(tile + (uint32_t)((x >> 3) * tall + (y >> 3))) * 32U + (uint32_t)(y & 7) * 4U + (uint32_t)(x & 7) / 2U] |= (uint8_t)((c & 15U) << ((x & 1) != 0 ? 0 : 4));
          }
        }
        for (i = 1U; i < 4U; ++i) if (hue[i] > hue[best]) best = i;
        s = &g_floor.sprites[n++];
        s->provenance = GENESIS_VSPRITE_MOD_AUTHORED; s->layer = GENESIS_VSPRITE_LAYER_BEHIND_PLANES; s->width_cells = 4U; s->height_cells = (uint8_t)tall; s->palette = (uint8_t)best;
        s->tile_index = (uint16_t)tile; s->x = (int16_t)x0; s->y = (int16_t)(FLOOR_LINE + sy * 8);
      }
  }
  g_floor.count = n;
  if (n != 0U) (void)r->virtual_sprites(&g_floor);
}

#define EMPTY_COLS 80U
#define EMPTY_ROWS 8
static uint16_t g_empty[EMPTY_COLS * EMPTY_ROWS];
static uint32_t empty_cell(const SegaGenesisFrameView *v) {   /* 0x600 = none */
  uint32_t i, cell;
  for (cell = 0U; cell < 0x600U; ++cell) {
    for (i = 0U; i < 32U && v->vram[cell * 32U + i] == 0U; ++i) { }
    if (i == 32U) break;
  }
  return cell;
}
/* The backdrop: the plane itself, and empty cells where the floor is drawn. */
static void serve_backdrop(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t first) {
  uint8_t rows[PICTURE_H / 8];
  int16_t delta[PICTURE_H];
  int32_t y, hs = 0, vs = 0;
  uint32_t i, cell;
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = 0; y < PICTURE_H; ++y) if (y < first) rows[y >> 3] |= (uint8_t)(1U << (y & 7));
  (void)r->scenery_generic_rows(1U, rows, PICTURE_H, PICTURE_H / 8U);
  if (first >= PICTURE_H) return;
  cell = empty_cell(v);
  if (cell == 0x600U || vdp->read_vscroll(v->lines[first].vsram, v->lines[first].registers, 1U, 0U, &vs) != 0) return;
  for (y = 0; y < PICTURE_H; ++y) { if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &hs) != 0) return; delta[y] = (int16_t)(hs >> 3); }
  for (i = 0U; i < EMPTY_COLS * EMPTY_ROWS; ++i) g_empty[i] = (uint16_t)cell;
  (void)r->scenery_window(1U, -18, (first + vs) >> 3, EMPTY_COLS, EMPTY_ROWS, g_empty);
  (void)r->scenery_row_origin(1U, delta, PICTURE_H, (uint32_t)sizeof delta);
}

/* Sprites are left out only together with something drawn: here one clear pixel. */
static void hud_drop(const SegaGenesisRenderApi *r, const HudPiece *list, uint32_t n) {
  static const uint8_t clear[4] = {0U, 0U, 0U, 0U};
  if (layer_open(r, 0U, 1U, 0, 0, 1U, 1U, 0U) == 0U) return;
  (void)r->overlay_bitmap(0, 0, 1U, 1U, clear, 4U);
  hud_leave_out(r, list, n);
}
static void hud_show(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const HudPiece *list, uint32_t n) {
  if (st.option[ITEM_HUD] == HUD_WIDE) hud_move(r, v, vdp, list, n);
  else hud_drop(r, list, n);
}

/* ------------------------------------------------------------------------------------------------------------ the race and the maze: 256 pixels */
#define NARROW_W 256
#define RACE_COLS 60
#define RACE_ROWS 54
static uint16_t g_race[2][RACE_COLS * RACE_ROWS];
static uint32_t race_frame(const SegaGenesisFrameView *v) {
  const uint16_t *top = v->lines[8].registers, *road = v->lines[200].registers;
  return v->width == (uint32_t)NARROW_W && ram16(v, LEVEL) == LEVEL_ROAD && plane_cols(top) == 128U && (top[11] & 3U) == 0U && (road[11] & 3U) == 3U ? 1U : 0U;
}
/* The road is 512 pixels wide in its plane and is served from there. Above it the sky and the houses come around after 512 pixels in the right half of their plane, and the hedges and the trucks, which the game draws only
 * as wide as the picture, go on as in a mirror: their part above the horizon stands in one place of the plane, their part below it in another. */
static void serve_race(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  uint8_t rows[PICTURE_H / 8];
  int16_t delta[PICTURE_H];
  int32_t y, c, first = 0, hs[3] = {0, 0, 0}, vs[3] = {0, 0, 0}, x0, row0;
  while (first < PICTURE_H && (v->lines[first].registers[11] & 3U) == 0U) ++first;
  if (vdp->read_hscroll(v->vram, v->lines[8].registers, 0U, 8U, &hs[0]) != 0 || vdp->read_vscroll(v->lines[8].vsram, v->lines[8].registers, 0U, 0U, &vs[0]) != 0
      || vdp->read_hscroll(v->vram, v->lines[8].registers, 1U, 8U, &hs[1]) != 0 || vdp->read_vscroll(v->lines[8].vsram, v->lines[8].registers, 1U, 0U, &vs[1]) != 0
      || vdp->read_hscroll(v->vram, v->lines[200].registers, 1U, 200U, &hs[2]) != 0 || vdp->read_vscroll(v->lines[200].vsram, v->lines[200].registers, 1U, 0U, &vs[2]) != 0) return;
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = 0; y < PICTURE_H; ++y) { delta[y] = 0; if (y >= first) rows[y >> 3] |= (uint8_t)(1U << (y & 7)); }
  x0 = cell_of(-hs[0] - m) - 1; row0 = vs[0] >> 3;
  for (y = 0; y < RACE_ROWS; ++y) for (c = 0; c < RACE_COLS; ++c) g_race[0][y * RACE_COLS + c] = (uint16_t)cell_word(v, 0U, row0 + y, 64 + ((x0 + c) & 63));
  (void)r->scenery_generic_rows(0U, rows, PICTURE_H, PICTURE_H / 8U);
  (void)r->scenery_window(0U, x0, row0, RACE_COLS, 20U, g_race[0]);
  (void)r->scenery_row_origin(0U, delta, PICTURE_H, (uint32_t)sizeof delta);
  /* the window's column 0 stands 13 cells left of the picture on every line */
  x0 = cell_of(-hs[1]) - 13; row0 = vs[1] >> 3;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t at = 0;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &at) != 0) return;
    delta[y] = (int16_t)(cell_of(-hs[1]) - cell_of(-at));
  }
  for (y = 0; y < RACE_ROWS; ++y) {
    const int32_t row = row0 + y, own = cell_of(row < (first + vs[1]) / 8 + 2 ? -hs[1] : -hs[2]);
    for (c = 0; c < RACE_COLS; ++c) {
      const int32_t in = c - 13;
      g_race[1][y * RACE_COLS + c] = (uint16_t)(in < 0 ? cell_word(v, 1U, row, own - 1 - in) ^ 0x0800U : in >= NARROW_W / 8 ? cell_word(v, 1U, row, own + 2 * (NARROW_W / 8) - 1 - in) ^ 0x0800U : cell_word(v, 1U, row, own + in));
    }
  }
  (void)r->scenery_window(1U, x0, row0, RACE_COLS, RACE_ROWS, g_race[1]);
  (void)r->scenery_row_origin(1U, delta, PICTURE_H, (uint32_t)sizeof delta);
}
/* The hat, the lives and the battery stand at the right end in one block. The word PAUSE waits left of the picture, where the wide view would show it. */
#define PARKED_WORD 0x518U
#define RACE_HUD_PX (HUD_PX_W * 64)
static void draw_race(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  Piece p[80];
  HudPiece list[16];
  const uint32_t n = sprites(v, p), mode = st.option[ITEM_HUD];
  uint32_t i, k = 0U, parked = 0U;
  int32_t x0 = NARROW_W, x1 = 0, y0 = PICTURE_H, y1 = 0, px, py, w, hh;
  serve_race(r, v, vdp, m);
  if (hud_can_move(r) == 0U) return;
  for (i = 0U; i < n && k < 15U; ++i) {
    const uint32_t tile = p[i].word & 0x7FFU;
    if (tile == PARKED_WORD && parked == 0U && (p[i].x < 0 || p[i].x >= NARROW_W)) { list[15].p = p[i]; parked = 1U; continue; }
    if (mode == HUD_CLASSIC || tile < 0x528U || tile > 0x560U || (tile > 0x52CU && tile < 0x54CU) || p[i].x < 200 || p[i].x + p[i].w > NARROW_W || p[i].y < 0 || p[i].y + p[i].h > PICTURE_H) continue;
    list[k].p = p[i]; list[k++].right = 1U;
    if (p[i].x < x0) x0 = p[i].x;
    if (p[i].x + p[i].w > x1) x1 = p[i].x + p[i].w;
    if (p[i].y < y0) y0 = p[i].y;
    if (p[i].y + p[i].h > y1) y1 = p[i].y + p[i].h;
  }
  w = x1 - x0; hh = y1 - y0;
  if (k != 0U && mode == HUD_WIDE && w * hh <= RACE_HUD_PX) {
    for (px = 0; px < w * hh * 4; ++px) g_hud[1][px] = 0U;
    for (i = k; i-- > 0U;)
      for (py = 0; py < list[i].p.h; ++py) for (px = 0; px < list[i].p.w; ++px) {
        const uint32_t c = piece_pixel(v, &list[i].p, px, py);
        uint8_t *d = g_hud[1] + ((size_t)(list[i].p.y - y0 + py) * (size_t)w + (size_t)(list[i].p.x - x0 + px)) * 4U;
        if (c != 0U && vdp->cram_rgb(v->lines[list[i].p.y + py].cram, c, d) == 0) d[3] = 0xFFU;
      }
    if (layer_open(r, 2U, 1U, x1 - NARROW_W, y0, (uint32_t)w, (uint32_t)hh, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, (uint32_t)hh, g_hud[1], (uint32_t)w * 4U);
    else k = 0U;
    if (parked != 0U) list[k++].p = list[15].p;
    if (k > parked) hud_leave_out(r, list, k);
  } else {
    if (parked != 0U) list[k++].p = list[15].p;
    if (k != 0U) hud_drop(r, list, k);
  }
}
#define VOID_COLS 62
#define VOID_ROWS 64
static uint16_t g_void[VOID_COLS * VOID_ROWS];
/* The planes of the maze come around after its own 256 pixels: empty cells stand beside it instead, and the posts next to the picture. */
static void draw_maze(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const uint32_t cell = empty_cell(v), lit = brightness(v, vdp);
  const int32_t w = m < POST_W ? m : POST_W;
  int16_t delta[PICTURE_H];
  int32_t y, u, hs = 0;
  uint32_t i, p, right, n, k = 0U;
  Piece all[80];
  HudPiece parked[80];
  for (i = 0U; i < VOID_COLS * VOID_ROWS; ++i) g_void[i] = (uint16_t)cell;
  for (p = 0U; p < 2U && cell != 0x600U; ++p) {
    for (y = 0; y < PICTURE_H; ++y) { if (vdp->read_hscroll(v->vram, v->lines[y].registers, p, (uint32_t)y, &hs) != 0) return; delta[y] = (int16_t)(-cell_of(-hs)); }
    (void)r->scenery_window(p, -14, -1, VOID_COLS, VOID_ROWS, g_void);
    (void)r->scenery_row_origin(p, delta, PICTURE_H, (uint32_t)sizeof delta);
  }
  if (w <= 0) return;
  for (right = 0U; right < 2U; ++right) {
    for (y = 0; y < PICTURE_H; ++y)
      for (u = 0; u < w; ++u) {
        const uint32_t c = post(u, y);
        uint8_t *d = g_side[right] + ((size_t)y * (size_t)w + (size_t)(right == 0U ? w - 1 - u : u)) * 4U;
        d[0] = (uint8_t)((c >> 24) * lit / 255U); d[1] = (uint8_t)(((c >> 16) & 255U) * lit / 255U); d[2] = (uint8_t)(((c >> 8) & 255U) * lit / 255U); d[3] = 0xFFU;
      }
    if (layer_open(r, right != 0U ? 2U : 0U, 1U, right != 0U ? w - m : m - w, 0, (uint32_t)w, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, PICTURE_H, g_side[right], (uint32_t)w * 4U);
  }
  n = sprites(v, all);   /* what waits outside the picture is not shown beyond the posts */
  for (i = 0U; i < n; ++i) if (all[i].x + all[i].w <= 0 || all[i].x >= NARROW_W) { parked[k].p = all[i]; parked[k++].right = 0U; }
  if (k != 0U && hud_can_move(r) != 0U) hud_leave_out(r, parked, k);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
/* The star, the lives and the hat are the first three sprites. A banner of a thing just found pushes the star aside: at the end of the view it stays where it is. */
static uint32_t status_pieces(const SegaGenesisFrameView *v, HudPiece *out) {
  static const uint32_t tile[3] = {0x6F0U, 0x7D4U, 0x6E0U};
  Piece p[80];
  const uint32_t n = sprites(v, p);
  uint32_t i, k = 0U;
  for (i = 0U; i < n && i < 3U; ++i) {
    if ((p[i].word & 0x7FFU) != tile[i] || p[i].x < 0 || p[i].x + p[i].w > PICTURE_W) return 0U;
    out[k].p = p[i]; out[k].right = i != 0U ? 1U : 0U;
    if (i == 0U) out[k].p.x = 8;
    ++k;
  }
  return k;
}

/* The claw machine moves at the half and at a fourth of the camera's way: 512 columns before a cabinet of 416. The view stays inside the first, and the cabinet goes on as in a mirror. */
#define CABINET_COLS 52
#define CABINET_ROWS 16
#define CLAW_COLS 80
#define CLAW_ROWS 40
static uint16_t g_claw[CLAW_COLS * CLAW_ROWS];
static int32_t claw_left(int32_t hs, int32_t m) { return placement(m, -hs & 511, 0, 512); }
static void serve_claw(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  int16_t delta[PICTURE_H];
  int32_t y, c, hs = 0, vs = 0, row0;
  if (vdp->read_vscroll(v->lines[8].vsram, v->lines[8].registers, 1U, 0U, &vs) != 0) return;
  for (y = 0; y < PICTURE_H; ++y) { if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &hs) != 0) return; delta[y] = (int16_t)(((-hs & 511) + hs) / 8); }
  row0 = vs >> 3;
  for (y = 0; y < CLAW_ROWS; ++y)
    for (c = 0; c < CLAW_COLS; ++c) {
      const int32_t col = c - 10;
      const uint32_t cabinet = ((row0 + y) & 31) < CABINET_ROWS ? 1U : 0U;
      g_claw[y * CLAW_COLS + c] = (uint16_t)(cabinet != 0U && col < 0 ? cell_word(v, 1U, row0 + y, -1 - col) ^ 0x0800U
        : cabinet != 0U && col >= CABINET_COLS ? cell_word(v, 1U, row0 + y, 2 * CABINET_COLS - 1 - col) ^ 0x0800U : cell_word(v, 1U, row0 + y, col));
    }
  (void)r->scenery_window(1U, -10, row0, CLAW_COLS, CLAW_ROWS, g_claw);
  (void)r->scenery_row_origin(1U, delta, PICTURE_H, (uint32_t)sizeof delta);
}

static void draw_level(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const int32_t near = s16(ram16(v, CAMERA_X)), from = s16(ram16(v, LIMIT_LEFT)), to = s16(ram16(v, LIMIT_RIGHT)) + PICTURE_W, first = floor_first(v);
  const uint32_t claw = ram16(v, LEVEL) == LEVEL_CLAW ? 1U : 0U;
  int32_t hs = 0, cam, left;
  if (vdp->read_hscroll(v->vram, v->lines[8].registers, 0U, 8U, &hs) != 0) return;
  cam = near + ((((-hs - near) & 511) ^ 256) - 256);   /* the frame shows the camera of its own scroll, not the next one */
  left = claw != 0U ? claw_left(hs, m) : to - from > PICTURE_W ? placement(m, cam, from, to) : m;
  if (g_left >= 0 && st.menu == 0U) { if (left > g_left + 8) left = g_left + 8; if (left < g_left - 8) left = g_left - 8; }   /* limits that change on the way move the picture, step by step */
  g_left = left;
  g_reach = (uint32_t)left;
  (void)r->view_left((uint32_t)left, (uint32_t)m);
  if (claw != 0U || serve_level(r, v, vdp, left, m) == 0U) serve_plane(r, 0U);
  if (claw != 0U) serve_claw(r, v, vdp); else serve_backdrop(r, v, vdp, first);
  if (first < PICTURE_H) draw_floor(r, v, vdp, first, left, 2 * m - left);
  if (st.option[ITEM_HUD] != HUD_CLASSIC && hud_can_move(r) != 0U) {
    HudPiece list[3];
    const uint32_t n = status_pieces(v, list);
    if (n != 0U) hud_show(r, v, vdp, list, n);
  }
}

/* The game takes the vertical interrupt back to its page routine first and fades the level out after that. The sides stay the level's until the picture is dark. */
#define LEAVE_FRAMES 60U
static uint32_t g_leave, g_leave_level;
static uint32_t level_shown(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t level, uint32_t hook) {
  if (level == 0U || level == LEVEL_ROAD || level == LEVEL_MAZE || v->width != (uint32_t)PICTURE_W) { g_leave = 0U; return 0U; }
  if (hook != HOOK_PAGE) { g_leave = LEAVE_FRAMES; g_leave_level = level; return 1U; }
  if (g_leave == 0U || level != g_leave_level || g_left < 0 || brightness(v, vdp) == 0U) { g_leave = 0U; return 0U; }
  --g_leave;
  return 1U;
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t level, hook;
  if (f == NULL) return;
  g_reach = 0U;
  v = f->frame;
  level = ram16(v, LEVEL); hook = ram16(v, FRAME_HOOK) << 16U | ram16(v, FRAME_HOOK + 2U);
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U) draw_pick(f->render, 6);
  if (m == 0) return;
  if (level_shown(v, f->vdp, level, hook) != 0U) {
    (void)f->render->scene("level", 5U);
    draw_level(f->render, v, f->vdp, m);
    return;
  }
  g_left = -1;
  if (race_frame(v) != 0U) { (void)f->render->scene("level", 5U); draw_race(f->render, v, f->vdp, m); return; }
  (void)f->render->scene("screen", 6U);
  if (level == LEVEL_MAZE && v->width == (uint32_t)NARROW_W) draw_maze(f->render, v, f->vdp, m);
  else draw_sides(f->render, sky, m, brightness(v, f->vdp));
}
