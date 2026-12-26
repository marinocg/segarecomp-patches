/* Kid Chameleon (Genesis, Japan/USA/Europe): widescreen for ONE exact image: a native ABI 2 exact-frame provider (strict C11), guest routines (src/streaming.asm) and typed ROM edits (edits/widescreen.edits).
 *
 * The picture stays the game's native 320 pixels. Beside it this provider shows (up to 2:1):
 * (1) the level itself: the guest routines keep the whole plane of the level current instead of the picture's 41 columns, so the VDP's own words are the level. The view stays inside the level;
 * (2) the backdrop: a backdrop that is one picture comes around in its plane; one that is laid in layers of pieces is read from the game's own map of it in work memory (backdrop_pieces);
 * (3) the status sprites at the ends of the view;
 * (4) a drawn HOLOGRAM GRID (this package's own procedural art) where there is nothing beside the picture: levels of one screen's width, the title, the cards, the options and the story;
 * (5) a pause menu over the game's own pause, and a level choice on the title.
 *
 * Work-RAM facts of this one image (0xFFxxxx, big-endian): 0xFBCA the mode, 0xF81C / 0xF820 the camera, 0xF89A the level's width in pixels, 0xF8A6 the backdrop's width in cells, 0xFB48 how it is laid, 0x7392 its layers
 * (19 of 8 bytes: +4 x), 0x4D5C the addresses of its rows, 0xFAD0 the pause flag, 0xFAD1 its cursor, 0xFC44 the level, 0xFC3E the lives, 0xFC40 the hit points, 0xFC42 the diamonds, 0xFC46 the helmet, 0xFC4A the extra hit
 * points, 0xFC1C the clock. With the default options the provider writes no guest memory. */
#define MENU_TITLE "KID CHAMELEON"
#define MOD_ID "kid-chameleon-widescreen"
#define PICK_HINT "C  CHOOSE A LEVEL"
#define GO_CHOICES 103U
#define GO_PAUSED 1            /* GO TO is the game's own way out of its pause: it happens on the Start press itself */
#define LIT_CELLS 60U

enum { ITEM_RESUME, ITEM_GO, ITEM_HUD, ITEM_RUMBLE, ITEM_HELMET, ITEM_LIVES, ITEM_INVINCIBLE, ITEM_TIME, ITEM_REFILL, MENU_ITEMS };

/* The panel: the game's yellow and cyan on a dark violet. */
#define BRIGHT 0xFFE840FFU
#define WHITE 0xF0F0F8FFU
#define DIM 0x90D8E8FFU
#define SHADE 0x080010FFU
#define RULE 0x5060C0FFU
#define CURSOR 0x3890F060U
#define PANEL_TOP 0x301C58U
#define PANEL_END 0x0C0818U
#define PANEL_LINE 0x40D0F0FFU
#define PANEL_INNER 0x5838A0FFU
#include "src/kit.h"

#define CAMERA_X 0xF81CU
#define LEVEL_WIDTH 0xF89AU
#define DROP_WIDTH 0xF8A6U
#define THEME 0xF8AAU
#define DROP_LAID 0xFB48U
#define DROP_LAYERS 0x7392U
#define DROP_ROWS 0x4D5CU
#define DROP_WORDS 0x309B8U    /* in the cartridge: the word of each piece of a backdrop */
#define SCORE_BOARD 0xFB49U    /* the end of a level: the picture is taken over by a board, block by block */
#define MODE 0xFBCAU
#define PAUSED 0xFAD0U
#define PAUSE_CURSOR 0xFAD1U
#define MAY_PAUSE 0xFB56U
#define HELMET_NEW 0xFBCFU
#define HELMET_NEXT 0xFBD0U
#define CLOCK 0xFC1CU
#define LEVEL 0xFC44U
#define LIVES 0xFC3EU
#define HITS 0xFC40U
#define DIAMONDS 0xFC42U
#define HELMET 0xFC46U
#define HITS_MORE 0xFC4AU
#define CHANGING 0xFA6DU
#define HURT 0xFA73U
#define P1_LEVEL 0xFC5AU
#define P2_LEVEL 0xFC70U
#define MODE_CARD 0x08U
#define MODE_PLAY 0x0CU
#define MODE_DEMO 0x10U
#define MODE_TITLE 0x2CU
#define LIVES_MAX 99U

