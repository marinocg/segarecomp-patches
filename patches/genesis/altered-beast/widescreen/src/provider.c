/* Altered Beast (Genesis, USA, Europe): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), a few typed ROM edits (edits/widescreen.edits) and one guest-asm block (src/columns.asm).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the round itself. The game's front plane is 512 pixels wide and is drawn 80 pixels ahead of the picture, so it holds what is seen beside it; the view stays between the first and the last column of a round. The game's
 *     own actors live 128 pixels beside the picture without help;
 * (2) the band of the status bar over the whole view, and the scores and lives stand at the ends of the view;
 * (3) the title's wall and the flames of a change, turned around at the picture's edges; the other screens stand on one colour, which goes on;
 * (4) a pause menu over the game's own pause, and a choice of the round on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xB140 the next state of the game (0xFF none) and 0xB141 the one that runs (4 the title, 8 play, 0xC the change into a beast, 0x10 a round is won, 0x14 the
 * ending, 0x18 the story, 0x1C game over, 0x20 a demonstration; bit 7: it has been set up), 0xB143 the pause, 0xB104 who plays (bit 0 two players, bits 1 and 2 player 1 or 2 is out), 0xFE14 the round, 0xB206 the length of a
 * round in pixels and 0xB214 how far its end is from the left edge of the picture. Energy 0xCF10 / 0xCF50 (0xFE07 at most), lives 0xB120 / 0xB126, the form of a fighter 0xD02A / 0xD06A (3: the beast), and 0xB15C: which
 * parts of the status bar are drawn anew.
 * With the default options the provider writes no guest memory. */
#define MENU_TITLE "ALTERED BEAST"
#define MOD_ID "altered-beast-widescreen"
#define PICK_HINT "C  CHOOSE A ROUND"
#define GO_CHOICES 5U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_LIFE, ITEM_LIVES, ITEM_REFILL, ITEM_BEAST, MENU_ITEMS };

/* The panel: the pale green stone of the graveyard and the gold of the orbs. */
#define BRIGHT 0xFFE858FFU
#define WHITE 0xF0F8F0FFU
#define DIM 0xA8C8B0FFU
#define SHADE 0x081008FFU
#define RULE 0x709878FFU
#define CURSOR 0x7038A080U
#define PANEL_TOP 0x2C4434U
#define PANEL_END 0x0C1810U
#define PANEL_LINE 0xB0D0B8FFU
#define PANEL_INNER 0x486850FFU
#include "src/kit.h"

#define STATE_NEXT 0xB140U
#define STATE 0xB141U
#define PAUSE 0xB143U
#define PLAYERS 0xB104U
#define DRAW_ANEW 0xB15CU
#define LENGTH 0xB206U
#define FAR_END 0xB214U
#define ENERGY_FULL 0xFE07U
#define ROUND 0xFE14U
#define WALL_LINE 200          /* the first line of the status bar's window */
#define WALL_H 24
#define NO_STATE 0xFFU
#define SET_UP 0x80U
#define IN_TITLE 0x04U
#define IN_PLAY 0x08U
#define IN_CHANGE 0x0CU
#define IN_OVER 0x1CU
#define IN_DEMO 0x20U
#define KIND 0xB174U             /* the beast of the round: 0 wolf, 1 tiger, 2 bear, 3 dragon */
#define BEAST 3U               /* the first form that is one */

static const char *const k_places[GO_CHOICES] = {"ROUND 1", "ROUND 2", "ROUND 3", "ROUND 4", "ROUND 5"};
static const char *const k_names[GO_CHOICES] = {"1 THE GRAVEYARD", "2 THE SWAMP", "3 THE CAVERN", "4 THE PALACE", "5 THE CITY"};
static const char *const k_beasts[5] = {"THE ROUND'S", "WOLF", "TIGER", "BEAR", "DRAGON"};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_places, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"FULL ENERGY", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL ENERGY", ROW_ACTION, NULL, 0U, 0U}, {"BEAST NOW", ROW_GIVE, k_beasts, 5U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
typedef struct Fighter { uint32_t energy, lives, form, out, energy_bit, lives_bit; } Fighter;
static const Fighter k_fighter[2] = {{0xCF10U, 0xB120U, 0xD02AU, 0x02U, 0x08U, 0x20U}, {0xCF50U, 0xB126U, 0xD06AU, 0x04U, 0x10U, 0x40U}};
static uint32_t plays(const SegaModHost *h, uint32_t who) { return (get(h, PLAYERS, 1U) & k_fighter[who].out) == 0U ? 1U : 0U; }

