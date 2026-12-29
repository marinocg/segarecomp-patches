/* Sunset Riders (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), a few typed ROM edits (edits/widescreen.edits) and one guest-asm block (src/columns.asm).
 *
 * The picture stays the game's native 256 pixels. Beside it this provider shows (up to 2:1, 96 pixels at each side):
 * (1) the stage itself. The game's two planes are 512 pixels wide and hold the scenery around the picture; with the edits the column that is drawn next lies beyond the view. The view stays between the first and the last column of a
 *     stage;
 * (2) the status bar over the whole view, the parts of the two players at its ends;
 * (3) a pause menu over the game's own pause, and a choice of the stage on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xB002 what is shown (1 the title, 3 a demonstration, 4 the best ten, 5 a game begins, 6 a game, 7 the options) and 0xB004 its part, 0xB080 the section of a game (0 the choice of the riders, 1 a stage is loaded, 2 play, 3 game over,
 * 5 a stage is done) and 0xB082 its step, 0xB088 the stage (0 .. 10; 2, 5 and 8 are the rides), 0xB014 the pause, 0xB064 the duel of two players, 0xB184 how far the camera is. A player is 0x80 bytes at 0xCA00 / 0xCA80: +2 what
 * he does (1 plays, 3 is hit, 5 and more: out), +0x1E not drawn, +0x40 who he is, +0x42 the weapon (bit 0 quick, bit 1 two guns), +0x4F how long nothing hurts him. 0xB098 / 0xB09A the lives, 0xB0A2 / 0xB0A4 the credits,
 * 0xB0FA / 0xB0FC who takes part in a ride, 0xB092 which lives are drawn anew.
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "SUNSET RIDERS"
#define MOD_ID "sunset-riders-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 11U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_HURT, ITEM_LIVES, ITEM_ARMED, ITEM_ARM, MENU_ITEMS };

/* The panel: the red dusk of the title and the gold of the letters. */
#define BRIGHT 0xFFD848FFU
#define WHITE 0xFFF0D8FFU
#define DIM 0xE0B090FFU
#define SHADE 0x200800FFU
#define RULE 0xA05838FFU
#define CURSOR 0xC0482080U
#define PANEL_TOP 0x5C1C10U
#define PANEL_END 0x240C10U
#define PANEL_LINE 0xF0A050FFU
#define PANEL_INNER 0x883820FFU
#include "src/kit.h"

#define SHOWN 0xB002U
#define PART 0xB004U
#define DEMO 0xB008U
#define PAUSE 0xB014U
#define DUEL 0xB064U
#define SECTION 0xB080U
#define STEP 0xB082U
#define STAGE 0xB088U
#define DRAW_ANEW 0xB092U
#define LIVES 0xB098U
#define CREDITS 0xB0A2U
#define RIDES 0xB0FAU
#define CAMERA 0xB184U
#define PLAYER 0xCA00U
#define PLAYER_SIZE 0x80U
#define P_STATE 0x02U
#define P_HIDDEN 0x1EU
#define P_WHO 0x40U
#define P_WEAPON 0x42U
#define P_SAFE 0x4FU
#define OUT 5U                 /* this state and more: the player is not in the game */
#define ON_TITLE 1U
#define ON_DEMO 3U
#define ON_BEST 4U
#define ON_START 5U
#define ON_OPTIONS 7U
#define ON_GAME 6U
#define LOADS 1U
#define PLAYS 2U
#define CAMERA_FAR 0xB1B4U   /* a ride moves only this one, to 0x1300: its map ends 256 pixels further */
#define IS_OVER 3U
#define ENDS 6U
#define NARROW 256             /* the picture of this game */
#define BAR_H 32

