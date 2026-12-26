/* Sparkster (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11) and a few typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the section itself: the game keeps its plane current for 32 pixels beside the picture; what lies further away is read from the game's own level map in work RAM, as the game would do when it gets there. Far
 *     backgrounds are whole planes that go around. The game's own sprites are drawn 64 pixels beside the picture without help, and the edits let its objects live there;
 * (2) the status bar across the whole view: lives, life and rocket at the left end, gems and the item at the right end;
 * (3) a drawn airship hull (this package's own procedural art) where a screen has nothing beside the picture: logos, title, options, password, story and credits;
 * (4) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): the game runs in small tasks that each keep where they wait on their own stack: 0xF0FE is the low word of that address of the first task (it tells logos, title,
 * demonstration and game apart), 0xF1FE that of the second (the title waits for a button, or a section is played). 0xAD30 the section, 0xAE42 the next one, 0xAD38 the lives, 0xAD44 bit 15 the pause, 0xAD00 / 0xAD04
 * the camera, 0xAD08 / 0xAD0C the one of plane B, 0xAD42 how that moves, 0xFF4000 and 0xFF6000 the maps of the planes: a word for each block of 32 x 32 pixels, 0xAE3C bytes a row, bits 6 .. 15 the block; 0xFF2000 the blocks: 4 x 4 cells each. The player is at 0xD280:
 * bits 2 and 3 of its first word: dead, +0x22 its life (0 .. 10), +0x42 = 0x20: the section is done. With the default options the provider writes no guest memory. */
#define MENU_TITLE "SPARKSTER"
#define MOD_ID "sparkster-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 21U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_LIFE, ITEM_LIVES, ITEM_REFILL, ITEM_NINE, MENU_ITEMS };

/* The panel: the yellow of the logo's letters on the night blue of the status bar. */
#define BRIGHT 0xFFE048FFU
#define WHITE 0xF0F8FFFFU
#define DIM 0xA8C0F0FFU
#define SHADE 0x000820FFU
#define RULE 0xE07820FFU
#define CURSOR 0x3068F070U
#define PANEL_TOP 0x102878U
#define PANEL_END 0x080830U
#define PANEL_LINE 0xF0A028FFU
#define PANEL_INNER 0x803810FFU
#include "src/kit.h"

#define SECTION 0xAD30U
#define LIVES 0xAD38U
#define PAUSE 0xAD44U
#define CAMERA_X 0xAD00U
#define CAMERA_Y 0xAD04U
#define FAR_X 0xAD08U          /* the camera of plane B, where that has a map of its own */
#define FAR_Y 0xAD0CU
#define FAR_MOVES 0xAD42U
#define WHOLE_PLANE 0x2000U    /* in the words that tell how a plane moves: it was drawn whole and is not renewed */
#define MAP_ROW 0xAE3CU
#define NEXT_SECTION 0xAE42U
#define SCENE_OWN 0xAD52U      /* a word each scene uses in its own way; the duel stays dark when the prologue's value is left in it */
#define QUAKE_Y 0xCB01U
#define QUAKE_X 0xCB02U
#define PLAYER 0xD280U
#define LIFE 0xD2A2U
#define PLAYER_DONE 0xD2C2U
#define FIRST_TASK 0xF0FEU
#define SECOND_TASK 0xF1FEU
#define AT_TITLE 0x637EU
#define AT_DEMO 0x638EU
#define AT_GAME 0x6394U
#define TITLE_WAITS 0x6700U
#define SECTION_RUNS 0x5BE8U
#define PROLOGUE 0x19U
#define ROBOTS 0x10U          /* two sections of the fight between two robots, each a plane: the view stays centred */
#define ROBOTS_2 0x11U
#define RIVAL 0x17U
#define HALL 0x18U
#define STORY 0x1AU           /* the ending: pictures of one screen */
#define SECTIONS 0x1AU
#define LIFE_FULL 10U

