/* Alien Storm (Genesis, World): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), a few typed ROM edits (edits/widescreen.edits) and one guest-asm block (src/columns.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the streets and the runs. The game's front plane is 512 pixels wide; with the edits the game draws it as far as a wide view looks, and its own people and aliens live beside the picture. The view stays between the
 *     beginning and the end of a street;
 * (2) the rooms seen through the eyes of a player. Their planes hold more than the picture, and where a layer ends, the same furniture goes on;
 * (3) the status panel over the whole width of the view, a player at each end;
 * (4) a pause menu over the game's own pause, and a choice of the scene on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xF30C what runs (4 the title and the game that it starts), 0xF335 the pause, 0xFF14 the scene in the order of the game and 0xFF20 which one that is, 0xFF0E the flags of a scene
 * (bit 0 no game: the title or a demonstration, bit 5 it is over, bit 7 the players cannot move), 0xFF0C / 0xFF0D what the players do (bit 0: plays), 0xF351 the way chosen at a fork. 0xF388 the camera (0x1000 at the beginning of a street), 0xF348
 * the end of the street less 320 pixels, 0xF35E a run and 0xF39A how far it is, 0xF30B a room seen through a player's eyes. Life 0xCE0B / 0xCE8B (0xFF07 at most), special energy 0xCE0C / 0xCE8C (0xF000 at most), credits
 * 0xF312, and 0xF34A while a special attack runs.
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "ALIEN STORM"
#define MOD_ID "alien-storm-widescreen"
#define PICK_HINT "C  CHOOSE A SCENE"
#define GO_CHOICES 22U
#define GO_PAUSED 0
#define LIT_CELLS 8U
enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_LIFE, ITEM_ENERGY, ITEM_CREDITS, ITEM_REFILL, MENU_ITEMS };
/* The panel: the grey steel of the status panel and the yellow of its letters. */
#define BRIGHT 0xFFE840FFU
#define WHITE 0xF0F0F8FFU
#define DIM 0xB0B0C0FFU
#define SHADE 0x080810FFU
#define RULE 0x707084FFU
#define CURSOR 0xC0483080U
#define PANEL_TOP 0x3C3C50U
#define PANEL_END 0x101018U
#define PANEL_LINE 0xC8C8D0FFU
#define PANEL_INNER 0x505064FFU
#include "src/kit.h"

#define RUNS 0xF30CU
#define IN_TITLE 4U           /* and in the game that the title starts */
#define CREDITS 0xF312U
#define PAUSE 0xF335U
#define SPECIAL 0xF34AU
#define FORK 0xF351U
#define LIFE_FULL 0xFF07U
#define DOES 0xFF0CU
#define FLAGS 0xFF0EU
#define NO_GAME 0x01U          /* the title, a demonstration */
#define OVER 0x20U
#define ORDER 0xFF14U
#define SCENE 0xFF20U
#define ENERGY_FULL 0xF000U
#define CAMERA 0xF388U
#define STREET_END 0xF348U
#define A_RUN 0xF35EU
#define LAST_END 0x1280        /* no street's map goes further than 320 pixels beyond */
#define ENDING 0x23U          /* its place in the order of the scenes */
#define FLIGHT 0x22U          /* the scene in which the last mission's ship flies */
#define SLOTS 0xD800U         /* eight aliens, things and people */
#define SLOT_STEP 0x120U
#define GREAT_HIGH 0x0001U    /* what the great alien does */
#define GREAT_LOW 0x4CF0U
#define RUN_AT 0xF39AU
#define ROOM 0xF30BU
#define LAST_ROOM 8U           /* the brain's room stands still */
#define PANEL 176              /* the first line of the status panel's window */
#define PANEL_H 48

static const uint8_t k_order[GO_CHOICES] = {0x01U, 0x03U, 0x04U, 0x06U, 0x07U, 0x09U, 0x0AU, 0x0CU, 0x0DU, 0x0FU, 0x10U, 0x12U, 0x13U, 0x15U, 0x16U, 0x18U, 0x19U, 0x1AU, 0x1BU, 0x1CU, 0x1EU, 0x22U};
static const char *const k_places[GO_CHOICES] = {"MISSION 1", "1 WAREHOUSE", "MISSION 2", "2 THE RUN", "MISSION 3", "3 MARKET", "MISSION 4", "4 TV SHOP", "MISSION 5", "5 LABORATORY", "MISSION 6", "6 THE RUN", "MISSION 7",
  "7 THE UFO", "MISSION 8", "8 CAVE 1", "8 CAVE 2", "8 CAVE 3", "8 CAVE 4", "8 NEST 1", "8 NEST 2", "8 THE BRAIN"};
