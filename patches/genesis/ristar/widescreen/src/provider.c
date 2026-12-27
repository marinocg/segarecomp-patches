/* Ristar (Genesis, USA / Europe, September 1994): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), a few typed ROM edits (edits/widescreen.edits) and a little guest code (src/ranges.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the stage itself, read from the game's own level map in work RAM: on the left the game's plane is current for nothing beside the picture, on the right for 192 pixels. Far backgrounds are whole planes that go
 *     around. The edits and the guest code let the game's own sprites live and be drawn 64 pixels beside the picture;
 * (2) the sprites of the display at the ends of the view: points and lives at the left end, the stars of the health at the right end;
 * (3) the whole sky of the title, where the game's own plane holds a galaxy that the picture cuts, and the whole sky of the flight between two planets;
 * (4) a drawn night sky with gold stars (this package's own procedural art) where a screen has nothing beside the picture: logo, story, options, round and area cards, credits;
 * (5) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xEA00 what runs (0x0C the game, 0x4C a demonstration, 0x54 a scene without play), 0xEA02 its step (in a game: 1 the round's card is due, 4 fade in, 5 play),
 * 0xE57D (byte) the stage, or the scene without play (3 the title, 5 the flight), 0xE57E the place of the stage in the course of the game, 0xE596 (byte) the pause, 0xE578 (byte) the lives, 0xC038 (byte) the stars of the
 * player, 0xAEEC (byte) the player dies. 0xF000 is the record of plane A: right end, left end, +0x20 / +0x24 the camera; 0xA400 its map: 8 rows of 64 bytes, a chunk of 256 pixels each (0 = nothing); 0xFF0000 the
 * chunks from 1 on: 16 x 16 words, bits 0 .. 8 the block, 10 and 11 its mirroring, 15 in front; 0xFF8000 the blocks: 2 x 2 cells; 0xE72A is or-ed into every block's word. With the default options the provider writes no
 * guest memory. */
#define MENU_TITLE "RISTAR"
#define MOD_ID "ristar-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 21U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_LIFE, ITEM_LIVES, ITEM_REFILL, ITEM_NINE, MENU_ITEMS };

/* The panel: the gold of the star on the violet of the title's sky. */
#define BRIGHT 0xFFE040FFU
#define WHITE 0xFFF8F0FFU
#define DIM 0xC8B0F0FFU
#define SHADE 0x080018FFU
#define RULE 0xE09020FFU
#define CURSOR 0x7038C070U
#define PANEL_TOP 0x301868U
#define PANEL_END 0x0C0828U
#define PANEL_LINE 0xF8C830FFU
#define PANEL_INNER 0x6830A0FFU
#include "src/kit.h"

#define RUNS 0xEA00U
#define STEP 0xEA02U
#define STAGE 0xE57DU
#define COURSE 0xE57EU
#define COURSE_COPY 0xFE98U
#define AGAIN 0xE5BBU          /* the same stage once more, after a death */
#define KEPT_PLACE 0xE5BDU
#define PAUSE 0xE596U
#define LIVES 0xE578U
#define LIFE 0xC038U
#define DYING 0xAEECU
#define ONLY_BOSSES 0xFE04U    /* bit 6: the course of bosses alone, which counts its stages in its own way */
#define CAMERA_X 0xF020U
#define CAMERA_Y 0xF024U
#define MAP 0xA400U
#define BLOCKS 0x8000U
#define FRONT 0xE72AU
#define GAME 0x0CU
#define DEMO 0x4CU
#define SCENE 0x54U
#define SCENE_TITLE 3U
#define OPTIONS_SHOWN 0x00F8U   /* where the title's logo stands while its options are open */
#define SCENE_FLIGHT 5U
#define CARD_DUE 1U
#define FADES_IN 4U
#define PLAY 5U
#define STAGES 0x16U
#define LIFE_FULL 4U
#define SLIDE 0x0CU            /* begins with a slide of snow that goes around: the camera falls back by 512 pixels, across and down, about once a second */
#define LONE_ROOM 0x12U        /* one room of the picture's width with nothing around it */