static const char *const k_places[GO_CHOICES] = {
  "1 THE RUINS", "1 THE FALLS", "1 THE FOREST", "1 THE MACHINE", "2 THE DESERT", "2 THE PYRAMID", "2 THE PIPES", "2 THE TUNNEL", "2 THE SERPENT", "3 THE LAVA", "3 THE TRAIN", "3 THE GUARD",
  "4 THE ROBOT", "4 THE DUEL", "5 THE CASTLE", "5 THE WORKS", "5 THE PRESS", "5 THE SPINES", "5 THE GATE", "6 THE RIVAL", "6 THE HALL"};
static const uint8_t k_section[GO_CHOICES] = {0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U, 0x09U, 0x0AU, 0x0CU, 0x0DU, 0x0EU, 0x0FU, 0x10U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U, 0x17U, 0x18U};
/* The last camera of each section (in 32-pixel blocks), as the section begins. */
static const uint8_t k_last[SECTIONS] = {0U, 56U, 192U, 112U, 184U, 120U, 112U, 24U, 48U, 48U, 48U, 48U, 8U, 112U, 248U, 24U, 56U, 56U, 96U, 120U, 88U, 22U, 16U, 0U, 0U, 208U};

static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"FULL LIFE", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL LIFE", ROW_ACTION, NULL, 0U, 0U}, {"NINE LIVES", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t running(const SegaModHost *h) { return get(h, FIRST_TASK, 2U) == AT_GAME && get(h, SECOND_TASK, 2U) == SECTION_RUNS ? 1U : 0U; }
static uint32_t game_in_play(const SegaModHost *h) { return running(h) != 0U && get(h, SECTION, 2U) < PROLOGUE ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return (get(h, PAUSE, 2U) & 0x8000U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, FIRST_TASK, 2U) == AT_TITLE && get(h, SECOND_TASK, 2U) == TITLE_WAITS ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {   /* the choice that was reached last: the same section, or the nearest one before it */
  const uint32_t section = get(h, SECTION, 2U);
  uint32_t i, best = 0U, near = 0xFFU;
  for (i = 0U; i < GO_CHOICES; ++i) if (k_section[i] <= section && section - k_section[i] < near) { near = section - k_section[i]; best = i; }
  return best;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_places[game_here(h)]); }
static uint32_t alive(const SegaModHost *h) { const uint32_t v = get(h, LIFE, 2U); return v != 0U && v <= LIFE_FULL && (get(h, PLAYER, 2U) & 0xCU) == 0U ? 1U : 0U; }
/* The same two words the game writes when the player leaves a section; the game does the rest. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (running(h) == 0U || n >= GO_CHOICES || (get(h, PLAYER, 2U) & 0xCU) != 0U || game_paused(h) != 0U) return 0U;
  (void)wr(h, LIFE, 2U, LIFE_FULL); (void)wr(h, SCENE_OWN, 4U, 0U); (void)wr(h, NEXT_SECTION, 2U, k_section[n]); (void)wr(h, PLAYER_DONE, 1U, 0x20U);
  return 1U;
}
/* A new game starts with the story: when its last scene runs, it is left for the chosen stage. */
static void game_start(const SegaModHost *h, uint32_t n) { if (running(h) != 0U && get(h, SECTION, 2U) == PROLOGUE && game_go(h, n) != 0U) st.start = 0U; }
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row == ITEM_REFILL) return alive(h) != 0U && wr(h, LIFE, 2U, LIFE_FULL) == 0 ? 1U : 0U;
  return row == ITEM_NINE && wr(h, LIVES, 2U, 9U) == 0 ? 1U : 0U;
}
/* st.game[0]: the lives that are kept + 1. */
static uint32_t game_word_max(uint32_t i) { return i == 0U ? 100U : 0U; }
static void game_keep(const SegaModHost *h) {
  const uint32_t lives = get(h, LIVES, 2U);
  if (st.option[ITEM_LIFE] != 0U && alive(h) != 0U && get(h, LIFE, 2U) != LIFE_FULL) (void)wr(h, LIFE, 2U, LIFE_FULL);
  if (st.option[ITEM_LIVES] == 0U || lives > 99U) st.game[0] = 0U;
  else if (lives + 1U > st.game[0]) st.game[0] = lives + 1U;
  else if (lives + 1U < st.game[0]) (void)wr(h, LIVES, 2U, st.game[0] - 1U);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_life = UNKNOWN, g_section = UNKNOWN, g_shaking, g_dead;
static void game_forget(void) { g_life = g_section = UNKNOWN; g_shaking = g_dead = 0U; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t life = get(h, LIFE, 2U) > LIFE_FULL ? 0U : get(h, LIFE, 2U), section = get(h, SECTION, 2U);
  const uint32_t shaking = ((get(h, QUAKE_X, 1U) | get(h, QUAKE_Y, 1U)) & 0x80U) != 0U ? 1U : 0U, dead = (get(h, PLAYER, 2U) & 0xCU) != 0U ? 1U : 0U;
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U && g_life != UNKNOWN && section == g_section) {
    if ((dead != 0U && g_dead == 0U) || (life == 0U && g_life != 0U)) feel(h, 65535U, 50000U, 800U);
    else if (life < g_life) feel(h, 40000U + (g_life - life > 5U ? 5U : g_life - life) * 5000U, 34000U, 220U);
    else if (shaking != 0U && g_shaking == 0U) feel_lightly(h, 36000U, 18000U, 260U);   /* the ground shakes */
  }
  g_life = life; g_section = section; g_shaking = shaking; g_dead = dead;
}