static const char *const k_level_names[GO_CHOICES] = {
  "BLUE LAKE WOODS 1", "BLUE LAKE WOODS 2", "HIGHWATER PASS 1", "HIGHWATER PASS 2", "UNDER SKULL MT 1", "UNDER SKULL MT 2", "UNDER SKULL MT 3", "ISLE OF LION LORD", "HILLS OF WARRIOR 1", "HILLS OF WARRIOR 2",
  "WINDY CITY", "SINISTER SEWERS", "CRYSTAL CRAGS 1", "CRYSTAL CRAGS 2", "DRAGONSPIKE", "STORMWALK MOUNTAIN", "SHISHKABOSS", "WHISPERING WOODS 1", "WHISPERING WOODS 2", "DEVIL'S MARSH 1", "DEVIL'S MARSH 2",
  "KNIGHT'S ISLE", "WHALE GROTTO", "HOVERBOARD BEACH", "PYRAMIDS OF PERIL", "MADMAZE MOUNTAIN", "DEADLY SKYSCRAPERS", "SKYDRAGON CASTLE 1", "SKYDRAGON CASTLE 2", "CORAL BLADE GROTTO", "BOOMERANG BOSSES",
  "WOODS OF DESPAIR 1", "WOODS OF DESPAIR 2", "FORCED ENTRY", "CLIFFS OF ILLUSION", "LION'S DEN", "WIND CASTLES 1", "WIND CASTLES 2", "BLIZZARD MOUNTAIN", "CAVES OF ICE", "NIGHTMARE PEAKS 1",
  "NIGHTMARE PEAKS 2", "BAGEL BROTHERS", "DIAMOND EDGE", "HILLS HAVE EYES", "SECRETS IN ROCKS", "ICE GODS VENGEANCE", "BENEATH THE HILLS", "ALIEN ISLE", "THE LAND BELOW", "FINAL MARATHON", "PLETHORA",
  "THE PINNACLE", "HIDDEN CANYON", "THE CAGED BEASTS", "CRAB COVE", "FORBIDDEN TOMBS", "STAIRS TO OBLIVION", "THE VALLEY OF LIFE", "THE BLACK PIT", "FROSTY DOOM", "BLOODY SWAMP", "SCORPION ISLE",
  "TOWERS OF BLOOD", "THE CRYPT", "ALIEN TWILIGHT", "TUNNELS OF WOODS", "HILLS OF FOREVER", "MONSTER ISLAND", "SHIMMERING CAVES", "SKY FORTRESS", "ELSEWHERE 1", "ELSEWHERE 2", "ELSEWHERE 3", "ELSEWHERE 4",
  "ELSEWHERE 5", "ELSEWHERE 6", "ELSEWHERE 7", "ELSEWHERE 8", "ELSEWHERE 10", "ELSEWHERE 9", "ELSEWHERE 11", "ELSEWHERE 12", "ELSEWHERE 13", "ELSEWHERE 14", "ELSEWHERE 32", "ELSEWHERE 16", "ELSEWHERE 15",
  "ELSEWHERE 17", "ELSEWHERE 19", "ELSEWHERE 18", "ELSEWHERE 22", "ELSEWHERE 20", "ELSEWHERE 21", "ELSEWHERE 23", "ELSEWHERE 24", "ELSEWHERE 25", "ELSEWHERE 26", "ELSEWHERE 27", "ELSEWHERE 28", "ELSEWHERE 29",
  "ELSEWHERE 30", "ELSEWHERE 31"};
