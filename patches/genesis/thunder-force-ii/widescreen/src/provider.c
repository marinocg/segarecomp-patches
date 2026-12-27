/* Thunder Force II (Genesis, USA): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest code in the image's free space (src/stage.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the stage itself: the guest code draws the game's own maps 64 pixels further on both sides, so the VDP's own words around the picture are the stage;
 * (2) the enemies, their bullets and the player's shots, which the guest code lets live until they have left the wide view and lets come in from its ends;
 * (3) the status bar in its two halves over the whole view;
 * (4) drawn hangar walls (this package's own procedural art) where a screen has nothing beside the picture: title, options, texts between the stages, continue, ending;
 * (5) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0x981A the area (1..5), 0x9A38 its second part (seen from the side), 0x981C the ships that are left, 0x9808 the score, 0x9BAC a demonstration, 0x8000 the ship
 * (0 flies, 1 and 2 comes in, 3 explodes), 0x9A82 nothing hits the ship, 0x99EA and 0x99F6 one byte for each weapon seen from above and from the side, 0x9A00 and 0x9A04 the claws there.
 * The words from 0xA000 belong to the guest code (src/stage.asm). */
#define MENU_TITLE "THUNDER FORCE II"
#define MOD_ID "thunder-force-ii-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 9U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_SHIPS, ITEM_WEAPONS, ITEM_SAFE, ITEM_CLAWS, MENU_ITEMS };

/* The panel: the red and gold of the numeral on the title over deep blue. */
#define BRIGHT 0xFFD860FFU
#define WHITE 0xFFF8F0FFU
#define DIM 0xB0B8D8FFU
#define SHADE 0x100008FFU
#define RULE 0xC03020FFU
#define CURSOR 0xD0402070U
#define PANEL_TOP 0x102050U
#define PANEL_END 0x040414U
#define PANEL_LINE 0xF08030FFU
#define PANEL_INNER 0x802018FFU
#include "src/kit.h"

#define AREA 0x981AU
#define PART 0x9A38U
#define SCORE 0x9808U
#define SHIPS 0x981CU
#define DEMO 0x9BACU
#define SHIP_STATE 0x8000U
#define SAFE 0x9A82U
#define ARMS_ABOVE 0x99EAU
#define ARMS_SIDE 0x99F6U
#define CLAWS_ABOVE 0x9A00U
#define CLAWS_SIDE 0x9A04U
#define TITLE_LOGO 0xB382U
#define MY_GO 0xA000U
#define MY_STAGE 0xA002U
#define MY_PAUSE 0xA004U
#define MY_TITLE 0xA006U
#define MY_PLAY 0xA008U
#define SHIP_FLIES 0U
#define SHIP_LOST 3U
#define SHIPS_MAX 99U
#define ARMS_ALL 0xFFFFFFFFU

static const char *const k_stages[GO_CHOICES] = {"AREA 1 ABOVE", "AREA 1 SIDE", "AREA 2 ABOVE", "AREA 2 SIDE", "AREA 3 ABOVE", "AREA 3 SIDE", "AREA 4 ABOVE", "AREA 4 SIDE", "AREA 5"};