/* ------------------------------------------------------------------------------------------------------------ the section beside the picture */
static uint32_t g_blank;   /* a word that shows nothing: tile 0 of this game is no blank */
static void find_blank(const uint8_t *vram) {
  uint32_t t, i;
  for (t = 1U; t < 2048U; ++t) { for (i = 0U; i < 32U && vram[t * 32U + i] == 0U; ++i) { } if (i == 32U) break; }
  g_blank = t & 2047U;
}
#define MAP_A 0x4000U
#define MAP_B 0x6000U
#define MAP_BYTES 0x2000U
#define BLOCKS 0x2000U
/* The word of world cell (c, r) in the map of a plane. */
static uint32_t map_word(const SegaGenesisFrameView *v, uint32_t map, int32_t c, int32_t r) {
  const uint32_t bytes = ram16(v, MAP_ROW), at = (uint32_t)(r >> 2) * bytes + (uint32_t)(c >> 2) * 2U;
  if (c < 0 || r < 0 || (uint32_t)(c >> 2) * 2U >= bytes || at + 2U > MAP_BYTES) return g_blank;
  return ram16(v, BLOCKS + ((ram16(v, map + at) & 0xFFC0U) >> 1U) + ((uint32_t)r & 3U) * 8U + ((uint32_t)c & 3U) * 2U);
}
#define WINDOW_COLS 64
#define WINDOW_ROWS 64
static uint16_t g_words[2][WINDOW_COLS * WINDOW_ROWS];

/* The two halls at the end are 320 pixels wide and symmetrical: their own columns go on beside them, turned around. Left of the prologue's meadow lies the end of another scene. */
static uint32_t beside(const SegaGenesisFrameView *v, uint32_t map, uint32_t section, int32_t c, int32_t r) {
  if (section == PROLOGUE && c * 8 < 0x1990) return g_blank;
  if ((section == RIVAL || section == HALL) && (c < 0 || c >= PICTURE_W / 8)) {
    const uint32_t word = map_word(v, map, c < 0 ? -1 - c : PICTURE_W / 4 - 1 - c, r);
    return word == g_blank ? word : word ^ 0x0800U;
  }
  return map_word(v, map, c, r);
}