static const char *const k_helmets[9] = {"SKYCUTTER", "CYCLONE", "RED STEALTH", "EYECLOPS", "JUGGERNAUT", "IRON KNIGHT", "BERZERKER", "MANIAXE", "MICROMAX"};
static const Row k_rows[MENU_ITEMS] = {
  {"RESUME", ROW_RESUME, NULL, 0U, 0U}, {"GO TO", ROW_GO, k_level_names, GO_CHOICES, 0U}, {"STATUS SPRITES", ROW_CHOICE, k_hud_names, 3U, HUD_WIDE}, {"RUMBLE", ROW_CHOICE, k_off_on, 2U, 1U},
  {"HELMET", ROW_GIVE, k_helmets, 9U, 0U}, {"INFINITE LIVES", ROW_CHOICE, k_off_on, 2U, 0U}, {"INVINCIBLE", ROW_CHOICE, k_off_on, 2U, 0U}, {"ENDLESS TIME", ROW_CHOICE, k_off_on, 2U, 0U},
  {"REFILL HIT POINTS", ROW_ACTION, NULL, 0U, 0U}};

/* ------------------------------------------------------------------------------------------------------------ the game */
/* The levels in the order the game numbers them; two of the numbers are leftovers that cannot be played. */
static uint32_t level_id(uint32_t n) { return n + (n >= 0x38U ? 1U : 0U) + (n >= 0x46U ? 1U : 0U); }
static uint32_t game_in_play(const SegaModHost *h) { return get(h, MODE, 2U) == MODE_PLAY && get(h, LIVES, 2U) != 0U ? 1U : 0U; }
static uint32_t game_paused(const SegaModHost *h) { return get(h, PAUSED, 1U) == 0xFFU ? 1U : 0U; }
static uint32_t game_title(const SegaModHost *h) { return get(h, MODE, 2U) == MODE_TITLE ? 1U : 0U; }
static uint32_t game_here(const SegaModHost *h) {
  const uint32_t id = get(h, LEVEL, 2U);
  uint32_t n;
  for (n = GO_CHOICES - 1U; n != 0U && level_id(n) > id; --n) { }
  return n;
}
static void game_subtitle(const SegaModHost *h, char *line, uint32_t cap) { (void)append(line, 0U, cap, k_level_names[game_here(h)]); }

/* The game's own pause has a second row that starts the level again for one life: the same with another level's number, a life lent for it, and that level's card. */
static uint32_t game_go(const SegaModHost *h, uint32_t n) {
  if (wr(h, LEVEL, 2U, level_id(n)) != 0) return 1U;
  (void)wr(h, LIVES, 2U, get(h, LIVES, 2U) + 1U);
  (void)wr(h, MODE, 2U, MODE_CARD);
  (void)wr(h, PAUSE_CURSOR, 1U, 1U);
  return 1U;
}
/* A new game takes its level from the two players' own counts, which the title holds ready. */
static void game_start(const SegaModHost *h, uint32_t n) { if (get(h, MODE, 2U) == MODE_TITLE) { (void)wr(h, P1_LEVEL, 2U, level_id(n)); (void)wr(h, P2_LEVEL, 2U, level_id(n)); } }

static uint32_t hits_full(const SegaModHost *h) {
  const uint32_t helmet = get(h, HELMET, 2U), more = get(h, HITS_MORE, 2U);
  return (helmet == 0U ? 2U : helmet == 6U ? 5U : 3U) + (more <= 8U ? more : 0U);
}
static uint32_t refill(const SegaModHost *h) {   /* never revives */
  const uint32_t now = get(h, HITS, 2U), full = hits_full(h);
  if (now != 0U && now < full && now < 0x100U) (void)wr(h, HITS, 2U, full);
  return 1U;
}
static uint32_t game_act(const SegaModHost *h, uint32_t row) {
  if (row == ITEM_REFILL) return refill(h);
  if (row == ITEM_HELMET && get(h, CHANGING, 1U) == 0U) {   /* what the game does when the Kid picks one up */
    (void)wr(h, HELMET_NEXT, 2U, st.option[ITEM_HELMET] + 1U);
    (void)wr(h, HELMET_NEW, 1U, 0xFFU);
    return 1U;
  }
  return 0U;
}
/* st.game: 0 = the lives kept + 1; 1 = the clock kept (minutes, tens, ones) + 1. */
static uint32_t game_word_max(uint32_t i) { return i == 0U ? LIVES_MAX + 1U : i == 1U ? 0x1000U : 0U; }
static void game_keep(const SegaModHost *h) {
  const uint32_t lives = get(h, LIVES, 2U);
  if (st.option[ITEM_LIVES] == 0U) st.game[0] = 0U;
  else if (lives <= LIVES_MAX) {   /* the highest count seen is kept (two at least, so that a loss is never the last); a loss is written back */
    if (lives + 1U > st.game[0]) st.game[0] = lives + 1U;
    if (st.game[0] < 3U) st.game[0] = 3U;
    if (lives + 1U < st.game[0]) (void)wr(h, LIVES, 2U, st.game[0] - 1U);
  }
  if (st.option[ITEM_INVINCIBLE] != 0U) (void)refill(h);
  if (st.option[ITEM_TIME] != 0U && get(h, CLOCK, 2U) == 1U) (void)wr(h, CLOCK, 2U, 60U);   /* the second never ends */
}