static const char *const k_places[GO_CHOICES] = {"TOWN 1", "TOWN 2", "RIDE 1", "TRAIN 1", "TRAIN 2", "RIDE 2", "CANYON 1", "CANYON 2", "RIDE 3", "ESTATE 1", "ESTATE 2"};
static const char *const k_names[GO_CHOICES] = {"THE TOWN 1", "THE TOWN 2", "A RIDE", "THE TRAIN 1", "THE TRAIN 2", "A RIDE", "THE CANYON 1", "THE CANYON 2", "A RIDE", "THE ESTATE 1", "THE ESTATE 2"};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"NEVER HURT", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"KEEP THE GUNS", ROW_CHOICE, k_off_on, 2U, 0U}, {"BEST GUNS NOW", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t player(uint32_t who) { return PLAYER + who * PLAYER_SIZE; }
static uint32_t is_in(const SegaModHost *h, uint32_t who) { return get(h, player(who), 2U) != 0U && get(h, player(who) + P_STATE, 2U) < OUT ? 1U : 0U; }
static uint32_t a_ride(uint32_t n) { return n == 2U || n == 5U || n == 8U ? 1U : 0U; }

static uint32_t game_in_play(const SegaModHost *h) { return get(h, SHOWN, 2U) == ON_GAME && get(h, SECTION, 2U) == PLAYS && get(h, DEMO, 2U) == 0U && get(h, DUEL, 2U) == 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSE, 2U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, SHOWN, 2U) == ON_TITLE ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) { const uint32_t n = get(h, STAGE, 2U); return n < GO_CHOICES ? n : 0U; }
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_names[game_here(h)]); }
static void choose(const SegaModHost *h, uint32_t n) {   /* only who found the horseshoe takes part in a ride: with this choice everyone does */
  uint32_t who;
  (void)wr(h, STAGE, 2U, n);
  if (a_ride(n) != 0U) for (who = 0U; who < 2U; ++who) if (is_in(h, who) != 0U) (void)wr(h, RIDES + 2U * who, 2U, 2U);
}
/* The same the game does between two stages: the players stand anew (who they are and their weapon stay), and the stage is loaded. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  uint32_t who, i;
  if (n >= GO_CHOICES || get(h, STEP, 2U) != 0U) return 0U;
  for (who = 0U; who < 2U; ++who) {
    if (is_in(h, who) == 0U) continue;
    for (i = 2U; i < PLAYER_SIZE; i += 2U) if (i != P_WHO && i != P_WEAPON) (void)wr(h, player(who) + i, 2U, 0U);
    (void)wr(h, player(who) + P_WEAPON, 1U, get(h, player(who) + P_WEAPON, 1U) & 3U);
    (void)wr(h, player(who) + P_HIDDEN, 1U, 1U);
  }
  choose(h, n);
  (void)wr(h, SECTION, 2U, LOADS);
  return 1U;
}
/* A new game loads the first stage once the riders are chosen. */
static void game_start(const SegaModHost *h, uint32_t n) {
  if (get(h, SHOWN, 2U) != ON_GAME) return;
  if (get(h, DEMO, 2U) != 0U || get(h, DUEL, 2U) != 0U || get(h, SECTION, 2U) >= PLAYS) st.start = 0U;
  else if (get(h, SECTION, 2U) == LOADS) { choose(h, n); st.start = 0U; }
}
static uint32_t arm(const SegaModHost *h, uint32_t who) {
  const uint32_t at = player(who) + P_WEAPON, now = get(h, at, 1U);
  if (is_in(h, who) == 0U) return 0U;
  if ((now & 3U) != 3U) { (void)wr(h, at, 1U, now | 3U); (void)wr(h, DRAW_ANEW, 2U, get(h, DRAW_ANEW, 2U) | (3U << (2U * who))); }
  return 1U;
}
/* st.game[0], [1]: the lives of each player that are kept, + 1. */
static uint32_t game_word_max(uint32_t i) { return i < 2U ? 0x100U : 0U; }
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row != ITEM_ARM) return 0U;
  return (arm(h, 0U) | arm(h, 1U)) != 0U ? 1U : 0U;
}
static void game_keep(const SegaModHost *h) {
  uint32_t who;
  for (who = 0U; who < 2U; ++who) {
    const uint32_t at = LIVES + 2U * who, lives = get(h, at, 2U), doing = get(h, player(who) + P_STATE, 2U);
    if (st.option[ITEM_LIVES] == 0U || is_in(h, who) == 0U || lives > 0x99U) st.game[who] = 0U;
    else if (lives + 1U > st.game[who]) st.game[who] = lives + 1U;
    else if (lives + 1U < st.game[who]) { (void)wr(h, at, 2U, st.game[who] - 1U); (void)wr(h, DRAW_ANEW, 2U, get(h, DRAW_ANEW, 2U) | (3U << (2U * who))); }
    if (st.option[ITEM_ARMED] != 0U && doing != 0U && doing < 3U) (void)arm(h, who);
    /* Two frames of the game's own safety after a new life: of these the rider is drawn in the first. */
    if (st.option[ITEM_HURT] != 0U && is_in(h, who) != 0U && doing != 0U && doing < 3U && get(h, player(who) + P_SAFE, 1U) < 2U) (void)wr(h, player(who) + P_SAFE, 1U, 2U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_state = UNKNOWN, g_weapon = UNKNOWN;
static void game_forget(void) { g_state = g_weapon = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {   /* the first gamepad is player 1's */
  const uint32_t state = get(h, PLAYER + P_STATE, 2U), weapon = get(h, PLAYER + P_WEAPON, 1U) & 3U;
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U && g_state != UNKNOWN) {
    if (state >= 3U && g_state < 3U) feel(h, 62000U, 50000U, 600U);
    else if ((weapon & ~g_weapon) != 0U && state < 3U) feel(h, 20000U, 36000U, 160U);
  }
  g_state = state; g_weapon = weapon;
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The window plane covers the first lines of the picture. The host leaves the backdrop beside it, so the band is drawn whole: the cells of player 1 at the left end, those of player 2 at the right one, and what of the game's
 * sprites reaches into the band. */
static uint8_t g_bar[2][(NARROW / 2 + SIDE_256) * BAR_H * 4];
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t total, uint32_t wide) {
  const int32_t w = total / 2;
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3EU) << 10U;
  Piece piece[80];
  const uint32_t all = sprites(v, piece);
  uint32_t side, i, n = 0U;
  for (i = 0U; i < all; ++i) if (piece[i].y < BAR_H && piece[i].y + piece[i].h > 0 && piece[i].x > -127) piece[n++] = piece[i];
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < BAR_H; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : total - w + x, px = at - left, cell = wide == 0U ? px : side == 0U ? (x < NARROW / 2 ? x : -1) : x >= w - NARROW / 2 ? NARROW - w + x : -1;
        uint32_t c = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_bar[side] + (y * w + x) * 4;
        if (cell >= 0 && cell < NARROW) c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 64U + (uint32_t)(cell / 8) * 2U), (uint32_t)cell & 7U, (uint32_t)y & 7U);
        for (i = 0U; i < n && c == 0U; ++i) c = piece_pixel(v, &piece[i], px - piece[i].x, y - piece[i].y);
        (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, BAR_H, 2U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, BAR_H, g_bar[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the other screens */
/* The title's evening is 256 pixels wide and stands twice in its plane, so a wide view would show the sun twice. The one the picture ends with stays; where the other would stand the sky beside it goes on, turned around.
 * `x` is a column of the plane, counted from where it begins; the first sun lies between SUN and SUN + SUN_W. */
#define SUN 150
#define SUN_W 108
#define SUN_FROM 90            /* its lines */
#define SUN_TO 180
static int32_t one_sun(int32_t x) {
  int32_t d = x - (SUN + NARROW);
  if (d < 0) d = x - (SUN - NARROW);
  if (d < 0 || d >= SUN_W) return x;
  return d < SUN_W / 2 ? x - 2 * d - 1 : x + 2 * (SUN_W - d) - 1;
}
/* Both sides of a screen: the evening with one sun (`fold` 0), or a plane (BOTH: the front one before the other) turned around at the picture's edges, and again after `fold` columns. */
#define BOTH 2U
static void draw_beside(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t plane, int32_t fold) {
  const uint32_t evening = fold == 0 ? 1U : 0U;
  const int32_t from = evening != 0U ? SUN_FROM : 0, rows = evening != 0U ? SUN_TO - SUN_FROM : PICTURE_H;
  Piece piece[80];
  const uint32_t all = sprites(v, piece);
  uint32_t side, i, n = 0U;
  for (i = 0U; i < all; ++i) if (piece[i].x > -127 && (piece[i].x + piece[i].w > NARROW || piece[i].x < 0) && piece[i].y < PICTURE_H && piece[i].y + piece[i].h > 0) piece[n++] = piece[i];
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < rows; ++y) {
      const int32_t line = from + y;
      int32_t hs = 0;
      (void)vdp->read_hscroll(v->vram, v->lines[line].registers, 1U, (uint32_t)line, &hs);
      for (x = 0; x < m; ++x) {
        const int32_t px = side == 0U ? x - m : NARROW + x, away = side == 0U ? m - 1 - x : x, back = away < fold ? away : 2 * fold - 1 - away,
                      own = evening != 0U ? one_sun(px - hs) + hs : side == 0U ? back : NARROW - 1 - back;
        uint32_t c = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_side[side] + (y * m + x) * 4;
        for (i = 0U; i < n && c == 0U; ++i) c = piece_pixel(v, &piece[i], px - piece[i].x, line - piece[i].y);
        if (c == 0U && plane == BOTH) c = plane_pixel(v, vdp, 0U, own, line) & 63U;
        if (c == 0U) c = plane_pixel(v, vdp, plane == BOTH ? 1U : plane, own, line) & 63U;
        (void)vdp->cram_rgb(v->lines[line].cram, c != 0U ? c : (uint32_t)v->lines[line].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, from, (uint32_t)m, (uint32_t)rows, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, (uint32_t)rows, g_side[side], (uint32_t)m * 4U);
  }
}

/* At the end of the town and of the estate the game loads the last man's own tiles over those of the scenery its picture no longer shows. The view shows the front of his house there, turned around. */
#define LAST_CAMERA 0xB00
static uint32_t his_house(uint32_t stage) { return stage == 1U || stage == 10U ? 1U : 0U; }
#define WINDOW 64
static uint16_t g_words[WINDOW * (PICTURE_H / 8 + 1)];
static uint32_t serve_house(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t plane) {   /* the picture stands at the right end of the view */
  const int32_t y = PICTURE_H / 2, tall = PICTURE_H / 8 + 1;
  int32_t hs = 0, vs = 0, edge, first, top, i, c;
  if (vdp->read_hscroll(v->vram, v->lines[y].registers, plane, (uint32_t)y, &hs) != 0 || vdp->read_vscroll(v->lines[y].vsram, v->lines[y].registers, plane, 0U, &vs) != 0) return 0U;
  if (((uint32_t)hs & 7U) != 0U || plane_cols(v->lines[y].registers) != 64U) return 0U;
  edge = (-hs) >> 3; first = edge + NARROW / 8 + 1 - WINDOW; top = vs >> 3;
  for (i = 0; i < tall; ++i)
    for (c = 0; c < WINDOW; ++c) {
      const int32_t col = first + c;
      g_words[i * WINDOW + c] = (uint16_t)(col < edge ? cell_word(v, plane, top + i, 2 * edge - 1 - col) ^ 0x0800U : cell_word(v, plane, top + i, col));
    }
  return r->scenery_window(plane, first, top, WINDOW, (uint32_t)tall, g_words) == 0 ? 1U : 0U;
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t shown, band, plane;
  (void)draw_sides; (void)rgba_of;   /* of the kit: this game needs no painted sides */
  if (f == NULL) return;
  v = f->frame; shown = ram16(v, SHOWN);
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, PICTURE_H - 15 - 2);   /* above the letters */
  if (m == 0) return;
  band = v->width == (uint32_t)NARROW && ((uint32_t)v->lines[0].registers[18] & 0x9FU) == BAR_H / 8 ? 1U : 0U;
  if (band != 0U && ram16(v, DUEL) == 0U && (shown == ON_GAME || shown == ON_DEMO) && ram16(v, SECTION) == PLAYS) {
    const uint32_t n = ram16(v, STAGE);
    const int32_t cam = (int32_t)ram16(v, a_ride(n) != 0U ? CAMERA_FAR : CAMERA), end = a_ride(n) != 0U ? 0x1400 : n == 3U || n == 4U ? 0x800 : 0xC00, left = placement(m, cam, a_ride(n) != 0U ? -0x100 : 0, end + PICTURE_W - NARROW);
    (void)f->render->scene("stage", 5U);
    (void)f->render->view_left((uint32_t)left, (uint32_t)m);
    for (plane = 0U; plane < 2U; ++plane) if (his_house(n) == 0U || cam < LAST_CAMERA || serve_house(f->render, v, f->vdp, plane) == 0U) serve_plane(f->render, plane);
    draw_bar(f->render, v, f->vdp, left, NARROW + 2 * m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
  } else {
    (void)f->render->scene("screen", 6U);
    serve_plane(f->render, 0U); serve_plane(f->render, 1U);
    if (v->width == (uint32_t)NARROW) {
      if (shown == ON_GAME && ram16(v, DUEL) != 0U) { if (band != 0U) draw_beside(f->render, v, f->vdp, m, BOTH, SIDE_256); }   /* the arena is as wide as the picture */
      else if (shown == ON_TITLE || shown == ON_START || (shown == ON_OPTIONS && ram16(v, PART) < 2U)) draw_beside(f->render, v, f->vdp, m, 1U, 0);
      else if (shown == ON_OPTIONS || shown == ON_BEST || (shown == ON_GAME && ram16(v, SECTION) > PLAYS && ram16(v, DUEL) == 0U)) draw_beside(f->render, v, f->vdp, m, shown == ON_GAME && ram16(v, SECTION) == IS_OVER ? 0U : 1U, shown == ON_GAME && ram16(v, SECTION) == ENDS ? 56 : SIDE_256);
    }
    if (band != 0U) draw_bar(f->render, v, f->vdp, m, NARROW + 2 * m, shown == ON_GAME && ram16(v, DUEL) != 0U && st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
  }
}