/* A plane with a map: a line that is scrolled by the camera shows the map; every other line shows the VDP's own plane. */
static void serve_map(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, uint32_t plane) {
  const uint32_t map = plane == 0U ? MAP_A : MAP_B, section = ram16(v, SECTION);
  const int32_t cx = s16(ram16(v, plane == 0U ? CAMERA_X : FAR_X)), cy = s16(ram16(v, plane == 0U ? CAMERA_Y : FAR_Y));
  uint8_t rows[PICTURE_H / 8];
  int32_t seen_from = 0, y, hs0 = 0, vs = 0, low = 0, high = 0, first_col, first_row, tall, c, i;
  uint32_t any = 0U;
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t hs = 0, off;
    uint32_t fits = 0U;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &hs) == 0) {
      off = ((-hs - cx + 256) & 511) - 256;   /* the frame can be a few pixels behind the camera of the work RAM, or shaken */
      if (off >= -32 && off <= 32) {
        if (any == 0U) { hs0 = hs; seen_from = (cx + off) >> 3; }
        fits = hs - hs0 <= 16 && hs0 - hs <= 16 && vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, plane, 0U, &vs) == 0 ? 1U : 0U;
        if (fits != 0U) {
          const int32_t from = any == 0U || y + vs < low ? y + vs : low, to = any == 0U || y + vs > high ? y + vs : high;
          if (to - from >= (WINDOW_ROWS - 2) * 8) fits = 0U;
          else { low = from; high = to; any = 1U; }
        }
      }
    }
    if (fits == 0U) rows[y / 8] = (uint8_t)(rows[y / 8] | (1U << ((uint32_t)y & 7U)));
  }
  (void)r->scenery_generic_rows(plane, rows, PICTURE_H, PICTURE_H / 8U);
  if (any == 0U) return;
  first_col = ((-left - hs0) >> 3) - 3; first_row = low >> 3; tall = (high >> 3) - first_row + 1;
  for (i = 0; i < tall; ++i) {
    const int32_t row = first_row + i, map_row = (cy >> 3) + (((row - (cy >> 3) + 2) & 31) - 2);
    for (c = 0; c < WINDOW_COLS; ++c) {
      const int32_t col = first_col + c, world = seen_from + col - ((-hs0) >> 3), held = world - (cx >> 3);   /* the plane is current in the picture */
      g_words[plane][i * WINDOW_COLS + c] = (uint16_t)(held >= 0 && held < 40 ? cell_word(v, plane, row, col) : beside(v, map, section, world, map_row));
    }
  }
  (void)r->scenery_window(plane, first_col, first_row, WINDOW_COLS, (uint32_t)tall, g_words[plane]);
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The bar is the window plane over the first 32 lines, with three gems or the item as sprites on it; every other sprite there is behind the window or hidden. The wide bar is drawn whole: what stands left of BAR_SPLIT at the left end of the
 * view, the rest at the right end, the bar's own ground between them. */
