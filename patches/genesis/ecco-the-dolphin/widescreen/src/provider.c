/* Ecco the Dolphin (Genesis, USA/Europe): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest routines (src/widescreen.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the level and its backdrop: the game keeps the 512 pixels of both planes current around the picture, and the guest routines keep those inside the level, so the VDP's own words are the level;
 * (2) the health and air bars at the left end of the view;
 * (3) around the title and the echo map the colours of the picture's own edges, around the logo black, and around the pages of text their own water, as in a mirror;
 * (4) a pause menu over the game's own pause, and a level choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xA450 the graphics in use (one record for each of the five worlds, others for the title, the pages of text and the logo), 0xA582 the frames since the level began, 0xA61C the level (0xFF: the cave after the
 * title), 0xA61E / 0xA620 a place in it to begin at, 0xB5F6 a demonstration runs, 0xB632 the state of the dolphin, 0xB634 the health, 0xB636 the air, 0xB6D0 the camera's x, 0xB818 the pause (bit 7 of the second byte),
 * 0xB876 the level's width in blocks of 128 pixels. With the default options the provider writes no guest memory. */
#define MENU_TITLE "ECCO THE DOLPHIN"
#define MOD_ID "ecco-the-dolphin-widescreen"
#define PICK_HINT "C  CHOOSE A LEVEL"
#define GO_CHOICES 23U
#define LIT_CELLS 40U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_HEALTH, ITEM_AIR, ITEM_REFILL, MENU_ITEMS };

/* The panel: moonlight on deep water. */
#define BRIGHT 0xF8F0FFFFU
#define WHITE 0xC8D8F8FFU
#define DIM 0x90A8F0FFU
#define SHADE 0x000010FFU
#define RULE 0x4860C8FFU
#define CURSOR 0x5088F868U
#define PANEL_TOP 0x283890U
#define PANEL_END 0x080830U
#define PANEL_LINE 0xA0B0F8FFU
#define PANEL_INNER 0x3848A8FFU
#include "src/kit.h"

#define GRAPHICS 0xA450U
#define CLOCK 0xA582U         /* the frames since the level began */
#define LEVEL 0xA61CU
#define PLACE 0xA61EU
#define DEMO 0xB5F6U
#define DOLPHIN 0xB632U
#define HEALTH 0xB634U
#define AIR 0xB636U
#define CAMERA_X 0xB6D0U
#define PAUSED 0xB818U
#define LEVEL_BLOCKS 0xB876U
#define LEVEL_CAVE 0xFFU
#define PLACE_CHOSEN 0x4000U   /* and a level: what the guest routine at the password screen takes as the password's level */
#define LEAVES 0x3000U         /* the dolphin leaves the level now */
#define HEALTH_FULL 0x38U
#define AIR_FULL 0x380U
#define GRAPHICS_TITLE 0xCB55CU
#define GRAPHICS_LOGO 0xCB338U
#define GRAPHICS_TEXT 0xCBB8CU

static const char *const k_level_names[GO_CHOICES] = {
  "HOME BAY", "UNDERCAVES", "THE VENTS", "THE LAGOON", "RIDGE WATER", "OPEN OCEAN", "ICE ZONE", "HARD WATER", "COLD WATER", "ISLAND ZONE", "DEEP WATER", "THE MARBLE SEA", "THE LIBRARY", "DEEP CITY", "CITY OF FOREVER",
  "JURASSIC BEACH", "PTERANODON POND", "ORIGIN BEACH", "TRILOBITE CIRCLE", "DARK WATER", "THE TUBE", "THE MACHINE", "THE LAST FIGHT"};
static const uint8_t k_level_ids[GO_CHOICES] = {0U, 1U, 2U, 3U, 5U, 8U, 26U, 25U, 24U, 4U, 6U, 21U, 22U, 20U, 23U, 12U, 13U, 14U, 15U, 16U, 18U, 17U, 27U};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_level_names, GO_CHOICES, 0U}, {"STATUS BARS", ROW_CHOICE, k_hud_names, 3U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"ENDLESS HEALTH", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS AIR", ROW_CHOICE, k_off_on, 2U, 0U}, {"REFILL HEALTH AND AIR", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t world_graphics(uint32_t at) { return at == 0x71C8CU || at == 0x9241CU || at == 0xA698CU || at == 0xACC38U || at == 0xBF64CU || at == 0xC95F8U ? 1U : 0U; }
static uint32_t game_in_play(const SegaModHost *h) { return get(h, LEVEL, 1U) < 0x20U && get(h, DEMO, 1U) == 0U && world_graphics(get(h, GRAPHICS, 4U)) != 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSED, 2U) >> 7U & 1U; }
static uint32_t game_cave(const SegaModHost *h) { return get(h, LEVEL, 1U) == LEVEL_CAVE && world_graphics(get(h, GRAPHICS, 4U)) != 0U && get(h, CLOCK, 2U) > 16U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, GRAPHICS, 4U) == GRAPHICS_TITLE || game_cave(h) != 0U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t id = get(h, LEVEL, 1U);
  uint32_t n;
  for (n = GO_CHOICES - 1U; n != 0U && k_level_ids[n] != id; --n) { }
  return n;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_level_names[game_here(h)]); }

