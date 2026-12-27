/* Thunder Force IV (Mega Drive, Japan): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest code in the image's free space (src/stage.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the stage itself: the game keeps both planes filled around the camera, 64 pixels to the left and more to the right, and gives every line its own scroll;
 * (2) the enemies, which the guest code lets live until they have left the wide view and calls early enough to come in from its end;
 * (3) the status bar in its three parts over the whole view;
 * (4) a drawn hull (this package's own procedural art) where a screen has nothing beside the picture: title, choice of the stages, options, ending;
 * (5) a pause menu over the game's own pause, and a stage choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xF0B8 the stage (0..9), 0xF05C the order of the first four, 0xF0BC the place in it, 0x8000 the ship (+2 claw, +4 shield), 0xF2DC a bit for each weapon,
 * 0xF2F0 the ships that are left, 0xF2FA the game is over, 0xF2FE a demonstration, 0xF300 the pause, 0xF08E the score.
 * The words from 0xF380 belong to the guest code (src/stage.asm). */
#define MENU_TITLE "THUNDER FORCE IV"
#define MOD_ID "thunder-force-iv-widescreen"
#define PICK_HINT "C  CHOOSE A STAGE"
#define GO_CHOICES 10U
#define GO_PAUSED 0
#define LIT_CELLS 8U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_SHIPS, ITEM_WEAPONS, ITEM_SHIELD, ITEM_CLAW, MENU_ITEMS };

/* The panel: the grey blue of the game's stage choice. */
#define BRIGHT 0xFFE060FFU
#define WHITE 0xF0F4FFFFU
#define DIM 0xA8B8D0FFU
#define SHADE 0x081020FFU
#define RULE 0x5078A8FFU
#define CURSOR 0x4878B070U
#define PANEL_TOP 0x283C58U
#define PANEL_END 0x080C18U
#define PANEL_LINE 0x80A8D8FFU
#define PANEL_INNER 0x385078FFU
#include "src/kit.h"

#define STAGE 0xF0B8U
#define ORDER 0xF05CU
#define SCORE 0xF08EU
#define SHIPS 0xF2F0U
#define WEAPONS 0xF2DCU
#define OVER 0xF2FAU
#define DEMO 0xF2FEU
#define PAUSED 0xF300U
#define SHIP 0x8000U
#define CLAW 0x8002U
#define SHIELD 0x8004U
#define MY_GO 0xF380U
#define MY_STAGE 0xF382U
#define MY_PLACE 0xF384U
#define MY_ORDER 0xF386U
#define MY_PLAY 0xF38AU
#define MY_TITLE 0xF38CU
#define LAST_STAGE 9U
#define EMPTY_COLS 60U
#define EMPTY_ROWS 32U
#define FIRST_PART 4U          /* the stages the player puts in order */
#define SHIPS_MAX 99U

/* In the order in which the game plays them; k_number is the game's own number. */
static const char *const k_stages[GO_CHOICES] = {"STRITE", "RUIN", "AIR-RAID", "DASER", "VIOS", "VOLBADOS", "DESVIO", "BIO-BASE", "WALL", "VERSUS"};
static const uint8_t k_number[GO_CHOICES] = {0U, 1U, 2U, 3U, 4U, 5U, 6U, 8U, 7U, 9U};

static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_stages, GO_CHOICES, 0U}, {"STATUS BAR", ROW_CHOICE, k_hud_names, 2U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"ENDLESS SHIPS", ROW_CHOICE, k_off_on, 2U, 0U}, {"ALL WEAPONS", ROW_CHOICE, k_off_on, 2U, 0U}, {"SHIELD", ROW_ACTION, NULL, 0U, 0U}, {"CLAW", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
static uint32_t game_in_play(const SegaModHost *h) { return get(h, MY_PLAY, 2U) == 1U && get(h, DEMO, 2U) == 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSED, 2U) == 1U ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, MY_TITLE, 2U) == 1U ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t n = get(h, STAGE, 2U);
  uint32_t i;
  for (i = 0U; i < GO_CHOICES; ++i) if (k_number[i] == n) return i;
  return 0U;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_stages[game_here(h)]); }