#define BAR_LINES 32
#define BAR_SPLIT 212
#define BAR_VIEW_HALF 224
static uint8_t g_bar[2][BAR_VIEW_HALF * BAR_LINES * 4];
static uint32_t bar_shown(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[0].registers[18] & 0x9FU) == (uint32_t)BAR_LINES / 8U && (v->lines[0].registers[17] & 0x9FU) == 0U ? 1U : 0U; }
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t total, uint32_t wide) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U;
  const int32_t w = total / 2;
  Piece piece[80];
  uint32_t side, n = sprites(v, piece), i;
  if (w > BAR_VIEW_HALF || w < PICTURE_W / 2) return;
  for (i = 0U; i < n && piece[i].x != -128; ++i) { }   /* two sprites at the hardware's mask position hide all that follow */
  n = i;
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < BAR_LINES; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : total - w + x;   /* the view's column, then the picture's column that is shown there */
        int32_t from = wide == 0U ? at - left : at < BAR_SPLIT ? at : at >= total - PICTURE_W + BAR_SPLIT ? at - total + PICTURE_W : 0;
        uint32_t c = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_bar[side] + (y * w + x) * 4;
        if (from < 0 || from >= PICTURE_W) from = 0;
        for (i = 0U; i < n && c == 0U; ++i) if ((piece[i].word & 0x8000U) != 0U) c = piece_pixel(v, &piece[i], from - piece[i].x, y - piece[i].y);
        if (c == 0U) c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 128U + (uint32_t)(from / 8) * 2U), (uint32_t)from & 7U, (uint32_t)y & 7U);
        (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, BAR_LINES, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, BAR_LINES, g_bar[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the hull */
/* The inside of an airship: a brass rim at the picture's edge, riveted steel plates, and round windows with the sky and a cloud behind them. */
static uint32_t hull(int32_t u, int32_t y, uint32_t right) {
  const int32_t grain = (u * 5 + y * 11 + (u ^ y)) % 5, wy = (y + 12) % 82 - 41, wx = u - 38, d = wx * wx + wy * wy, px = u % 82, rim = 100 - (u - 1) * 9;
  if (u == 0) return 0x100804FFU;
  if (u < 9) {
    const int32_t bolt = y % 24, k = bolt > 9 && bolt < 14 && u > 2 && u < 7 ? 130 : rim;
    return rgba_of(226 * k / 100, 140 * k / 100, 34 * k / 100);
  }
  if (u < 11) return 0x0C0A14FFU;
  if (px < 72 && d < 22 * 22) {
    const int32_t cx = wx - (right != 0U ? -4 : 5) - (y / 82) * 3, cy = wy - 4;
    if (d >= 19 * 19) return rgba_of(214 - wy * 2 - wx, 132 - wy * 2 - wx, 30);
    if (d >= 17 * 17) return 0x201008FFU;
    if (cx * cx / 5 + cy * cy < 12 || (cx - 6) * (cx - 6) / 2 + (cy + 3) * (cy + 3) < 16 || (cx + 6) * (cx + 6) / 2 + (cy + 1) * (cy + 1) < 10) return rgba_of(226 - cy * 4, 240 - cy * 3, 255);
    return rgba_of(8 + (wy + 17) * 2, 56 + (wy + 17) * 4, 196 + (wy + 17));
  }
  {
    const int32_t row = y / 41, jx = (u + (row & 1) * 20) % 41, jy = y % 41, light = 14 - jy / 3;
    int32_t red = 66 + light, green = 74 + light, blue = 104 + light;
    if (jx == 0 || jy == 0) { red -= 44; green -= 44; blue -= 50; }
    else if (jx == 1 || jy == 1) { red += 30; green += 32; blue += 34; }
    else if (((jx >= 4 && jx < 7) || (jx >= 36 && jx < 39)) && ((jy >= 4 && jy < 7) || (jy >= 36 && jy < 39))) { const int32_t up = jy % 32 == 4 ? 44 : jy % 32 == 6 ? -26 : 12; red += up; green += up; blue += up; }
    return rgba_of(red - u / 4 + grain, green - u / 4 + grain, blue - u / 5 + grain);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t task, section;
  if (f == NULL) return;
  v = f->frame;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 3);
  if (m == 0) return;
  task = ram16(v, FIRST_TASK); section = ram16(v, SECTION);
  if ((task == AT_GAME || task == AT_DEMO) && v->width == (uint32_t)PICTURE_W && section >= 1U && section < STORY && (bar_shown(v) != 0U || section == PROLOGUE)) {
    const int32_t left = section == ROBOTS || section == ROBOTS_2 ? m : placement(m, s16(ram16(v, CAMERA_X)), 0, (int32_t)k_last[section] * 32 + PICTURE_W);
    (void)f->render->scene("stage", 5U);
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    find_blank(v->vram);
    serve_map(f->render, v, f->vdp, left, 0U);
    if ((ram16(v, FAR_MOVES) & WHOLE_PLANE) == 0U) serve_map(f->render, v, f->vdp, left, 1U); else serve_plane(f->render, 1U);
    if (bar_shown(v) != 0U) draw_bar(f->render, v, f->vdp, left, PICTURE_W + 2 * m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, hull, m, brightness(v, f->vdp)); }
}