/* The game leaves a level when the dolphin has gone through its end: the next level's number, no place in it, and the two flags of a dolphin that is out of the picture. */
static uint32_t leave_for(const SegaModHost *h, uint32_t level, uint32_t place) {
  if (wr(h, LEVEL, 1U, level) != 0) return 1U;
  (void)wr(h, PLACE, 4U, place << 16U | 0xFFFFU);
  (void)wr(h, DOLPHIN, 2U, get(h, DOLPHIN, 2U) | LEAVES);
  return 1U;
}
static uint32_t game_go(const SegaModHost *h, uint32_t n) { return get(h, HEALTH, 2U) == 0U ? 0U : leave_for(h, k_level_ids[n], 0xFFFFU); }
/* The title leads into a cave where the dolphin swims right for a new game and left for the password; the choice leaves it the way to the password. */
static void game_start(const SegaModHost *h, uint32_t n) { if (st.pick == 0U && game_cave(h) != 0U) { (void)leave_for(h, LEVEL_CAVE, PLACE_CHOSEN | k_level_ids[n]); st.start = 0U; } }

static void refill(const SegaModHost *h, uint32_t health, uint32_t air) {   /* never revives */
  const uint32_t now = get(h, HEALTH, 2U), breath = get(h, AIR, 2U);
  if (now == 0U) return;
  if (health != 0U && now < HEALTH_FULL) (void)wr(h, HEALTH, 2U, HEALTH_FULL);
  if (air != 0U && breath < AIR_FULL) (void)wr(h, AIR, 2U, AIR_FULL);
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) { if (row != ITEM_REFILL) return 0U; refill(h, 1U, 1U); return 1U; }
static uint32_t game_word_max(uint32_t i) { (void)i; return 0U; }
static void game_keep(const SegaModHost *h) { if (st.option[ITEM_HEALTH] != 0U || st.option[ITEM_AIR] != 0U) refill(h, st.option[ITEM_HEALTH], st.option[ITEM_AIR]); }

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_health = UNKNOWN, g_air = UNKNOWN, g_level = UNKNOWN;
static void game_forget(void) { g_health = g_air = g_level = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t health = get(h, HEALTH, 2U), air = get(h, AIR, 2U), level = get(h, LEVEL, 1U);
  if (get(h, DEMO, 1U) != 0U || world_graphics(get(h, GRAPHICS, 4U)) == 0U || level >= 0x20U || (health == 0U && g_health == UNKNOWN)) { game_forget(); return; }
  if (quiet == 0U && g_health != UNKNOWN && level == g_level) {
    if (health == 0U && g_health != 0U) feel(h, 65535U, 32000U, 700U);                           /* the end of a try */
    else if (health + 1U < g_health) feel(h, 40000U, 52000U, 220U);                              /* bitten, stung or crushed */
    else if (health < g_health) feel_lightly(h, 26000U, 12000U, 120U);                           /* no air left: the health goes bit by bit */
    else if (health > g_health && st.option[ITEM_HEALTH] == 0U) feel_lightly(h, 0U, 24000U, 70U);   /* a fish, a healing song */
    else if (air > g_air + 16U && st.option[ITEM_AIR] == 0U) feel_lightly(h, 12000U, 20000U, 110U);   /* a breath */
  }
  g_health = health; g_air = air; g_level = level;
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
/* The edges of the title and of the echo map are water and sky without a drawing in them: each line goes on in the colour it ends with. */
static uint32_t shown(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t x, int32_t y, uint8_t rgb[3]) {
  const uint32_t a = plane_pixel(v, vdp, 0U, x, y), b = plane_pixel(v, vdp, 1U, x, y);
  const uint32_t c = a != 0U && ((a & 0x100U) != 0U || (b & 0x100U) == 0U) ? a & 63U : b != 0U ? b & 63U : v->lines[y].registers[7] & 63U;
  return vdp->cram_rgb(v->lines[y].cram, c, rgb) == 0 ? 1U : 0U;
}
static void draw_edges(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  uint32_t right;
  int32_t x, y, k;
  for (right = 0U; right < 2U; ++right) {
    for (y = 0; y < PICTURE_H; ++y) {
      uint32_t sum[2][3] = {{0U, 0U, 0U}, {0U, 0U, 0U}};
      for (x = 0; x < 4; ++x) {   /* the picture mixes colours in a checkerboard: the odd and the even columns stay apart */
        uint8_t rgb[3] = {0U, 0U, 0U};
        const int32_t at = right != 0U ? PICTURE_W - 4 + x : x;
        (void)shown(v, vdp, at, y, rgb);
        for (k = 0; k < 3; ++k) sum[at & 1][k] += rgb[k];
      }
      for (x = 0; x < m; ++x) {
        uint8_t *d = g_side[right] + ((size_t)y * (size_t)m + (size_t)x) * 4U;
        const uint32_t odd = (uint32_t)((right != 0U ? x : m - x) & 1);
        for (k = 0; k < 3; ++k) d[k] = (uint8_t)(sum[odd][k] / 2U);
        d[3] = 0xFFU;
      }
    }
    if (layer_open(r, right != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)m, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, PICTURE_H, g_side[right], (uint32_t)m * 4U);
  }
}

/* The water behind a page of text is as wide as the screen and has no end in it: it goes on beside the picture as in a mirror, without the words, which are on the other plane. */
static void draw_mirror(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  uint32_t right;
  int32_t x, y;
  for (right = 0U; right < 2U; ++right) {
    for (y = 0; y < PICTURE_H; ++y)
      for (x = 0; x < m; ++x) {
        uint8_t *d = g_side[right] + ((size_t)y * (size_t)m + (size_t)x) * 4U;
        const uint32_t b = plane_pixel(v, vdp, 1U, right != 0U ? PICTURE_W - 1 - x : m - 1 - x, y);
        (void)vdp->cram_rgb(v->lines[y].cram, b != 0U ? b & 63U : v->lines[y].registers[7] & 63U, d);
        d[3] = 0xFFU;
      }
    if (layer_open(r, right != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)m, PICTURE_H, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, PICTURE_H, g_side[right], (uint32_t)m * 4U);
  }
}

/* The two bars: at most four sprites in a row of eight-pixel height at the head of the table; while the game is paused they are its sign for that. */
static uint32_t bar_pieces(const SegaGenesisFrameView *v, HudPiece *out) {
  Piece p[80];
  const uint32_t n = sprites(v, p);
  uint32_t i, k = 0U;
  for (i = 0U; i < n && i < 8U; ++i) {
    if (p[i].h != 8 || p[i].x < 10 || p[i].x + p[i].w > 74 || p[i].y < 10 || p[i].y > 44 || (p[i].word & 0x8000U) == 0U || (p[i].word & 0x7FFU) > 0x40FU || (p[i].word & 0x7FFU) < 0x400U) break;
    out[k].p = p[i]; out[k].right = 0U; ++k;
  }
  return k;
}

static void draw_level(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const int32_t wide = (int32_t)ram16(v, LEVEL_BLOCKS) * 128, near = (int32_t)ram16(v, CAMERA_X + 2U);
  int32_t hs = 0, cam, left;
  if (vdp->read_hscroll(v->vram, v->lines[100].registers, 0U, 100U, &hs) != 0) return;
  cam = near + ((((-hs - near) & 511) ^ 256) - 256);   /* the frame shows the camera of its own scroll, not the next one */
  left = placement(m, cam, 0, wide);
  (void)r->view_left((uint32_t)(left < 0 ? 0 : left > 2 * m ? 2 * m : left), (uint32_t)m);
  serve_plane(r, 0U);
  serve_plane(r, 1U);
  if (st.option[ITEM_HUD] != HUD_CLASSIC && hud_can_move(r) != 0U) {
    HudPiece list[8];
    const uint32_t n = bar_pieces(v, list);
    if (st.option[ITEM_HUD] == HUD_OFF) hud_leave_out(r, list, n); else hud_move(r, v, vdp, list, n);
  }
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t graphics, wide, title;
  (void)&draw_sides; (void)&rgba_of;   /* the kit's drawn walls: every picture of this game goes on by itself */
  if (f == NULL) return;
  v = f->frame;
  graphics = ram16(v, GRAPHICS) << 16U | ram16(v, GRAPHICS + 2U); wide = ram16(v, LEVEL_BLOCKS);
  title = graphics == GRAPHICS_TITLE ? 1U : 0U;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if ((title != 0U || (v->work_ram[LEVEL] == LEVEL_CAVE && world_graphics(graphics) != 0U)) && brightness(v, f->vdp) > 128U) draw_pick(f->render, PICTURE_H - PICK_H - 6);
  if (m == 0) return;
  if (world_graphics(graphics) != 0U && (v->lines[0].registers[16] & 0x33U) == 1U && wide >= 3U && wide <= 256U) {
    (void)f->render->scene("level", 5U);
    draw_level(f->render, v, f->vdp, m);
  } else {
    (void)f->render->scene("screen", 6U);
    if (graphics == GRAPHICS_TEXT) draw_mirror(f->render, v, f->vdp, m);
    else if (graphics != GRAPHICS_LOGO) draw_edges(f->render, v, f->vdp, m);
  }
}