static const char *const k_places[GO_CHOICES] = {
  "1 FLORA", "1 DARK WOODS", "1 RIHO", "2 UNDERTOW", "2 LOST PALACE", "2 OHSAT", "3 SCORCH", "3 FACTORY", "3 ADAHAN", "4 SONATA", "4 DANCE", "4 AWAUECK",
  "5 FREON", "5 SPLASH SNOW", "5 ITAMOR", "6 AUTOMATON", "6 BRAIN MAZE", "6 URANIM", "7 THE CASTLE", "7 INONIS", "7 GREEDY"};
/* The last camera of each stage as it begins (in 8-pixel cells). The maze (0x10, played as 0x15) is made of rooms and has no such end. */
static const uint16_t k_last[STAGES] = {727U, 727U, 80U, 727U, 535U, 184U, 727U, 599U, 88U, 727U, 727U, 12U, 983U, 727U, 120U, 631U, 0U, 88U, 0U, 56U, 12U, 0U};

static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"DISPLAY", ROW_CHOICE, k_hud_names, 3U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"FULL LIFE", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL LIFE", ROW_ACTION, NULL, 0U, 0U}, {"NINE LIVES", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t game_in_play(const SegaModHost *h) { return get(h, RUNS, 2U) == GAME && get(h, STEP, 2U) == PLAY ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSE, 1U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, RUNS, 2U) == SCENE && get(h, STAGE, 1U) == SCENE_TITLE && get(h, STEP, 2U) == 1U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) { const uint32_t n = get(h, STAGE, 1U); return n < GO_CHOICES ? n : 0x10U; }
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_places[game_here(h)]); }
static uint32_t alive(const SegaModHost *h) { const uint32_t v = get(h, LIFE, 1U); return v != 0U && v <= LIFE_FULL && get(h, DYING, 1U) == 0U ? 1U : 0U; }
/* The words a new game begins with, for another stage: the game shows the round's card and loads the stage itself. */
static uint32_t begin_at(const SegaModHost *h, uint32_t n) {
  (void)wr(h, STAGE, 1U, n); (void)wr(h, COURSE, 2U, n); (void)wr(h, COURSE_COPY, 2U, n); (void)wr(h, AGAIN, 1U, 0U); (void)wr(h, KEPT_PLACE, 1U, 0U); (void)wr(h, STEP, 2U, CARD_DUE);
  return 1U;
}
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES || game_in_play(h) == 0U || game_paused(h) != 0U || alive(h) == 0U || (get(h, ONLY_BOSSES, 1U) & 0x40U) != 0U) return 0U;
  return begin_at(h, n);
}
static void game_start(const SegaModHost *h, uint32_t n) {
  if (get(h, RUNS, 2U) != GAME || n >= GO_CHOICES) return;
  if ((get(h, STEP, 2U) == CARD_DUE && begin_at(h, n) != 0U) || game_go(h, n) != 0U) st.start = 0U;
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row == ITEM_REFILL) return alive(h) != 0U && wr(h, LIFE, 1U, LIFE_FULL) == 0 ? 1U : 0U;
  return row == ITEM_NINE && wr(h, LIVES, 1U, 9U) == 0 ? 1U : 0U;
}
/* st.game[0]: the lives that are kept + 1. */
static uint32_t game_word_max(uint32_t i) { return i == 0U ? 100U : 0U; }
static void game_keep(const SegaModHost *h) {
  const uint32_t lives = get(h, LIVES, 1U);
  if (st.option[ITEM_LIFE] != 0U && alive(h) != 0U && get(h, LIFE, 1U) != LIFE_FULL) (void)wr(h, LIFE, 1U, LIFE_FULL);
  if (st.option[ITEM_LIVES] == 0U || lives > 99U) st.game[0] = 0U;
  else if (lives + 1U > st.game[0]) st.game[0] = lives + 1U;
  else if (lives + 1U < st.game[0]) (void)wr(h, LIVES, 1U, st.game[0] - 1U);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_life = UNKNOWN, g_stage = UNKNOWN, g_dying;
static void game_forget(void) { g_life = g_stage = UNKNOWN; g_dying = 0U; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t life = get(h, LIFE, 1U) > LIFE_FULL ? 0U : get(h, LIFE, 1U), stage = get(h, STAGE, 1U), dying = get(h, DYING, 1U) != 0U ? 1U : 0U;
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U && g_life != UNKNOWN && stage == g_stage) {
    if ((dying != 0U && g_dying == 0U) || (life == 0U && g_life != 0U)) feel(h, 65535U, 50000U, 800U);
    else if (life < g_life) feel(h, 52000U, 36000U, 260U);
  }
  g_life = life; g_stage = stage; g_dying = dying;
}

