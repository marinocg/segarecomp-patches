/* Sonic the Hedgehog Spinball (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest routines (src/streaming.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the table itself: the guest routines keep the whole of both planes current instead of the picture's 41 columns, so the VDP's own words are the table. The view stays inside the table;
 * (2) the scoreboard's empty display cell, repeated to the ends of the view (or, as an option, black: the game does not keep the table current behind the scoreboard);
 * (3) a drawn BACKGLASS with bulbs (this package's own procedural art) where there is nothing beside the picture: the title, the options, the story, the bonus rooms and the score table;
 * (4) a pause menu over the game's own pause, and a table choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0x3CB4 the mode (long), 0x0008 / 0x000A the camera that the planes show, 0x5748 the camera's last x (the table's width - 320), 0x75B0 the table, 0x7838 the pause flag,
 * 0x5736 the player whose turn it is, 0x5758 + 76 x player: +4 the score, +0x1E / +0x22 the speed, +0x46 the balls, +0x47 the emeralds. 0xF900 / 0xF902 are not the game's: a table asked for (see src/streaming.asm).
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "SONIC SPINBALL"
#define MOD_ID "sonic-spinball-widescreen"
#define PICK_HINT "C  CHOOSE A TABLE"
#define GO_CHOICES 4U
#define GO_PAUSED 1            /* GO TO is a request that the game's own loop takes up when it runs again */
#define LIT_CELLS 40U

enum { ITEM_RESUME, ITEM_GO, ITEM_BOARD, ITEM_RUMBLE, ITEM_BALLS, ITEM_BALL, MENU_ITEMS };

/* The panel: the amber of a scoreboard on Sonic's blue. */
#define BRIGHT 0xFFD038FFU
#define WHITE 0xF0F4FFFFU
#define DIM 0x98B8F0FFU
#define SHADE 0x000820FFU
#define RULE 0x4070D0FFU
#define CURSOR 0xD0303860U
#define PANEL_TOP 0x143080U
#define PANEL_END 0x040A28U
#define PANEL_LINE 0xFFB020FFU
#define PANEL_INNER 0x2858B8FFU
#include "src/kit.h"

#define CAMERA_X 0x0008U
#define MODE 0x3CB6U
#define DEMO 0x0006U
#define PLAYER 0x5736U
#define PLAYERS 0x5758U        /* two records of 76 bytes */
#define CAMERA_END 0x5748U
#define TABLE 0x75B0U
#define PAUSED 0x7838U
#define TITLE_ART 0x5968U      /* in the buffer of unpacked art: these four bytes are the title's */
#define TITLE_ART_IS 0x00990124U
#define BOARD_TILES 0x5690U    /* the first cell of the scoreboard's art */
#define ASK_GO 0xF900U
#define ASK_START 0xF902U
#define ASK 0xA550U
#define SPEED_X 0x1EU
#define SPEED_Y 0x22U
#define BALLS 0x46U
#define EMERALDS 0x47U
#define MODE_TITLE 0U
#define MODE_PLAY 2U
#define MODE_MULTIBALL 3U
#define BALLS_MAX 9U