/* The order of the first part is a byte for each stage. A stage of the first part takes its own place in the order that stands (from the title: the first place); a later stage follows after all four. */
static void order(const SegaModHost *h, uint32_t n, uint32_t fresh) {
  uint32_t standing = fresh != 0U ? 0x00010203U : get(h, ORDER, 4U), place = FIRST_PART - 1U, i, all = 0U;
  for (i = 0U; i < FIRST_PART; ++i) { const uint32_t s = (standing >> (24U - 8U * i)) & 0xFFU; if (s < FIRST_PART) all |= 1U << s; }
  if (all != 0xFU) standing = 0x00010203U;
  if (n < FIRST_PART) {
    if (fresh != 0U) {
      uint32_t rest = 0U;
      for (i = 0U; i < FIRST_PART; ++i) if (i != n) rest = rest << 8U | i;
      standing = n << 24U | rest;
    }
    for (i = 0U; i < FIRST_PART; ++i) if (((standing >> (24U - 8U * i)) & 0xFFU) == n) place = i;
  }
  (void)wr(h, MY_STAGE, 2U, k_number[n]); (void)wr(h, MY_PLACE, 2U, place); (void)wr(h, MY_ORDER, 4U, standing); (void)wr(h, MY_GO, 2U, 1U);
}
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (game_in_play(h) == 0U || n >= GO_CHOICES || get(h, OVER, 2U) == 0xFFFFU) return 0U;
  order(h, n, 0U);
  return 1U;
}
static void game_start(const SegaModHost *h, uint32_t n) {
  if (n >= GO_CHOICES) { st.start = 0U; return; }
  if (get(h, MY_TITLE, 2U) == 1U) order(h, n, 1U);
  else if (get(h, MY_GO, 2U) == 0U) st.start = 0U;   /* the guest code has taken it, or a demonstration came first */
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row == ITEM_SHIELD && get(h, SHIELD, 2U) < 3U) return wr(h, SHIELD, 2U, 3U) == 0 ? 1U : 0U;
  if (row == ITEM_CLAW && get(h, CLAW, 2U) == 0U) return wr(h, CLAW, 2U, 1U) == 0 ? 1U : 0U;
  return 0U;
}
/* st.game[0]: the ships that are kept, plus one. */
static uint32_t game_word_max(uint32_t i) { return i == 0U ? SHIPS_MAX + 1U : 0U; }
static void game_keep(const SegaModHost *h) {
  const uint32_t ships = get(h, SHIPS, 2U);
  if (st.option[ITEM_SHIPS] == 0U || get(h, OVER, 2U) == 0xFFFFU) st.game[0] = 0U;
  else if (ships < SHIPS_MAX && ships + 1U > st.game[0]) st.game[0] = ships + 1U;
  else if (st.game[0] != 0U && ships != st.game[0] - 1U) (void)wr(h, SHIPS, 2U, st.game[0] - 1U);
  if (st.option[ITEM_WEAPONS] != 0U && get(h, WEAPONS, 2U) != 0xFFU) (void)wr(h, WEAPONS, 2U, 0xFFU);
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_ships = UNKNOWN, g_shield, g_score;
static void game_forget(void) { g_ships = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t ships = get(h, OVER, 2U) == 1U ? 0U : 1U, shield = get(h, SHIELD, 2U), score = get(h, SCORE, 4U);
  if (game_in_play(h) == 0U) { game_forget(); return; }
  if (quiet == 0U && g_ships != UNKNOWN) {
    const uint32_t more = score > g_score ? score - g_score : 0U;
    if (ships < g_ships) feel(h, 65535U, 50000U, 700U);
    else if (shield < g_shield && shield < 3U) feel(h, 40000U, 40000U, 200U);
    else if (more >= 3000U && more < 100000U) feel(h, 60000U, 40000U, 600U);        /* a boss, a great machine */
    else if (more >= 100U && more < 3000U) feel_lightly(h, 16000U + more * 10U, 14000U, more >= 500U ? 160U : 70U);
  }
  g_ships = ships; g_shield = shield; g_score = score;
}

/* ------------------------------------------------------------------------------------------------------------ the status bar */
/* The window plane over the first 32 lines holds three parts (score, weapons, ships). The wide bar is drawn whole: the parts at the left end, in the middle and at the right end of the view, the bar's black between them. */
#define BAR_LINES 32
#define BAR_HALF 160
#define BAR_VIEW_HALF (BAR_HALF + SIDE_MAX)
#define PANEL_2 112
#define PANEL_3 224
static uint8_t g_bar[2][BAR_VIEW_HALF * BAR_LINES * 4];
static uint32_t bar_shown(const SegaGenesisFrameView *v) { return ((uint32_t)v->lines[0].registers[18] & 0x9FU) == (uint32_t)BAR_LINES / 8U && (v->lines[0].registers[17] & 0x9FU) == 0U ? 1U : 0U; }
static void draw_bar(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t wide) {
  const uint32_t base = ((uint32_t)v->lines[0].registers[3] & 0x3CU) << 10U;
  const int32_t total = PICTURE_W + 2 * m, w = total / 2;
  Piece piece[80];
  uint32_t side, k, n;
  if (w > BAR_VIEW_HALF || w < BAR_HALF) return;
  n = sprites(v, piece);
  for (k = 0U; k < n; ++k) if (piece[k].y < 0 || piece[k].y + piece[k].h > BAR_LINES || (piece[k].word & 0x8000U) == 0U) piece[k].h = 0;
  for (side = 0U; side < 2U; ++side) {
    int32_t x, y;
    for (y = 0; y < BAR_LINES; ++y)
      for (x = 0; x < w; ++x) {
        const int32_t at = side == 0U ? x : total - w + x;   /* the view's column, then the picture's column that is shown there */
        int32_t from = at - m;
        uint32_t c = 0U;
        uint8_t rgb[3] = {0U, 0U, 0U}, *d = g_bar[side] + (y * w + x) * 4;
        if (wide != 0U) from = at < PANEL_2 ? at : at >= total - (PICTURE_W - PANEL_3) ? at - total + PICTURE_W : from >= PANEL_2 && from < PANEL_3 ? from : -1;
        if (from >= 0 && from < PICTURE_W) {
          for (k = 0U; k < n && c == 0U; ++k) if (piece[k].h != 0) c = piece_pixel(v, &piece[k], from - piece[k].x, y - piece[k].y);
          if (c == 0U) c = tile_pixel(v->vram, rd16(v->vram + base + (uint32_t)(y / 8) * 128U + (uint32_t)(from / 8) * 2U), (uint32_t)from & 7U, (uint32_t)y & 7U);
          (void)vdp->cram_rgb(v->lines[y].cram, c != 0U ? c : (uint32_t)v->lines[y].registers[7] & 63U, rgb);
        }
        d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
      }
    if (layer_open(r, side != 0U ? 2U : 0U, 1U, 0, 0, (uint32_t)w, BAR_LINES, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)w, BAR_LINES, g_bar[side], (uint32_t)w * 4U);
  }
}

/* ------------------------------------------------------------------------------------------------------------ the hull */
/* The hull of a great ship: plates in blue steel, a lit duct along the picture, rows of windows. */
static uint32_t hull(int32_t u, int32_t y, uint32_t right) {
  const int32_t plate = (y + u / 2 + (right != 0U ? 20 : 0)) % 44, seam = (u - 16) % 26, grain = (u * 7 + y * 13) % 5, window = (y + 11) % 44, far = u / 3;
  int32_t red, green, blue;
  if (u < 2) return u == 0 ? 0x02040AFFU : 0x88B8E8FFU;
  if (u < 5) return 0x182438FFU;
  if (u < 9) { const int32_t glow = 60 - 12 * (u < 7 ? 6 - u : u - 7) + ((y / 4) % 6 == 0 ? -50 : 0); return rgba_of(24 + glow / 2, 110 + glow, 190 + glow); }
  if (u < 12) return 0x182438FFU;
  if (u < 14) return u == 12 ? 0x7088A8FFU : 0x060A14FFU;
  red = 50 - far; green = 62 - far; blue = 88 - far;
  if (plate == 0) { red += 44; green += 48; blue += 54; }
  else if (plate == 1 || seam == 0) { red -= 30; green -= 34; blue -= 40; }
  else if (seam == 1) { red += 16; green += 18; blue += 22; }
  if (window > 18 && window < 23 && u > 22 && seam > 5 && seam < 20 && seam % 5 != 0) return ((y + 11) / 44 + (u - 16) / 26 * 3 + seam / 5) % 4 != 0 ? rgba_of(255, 214 - window, 120) : rgba_of(40, 44, 60);
  return rgba_of(red + grain, green + grain, blue + grain);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
/* Between two stages a wipe of plain lines goes over the picture alone. A plain line goes on to the ends of the view. 1 when the frame is made of such lines. */
static uint32_t g_line[PICTURE_H];
static uint32_t wipe_line(int32_t u, int32_t y, uint32_t right) { (void)u; (void)right; return g_line[y]; }
static uint32_t wipe(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  uint32_t plain = 0U;
  int32_t x, y;
  for (y = 0; y < PICTURE_H; ++y) {
    uint8_t rgb[3] = {0U, 0U, 0U};
    uint32_t first = 0U, same = 1U;
    for (x = 4; x < PICTURE_W; x += 39) {
      uint32_t c = plane_pixel(v, vdp, 0U, x, y) & 63U;
      if (c == 0U) c = plane_pixel(v, vdp, 1U, x, y) & 63U;
      if (c == 0U) c = (uint32_t)v->lines[y].registers[7] & 63U;
      if (x == 4) first = c; else if (c != first) same = 0U;
    }
    (void)vdp->cram_rgb(v->lines[y].cram, first, rgb);
    g_line[y] = rgba_of(rgb[0], rgb[1], rgb[2]);
    plain += y >= BAR_LINES ? same : 0U;
  }
  return plain >= 180U ? 1U : 0U;
}

/* In the last stage a great fire waits exactly beside the picture of 320 pixels, on both ends of the turning plane, until the machine lights it. 1 while plane A shows something in the picture. */
static uint32_t front_shows(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  int32_t x, y;
  for (y = BAR_LINES + 8; y < PICTURE_H; y += 16)
    for (x = 0; x < PICTURE_W; x += 8) if (plane_pixel(v, vdp, 0U, x, y) != 0U) return 1U;
  return 0U;
}

/* The gate of the last stage. The game has the left half of it alone, 32 pixels of sprites that end where the picture of 320 pixels ends, and makes it when it is about to come into that picture; the great machine then hides behind it.
 * In the wide view the gate stands there as soon as its place in the stage does, gets its right half (the left one, turned over), and the stage's own wall covers what is behind it. */
#define GATE_PIECES 6U
#define GATE_W 32
#define GATE_AT 504            /* the gate's middle in plane B */
#define CAMERA 0xF27CU         /* how far the stage has come, quarter pixels (the low word: the last stage is short) */
#define GATE_NEAR 0x1050U      /* the gate's place comes into a 2:1 view */
#define GATE_MADE 0x1150U      /* the game has made it by now */
static const uint32_t k_gate[GATE_PIECES] = {0xA182U, 0xA192U, 0xA1A2U, 0xB1A2U, 0xB192U, 0xB182U};
static uint8_t g_gate[SIDE_MAX * (PICTURE_H - BAR_LINES) * 4];
/* The colour of the pixel (x, y) of the left half. */
static uint32_t gate_pixel(const SegaGenesisFrameView *v, int32_t x, int32_t y) {
  const uint32_t i = (uint32_t)y / 32U;
  Piece p = {0};
  if (x < 0 || x >= GATE_W || y < 0 || i >= GATE_PIECES) return 0U;
  p.word = k_gate[i]; p.h = 32; p.w = i == 2U || i == 3U ? 24 : 32;   /* the two in the middle are narrower */
  return piece_pixel(v, &p, x - (GATE_W - p.w), y & 31);
}
static void draw_gate(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m, uint32_t front) {
  Piece piece[80];
  const uint32_t n = sprites(v, piece), camera = ram16(v, CAMERA);
  uint32_t i, k, first = 0U, made = 0U;
  int32_t middle = 0, hs = 0, vs = 0, u, y;
  if (camera < GATE_NEAR || m > SIDE_MAX || vdp->read_vscroll(v->lines[BAR_LINES].vsram, v->lines[BAR_LINES].registers, 1U, 0U, &vs) != 0) return;
  for (i = 0U; i + GATE_PIECES <= n && made == 0U; ++i) {
    for (k = 0U; k < GATE_PIECES; ++k) if (piece[i + k].word != k_gate[k] || piece[i + k].y != BAR_LINES + (int32_t)k * 32 || piece[i + k].x + piece[i + k].w != piece[i].x + GATE_W) break;
    if (k == GATE_PIECES) { made = 1U; first = i; middle = piece[i].x + GATE_W; }
  }
  if (made == 0U) {
    if (camera >= GATE_MADE || vdp->read_hscroll(v->vram, v->lines[BAR_LINES].registers, 1U, BAR_LINES, &hs) != 0) return;
    middle = (GATE_AT + hs) & 511; first = n;
  }
  if (middle < PICTURE_W || middle - GATE_W >= PICTURE_W + m) return;
  for (y = 0; y < PICTURE_H - BAR_LINES; ++y)
    for (u = 0; u < m; ++u) {
      const int32_t x = PICTURE_W + u, line = BAR_LINES + y;
      uint8_t *d = g_gate + (y * m + u) * 4;
      uint32_t c = 0U, behind = 0U, a;
      d[0] = d[1] = d[2] = d[3] = 0U;
      if (x < middle - GATE_W) continue;
      for (k = 0U; k < first && c == 0U; ++k) if (x >= piece[k].x && x < piece[k].x + piece[k].w) c = piece_pixel(v, &piece[k], x - piece[k].x, line - piece[k].y);
      if (c != 0U) continue;                                    /* something in front of the gate */
      a = front != 0U ? plane_pixel(v, vdp, 0U, x, line) : 0U;
      if ((a & 0x100U) != 0U) continue;
      if (x >= middle) c = gate_pixel(v, middle + GATE_W - 1 - x, y); else if (made == 0U) c = gate_pixel(v, x - middle + GATE_W, y);
      if (c == 0U) {
        if (x < middle) continue;
        for (k = first; k < n && behind == 0U; ++k) if (x >= piece[k].x && x < piece[k].x + piece[k].w) behind = piece_pixel(v, &piece[k], x - piece[k].x, line - piece[k].y);
        if (behind == 0U) continue;                             /* the wall is seen already */
        c = a != 0U ? a : plane_pixel(v, vdp, 1U, x, line);
        if (c == 0U) c = (uint32_t)v->lines[line].registers[7];
      }
      (void)vdp->cram_rgb(v->lines[line].cram, c & 63U, d);
      d[3] = 0xFFU;
    }
  if (layer_open(r, 2U, 1U, 0, BAR_LINES, (uint32_t)m, PICTURE_H - BAR_LINES, 1U) != 0U) (void)r->overlay_bitmap(0, 0, (uint32_t)m, PICTURE_H - BAR_LINES, g_gate, (uint32_t)m * 4U);
}

/* Plane A with nothing on it, around the wide view. */
static uint16_t g_empty[EMPTY_COLS * EMPTY_ROWS];
static void serve_empty_front(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  int32_t hs = 0, vs = 0;
  if (vdp->read_hscroll(v->vram, v->lines[BAR_LINES].registers, 0U, BAR_LINES, &hs) != 0 || vdp->read_vscroll(v->lines[BAR_LINES].vsram, v->lines[BAR_LINES].registers, 0U, 0U, &vs) != 0) return;
  (void)r->scenery_window(0U, (-m - hs - 7) / 8 - 1, (vs - 7) / 8 - 1, EMPTY_COLS, EMPTY_ROWS, g_empty);
}

/* The room of the last machine. The game's map ends where the picture of 320 pixels ends on the right, and the strip that stands left of the picture is filled only in part: which rows, changes while the machine
 * moves up and down. The room is the same on both sides, so both get the strip, turned over on the right. The strip is made of blocks of four rows; the cells beside a block say which one it is. A block is kept
 * from the moment the game shows it; one that has not been seen yet (a state loaded in the room) is the wall beside it, turned over. */
#define ROOM_CAMERA 0x1A80U
#define ROOM_SCROLL 256        /* plane B's scroll from which the right end of the map can be seen */
#define ROOM_LEFT 32U          /* the cells 32 .. 39 of plane B stand left of the picture, 16 .. 23 right of it */
#define ROOM_RIGHT 16U
#define ROOM_CELLS 8U
#define ROOM_EMPTY 0x4000U
#define ROOM_BLOCKS 3U
#define TURNED 0x0800U
static uint16_t g_room[EMPTY_COLS * EMPTY_ROWS];
static struct { uint32_t key; uint16_t cell[4][ROOM_CELLS]; } g_block[ROOM_BLOCKS];
static uint32_t room_word(const SegaGenesisFrameView *v, uint32_t base, uint32_t c, uint32_t l) { return rd16(v->vram + ((base + (l * 64U + c) * 2U) & 0xFFFEU)); }
/* The block at the row l (0 when it is not known); it is kept when the game shows it. */
static uint32_t room_block(const SegaGenesisFrameView *v, uint32_t base, uint32_t l) {
  const uint32_t key = room_word(v, base, ROOM_LEFT + ROOM_CELLS + 2U, l) << 16 | room_word(v, base, ROOM_LEFT + ROOM_CELLS + 3U, l);
  uint32_t i, x, y;
  for (i = 0U; i < ROOM_BLOCKS && g_block[i].key != 0U; ++i) if (g_block[i].key == key) return i + 1U;
  if (i == ROOM_BLOCKS || key == 0U) return 0U;
  for (y = 0U; y < 4U; ++y) for (x = 0U; x < ROOM_CELLS; ++x) {
    const uint32_t word = room_word(v, base, ROOM_LEFT + x, l + y);
    if (word == ROOM_EMPTY || word == 0U) return 0U;
    g_block[i].cell[y][x] = (uint16_t)word;
  }
  g_block[i].key = key;
  return i + 1U;
}
static uint32_t serve_room(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const uint16_t *reg = v->lines[BAR_LINES].registers;
  const uint32_t base = plane_base(reg, 1U);
  int32_t hs = 0, vs = 0, col, row;
  uint32_t block[8], x, y;
  if (ram16(v, CAMERA) < ROOM_CAMERA || plane_cols(reg) != 64U || plane_rows(reg) != 32U) return 0U;
  if (vdp->read_hscroll(v->vram, reg, 1U, BAR_LINES, &hs) != 0 || vdp->read_vscroll(v->lines[BAR_LINES].vsram, reg, 1U, 0U, &vs) != 0 || (hs & 511) > ROOM_SCROLL) return 0U;
  col = (-m - hs - 7) / 8 - 1; row = (vs - 7) / 8 - 1;
  for (x = 0U; x < 2U; ++x) for (y = 0U; y < 8U; ++y) block[y] = room_block(v, base, y * 4U);   /* twice: a block may be learned below the place that needs it */
  for (y = 0U; y < EMPTY_ROWS; ++y)
    for (x = 0U; x < EMPTY_COLS; ++x) {
      uint32_t c = (uint32_t)(col + (int32_t)x) & 63U, turned = 0U, word;
      const uint32_t l = (uint32_t)(row + (int32_t)y) & 31U;
      if (c >= ROOM_RIGHT && c < ROOM_RIGHT + ROOM_CELLS) { c = ROOM_LEFT + ROOM_CELLS - 1U - (c - ROOM_RIGHT); turned = TURNED; }
      if (c < ROOM_LEFT || c >= ROOM_LEFT + ROOM_CELLS) word = room_word(v, base, c, l);
      else if (block[l / 4U] != 0U) word = g_block[block[l / 4U] - 1U].cell[l & 3U][c - ROOM_LEFT] ^ turned;
      else word = room_word(v, base, 2U * (ROOM_LEFT + ROOM_CELLS) - 1U - c, l) ^ TURNED ^ turned;
      g_room[y * EMPTY_COLS + x] = (uint16_t)word;
    }
  return r->scenery_window(1U, col, row, EMPTY_COLS, EMPTY_ROWS, g_room) == 0 ? 1U : 0U;
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t front;
  if (f == NULL) return;
  v = f->frame;
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (game_title(h) != 0U && brightness(v, f->vdp) != 0U) draw_pick(f->render, 24);
  if (m == 0) return;
  if (ram16(v, MY_PLAY) != 0U && v->width == (uint32_t)PICTURE_W && bar_shown(v) != 0U) {
    (void)f->render->scene("stage", 5U);
    (void)f->render->view_left((uint32_t)placement(m, 0, -SIDE_MAX, PICTURE_W + SIDE_MAX), (uint32_t)m);   /* the stage goes on to both sides */
    front = ram16(v, STAGE) != LAST_STAGE || front_shows(v, f->vdp) != 0U ? 1U : 0U;
    if (front != 0U) serve_plane(f->render, 0U);
    else serve_empty_front(f->render, v, f->vdp, m);
    if (ram16(v, STAGE) != LAST_STAGE || serve_room(f->render, v, f->vdp, m) == 0U) serve_plane(f->render, 1U);
    if (ram16(v, MY_PLAY) == 2U && wipe(v, f->vdp) != 0U) { g_art_of[0] = g_art_of[1] = NULL; draw_sides(f->render, wipe_line, m, 255U); }
    draw_bar(f->render, v, f->vdp, m, st.option[ITEM_HUD] == HUD_WIDE ? 1U : 0U);
    if (ram16(v, STAGE) == LAST_STAGE && ram16(v, MY_PLAY) == 1U) draw_gate(f->render, v, f->vdp, m, front);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, hull, m, brightness(v, f->vdp)); }
}