/* ------------------------------------------------------------------------------------------------------------ rumble */
static uint32_t g_hits = UNKNOWN, g_lives = UNKNOWN, g_gems = UNKNOWN, g_helmet = UNKNOWN, g_level = UNKNOWN;
static void game_forget(void) { g_hits = g_lives = g_gems = g_helmet = g_level = UNKNOWN; }
static void game_events(const SegaModHost *h, uint32_t quiet) {
  const uint32_t play = game_in_play(h), hits = get(h, HITS, 2U), lives = get(h, LIVES, 2U), gems = get(h, DIAMONDS, 2U), helmet = get(h, HELMET, 2U), level = get(h, LEVEL, 2U);
  if (quiet == 0U && play != 0U && g_hits != UNKNOWN && level == g_level) {
    if (hits == 0U && g_hits != 0U) feel(h, 65535U, 32000U, 700U);                                       /* a life lost */
    else if (hits < g_hits && helmet == g_helmet) feel(h, 42000U, 52000U, 220U);                         /* a hit */
    else if (helmet != g_helmet && helmet != 0U) feel(h, 30000U, 46000U, 420U);                          /* a helmet: the Kid changes */
    else if (helmet != g_helmet) feel(h, 48000U, 40000U, 320U);                                          /* the helmet is lost */
    else if (lives == g_lives + 1U && st.option[ITEM_LIVES] == 0U) feel(h, 12000U, 40000U, 160U);        /* a new life */
    else if (gems < g_gems && g_gems != UNKNOWN) feel(h, 52000U, 44000U, 500U);                          /* a diamond power */
    else if (hits > g_hits && st.option[ITEM_INVINCIBLE] == 0U) feel_lightly(h, 8000U, 26000U, 100U);
    else if (gems > g_gems) feel_lightly(h, 0U, 18000U, 45U);                                            /* a diamond */
  }
  if (play == 0U) { game_forget(); return; }
  g_hits = hits; g_lives = lives; g_gems = gems; g_helmet = helmet; g_level = level;
}

/* ------------------------------------------------------------------------------------------------------------ the level beside the picture */
static int32_t cell_of(int32_t v) { return v >= 0 ? v / 8 : -((7 - v) / 8); }

/* A backdrop of pieces: 8 lines of the plane are one row of the game's map (a byte for each cell, as wide as the backdrop, which comes around), and each row moves with one of 19 layers. The game keeps 41 cells of a row in
 * the plane; the others are taken from its map. The layer of a line is the one that stands where the line does. 0 = the lines and the layers do not go together. */