static const char *const k_tables[GO_CHOICES] = {"TOXIC CAVES", "LAVA POWERHOUSE", "THE MACHINE", "SHOWDOWN"};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_tables, GO_CHOICES, 0U}, {"SCOREBOARD", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"INFINITE BALLS", ROW_CHOICE, k_off_on, 2U, 0U}, {"ONE MORE BALL", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t of_player(const SegaModHost *h, uint32_t at) { const uint32_t n = get(h, PLAYER, 2U); return PLAYERS + (n <= 1U ? n : 0U) * 76U + at; }
static uint32_t demo(const SegaModHost *h) { return get(h, DEMO, 1U) != 0U ? 1U : 0U; }
static uint32_t game_in_play(const SegaModHost *h) { return get(h, MODE, 2U) == MODE_PLAY && get(h, TABLE, 2U) < GO_CHOICES && demo(h) == 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSED, 1U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, MODE, 2U) == MODE_TITLE && get(h, TITLE_ART, 4U) == TITLE_ART_IS ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) { const uint32_t n = get(h, TABLE, 2U); return n < GO_CHOICES ? n : 0U; }
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_tables[game_here(h)]); }
static uint32_t game_go(const SegaModHost *h, uint32_t n) { (void)wr(h, ASK_GO, 2U, ASK + n); return 1U; }
static void game_start(const SegaModHost *h, uint32_t n) { if (get(h, MODE, 2U) == MODE_TITLE) (void)wr(h, ASK_START, 2U, ASK + n); }
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  const uint32_t at = of_player(h, BALLS), balls = get(h, at, 1U);
  if (row != ITEM_BALL || balls == 0U || balls >= BALLS_MAX) return 0U;
  return wr(h, at, 1U, balls + 1U) == 0 ? 1U : 0U;
}
/* st.game[n]: the balls kept for player n + 1, + 1. */
static uint32_t game_word_max(uint32_t i) { return i < 2U ? BALLS_MAX + 1U : 0U; }
static void game_keep(const SegaModHost *h) {
  const uint32_t n = get(h, PLAYER, 2U) & 1U, at = of_player(h, BALLS), balls = get(h, at, 1U);
  if (st.option[ITEM_BALLS] == 0U) { st.game[0] = st.game[1] = 0U; return; }
  if (balls > BALLS_MAX) return;
  if (balls + 1U > st.game[n]) st.game[n] = balls + 1U;   /* the highest count seen is kept, two at least, so that a loss is never the last */
  if (st.game[n] < 3U) st.game[n] = 3U;
  if (balls + 1U < st.game[n]) (void)wr(h, at, 1U, st.game[n] - 1U);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_balls = UNKNOWN, g_emeralds, g_player, g_vx, g_vy;
static void game_forget(void) { g_balls = UNKNOWN; }
static uint32_t apart(uint32_t a, uint32_t b) { const uint32_t d = a - b; return (d & 0x80000000U) != 0U ? 0U - d : d; }
/* A bumper, a flipper or a wall is felt as what it does to Sonic: a change of his speed that no slope and no gravity makes. */
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t mode = get(h, MODE, 2U), player = get(h, PLAYER, 2U), balls = get(h, of_player(h, BALLS), 1U), emeralds = get(h, of_player(h, EMERALDS), 1U);
  const uint32_t vx = get(h, of_player(h, SPEED_X), 4U), vy = get(h, of_player(h, SPEED_Y), 4U);
  if (mode == MODE_TITLE || mode > 5U || demo(h) != 0U) { game_forget(); return; }
  if (quiet == 0U && g_balls != UNKNOWN && player == g_player) {
    const uint32_t push = apart(vx, g_vx) / 2U + apart(vy, g_vy) / 2U;   /* 0x8000 = one pixel a frame */
    if (balls < g_balls) feel(h, 65535U, 30000U, 700U);
    else if (balls > g_balls && st.option[ITEM_BALLS] == 0U) feel(h, 12000U, 40000U, 160U);
    else if (emeralds > g_emeralds) feel(h, 36000U, 52000U, 450U);
    else if (push > 0x38000U) feel_lightly(h, 30000U, 60000U, 110U);
    else if (push > 0x18000U) feel_lightly(h, 0U, 36000U, 70U);
  }
  g_balls = balls; g_emeralds = emeralds; g_player = player; g_vx = vx; g_vy = vy;
}