static uint32_t game_in_play(const SegaModHost *h) { return get(h, STATE, 1U) == (IN_PLAY | SET_UP) && (get(h, PLAYERS, 1U) & 0xC0U) == 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSE, 1U) != 0U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, STATE, 1U) == (IN_TITLE | SET_UP) ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) { const uint32_t n = get(h, ROUND, 2U); return n < GO_CHOICES ? n : 0U; }
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_names[game_here(h)]); }
/* The same words the game writes when a round is won. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES || get(h, STATE_NEXT, 1U) != NO_STATE) return 0U;
  (void)wr(h, ROUND, 2U, n); (void)wr(h, STATE_NEXT, 1U, IN_PLAY);
  return 1U;
}
/* The title sets the round to the first one, and a new game takes what stands there. */
static void game_start(const SegaModHost *h, uint32_t n) {
  if (game_title(h) != 0U) { if (get(h, ROUND, 2U) != n) (void)wr(h, ROUND, 2U, n); }
  else if (game_in_play(h) != 0U) st.start = 0U;
}
static uint32_t refill(const SegaModHost *h) {
  const uint32_t full = get(h, ENERGY_FULL, 1U);
  uint32_t who, done = 0U;
  for (who = 0U; who < 2U; ++who) {
    const uint32_t now = get(h, k_fighter[who].energy, 1U);
    if (plays(h, who) == 0U || now == 0U || full == 0U || full > 0x14U) continue;
    done = 1U;
    if (now >= full) continue;
    (void)wr(h, k_fighter[who].energy, 1U, full); (void)wr(h, DRAW_ANEW, 1U, get(h, DRAW_ANEW, 1U) | k_fighter[who].energy_bit);
  }
  return done;
}
/* st.game[0], [1]: the lives of each player that are kept, + 1. st.game[2]: the choice of BEAST NOW + 1, which waits for the game to run. */
static uint32_t game_word_max(uint32_t i) { return i < 2U ? 0x100U : i == 2U ? 5U : 0U; }
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row == ITEM_REFILL) return refill(h);
  if (row != ITEM_BEAST || plays(h, 0U) == 0U) return 0U;
  st.game[2] = st.option[ITEM_BEAST] + 1U;
  return 1U;
}
static void game_keep(const SegaModHost *h) {
  uint32_t who;
  if (st.option[ITEM_LIFE] != 0U) (void)refill(h);
  for (who = 0U; who < 2U; ++who) {
    const uint32_t lives = get(h, k_fighter[who].lives, 1U);
    if (st.option[ITEM_LIVES] == 0U || plays(h, who) == 0U || lives > 0x99U) st.game[who] = 0U;
    else if (lives + 1U > st.game[who]) st.game[who] = lives + 1U;
    else if (lives + 1U < st.game[who]) { (void)wr(h, k_fighter[who].lives, 1U, st.game[who] - 1U); (void)wr(h, DRAW_ANEW, 1U, get(h, DRAW_ANEW, 1U) | k_fighter[who].lives_bit); }
  }
  if (st.game[2] != 0U && game_paused(h) == 0U && st.menu == 0U && get(h, STATE_NEXT, 1U) == NO_STATE) {   /* as the third orb does: the form, then the scene of the change */
    const uint32_t kind = st.game[2] >= 2U ? st.game[2] - 2U : get(h, KIND, 2U) & 3U;
    if (get(h, k_fighter[0].energy, 1U) != 0U && get(h, k_fighter[0].form, 2U) != BEAST + kind) { (void)wr(h, KIND, 2U, kind); (void)wr(h, k_fighter[0].form, 2U, BEAST + kind); (void)wr(h, STATE_NEXT, 1U, IN_CHANGE); }
    st.game[2] = 0U;
  }
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_energy[2] = {UNKNOWN, UNKNOWN}, g_form[2] = {UNKNOWN, UNKNOWN};
static void game_forget(void) { g_energy[0] = g_energy[1] = g_form[0] = g_form[1] = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {   /* the first gamepad is player 1's */
  const uint32_t energy = get(h, k_fighter[0].energy, 1U), form = get(h, k_fighter[0].form, 2U);
  if (game_in_play(h) == 0U) { g_energy[0] = UNKNOWN; return; }
  if (quiet == 0U && plays(h, 0U) != 0U) {
    if (g_energy[0] != UNKNOWN && energy < g_energy[0]) { if (energy == 0U) feel(h, 65535U, 50000U, 700U); else feel(h, 38000U, 34000U, 200U); }
    if (g_form[0] != UNKNOWN && form > g_form[0]) feel(h, form >= BEAST ? 60000U : 30000U, 44000U, form >= BEAST ? 900U : 260U);
  }
  g_energy[0] = energy; g_form[0] = form;
}

/* ------------------------------------------------------------------------------------------------------------ the round beside the picture */
static uint32_t window_base(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U; }
static uint32_t bar_shown(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[WALL_LINE + 8].registers[18] & 0x9FU) == 0x99U ? 1U : 0U; }
/* The window plane covers the lowest lines. The host keeps a window in the middle of the view and leaves the backdrop beside it, so the band is drawn whole: the plane behind goes on over the whole width of the view, and the
 * energy (cells of the window and a few of the game's sprites) stands where the picture is. */
static uint8_t g_wall[2][(PICTURE_W / 2 + SIDE_MAX) * WALL_H * 4];
static void draw_wall(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left, int32_t total) {
  const int32_t w = total / 2;
  Piece piece[80];
  const uint32_t base = window_base(v), all = sprites(v, piece);
  uint32_t side, i, n = 0U;
  for (i = 0U; i < all; ++i) if (piece[i].y < PICTURE_H && piece[i].y + piece[i].h > WALL_LINE && piece[i].x > -127) piece[n++] = piece[i];
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < WALL_H; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t px = (side == 0U ? x : total - w + x) - left, line = WALL_LINE + y;
        uint32_t c = 0U, behind, actor = 0U, high = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_wall[side] + (y * w + x) * 4;
        if (px >= 0 && px < PICTURE_W) c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(line / 8) * 128U + (uint32_t)(px / 8) * 2U), (uint32_t)px & 7U, (uint32_t)line & 7U);
        for (i = 0U; i < n && actor == 0U; ++i) { actor = piece_pixel(v, &piece[i], px - piece[i].x, line - piece[i].y); high = piece[i].word & 0x8000U; }
        behind = plane_pixel(v, vdp, 1U, px, line);
        if (actor != 0U && high != 0U) c = actor;
        if (c == 0U) c = (behind & 0x100U) != 0U || actor == 0U ? behind & 63U : actor;
        (void)vdp->cram_rgb(v->lines[line].cram, c != 0U ? c : (uint32_t)v->lines[line].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, WALL_LINE, (uint32_t)w, WALL_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, WALL_H, g_wall[side], (uint32_t)w * 4U);
  }
}