static const char *const k_names[9] = {"ALIEN STORM", "1 SAVE THE PEOPLE", "2 EXPEL THE ALIENS", "3 ALIEN'S NEST", "4 DUEL IN BROAD DAYLIGHT", "5 SAVE THE LABORATORY", "6 NIGHT CRAWLER", "7 DESTROY THE UFO", "8 FINAL BATTLE"};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"STATUS PANEL", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"FULL LIFE", ROW_CHOICE, k_off_on, 2U, 0U}, {"FULL ENERGY", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS CREDITS", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL BOTH", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static const uint32_t k_life[2] = {0xCE0BU, 0xCE8BU};
static uint32_t plays(const SegaModHost *h, uint32_t who) { return get(h, DOES + who, 1U) & 1U; }
static uint32_t game_in_play(const SegaModHost *h) {
  const uint32_t what = get(h, RUNS, 1U);   /* 0 in the battles of a duel */
  return (what == IN_TITLE || (what == 0U && get(h, ORDER, 1U) > ENDING)) && (get(h, FLAGS, 1U) & NO_GAME) == 0U && get(h, SCENE, 1U) != 0U && (plays(h, 0U) | plays(h, 1U)) != 0U ? 1U : 0U;
}
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSE, 1U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, RUNS, 1U) == IN_TITLE && (get(h, FLAGS, 1U) & NO_GAME) != 0U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t at = get(h, ORDER, 1U);
  uint32_t i, n = 0U;
  for (i = 0U; i < GO_CHOICES; ++i) if (k_order[i] <= at) n = i;
  return n;
}
static uint32_t mission(uint32_t at) {   /* 0: none of them */
  static const uint8_t begins[8] = {0x01U, 0x04U, 0x07U, 0x0AU, 0x0DU, 0x10U, 0x13U, 0x16U};
  uint32_t i, n = 0U;
  for (i = 0U; i < 8U; ++i) if (at >= begins[i] && at < 0x24U) n = i + 1U;
  return n;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, get(h, ORDER, 1U) > ENDING ? "THE DUEL" : k_names[mission(get(h, ORDER, 1U))]); }