#define DROP_COLS 66
#define DROP_LINES 30
static uint16_t g_drop[DROP_COLS * DROP_LINES];
static uint32_t backdrop_pieces(const SegaModHost *h, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t left) {
  static uint16_t words[256];
  static uint8_t known[256];
  int16_t origin[PICTURE_H];
  const int32_t wide = (int32_t)ram16(v, DROP_WIDTH);
  int32_t vs = 0, y, row0, i;
  if (wide < 16 || wide > 1024 || vdp->read_vscroll(v->lines[0].vsram, v->lines[0].registers, 1U, 0U, &vs) != 0) return 0U;
  for (i = 0; i < 256; ++i) known[i] = 0U;
  row0 = cell_of(vs);
  for (y = 0; y < PICTURE_H; ++y) {
    const int32_t row = cell_of(y + vs);
    int32_t hs = 0, k, best = 1 << 20, at = 0, base;
    static int32_t base_of;
    if (vdp->read_hscroll(v->vram, v->lines[y].registers, 1U, (uint32_t)y, &hs) != 0) return 0U;
    if (y == 0 || row != cell_of(y - 1 + vs)) {
      uint32_t from;
      for (k = 0; k < 19; ++k) {
        const int32_t x = (int32_t)ram16(v, DROP_LAYERS + (uint32_t)k * 8U + 4U), off = (((-hs - x) & 1023) ^ 512) - 512, dist = off < 0 ? -off : off;
        if (dist < best) { best = dist; at = x + off; }
      }
      if (best > 40) return 0U;
      base_of = cell_of(-left - hs) - 1;
      if (row < 0 || row > 255) return 0U;
      from = ram16(v, DROP_ROWS + (uint32_t)row * 2U);
      base = cell_of(at - left) - 1;
      for (i = 0; i < DROP_COLS; ++i) {
        const uint32_t piece = v->work_ram[(from + (uint32_t)(((base + i) % wide + wide) % wide)) & 0xFFFFU];
        if (known[piece] == 0U) { uint32_t w = 0U; if (h->read(SEGA_GEN_SPACE_M68K_ROM, DROP_WORDS + piece * 2U, 2U, &w) != 0) return 0U; words[piece] = (uint16_t)w; known[piece] = 1U; }
        g_drop[(row - row0) * DROP_COLS + i] = words[piece];
      }
    }
    origin[y] = (int16_t)-base_of;
  }
  (void)r->scenery_row_origin(1U, origin, PICTURE_H, PICTURE_H * 2U);
  (void)r->scenery_window(1U, 0, row0, DROP_COLS, (uint32_t)(cell_of(PICTURE_H - 1 + vs) - row0 + 1), g_drop);
  return 1U;
}

/* ------------------------------------------------------------------------------------------------------------ the hologram */
/* A room of light: a floor and a ceiling of lines that run to the horizon, the wall behind them in cells, brighter near the picture. */
static uint32_t hologram(int32_t u, int32_t y, uint32_t right) {
  const int32_t dy = y < 112 ? 112 - y : y - 111, far = u < 128 ? u : 127;
  int32_t red = 14, green = 8, blue = 40, line = 0;
  (void)right;
  if (u < 2) return u == 0 ? 0x000008FFU : 0x50E0F8FFU;
  if (dy > 40) {   /* the floor (and the ceiling): rows get closer to each other towards the horizon, columns run together */
    const int32_t depth = 40 * 256 / dy, col = (u + 24) * 256 / dy;
    if (depth / 14 != 40 * 256 / (dy + 1) / 14) line = 150;
    if (col / 60 != (u + 25) * 256 / dy / 60) line = line > 110 ? line : 110;
    red += 26 * (dy - 40) / 72; blue += 50 * (dy - 40) / 72;
  } else {
    if (dy % 13 == 0 || u % 16 == 8) line = 60;
    if (dy == 40) line = 190;
    blue += 16;
  }
  line = line * (150 - far) / 150;
  red += line * 40 / 255 + (y < 112 ? line / 3 : 0); green += line * 200 / 255; blue += line * 220 / 255;
  if ((y & 1) != 0) { red = red * 7 / 8; green = green * 7 / 8; blue = blue * 7 / 8; }
  return rgba_of(red, green, blue);
}

/* ------------------------------------------------------------------------------------------------------------ the frame */
/* The status sprites: the clock and the counts in the first ten entries of the table, then the hit points, all on fixed places. */
static uint32_t status_pieces(const SegaGenesisFrameView *v, HudPiece *out) {
  Piece p[80];
  const uint32_t n = sprites(v, p);
  uint32_t i, k = 0U;
  for (i = 0U; i < n && k < 40U; ++i) {
    const uint32_t tile = p[i].word & 0x7FFU;
    if (p[i].entry >= 24U || p[i].x < 0 || p[i].y < 0 || p[i].y >= 64 || p[i].x + p[i].w > PICTURE_W) continue;
    if (p[i].entry >= 10U && (tile < 0x22DU || tile > 0x232U || p[i].y != 0x24)) continue;
    out[k].p = p[i]; out[k].right = p[i].x >= PICTURE_W / 2 ? 1U : 0U; ++k;
  }
  return k;
}