/* ------------------------------------------------------------------------------------------------------------ beside the scoreboard */
/* The scoreboard is the window plane over the first 24 lines. Its empty cell (one for each of its three rows) goes on to both ends of the view. */
#define BOARD_LINES 24
static uint8_t g_board[2][COVER_MAX * BOARD_LINES * 4];
static void draw_board(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t right, uint32_t wide) {
  const uint32_t tiles = ram16(v, BOARD_TILES);
  const uint32_t blank[3] = {0xC000U | ((tiles + 0x26U) & 0x7FFU), 0xC000U | ((tiles + 0x2AU) & 0x7FFU), 0xC000U | ((tiles + 0x1EU) & 0x7FFU)};
  uint32_t side;
  if (((uint32_t)v->lines[0].registers[18] & 0x9FU) != (uint32_t)BOARD_LINES / 8U) return;
  for (side = 0U; side < 2U; ++side) {
    const int32_t w = side == 0U ? left : right;
    int32_t x, y;
    if (w <= 0 || w > COVER_MAX) continue;
    for (y = 0; y < BOARD_LINES; ++y)
      for (x = 0; x < w; ++x) {
        const uint32_t px = (uint32_t)(side == 0U ? x - w + COVER_MAX : x) & 7U, c = tile_pixel(v->vram, blank[y / 8], px, (uint32_t)y & 7U);
        uint8_t rgb[3] = {0U, 0U, 0U};
        uint8_t *d = g_board[side] + (y * w + x) * 4;
        if (wide != 0U) (void)vdp->cram_rgb(v->lines[y].cram, c, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, BOARD_LINES, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, BOARD_LINES, g_board[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the backglass */
/* A cabinet's side: brushed blue metal between two rails, stars, and a row of bulbs, every third one red. */
static uint32_t backglass(int32_t u, int32_t y, uint32_t right) {
  const int32_t by = y % 28 - 14, bx = u - 14, at = bx * bx + by * by, n = (y / 28 + (int32_t)right) % 3;
  int32_t red = 10 + y / 14, green = 26 + y / 8, blue = 92 + y / 5, k;
  if (u < 3) return u == 0 ? 0x000010FFU : u == 1 ? 0xFFE080FFU : 0xB07010FFU;
  if (at < 26) return n == 0 ? rgba_of(255, 90 - at, 60) : rgba_of(255, 236 - at * 2, 130 - at * 3);
  if (at < 44) return 0x503008FFU;
  if (at < 170) { const int32_t glow = (170 - at) / 2; red += n == 0 ? glow : glow; green += n == 0 ? glow / 5 : glow * 3 / 4; }
  if (u >= 26 && u < 29) return u == 26 ? 0x6090F0FFU : 0x102868FFU;
  if (u >= 29) {
    const int32_t v = u - 29 + (y + (int32_t)right * 40) / 2, band = v / 24 & 1;   /* slanted stripes */
    red += band != 0 ? 70 : 0; green -= band != 0 ? 14 : 0; blue -= band != 0 ? 50 : 0;
    for (k = 0; k < 3; ++k) {
      const int32_t dx = u - 47, dy = y - 37 - k * 75, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
      if (ax * ay < 14 && ax + ay < 15) { red = 255; green = 232; blue = 120; }   /* a star with four points */
    }
  }
  k = (u * 7 + y * 3) % 5;
  return rgba_of(red + k * 2, green + k * 2, blue + k * 2);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t end, table;
  int32_t hs = 0, near, late, cam, wide, left;
  if (f == NULL) return;
  v = f->frame;
  end = ram16(v, CAMERA_END); table = ram16(v, TABLE);
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) > 128U) draw_pick(f->render, 4);
  if (m == 0) return;
  if (f->vdp->read_hscroll(v->vram, v->lines[100].registers, 0U, 100U, &hs) != 0) return;
  near = (int32_t)ram16(v, CAMERA_X);
  late = (((-hs - near) & 511) ^ 256) - 256;   /* the frame shows the camera of its own scroll, not the next one */
  cam = near + late;
  if (((uint32_t)v->lines[0].registers[18] & 0x9FU) == (uint32_t)BOARD_LINES / 8U && table < GO_CHOICES && end >= 64U && end <= 2048U && late >= -64 && late <= 64 && cam >= 0 && cam <= (int32_t)end) {
    wide = (int32_t)end + PICTURE_W;
    left = placement(m, cam, 0, wide);
    (void)f->render->scene("table", 5U);
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    serve_plane(f->render, 0U); serve_plane(f->render, 1U);
    draw_board(f->render, v, f->vdp, left, 2 * m - left, st.option[ITEM_BOARD] == HUD_WIDE ? 1U : 0U);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, backglass, m, brightness(v, f->vdp)); }
}