/* The scene before the chosen one is over: the game's own way goes on to the next. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  const uint32_t flags = get(h, FLAGS, 1U);
  if (n >= GO_CHOICES || get(h, ORDER, 1U) >= 0x24U || (flags & OVER) != 0U || get(h, SPECIAL, 1U) != 0U) return 0U;
  (void)wr(h, FORK, 1U, 0U); (void)wr(h, ORDER, 1U, k_order[n] - 1U); (void)wr(h, FLAGS, 1U, flags | OVER);
  return 1U;
}
/* A new game begins with the choice of the players, number 0 in the order, and goes on to the next number. */
static void game_start(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES || game_title(h) != 0U) return;
  if ((get(h, FLAGS, 1U) & NO_GAME) != 0U || get(h, ORDER, 1U) >= 0x24U) { st.start = 0U; return; }   /* a demonstration, a duel */
  if (get(h, SCENE, 1U) != 0U) { if (game_in_play(h) != 0U) st.start = 0U; return; }
  if ((get(h, FLAGS, 1U) & OVER) != 0U && get(h, ORDER, 1U) == 0U) { (void)wr(h, ORDER, 1U, k_order[n] - 1U); st.start = 0U; }
}
static uint32_t fill_life(const SegaModHost *h) {
  const uint32_t full = get(h, LIFE_FULL, 1U);
  uint32_t who, done = 0U;
  for (who = 0U; who < 2U; ++who) {
    const uint32_t now = get(h, k_life[who], 1U);
    if (plays(h, who) == 0U || now == 0U || full == 0U) continue;
    done = 1U;
    if (now < full) (void)wr(h, k_life[who], 1U, full);
  }
  return done;
}
static uint32_t fill_energy(const SegaModHost *h) {
  uint32_t who, done = 0U;
  for (who = 0U; who < 2U; ++who) if (plays(h, who) != 0U) {
    done = 1U;
    if (get(h, SPECIAL, 1U) == 0U && get(h, k_life[who] + 1U, 2U) < ENERGY_FULL) (void)wr(h, k_life[who] + 1U, 2U, ENERGY_FULL);
  }
  return done;
}
/* st.game[0]: the credits that are kept, + 1. */
static uint32_t game_word_max(uint32_t i) { return i == 0U ? 0x100U : 0U; }
static uint32_t game_act(const SegaModHost *h, uint32_t row) { return row == ITEM_REFILL ? fill_life(h) & fill_energy(h) : 0U; }
static void game_keep(const SegaModHost *h) {
  const uint32_t credits = get(h, CREDITS, 1U);
  if (st.option[ITEM_LIFE] != 0U) (void)fill_life(h);
  if (st.option[ITEM_ENERGY] != 0U) (void)fill_energy(h);
  if (st.option[ITEM_CREDITS] == 0U) { st.game[0] = 0U; return; }
  if (credits + 1U > st.game[0]) st.game[0] = credits + 1U;
  if (st.game[0] < 2U) st.game[0] = 2U;
  if (credits + 1U < st.game[0]) (void)wr(h, CREDITS, 1U, st.game[0] - 1U);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_life = UNKNOWN, g_special = UNKNOWN;
static void game_forget(void) { g_life = g_special = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {   /* the first gamepad is player 1's */
  const uint32_t life = get(h, k_life[0], 1U), special = get(h, SPECIAL, 1U);
  if (game_in_play(h) == 0U || plays(h, 0U) == 0U) { g_life = UNKNOWN; g_special = special; return; }
  if (quiet == 0U) {
    if (g_life != UNKNOWN && life < g_life) { if (life == 0U) feel(h, 65535U, 50000U, 700U); else feel(h, 38000U, 34000U, 200U); }
    if (g_special == 0U && special != 0U) feel(h, 60000U, 44000U, 900U);
  }
  g_life = life; g_special = special;
}

/* ------------------------------------------------------------------------------------------------------------ the status panel */
/* The window plane covers the lowest lines. The host keeps a window in the middle of the view and leaves the backdrop beside it, so the panel is drawn whole: each player's half stands at its end of the view (or both in the
 * middle), and the plain steel between them goes on. */
#define HALF 160               /* the picture's column where player 2's half begins */
#define STEEL 4                /* a column of plain steel, left of the first post */
static uint32_t window_word(const SegaGenesisFrameView *v, int32_t row, int32_t col) {
  const uint32_t base = ((uint32_t)v->lines[PANEL + 8].registers[3] & 0x3CU) << 10U;
  return rd16(v->vram + ((base + (uint32_t)row * 128U + (uint32_t)col * 2U) & 0xFFFEU));
}
static uint32_t panel_shown(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[PANEL + 8].registers[18] & 0x9FU) == 0x96U && (window_word(v, 22, 0) & 0x7FFU) == 0x00BU && (window_word(v, 23, 0) & 0x7FFU) == 0x00FU ? 1U : 0U; }
static uint8_t g_panel[2][(PICTURE_W / 2 + SIDE_MAX) * PANEL_H * 4];
static void draw_panel(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t wide) {
  const int32_t total = PICTURE_W + 2 * m, w = total / 2;
  uint32_t side;
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < PANEL_H; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : w + x, line = PANEL + y;
        int32_t px;
        uint32_t c;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_panel[side] + (y * w + x) * 4;
        if (wide != 0U) px = at < HALF + 8 ? at : at >= total - HALF ? at - 2 * m : STEEL;
        else px = at - m < 0 || at - m >= PICTURE_W ? STEEL : at - m;
        c = tile_pixel(v->vram, window_word(v, line / 8, px / 8), (uint32_t)px & 7U, (uint32_t)line & 7U);
        (void)vdp->cram_rgb(v->lines[line].cram, c != 0U ? c : (uint32_t)v->lines[line].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, PANEL, (uint32_t)w, PANEL_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, PANEL_H, g_panel[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the far right */
/* The VDP places a sprite up to 383 pixels right of the picture's left edge. At the beginning of a street the view looks 128 pixels to the right: what the game's table places in the last 64 of them (its words hold the place
 * in full) is drawn here. */
#define FAR_X 384
static uint8_t g_far[SIDE_MAX * PANEL * 4];
static void draw_far(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t w) {
  Piece piece[80], far_piece[80];
  uint32_t n = sprites(v, piece), i, k = 0U, any = 0U;
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  int32_t x, y;
  if (w <= 0 || w > SIDE_MAX) return;
  for (i = 0U; i < n; ++i) {
    const uint32_t raw = rd16(v->vram + ((sat + piece[i].entry * 8U + 6U) & 0xFFFEU));
    if (raw >= 0x1E0U && raw < 0x280U && piece[i].y < PANEL) { far_piece[k] = piece[i]; far_piece[k].x = (int32_t)raw - 128; if (far_piece[k].x + far_piece[k].w > FAR_X) ++k; }
  }
  if (k == 0U) return;
  for (y = 0; y < PANEL; ++y)
    for (x = 0; x < w; ++x) {
      uint8_t *d = g_far + (y * w + x) * 4;
      uint32_t c = 0U;
      d[0] = d[1] = d[2] = d[3] = 0U;
      for (i = 0U; i < k && c == 0U; ++i) c = piece_pixel(v, &far_piece[i], FAR_X + x - far_piece[i].x, y - far_piece[i].y);
      if (c != 0U && vdp->cram_rgb(v->lines[y].cram, c, d) == 0) { d[3] = 0xFFU; any = 1U; }
    }
  if (any != 0U && layer_open(r, 2U, 1U, 0, 0, (uint32_t)w, PANEL, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, PANEL, g_far, (uint32_t)w * 4U);
}

/* Where the view looks left instead, those would come around at its left end: they are left out. The host only leaves sprites out of a frame that gets something drawn: beside a mission's name, a point of the backdrop. */
static void leave_far(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  Piece piece[80];
  uint8_t entry[80];
  const uint32_t n = sprites(v, piece);
  uint32_t i, k = 0U;
  for (i = 0U; i < n; ++i) if ((uint32_t)rd16(v->vram + ((sat + piece[i].entry * 8U + 6U) & 0xFFFEU)) >= 0x200U) entry[k++] = (uint8_t)piece[i].entry;
  if (k == 0U || hud_can_move(r) == 0U) return;
  if (panel_shown(v) == 0U) {
    uint8_t dot[4] = {0U, 0U, 0U, 0xFFU};
    (void)vdp->cram_rgb(v->lines[PICTURE_H - 1].cram, (uint32_t)v->lines[PICTURE_H - 1].registers[7] & 63U, dot);
    if (layer_open(r, 0U, 1U, 0, PICTURE_H - 1, 1U, 1U, 1U) != 0U) (void)r->overlay_bitmap(0, 0, 1U, 1U, dot, 4U);
  }
  (void)r->suppress_sprites(entry, k);
}

/* ------------------------------------------------------------------------------------------------------------ the rooms */
/* A room is made of layers of furniture that scroll at their own pace, each in some rows of one of the two planes of 128 x 32 cells. A layer begins and ends where the picture's edge can come. Beyond, the pieces of furniture
 * are those a whole piece further in (they stand at even distances), and in the last room, which is symmetrical, the mirror image. The host asks for cells that may lie left of the plane's first or right of its last. */
#define ROOM_COLS 92
#define ROOM_ROWS 22
#define ROOM_FROM (-72)
static uint16_t g_room[2][2][ROOM_COLS * ROOM_ROWS];
static uint32_t room_word(const SegaGenesisFrameView *v, uint32_t base, uint32_t plane, int32_t row, int32_t col, uint32_t last) {
  const uint32_t front = plane == 0U && row >= 13 ? 1U : 0U, floor = plane == 1U && row >= 15 ? 1U : 0U, top = plane == 1U && row < 8 ? 1U : 0U, flip = 0x0800U;
  int32_t t = col & 127;
  uint32_t turned = 0U;
  if (front == 0U && t >= 116) t -= 128;
  if (last != 0U) {
    if (front != 0U) { if (t < 12) { t = 23 - t; turned = flip; } else if (t >= 52) { t = 103 - t; turned = flip; } }
    else if (plane == 1U) { if (t < 0) { t = -1 - t; turned = flip; } else if (t >= 40) { t = 79 - t; turned = flip; } }
    else if (row >= 6 && (t < 0 || t >= 40)) t = 0;
  } else if (front != 0U) { if (t < 12) t += 32; else if (t >= 116) t -= 32; }
  else if (floor != 0U) { if (t < 0 || t >= 40) t = t & 7; }
  else if (top != 0U) { if (t < 0) t += 64; else if (t >= 64) t -= 64; }
  else if (plane == 1U) { if (t < 2) t += 22; else if (t >= 83) t -= 22; }
  return rd16(v->vram + ((base + (uint32_t)row * 256U + ((uint32_t)t & 127U) * 2U) & 0xFFFEU)) ^ turned;
}
static uint32_t draw_room(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v) {
  const uint16_t *reg = v->lines[100].registers;
  const uint32_t last = v->work_ram[SCENE] == LAST_ROOM ? 1U : 0U;
  uint32_t plane, part;
  if (reg[16] != 0x03U) return 0U;   /* 128 x 32 cells */
  for (plane = 0U; plane < 2U; ++plane)
    for (part = 0U; part < 2U; ++part) {
      const int32_t from = ROOM_FROM + (int32_t)part * ROOM_COLS;
      int32_t row, i;
      for (row = 0; row < ROOM_ROWS; ++row) for (i = 0; i < ROOM_COLS; ++i) g_room[plane][part][row * ROOM_COLS + i] = (uint16_t)room_word(v, plane_base(reg, plane), plane, row, from + i, last);
      (void)r->scenery_window(plane, from, 0, ROOM_COLS, ROOM_ROWS, g_room[plane][part]);
    }
  return 1U;
}

/* ------------------------------------------------------------------------------------------------------------ beyond the map */
/* Cells of plane A that the game has nothing for are the mirror image of those beside them: left of the first cell of a street or of a run, both sides of the street where two players fight each other, and both sides of the night sky of the last mission's flight (40 cells wide; the
 * town below it goes around). The lines below the picture hold the panel or a mission's name, which nothing goes on beside. */
static uint16_t g_beside[4096];
#define ARENA 1U
#define TOWN 2U
static void mirror(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, int32_t from, int32_t cols, uint32_t rows, uint32_t both) {
  static const uint8_t below[PICTURE_H / 8] = {[PANEL / 8] = 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
  const uint32_t base = plane_base(v->lines[0].registers, 0U);
  uint32_t row;
  int32_t i;
  for (row = 0U; row < rows; ++row)
    for (i = 0; i < cols; ++i) {
      const int32_t at = from + i;
      const uint32_t ends = both != TOWN || row < 34U || row >= 60U ? 1U : 0U, turned = ends != 0U && (at < 0 || (both != 0U && at >= 40)) ? 1U : 0U;
      const int32_t cell = turned == 0U ? at : at < 0 ? -1 - at : 79 - at;
      g_beside[row * (uint32_t)cols + (uint32_t)i] = (uint16_t)(rd16(v->vram + ((base + row * 128U + ((uint32_t)cell & 63U) * 2U) & 0xFFFEU)) ^ (turned != 0U ? 0x0800U : 0U));
    }
  (void)r->scenery_window(0U, from, 0, (uint32_t)cols, rows, g_beside);
  (void)r->scenery_generic_rows(0U, below, PICTURE_H, PICTURE_H / 8U);
}

/* ------------------------------------------------------------------------------------------------------------ the title */
/* The title, the choice of the players and the ending are 256 pixels wide, and their planes hold letters and other pictures beside them. The earth and the title's stars are sprites with one line of colours: they go on, turned
 * around. The ending's stars fill a plane that is twice as wide. The worn border of the choice of the players goes on in the same pattern. */
#define BESIDE_TITLE 0U
#define BESIDE_PLAYERS 1U
#define BESIDE_ENDING 2U
#define EARTH_ENDS 72   /* the ending's earth reaches as far down here as at the picture's left edge: turned around between them, it is a whole disc */
static void draw_beside(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t what) {
  const int32_t wide = (int32_t)v->width;
  Piece piece[80];
  uint32_t side, n = 0U, i;
  if (what != BESIDE_PLAYERS) {
    const uint32_t all = sprites(v, piece), line = what == BESIDE_ENDING ? 0x2000U : 0U;
    for (i = 0U; i < all; ++i) if ((piece[i].word & 0x6000U) == line && piece[i].x > -32 && piece[i].x < wide) piece[n++] = piece[i];
  }
  for (side = 0U; side < 2U; ++side) {
    int32_t u, y;
    for (y = 0; y < PICTURE_H; ++y)
      for (u = 0; u < m; ++u) {
        const int32_t in = what == BESIDE_PLAYERS ? 15 - (u & 15) : u, x = side == 0U ? in : wide - 1 - in;
        uint32_t c = what == BESIDE_PLAYERS ? plane_pixel(v, vdp, 0U, x, y) & 63U : 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_side[side] + (y * m + (side == 0U ? m - 1 - u : u)) * 4;
        for (i = 0U; i < n && c == 0U; ++i) c = piece_pixel(v, &piece[i], (what == BESIDE_ENDING && side == 0U ? EARTH_ENDS + u : x) - piece[i].x, y - piece[i].y);
        if (what != BESIDE_TITLE && c == 0U) c = plane_pixel(v, vdp, 1U, what == BESIDE_PLAYERS ? x : side == 0U ? -1 - u : wide + u, y) & 63U;
        (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)m, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, PICTURE_H, g_side[side], (uint32_t)m * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
/* The great alien of the sixth mission is only drawn as far as the old picture showed it: while it is there, the view ends with the old picture. How much the view must then show left of it, or 0. */
static int32_t great_left(const SegaGenesisFrameView *v, int32_t m) {
  int32_t left = 0;
  uint32_t i;
  for (i = 0U; i < 8U; ++i) {
    const uint32_t slot = SLOTS + i * SLOT_STEP;
    if ((v->work_ram[slot] & 0x80U) != 0U && ram16(v, slot + 2U) == GREAT_HIGH && ram16(v, slot + 4U) == GREAT_LOW) {
      const int32_t x = s16((ram16(v, slot + 0x10U) - ram16(v, CAMERA)) & 0xFFFFU);
      left = 2 * m - (x > 288 ? x - 288 : 0);
    }
  }
  return left;
}
/* The light of a special attack grows in the upper half of plane B and fades in its lower half, as wide as the old picture. Beside it goes what stands at its two ends. */
#define LIGHT_LEFT 320
#define FADE_AT 176
#define FLYING_COLS 24
#define ARRIVED 328   /* the ship waits here, outside the old picture, while the game loads other graphics over it */
static uint16_t g_light[2][20U * 23U];
static uint32_t draw_light(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  const uint16_t *reg = v->lines[PANEL / 2].registers;
  int32_t hs, vs = 0, from, row, i, side;
  if (v->work_ram[SPECIAL] == 0U || (reg[11] & 3U) != 0U || vdp->read_vscroll(v->lines[PANEL / 2].vsram, reg, 1U, 0U, &vs) != 0) return 0U;
  hs = s16(rd16(v->vram + ((((uint32_t)reg[13] & 0x3FU) << 10U) + 2U)));   /* in full: the plane itself goes around after 512 pixels */
  if (hs == LIGHT_LEFT && (vs == 0 || vs == FADE_AT)) {
    from = (-hs) >> 3;
    for (row = 0; row < 23; ++row) for (i = 0; i < 20; ++i) {
      g_light[0][row * 20 + i] = (uint16_t)cell_word(v, 1U, vs / 8 + row, from);
      g_light[1][row * 20 + i] = (uint16_t)cell_word(v, 1U, vs / 8 + row, from + PICTURE_W / 8 - 1);
    }
    (void)r->scenery_window(1U, from - 20, vs / 8, 20U, 23U, g_light[0]);
    (void)r->scenery_window(1U, from + PICTURE_W / 8, vs / 8, 20U, 23U, g_light[1]);
    return 1U;
  }
  /* The ship or the rocket stands in the first cells of the plane. It is at one place, and not at the other end of the view too. */
  for (side = 0; side < 2; ++side) {
    from = ((side == 0 ? -160 : PICTURE_W) - hs) >> 3;
    for (row = 0; row < 23; ++row) for (i = 0; i < 20; ++i) g_light[side][row * 20 + i] = (uint16_t)(hs < ARRIVED && from + i >= 0 && from + i < FLYING_COLS ? cell_word(v, 1U, (vs >> 3) + row, from + i) : 0U);
    (void)r->scenery_window(1U, from, vs >> 3, 20U, 23U, g_light[side]);
  }
  return 1U;
}

/* The score at the end of a game stands in a stadium of 40 cells. Beside it goes more of the sky, and the crowd and its boards, whose pictures repeat after 8 and after 12 cells. */
static uint32_t draw_stadium(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v) {
  int32_t row, i;
  if (panel_shown(v) != 0U || (v->lines[0].registers[16] & 0x33U) != 0x11U) return 0U;
  for (i = 0; i < 4; ++i) if (cell_word(v, 1U, 18, i) != 0x20F4U + (uint32_t)i || cell_word(v, 1U, 18, 40 + i) != 0U) return 0U;
  for (row = 0; row < 28; ++row)
    for (i = 0; i < 58; ++i) {
      const int32_t at = i - 9, in = at >= 0 && at < 40 ? at : row < 16 ? (at + 14) % 7 : row == 16 ? (at < 0 ? 0 : 39) : at < 0 ? at + 24 : at - 24;
      g_beside[row * 58 + i] = (uint16_t)cell_word(v, 1U, row, in);
    }
  (void)r->scenery_window(1U, -9, 0, 58U, 28U, g_beside);
  return 1U;
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  const uint8_t *ram;
  uint32_t shown;
  (void)draw_sides; (void)rgba_of; (void)hud_move;   /* of the kit: not needed here */
  if (f == NULL) return;
  v = f->frame; ram = v->work_ram;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 206);   /* above the sign: the foot of the title names its owner */
  shown = (v->lines[PICTURE_H / 2].registers[1] & 0x40U) != 0U ? 1U : 0U;
  if (m == 0) return;
  if (shown == 0U || v->width != (uint32_t)PICTURE_W || ram[SCENE] == 0U || (panel_shown(v) == 0U && (ram[RUNS] == 0U || ram[ORDER] > ENDING))) {   /* the last two: the maker's sign, also after a game, and who fights in the next battle of a duel */
    (void)f->render->scene("screen", 6U);
    serve_plane(f->render, 0U); serve_plane(f->render, 1U);
    if (v->width != (uint32_t)PICTURE_W && shown != 0U) {
      const uint32_t title = ram[RUNS] == IN_TITLE && (ram[FLAGS] & NO_GAME) != 0U ? 1U : 0U;
      draw_beside(f->render, v, f->vdp, m, title != 0U ? BESIDE_TITLE : ram[ORDER] == ENDING ? BESIDE_ENDING : BESIDE_PLAYERS);
    }
    return;
  }
  if (draw_stadium(f->render, v) != 0U) { (void)f->render->scene("screen", 6U); serve_plane(f->render, 0U); return; }
  (void)f->render->scene("stage", 5U);
  if (ram[ROOM] != 0U) {
    (void)f->render->view_left((uint32_t)m, (uint32_t)m);
    if (draw_room(f->render, v) == 0U) { serve_plane(f->render, 0U); serve_plane(f->render, 1U); }
  } else {
    const int32_t great = great_left(v, m), cam = (int32_t)ram16(v, CAMERA);
    int32_t left = m, end = (int32_t)ram16(v, STREET_END), before = PICTURE_W;   /* how much there is left of the picture */
    if (ram[A_RUN] != 0U) { left = m + m / 4; before = s16(ram16(v, RUN_AT)); }   /* a little more is seen behind the players than in front of them */
    else if (ram[SCENE] != FLIGHT && end > 0x1000) {
      if (end > LAST_END) end = LAST_END;
      left = placement(m, cam, 0x1000, end + PICTURE_W);
      before = cam - 0x1000;
    }
    if (left < great) left = great;
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    if (ram[SCENE] == FLIGHT) mirror(f->render, v, -9, 58, 64U, TOWN);
    else if (ram[ORDER] > ENDING && ram16(v, STREET_END) == 0x1000U) mirror(f->render, v, -9, 58, PANEL / 8U, ARENA);
    else if (before >= 0 && before < left) mirror(f->render, v, -18, 82, PANEL / 8U, 0U);
    else serve_plane(f->render, 0U);
    if (ram[SCENE] == FLIGHT || draw_light(f->render, v, f->vdp) == 0U) serve_plane(f->render, 1U);
    if (left >= 64) leave_far(f->render, v, f->vdp);
    else if (panel_shown(v) != 0U) draw_far(f->render, v, f->vdp, PICTURE_W + 2 * m - left - FAR_X);
  }
  if (panel_shown(v) != 0U) draw_panel(f->render, v, f->vdp, m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
}