/* ------------------------------------------------------------------------------------------------------------ the stage beside the picture */
/* The slide's map is one chunk after another down the diagonal; the stage behind it, with a map of its own, is not. */
static uint32_t on_slide(const SegaGenesisFrameView *v) {
  const uint8_t *map = &v->work_ram[MAP];
  return v->work_ram[STAGE] == SLIDE && map[0] != 0U && map[0] == map[65] && map[0] == map[130] ? 1U : 0U;
}
/* The word of world cell (c, r). Where the map has nothing the game draws block 0. */
static uint32_t map_word(const SegaGenesisFrameView *v, int32_t c, int32_t r) {
  uint32_t block = 0U, word, x = (uint32_t)c & 1U, y = (uint32_t)r & 1U;
  if (c >= 0 && r >= 0 && c < 64 * 32 && r < 8 * 32) {
    const uint32_t chunk = v->work_ram[MAP + (uint32_t)(r >> 5) * 64U + (uint32_t)(c >> 5)];
    if (chunk != 0U && chunk <= 64U) block = ram16(v, (chunk - 1U) * 512U + ((uint32_t)r >> 1U & 15U) * 32U + ((uint32_t)c >> 1U & 15U) * 2U);
  }
  block |= ram16(v, FRONT);
  if ((block & 0x0400U) != 0U) x ^= 1U;
  if ((block & 0x0800U) != 0U) y ^= 1U;
  word = ram16(v, BLOCKS + (block & 0x1FFU) * 8U + y * 4U + x * 2U);
  return (word ^ ((block & 0x0400U) << 1U) ^ ((block & 0x0800U) << 1U)) | (block & 0x8000U);
}
#define WINDOW_COLS 64
#define WINDOW_ROWS 64
static uint16_t g_words[WINDOW_COLS * WINDOW_ROWS];