static void draw_status(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t how) {
  HudPiece list[40];
  uint32_t n;
  if (how == HUD_CLASSIC || hud_can_move(r) == 0U || ram16(v, MODE) != MODE_PLAY) return;
  n = status_pieces(v, list);
  if (how == HUD_WIDE) hud_move(r, v, vdp, list, n);
  else if (n != 0U && layer_open(r, 0U, 0U, 0, 0, 1U, 1U, 2U) != 0U) {   /* sprites are only left out of a frame in which something is drawn: one clear pixel is */
    static const uint8_t k_clear[4] = {0U, 0U, 0U, 0U};
    (void)r->overlay_bitmap(0, 0, 1U, 1U, k_clear, 4U);
    hud_leave_out(r, list, n);
  }
}

static void draw_level(const SegaModHost *h, const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, int32_t m) {
  const int32_t wide = (int32_t)ram16(v, LEVEL_WIDTH), near = (int32_t)ram16(v, CAMERA_X);
  int32_t hs = 0, cam, left, cover[2];
  uint32_t lit;
  if (vdp->read_hscroll(v->vram, v->lines[100].registers, 0U, 100U, &hs) != 0) return;
  cam = near + ((((-hs - near) & 1023) ^ 512) - 512);   /* the frame shows the camera of its own scroll, not the next one */
  left = placement(m, cam, 0, wide);
  cover[0] = clamp0(left - cam, left); cover[1] = clamp0(cam + PICTURE_W + 2 * m - left - wide, 2 * m - left);
  (void)r->view_left((uint32_t)left, (uint32_t)m);
  serve_plane(r, 0U);
  if (v->work_ram[DROP_LAID] != 0U || (v->lines[0].registers[4] & 7U) != 7U || backdrop_pieces(h, r, v, vdp, left) == 0U) serve_plane(r, 1U);
  if (cover[0] != 0 || cover[1] != 0) { lit = brightness(v, vdp); draw_side(r, hologram, 0U, cover[0], lit); draw_side(r, hologram, 1U, cover[1], lit); }
  draw_status(r, v, vdp, st.option[ITEM_HUD]);
}

/* A level that ends fades out while the game is already on its way to the next card: it stays the level until it is dark (or lit again). */
static uint32_t g_fade;
static uint32_t still_level(uint32_t play, uint32_t lit) {
  g_fade = play != 0U ? lit : lit != 0U && lit <= g_fade ? lit : 0U;
  return g_fade != 0U || play != 0U ? 1U : 0U;
}

static void provider_render(const SegaModHost *h) {
  const SegaGenesisFeatures *f;
  const int32_t m = frame_open(h, &f);
  const SegaGenesisFrameView *v;
  uint32_t mode, wide, lit;
  if (f == NULL) return;
  v = f->frame;
  mode = ram16(v, MODE); wide = ram16(v, LEVEL_WIDTH); lit = brightness(v, f->vdp);
  if (st.menu != 0U) draw_menu(h, f->render);
  else if (mode == MODE_TITLE && lit > 128U) draw_pick(f->render, 4);
  if (m == 0) {
    if (st.option[ITEM_HUD] == HUD_OFF && v->work_ram[SCORE_BOARD] == 0U) draw_status(f->render, v, f->vdp, HUD_OFF);
    return;
  }
  if (still_level(mode == MODE_PLAY || mode == MODE_DEMO ? 1U : 0U, lit) != 0U && v->work_ram[SCORE_BOARD] == 0U && wide >= (uint32_t)PICTURE_W && wide <= 8192U && ram16(v, CAMERA_X) + (uint32_t)PICTURE_W <= wide) {
    (void)f->render->scene("level", 5U);
    draw_level(h, f->render, v, f->vdp, m);
  } else { (void)f->render->scene("screen", 6U); draw_sides(f->render, hologram, m, lit); }
}