static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_stages, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"ENDLESS SHIPS", ROW_CHOICE, k_off_on, 2U, 0U}, {"ALL WEAPONS", ROW_CHOICE, k_off_on, 2U, 0U}, {"NO DAMAGE", ROW_CHOICE, k_off_on, 2U, 0U}, {"CLAWS", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t game_in_play(const SegaModHost *h) { return get(h, MY_PLAY, 2U) == 1U && get(h, DEMO, 2U) == 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, MY_PAUSE, 2U) == 1U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, MY_TITLE, 2U) == 1U && get(h, TITLE_LOGO, 2U) == 0xFF00U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t area = get(h, AREA, 2U), n = area * 2U - 2U + (get(h, PART, 2U) != 0U ? 1U : 0U);
  return area != 0U && n < GO_CHOICES ? n : 0U;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_stages[game_here(h)]); }
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (game_in_play(h) == 0U || n >= GO_CHOICES || get(h, SHIP_STATE, 1U) == SHIP_LOST) return 0U;
  (void)wr(h, MY_STAGE, 2U, n); (void)wr(h, MY_GO, 2U, 1U);
  return 1U;
}
static void game_start(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES) { st.start = 0U; return; }
  if (get(h, MY_TITLE, 2U) == 1U) { (void)wr(h, MY_STAGE, 2U, n); (void)wr(h, MY_GO, 2U, 1U); }
  else if (get(h, MY_GO, 2U) == 0U) st.start = 0U;   /* the guest code has taken it, or a demonstration or the options came first */
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  const uint32_t claws = get(h, PART, 2U) != 0U ? CLAWS_SIDE : CLAWS_ABOVE;
  if (row != ITEM_CLAWS || get(h, SHIP_STATE, 1U) == SHIP_LOST || get(h, claws, 2U) >= 2U) return 0U;
  return wr(h, claws, 2U, 2U) == 0 ? 1U : 0U;
}
/* st.game[0]: the ships that are kept, plus one. st.game[1]: this package keeps the ship safe. */
static uint32_t game_word_max(uint32_t i) { return i == 0U ? SHIPS_MAX + 1U : i == 1U ? 1U : 0U; }
static void arm(const SegaModHost *h, uint32_t at) {
  if (get(h, at, 4U) != ARMS_ALL) (void)wr(h, at, 4U, ARMS_ALL);
  if (get(h, at + 4U, 2U) != 0xFFFFU) (void)wr(h, at + 4U, 2U, 0xFFFFU);
}
static void game_keep(const SegaModHost *h) {
  const uint32_t ships = get(h, SHIPS, 2U);
  if (st.option[ITEM_SHIPS] == 0U || ships > SHIPS_MAX) st.game[0] = 0U;
  else if (ships < SHIPS_MAX && ships + 1U > st.game[0]) st.game[0] = ships + 1U;
  else if (st.game[0] != 0U && ships != st.game[0] - 1U) (void)wr(h, SHIPS, 2U, st.game[0] - 1U);
  if (st.option[ITEM_WEAPONS] != 0U && get(h, SHIP_STATE, 1U) == SHIP_FLIES) { arm(h, ARMS_ABOVE); arm(h, ARMS_SIDE); }
  if (st.option[ITEM_SAFE] != 0U) { if (get(h, SAFE, 2U) == 0U) (void)wr(h, SAFE, 2U, 0xFFU); st.game[1] = 1U; }
  else if (st.game[1] != 0U) { (void)wr(h, SAFE, 2U, 0U); st.game[1] = 0U; }
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_ship = UNKNOWN, g_score;
static void game_forget(void) { g_ship = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t ship = get(h, SHIP_STATE, 1U), score = get(h, SCORE, 4U);
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U && g_ship != UNKNOWN) {
    const uint32_t more = score > g_score ? score - g_score : 0U;
    if (ship == SHIP_LOST && g_ship != SHIP_LOST) feel(h, 65535U, 50000U, 700U);
    else if (more >= 500U && more < 100000U) feel(h, 60000U, 40000U, 500U);        /* a base, a boss */
    else if (more >= 10U && more < 500U) feel_lightly(h, 16000U + more * 20U, 14000U, more >= 100U ? 160U : 70U);
  }
  g_ship = ship; g_score = score;
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
#define BAR_LINES 24
#define BAR_HALF 160
#define BAR_VIEW_HALF (BAR_HALF + 64)
#define BAR_SPLIT(y) ((y) < 16 ? 150 : 216)   /* the score and below it the weapons to its left, the best score and the ships to its right */
static uint8_t g_bar[2][BAR_VIEW_HALF * BAR_LINES * 4];
static uint32_t bar_shown(const SegaGenesisFrameView *v) { return v->lines[0].registers[18] == 3U && (v->lines[0].registers[1] & 0x40U) != 0U ? 1U : 0U; }
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t wide) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U;
  const int32_t total = PICTURE_W + 2 * m, w = total / 2;
  uint32_t side;
  if (w > BAR_VIEW_HALF || w < BAR_HALF) return;
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < BAR_LINES; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : total - w + x;   /* the view's column, then the picture's column that is shown there */
        const int32_t from = wide == 0U ? at - m : at < BAR_SPLIT(y) ? at : at >= total - (PICTURE_W - BAR_SPLIT(y)) ? at - total + PICTURE_W : -1;
        uint32_t c = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_bar[side] + (y * w + x) * 4;
        if (from >= 0 && from < PICTURE_W) c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 128U + (uint32_t)(from / 8) * 2U), (uint32_t)from & 7U, (uint32_t)y & 7U);
        else c = tile_pixel(v->vram, rd16(v->vram + base), 0U, 0U);   /* the bar's own plain tile */
        (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, BAR_LINES, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, BAR_LINES, g_bar[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the hangar */
/* The walls of the hangar the ship starts from: grey steel ribs with red lamps, a striped edge along the picture. */
static uint32_t hangar(int32_t u, int32_t y, uint32_t right) {
  const int32_t rib = (y + (right != 0U ? 24 : 0)) % 48, post = (u - 14) % 24, far = u / 2, grain = (u * 5 + y * 11) % 4;
  int32_t g;
  if (u < 2) return u == 0 ? 0x040408FFU : 0xC8C8D8FFU;
  if (u < 9) return (y + u) % 16 < 8 ? rgba_of(208 - u * 6, 160 - u * 6, 32) : rgba_of(28, 26, 30);
  if (u < 11) return u == 9 ? 0x9898A8FFU : 0x101018FFU;
  g = 78 - far;
  if (rib < 7) {
    g = 118 - far - (rib < 2 ? -30 : rib == 6 ? 66 : rib * 5);
    if (post > 8 && post < 15 && rib > 1 && rib < 6) return rib < 4 ? rgba_of(255, 84 - far, 56) : rgba_of(190, 30, 24);
    return rgba_of(g, g, g + 12);
  }
  if (post == 0) g += 34;
  else if (post == 1) g -= 36;
  else if (rib == 7 || rib == 8) g -= 34;
  else if (rib > 20 && rib < 34 && post > 5 && post < 20) g = (rib - 20) % 4 == 0 ? g + 18 : g - 40;
  return rgba_of(g + grain, g + grain, g + 10 + grain);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  if (f == NULL) return;
  v = f->frame;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 6);
  if (m == 0) return;
  if (ram16(v, MY_PLAY) == 1U && v->width == (uint32_t)PICTURE_W && bar_shown(v) != 0U) {
    (void)f->render->scene("stage", 5U);
    (void)f->render->view_left((uint32_t)placement(m, 0, -SIDE_MAX, PICTURE_W + SIDE_MAX), (uint32_t)m);   /* the stage goes on to both sides */
    draw_bar(f->render, v, f->vdp, m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, hangar, m, brightness(v, f->vdp)); }
}