/* Plane A: a line that is scrolled by the camera shows the map; every other line shows the VDP's own plane. */
static void serve_map(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left) {
  const int32_t cx = s16(ram16(v, CAMERA_X)), cy = s16(ram16(v, CAMERA_Y));
  uint8_t rows[PICTURE_H / 8];
  int32_t seen_from = 0, y, hs0 = 0, vs = 0, low = 0, high = 0, first_col, first_row, tall, c, i;
  uint32_t any = 0U;
  const int32_t around = on_slide(v) != 0U ? 32 : 0;   /* left of the slide's map: the same slope, one chunk further down it */
  for (y = 0; y < PICTURE_H / 8; ++y) rows[y] = 0U;
  for (y = 0; y < PICTURE_H; ++y) {
    int32_t hs = 0, off;
    uint32_t fits = 0U;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 0U, (uint32_t)y, &hs) == 0) {
      off = ((-hs - cx + 256) & 511) - 256;   /* the frame can be a few pixels behind the camera of the work RAM, or swaying */
      if (off >= -32 && off <= 32) {
        if (any == 0U) { hs0 = hs; seen_from = (cx + off) >> 3; }
        fits = hs - hs0 <= 16 && hs0 - hs <= 16 && vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, 0U, 0U, &vs) == 0 ? 1U : 0U;
        if (fits != 0U) {
          const int32_t from = any == 0U || y + vs < low ? y + vs : low, to = any == 0U || y + vs > high ? y + vs : high;
          if (to - from >= (WINDOW_ROWS - 2) * 8) fits = 0U;
          else { low = from; high = to; any = 1U; }
        }
      }
    }
    if (fits == 0U) rows[y / 8] = (uint8_t)(rows[y / 8] | (1U << ((uint32_t)y & 7U)));
  }
  (void)r->scenery_generic_rows(0U, rows, PICTURE_H, PICTURE_H / 8U);
  if (any == 0U) return;
  first_col = ((-left - hs0) >> 3) - 3; first_row = low >> 3; tall = (high >> 3) - first_row + 1;
  for (i = 0; i < tall; ++i) {
    const int32_t row = first_row + i, map_row = (cy >> 3) + (((row - (cy >> 3) + 2) & 31) - 2);
    for (c = 0; c < WINDOW_COLS; ++c) {
      const int32_t col = first_col + c, world = seen_from + col - ((-hs0) >> 3), held = world - (cx >> 3);   /* the plane is current in the picture */
      g_words[i * WINDOW_COLS + c] = (uint16_t)(held >= 0 && held < 40 ? cell_word(v, 0U, row, col) : world < 0 ? map_word(v, world + around, map_row + around) : map_word(v, world, map_row));
    }
  }
  (void)r->scenery_window(0U, first_col, first_row, WINDOW_COLS, (uint32_t)tall, g_words);
}

/* ------------------------------------------------------------------------------------------------------------ the display */
/* The display is among the first sprites of the table: letters and figures in the cells 0x03B .. 0x05B, the stars, also as they turn, in 0x084 .. 0x093. Points at the top left, lives at the bottom left, stars at the
 * top right. */