/* The title's cracked wall and the flames of a change are 320 pixels wide. Beside the picture they go on, turned around. On the title the window plane holds the letters, and only the plane behind it is the wall. */
static void draw_turned(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t planes, uint32_t turned) {
  uint32_t side;
  for (side = 0U; side < 2U; ++side) {
    int32_t u, y;
    for (y = 0; y < PICTURE_H; ++y)
      for (u = 0; u < m; ++u) {
        const int32_t x = turned != 0U ? (side == 0U ? u : PICTURE_W - 1 - u) : side == 0U ? 0 : PICTURE_W - 1;
        const uint32_t front = planes == 2U ? plane_pixel(v, vdp, 0U, x, y) : 0U, behind = turned != 0U ? plane_pixel(v, vdp, 1U, x, y) : 0U;
        const uint32_t c = (front & 63U) != 0U && ((front & 0x100U) != 0U || (behind & 0x100U) == 0U) ? front & 63U : behind & 63U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_side[side] + (y * m + (side == 0U ? m - 1 - u : u)) * 4;
        (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)m, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, PICTURE_H, g_side[side], (uint32_t)m * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the scores and the lives */
/* The scores are cells of the window plane (with the edits the window no longer covers the first lines, so this package draws them), the lives are sprites. Player 1's stand at the left end of the view, or of the picture, and
 * player 2's at the right end; the best score stays in the middle. */
#define BAR_H 34
#define BAR_W 256
#define BEST_X 104             /* the picture's column where the best score's part begins, and where player 2's does */
#define SECOND_X 208
static uint8_t g_bar[2][BAR_W * BAR_H * 4];
static void draw_scores(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t total, uint32_t wide) {
  const uint32_t base = window_base(v), can = hud_can_move(r);
  Piece piece[80];
  HudPiece moved[80];
  uint32_t end, n = can != 0U ? sprites(v, piece) : 0U, i, count = 0U, seen[2] = {0U, 0U};
  for (i = 0U; i < n; ++i) {
    const uint32_t tile = piece[i].word & 0x7FFU;
    if (tile >= 0x5F0U && tile < 0x600U && piece[i].y == 17 && piece[i].x >= 0 && piece[i].x + piece[i].w <= PICTURE_W) { moved[count].p = piece[i]; moved[count].right = piece[i].x >= SECOND_X ? 1U : 0U; ++count; }
  }
  for (end = 0U; end < 2U; ++end) {
    const int32_t w = end == 0U ? BAR_W : PICTURE_W - SECOND_X, middle = wide != 0U ? total / 2 - PICTURE_W / 2 : 0;
    uint8_t *out = g_bar[end];
    int32_t x, y;
    uint32_t any = 0U;
    for (y = 0; y < BAR_H; ++y)
      for (x = 0; x < w; ++x) {
        int32_t px = end != 0U ? SECOND_X + x : x < BEST_X ? x : x - middle >= BEST_X && x - middle < SECOND_X ? x - middle : -1;
        uint8_t *d = out + (y * w + x) * 4;
        uint32_t c = 0U;
        d[0] = d[1] = d[2] = d[3] = 0U;
        if (px < 0) continue;
        if (y < 16) c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 128U + (uint32_t)(px / 8) * 2U), (uint32_t)px & 7U, (uint32_t)y & 7U);
        for (i = 0U; i < count && c == 0U; ++i) c = piece_pixel(v, &moved[i].p, px - moved[i].p.x, y - moved[i].p.y);
        if (c != 0U && vdp->cram_rgb(v->lines[y].cram, c, d) == 0) { d[3] = 0xFFU; any = 1U; }
      }
    if (any == 0U) continue;
    if (layer_open(r, end != 0U ? 2U : 0U, wide, 0, 0, (uint32_t)w, BAR_H, 2U) == 0U) continue;   /* the menu takes the place of player 2's */
    (void)r->overlay_bitmap(0, 0, (uint32_t)w, BAR_H, out, (uint32_t)w * 4U);
    seen[end] = 1U;
  }
  for (i = 0U, n = 0U; i < count; ++i) if (seen[moved[i].right] != 0U) moved[n++] = moved[i];
  if (n != 0U) hud_leave_out(r, moved, n);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t state, shown;
  (void)draw_sides; (void)rgba_of;   /* of the kit: this game needs no painted sides */
  if (f == NULL) return;
  v = f->frame; state = v->work_ram[STATE];
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 2);
  shown = (v->lines[PICTURE_H / 2].registers[1] & 0x40U) != 0U ? 1U : 0U;
  if (shown != 0U && (bar_shown(v) != 0U || state == (IN_PLAY | SET_UP) || state == (IN_DEMO | SET_UP) || state == (IN_OVER | SET_UP))) {
    const int32_t to_end = (int32_t)ram16(v, FAR_END), cam = (int32_t)ram16(v, LENGTH) - to_end, left = placement(m, cam, 0, cam + to_end);
    if (m != 0) {
      (void)f->render->scene("stage", 5U);
      (void)f->render->view_left((uint32_t)left, (uint32_t)m);
      serve_plane(f->render, 0U); serve_plane(f->render, 1U);
      draw_wall(f->render, v, f->vdp, left, PICTURE_W + 2 * m);
    }
    draw_scores(f->render, v, f->vdp, PICTURE_W + 2 * m, m != 0 && st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
  } else if (m != 0) {
    (void)f->render->scene("screen", 6U);
    serve_plane(f->render, 0U); serve_plane(f->render, 1U);   /* the other screens stand on one colour, which goes on */
    if (shown == 0U) draw_turned(f->render, v, f->vdp, m, 1U, 0U);
    else if (state == IN_CHANGE) draw_turned(f->render, v, f->vdp, m, 2U, 1U);
    else if (state == (IN_TITLE | SET_UP) && (v->lines[8].registers[18] & 0x9FU) >= 28U) draw_turned(f->render, v, f->vdp, m, 1U, (v->lines[8].registers[4] & 7U) == 7U ? 1U : 0U);
  }
}