static uint32_t of_display(const Piece *p) {
  const uint32_t cell = p->word & 0x7FFU;
  if ((p->word & 0x1000U) != 0U || (p->y >= 24 && p->y < 188) || p->y >= 208) return 0U;
  return (cell >= 0x03BU && cell < 0x05CU) || (cell >= 0x084U && cell < 0x094U) ? 1U : 0U;
}
static void draw_display(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t how) {
  Piece piece[80];
  HudPiece top[80], low[80], all[80];
  uint32_t n, i, a = 0U, b = 0U, count = 0U;
  if (how == HUD_CLASSIC || hud_can_move(r) == 0U) return;
  n = sprites(v, piece);
  for (i = 0U; i < n && i < 20U; ++i) if (of_display(&piece[i]) != 0U) {
    const HudPiece one = {piece[i], piece[i].x >= PICTURE_W / 2 ? 1U : 0U};
    all[count++] = one;
    if (piece[i].y < PICTURE_H / 2) top[a++] = one; else low[b++] = one;
  }
  if (how == HUD_WIDE) { hud_move(r, v, vdp, top, a); hud_move(r, v, vdp, low, b); }
  else if (count != 0U) {
    static const uint8_t k_clear[4] = {0U, 0U, 0U, 0U};   /* sprites are only left out of a frame in which something is drawn: one clear pixel is */
    hud_leave_out(r, all, count);
    if (layer_open(r, 0U, 0U, 0, 0, 1U, 1U, 1U) != 0U) (void)r->overlay_bitmap(0, 0, 1U, 1U, k_clear, 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the night sky */
/* A five-pointed star of size `size` around (0, 0): the light of one pixel, 0 outside. Inside of four of the five edges is inside of the star. */
static int32_t star_light(int32_t x, int32_t y, int32_t size) {
  static const int32_t k_edge[5][2] = {{0, 1000}, {951, 309}, {588, -809}, {-588, -809}, {-951, 309}};
  int32_t i, inside = 0, nearest = 0x7FFFFFFF;
  for (i = 0; i < 5; ++i) {
    const int32_t room = size * 382 - (x * k_edge[i][0] - y * k_edge[i][1]) * -1;
    if (room >= 0) { ++inside; if (room < nearest) nearest = room; }
  }
  return inside < 4 ? 0 : 1 + nearest / 1000 + (x < 0 ? 4 : 0);
}
/* Violet clouds, small stars, and gold stars of three sizes. */
static uint32_t sky(int32_t u, int32_t y, uint32_t right) {
  static const int16_t k_gold[5][3] = {{30, 38, 17}, {52, 98, 9}, {20, 142, 9}, {42, 188, 15}, {88, 60, 12}};
  const uint32_t cell = (uint32_t)(u / 7) * 73U + (uint32_t)(y / 7) * 151U + right * 977U, hash = (cell * 2654435761U) >> 16U;
  const int32_t flow = (u * 3 + y * 2 + (right != 0U ? 90 : 0)) % 256, wave = flow < 128 ? flow : 255 - flow, band = (y + wave / 3) % 112, cloud = band < 56 ? band : 111 - band, grain = (u * 7 + y * 13 + (u ^ y)) % 7;
  int32_t red = 10 + cloud * wave / 90, green = 4 + cloud * wave / 260, blue = 34 + cloud * wave / 56, i;
  if (hash % 11U == 0U && (uint32_t)(u % 7) == hash / 11U % 7U && (uint32_t)(y % 7) == hash / 77U % 7U) { const int32_t lit = 120 + (int32_t)(hash % 5U) * 30; return rgba_of(lit, lit - 20, 255); }
  for (i = 0; i < 5; ++i) {
    const int32_t dx = u - k_gold[i][0], dy = y - (right != 0U ? PICTURE_H - k_gold[i][1] : k_gold[i][1]), size = k_gold[i][2], light = star_light(dx, dy, size), far = dx * dx + dy * dy;
    if (light != 0) return light == 1 ? rgba_of(150, 72, 8) : rgba_of(232 + light * 3, 150 + light * 9, 20 + light * 7);
    if (far < size * size * 2) { const int32_t glow = 46 - far * 46 / (size * size * 2); red += glow; green += glow * 2 / 3; }
  }
  return rgba_of(red + grain, green + grain / 2, blue + grain);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t runs, step, stage;
  if (f == NULL) return;
  v = f->frame;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && ram16(v, CAMERA_Y) != OPTIONS_SHOWN && brightness(v, f->vdp) != 0U) draw_pick(f->render, 20);   /* between START and the maker's line */
  runs = ram16(v, RUNS); step = ram16(v, STEP); stage = v->work_ram[STAGE];
  if (m == 0) {
    if (st.option[ITEM_HUD] == HUD_OFF && (runs == GAME || runs == DEMO) && step >= FADES_IN && step <= PLAY + 1U && stage < STAGES) draw_display(f->render, v, f->vdp, HUD_OFF);
    return;
  }
  if ((runs == GAME || runs == DEMO) && step >= FADES_IN && step <= PLAY + 1U && v->width == (uint32_t)PICTURE_W && stage < STAGES) {
    const int32_t left = k_last[stage] == 0U || on_slide(v) != 0U ? m : placement(m, s16(ram16(v, CAMERA_X)), 0, (int32_t)k_last[stage] * 8 + PICTURE_W);
    (void)f->render->scene("stage", 5U);
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    serve_map(f->render, v, f->vdp, left);
    serve_plane(f->render, 1U);
    if (stage == LONE_ROOM) draw_sides(f->render, sky, m, brightness(v, f->vdp));
    draw_display(f->render, v, f->vdp, stage == LONE_ROOM && st.option[ITEM_HUD] == HUD_WIDE ? HUD_CLASSIC : st.option[ITEM_HUD]);
  } else if (runs == SCENE && step == 1U && (stage == SCENE_TITLE || stage == SCENE_FLIGHT)) {
    (void)f->render->scene("sky", 3U);
    if (stage == SCENE_TITLE) (void)f->render->view_left(0U, (uint32_t)m);   /* the picture stands at the left end: the sky goes on to the right */
    else serve_plane(f->render, 0U);
    serve_plane(f->render, 1U);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, sky, m, brightness(v, f->vdp)); }
}
