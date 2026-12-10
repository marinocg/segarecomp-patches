/* Aladdin (Genesis, USA): widescreen for ONE exact image, ONE native ABI 2 exact-frame provider (strict C11), together with the injected hooks of src/streaming.asm and the typed edits of
 * edits/aladdin.edits.
 *
 * The picture stays the game's native 320 pixels. The injected hooks make the game stream its level map into the WHOLE 512-pixel plane instead of its own 368-pixel window, so the VDP plane holds the real
 * level beside the picture; the sprite-window edit makes the game's sprite builder also emit the object pieces beside it. This provider:
 * (1) declares the current level while one is in play, (2) marks every produced row of both planes as answered by the VDP's own name-table words beside the picture, (3) keeps the view inside the level:
 * the view's world window is the picture's window widened by the margin on each side and clamped to the level's horizontal extent, and the picture is placed inside it (product ADR 0315), so the view never
 * shows a column beyond the level's ends (the streamed 32-column window is clamped to the same extent),
 * (4) draws the game's own HUD at the corners of the WHOLE screen: the hud_hide hook moves the HUD's sprite pieces below the visible lines, and this provider finds them in the frame's sprite table, decodes the
 * same tiles with the frame's own palette and draws them as four RGBA layers anchored to the presentation's corners (at 4:3 exactly where the game draws them), and
 * (5) replaces the game's plain pause with a pause menu drawn over the paused picture, with the HUD left where it is (the game's pause itself still runs: the menu is shown while the game's own pause flag is
 * set and closes by sending the game its own Start press). Options: HUD layout (WIDE: screen corners, CLASSIC: the original positions, OFF), apple turbo (A held is delivered as a new A press every 16
 * frames), infinite lives, infinite apples, invincibility (the game's own no-damage flag) and refill health, and
 * (6) adds LEVEL SELECT to the game's title menu (below PRESS START and OPTIONS), drawn with the game's own font tiles: the game's sword cursor reaches it, Left / Right choose a level, and A, B, C or Start
 * starts a new game at that level through the game's own level script.
 *
 * A level is in play while the game's per-frame plane-streaming dispatcher runs (a `before` function hook on it observes only; it is called from the level loop and the level's scroll-in, never from the title,
 * story, transition or level-complete screens). The play state is latched while the screen's palette set stays the same, so a paused level (the loop stops, the picture does not) keeps its view.
 * Work-RAM facts of this one image: the long at 0xFF7DF2 points at the running screen's palette set; the byte at 0xFF7E26 is the level code; the word at 0xFF7DF6 is the camera x (the picture's left column is
 * world x camera + 16); the word at 0xFF7DB6 is the level's width in 16-pixel blocks; the byte at 0xFFF158 is non-zero while the game's pause routine runs; the byte at 0xFFEFFA is the health and 0xFFEFFB
 * its maximum; the byte at 0xFF7E3C is the lives (an ASCII digit); the word at 0xFFEFE0 is the apples (two ASCII digits); a non-zero byte at 0xFF7E20 makes the game skip damage and the loss of a life (the
 * game's own debug flag); the long at 0xFFF572 points into the game's level script. Title menu: the word at 0xFFF13C is the cursor row (0 PRESS START, 1 OPTIONS), 0xFFF13E counts down to the attract
 * demo, 0xFF7EC6 / 0xFF7EC8 are the sword cursor's x / y (y = 0x184 + 16 x row), 0xFFF157 is 0 on the title and 1 on the options screen.
 * Guest writes happen only for the options the player chooses: menu options in a level, the level select on the title. With the defaults the provider writes no guest memory. */
#include <segarecomp_mod_genesis.h>

#define RAM_BASE 0x7DB0U      /* 0xFF7DB0 .. 0xFF7E2F */
#define RAM_LEN 0x80U
#define WIDTH_BLOCKS 0x7DB6U
#define PALETTE_SET 0x7DF2U
#define CAM_X 0x7DF6U
#define LEVEL 0x7E26U
#define PAUSE_FLAG 0xF158U
#define HEALTH 0xEFFAU
#define HEALTH_MAX 0xEFFBU
#define HEALTH_FULL 8U
#define LIVES 0x7E3CU
#define APPLES 0xEFE0U
#define NO_DAMAGE 0x7E20U
#define SCRIPT 0xF572U
#define T_CURSOR 0xF13CU
#define T_COUNT 0xF13EU
#define T_SCREEN 0xF157U
#define T_SWORD_X 0x7EC6U
#define T_SWORD_Y 0x7EC8U
#define T_COUNT_FULL 0x5DCU   /* the title's own countdown reload */
#define T_SWORD_Y0 0x184U
#define LEVEL_CODES 13U
#define FRAME_ROWS 224U
#define PICTURE_W 320
#define PICTURE_H 224
#define LEVELS 11U

#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define BTN_START 0x80U

#define HUD_WIDE 0U
#define HUD_CLASSIC 1U
#define HUD_OFF 2U
#define MENU_ITEMS 7U
#define TURBO_PERIOD 16U   /* apple turbo: A held is delivered pressed for half of every period (one new press per period) */
#define PENDING_FRAMES 8U   /* a Start press opens the menu only if the game's pause flag is set within this many frames */
#define RESUME_FRAMES 12U   /* after the menu sends Start, a pause flag still set this many frames later reopens the menu */

/* Scene ids follow the game's own level order (its level script plays the codes 1, 3, 0, 4, 5, 7, 8, 9, 10, 12, 11); codes 2 and 6 are never played and declare nothing. */
static const uint8_t stage_of_code[LEVEL_CODES] = {3U, 1U, 0U, 2U, 4U, 5U, 0U, 6U, 7U, 8U, 9U, 11U, 10U};
static const char *const scene_name[11] = {"stage-01", "stage-02", "stage-03", "stage-04", "stage-05", "stage-06", "stage-07", "stage-08", "stage-09", "stage-10", "stage-11"};

/* The level select, in the level script's order: the script position just after each level's code word (the first level: the game's own new-game position), the code and the level's name (as the game titles it). The game reads the script from there when the level ends, so the levels that follow are the game's own. */
static const uint32_t k_script_pos[LEVELS] = {0x4082U, 0x408AU, 0x408EU, 0x4096U, 0x409AU, 0x40A2U, 0x40A6U, 0x40AAU, 0x40AEU, 0x40B2U, 0x40B6U};
static const uint8_t k_level_code[LEVELS] = {1U, 3U, 0U, 4U, 5U, 7U, 8U, 9U, 10U, 12U, 11U};
static const char *const k_level_name[LEVELS] = {"AGRABAH MARKET", "THE DESERT", "AGRABAH ROOFTOPS", "SULTAN'S DUNGEON", "CAVE OF WONDERS", "ESCAPE FROM CAVE", "RUG RIDE",
                                                  "INSIDE THE LAMP", "SULTAN'S PALACE", "JAFAR'S QUARTERS", "JAFAR'S PALACE"};

static uint32_t scene_idx;  /* 0 = nothing declared this frame, else the stage number (1..11) */
static uint32_t level_idx;  /* 0 = no level in play, else its stage number (1..11): the rug ride counts, although it declares no scene */
static int32_t cam_x;       /* the camera x at the latest frame end */
static int32_t level_w;     /* the level width in pixels at the latest frame end */
static uint32_t dispatched;  /* the streaming dispatcher ran since the latest frame end */
static uint32_t play_palette = 0xFFFFFFFFUL;   /* the palette set latched while the level is in play (all ones: no level) */

/* The mod state (saved with save states, rewind and replay; reset with the game). */
typedef struct AladdinModState {
  uint32_t hud;          /* HUD_WIDE, HUD_CLASSIC, HUD_OFF */
  uint32_t turbo;        /* 0/1 */
  uint32_t menu;         /* 1 while the pause menu is open */
  uint32_t cursor;       /* 0..MENU_ITEMS-1 */
  uint32_t prev;         /* the physical pad of the previous input phase (edges) */
  uint32_t suppress;     /* buttons kept from the game until released */
  uint32_t pending;      /* 1..PENDING_FRAMES: a Start press in a level waits for the game's pause flag */
  uint32_t fire;         /* 1: refill the health at the next post-input */
  uint32_t refilled;     /* 1: the menu shows that the refill was done */
  uint32_t resume_wait;  /* 1..RESUME_FRAMES: Start was sent, waiting for the pause flag to clear */
  uint32_t lives;        /* 0/1: infinite lives */
  uint32_t apples;       /* 0/1: infinite apples */
  uint32_t invincible;   /* 0/1 */
  uint32_t inv_set;      /* 1: this provider set the game's no-damage flag (cleared again when the option is turned off) */
  uint32_t lives_hold;   /* the lives kept (an ASCII digit), 0 = none yet */
  uint32_t apples_hold;  /* the apples kept (0..99) + 1, 0 = none yet */
  uint32_t turbo_t;      /* the turbo's position in its period while A is held */
  uint32_t lsel;         /* the level select's level, 0..LEVELS-1 */
  uint32_t title;        /* 1 while the game's title menu runs */
  uint32_t title_count;  /* the title countdown at the latest frame end */
  uint32_t title_op;     /* title writes for the next post-input: bit 0 cursor to LEVEL SELECT, bit 1 cursor to PRESS START + the chosen level, bit 2 reload the countdown */
} AladdinModState;
#define STATE_WORDS 21U
static AladdinModState st;

static void state_reset(void) {
  uint8_t *p = (uint8_t *)&st;
  uint32_t i;
  for (i = 0U; i < (uint32_t)sizeof st; ++i) p[i] = 0U;
  st.hud = HUD_WIDE;
}

static int rd(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static int wr(const SegaModHost *h, uint32_t offset, uint32_t size, uint32_t value) { return h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, size, value); }

static uint32_t paused(const SegaModHost *h) { uint32_t v = 0U; return rd(h, PAUSE_FLAG, 1U, &v) == 0 && v != 0U ? 1U : 0U; }

static uint32_t classify(const SegaModHost *h) {
  uint32_t palette = 0U, level = 0U, cam = 0U, width = 0U;
  const uint32_t ran = dispatched;
  dispatched = 0U;
  level_idx = 0U;
  if (rd(h, PALETTE_SET, 4U, &palette) || rd(h, LEVEL, 1U, &level) || rd(h, CAM_X, 2U, &cam) || rd(h, WIDTH_BLOCKS, 2U, &width)) { play_palette = 0xFFFFFFFFUL; return 0U; }
  if (ran != 0U) play_palette = palette;
  else if (palette != play_palette) play_palette = 0xFFFFFFFFUL;
  if (play_palette == 0xFFFFFFFFUL || level >= LEVEL_CODES || stage_of_code[level] == 0U) return 0U;
  level_idx = stage_of_code[level];
  if (width == 0U || width > 0x400U) return 0U;   /* the rug ride: in play, but not presented wide */
  cam_x = (int32_t)(int16_t)cam;
  level_w = (int32_t)width * 16;
  return stage_of_code[level];
}

/* The game's title menu runs: the screen flag says title, the sword is at the title's x (based at 0xD4; the game sways it. The options screen's is based at 0xB4 and sets the screen flag) and on a row, and the title's countdown moved since the latest frame end. */
static uint32_t title_menu(const SegaModHost *h) {
  uint32_t scr = 1U, sx = 0U, sy = 0U, cur = 9U, count = 0U;
  if (level_idx != 0U || rd(h, T_SCREEN, 1U, &scr) || rd(h, T_SWORD_X, 2U, &sx) || rd(h, T_SWORD_Y, 2U, &sy) || rd(h, T_CURSOR, 2U, &cur) || rd(h, T_COUNT, 2U, &count)) return 0U;
  { const uint32_t moved = count != st.title_count ? 1U : 0U; st.title_count = count;
    return scr == 0U && sx >= 0xC0U && sx <= 0xEFU && cur <= 2U && sy == T_SWORD_Y0 + 16U * cur && count != 0U && count <= T_COUNT_FULL && moved != 0U ? 1U : 0U; }
}

/* The world x of the picture's left column. The camera word says camera + 16, but in some levels the streamed plane is scrolled a few pixels beyond it (a stable offset of 5 to 17 pixels was
 * measured in one level): the frame's own horizontal scroll of the streamed plane (0xFFF165 non-zero: plane B) is what the picture shows, so an offset of at most 32 pixels is taken from it. */
static int32_t picture_left(const SegaGenesisFeatures *f) {
  const SegaGenesisFrameView *v = f->frame;
  int32_t hs = 0, cam, d;
  if (v == NULL || f->vdp == NULL || f->vdp->read_hscroll == NULL || v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->line_count <= 100U) return cam_x + 16;
  if (f->vdp->read_hscroll(v->vram, v->lines[100].registers, v->work_ram[0xF165] != 0U ? 1U : 0U, 100U, &hs) != 0) return cam_x + 16;
  cam = (int32_t)(int16_t)(uint16_t)(((uint32_t)v->work_ram[CAM_X] << 8) | v->work_ram[CAM_X + 1U]);
  d = ((-hs - (cam + 16)) % 512 + 512 + 256) % 512 - 256;
  return d >= -32 && d <= 32 ? cam + 16 + d : cam_x + 16;
}

/* The placement, a pure function of the frame (replay, rewind and load see the same value for the same state): the view's left world x is the centred one clamped to [0, width - view]. */
static uint32_t placement_left(int32_t margin, int32_t pic_left) {
  const int32_t view_w = PICTURE_W + 2 * margin;
  int32_t view_left = pic_left - margin, left;
  if (level_w <= view_w) return (uint32_t)margin;   /* a level narrower than the view: centred */
  if (view_left > level_w - view_w) view_left = level_w - view_w;
  if (view_left < 0) view_left = 0;
  left = pic_left - view_left;
  if (left < 0) left = 0;
  if (left > 2 * margin) left = 2 * margin;
  return (uint32_t)left;
}

/* ------------------------------------------------------------------------------------------------------------ input and menu */
static uint32_t menu_resume(uint32_t pad) {
  st.menu = 0U; st.suppress = pad & ~BTN_START; st.resume_wait = 1U;
  return BTN_START;   /* the game's own unpause: one Start press after the zero pad the menu delivered */
}

static uint32_t menu_input(uint32_t pad, uint32_t edge) {
  if ((edge & BTN_UP) != 0U) st.cursor = (st.cursor + MENU_ITEMS - 1U) % MENU_ITEMS;
  if ((edge & BTN_DOWN) != 0U) st.cursor = (st.cursor + 1U) % MENU_ITEMS;
  if ((edge & (BTN_B | BTN_START)) != 0U) return menu_resume(pad);
  if ((edge & (BTN_LEFT | BTN_RIGHT | BTN_A | BTN_C)) != 0U) {
    const uint32_t confirm = (edge & (BTN_A | BTN_C)) != 0U ? 1U : 0U;
    if (st.cursor == 0U) { if (confirm != 0U) return menu_resume(pad); }
    else if (st.cursor == 1U) st.hud = (edge & BTN_LEFT) != 0U ? (st.hud + 2U) % 3U : (st.hud + 1U) % 3U;
    else if (st.cursor == 2U) st.turbo ^= 1U;
    else if (st.cursor == 3U) { st.lives ^= 1U; st.lives_hold = 0U; }
    else if (st.cursor == 4U) { st.apples ^= 1U; st.apples_hold = 0U; }
    else if (st.cursor == 5U) st.invincible ^= 1U;
    else if (confirm != 0U) st.fire = 1U;
  }
  return 0U;   /* the paused game sees no button while the menu is open */
}

/* The title menu: the game knows two rows (PRESS START, OPTIONS); LEVEL SELECT is the third. Down on OPTIONS and Up on PRESS START move the game's own cursor (and sword) there; on it, Up and Down are
 * the game's own moves, Left / Right choose the level, and a select button (A, B, C, Start) starts the game with the chosen level (the cursor is put back on PRESS START first). */
static uint32_t title_input(const SegaModHost *h, uint32_t pad, uint32_t edge, uint32_t out) {
  uint32_t cur = 0U;
  if (rd(h, T_CURSOR, 2U, &cur) != 0 || cur > 2U) return out;
  if ((cur == 1U && (edge & BTN_DOWN) != 0U) || (cur == 0U && (edge & BTN_UP) != 0U)) { st.title_op |= 1U | 4U; st.suppress |= pad & (BTN_UP | BTN_DOWN); return out & ~(BTN_UP | BTN_DOWN); }
  if (cur != 2U) return out;
  if ((edge & (BTN_LEFT | BTN_RIGHT)) != 0U) { st.lsel = (edge & BTN_LEFT) != 0U ? (st.lsel + LEVELS - 1U) % LEVELS : (st.lsel + 1U) % LEVELS; st.title_op |= 4U; }
  if ((edge & (BTN_A | BTN_B | BTN_C | BTN_START)) != 0U) st.title_op |= 2U;
  return out & ~(BTN_LEFT | BTN_RIGHT);
}

static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, edge, out;
  if (h->input_get(1U, &pad) != 0) return;
  edge = pad & ~st.prev;
  st.prev = pad;
  if (st.menu != 0U) { (void)h->input_set(1U, menu_input(pad, edge)); return; }
  out = pad;
  if (st.suppress != 0U) { st.suppress &= pad; out &= ~st.suppress; }
  if (st.title != 0U) out = title_input(h, pad, edge, out);
  if (st.turbo != 0U && level_idx != 0U && (pad & BTN_A) != 0U) {   /* apple turbo: pressed for the first half of every period while held */
    if ((st.turbo_t % TURBO_PERIOD) >= TURBO_PERIOD / 2U) out &= ~BTN_A;
    st.turbo_t = (st.turbo_t + 1U) % TURBO_PERIOD;
  } else st.turbo_t = 0U;
  if ((edge & BTN_START) != 0U && level_idx != 0U && st.resume_wait == 0U) st.pending = 1U;   /* the game pauses on this press: the menu opens when its pause flag is set */
  if (out != pad) (void)h->input_set(1U, out);
}

/* Two ASCII digits (the apples) as 0..99, or 100 when they are not digits. */
static uint32_t digits2(uint32_t w) { const uint32_t hi = (w >> 8) & 0xFFU, lo = w & 0xFFU; return hi >= 0x30U && hi <= 0x39U && lo >= 0x30U && lo <= 0x39U ? (hi - 0x30U) * 10U + lo - 0x30U : 100U; }

static void post_input(const SegaModHost *h) {
  uint32_t v = 0U;
  if (st.title_op != 0U) {   /* the title menu */
    if ((st.title_op & 2U) != 0U) {
      if (wr(h, SCRIPT, 4U, k_script_pos[st.lsel]) == 0 && wr(h, LEVEL, 1U, k_level_code[st.lsel]) == 0) { (void)wr(h, T_CURSOR, 2U, 0U); (void)wr(h, T_SWORD_Y, 2U, T_SWORD_Y0); }
    } else if ((st.title_op & 1U) != 0U) { (void)wr(h, T_CURSOR, 2U, 2U); (void)wr(h, T_SWORD_Y, 2U, T_SWORD_Y0 + 32U); }
    if ((st.title_op & 4U) != 0U) (void)wr(h, T_COUNT, 2U, T_COUNT_FULL);
    st.title_op = 0U;
  }
  if (st.title != 0U) { st.lives_hold = 0U; st.apples_hold = 0U; }   /* a new game starts: its own lives and apples */
  if (st.invincible != 0U) { if (rd(h, NO_DAMAGE, 1U, &v) == 0 && v == 0U && wr(h, NO_DAMAGE, 1U, 0xFFU) == 0) st.inv_set = 1U; }
  else if (st.inv_set != 0U) { (void)wr(h, NO_DAMAGE, 1U, 0U); st.inv_set = 0U; }
  /* infinite lives / apples: the highest value seen in a level is kept; a loss (also during the death and restart that follow a level) is written back */
  if (st.lives != 0U && rd(h, LIVES, 1U, &v) == 0 && v >= 0x30U && v <= 0x39U) {
    if (level_idx != 0U && v > st.lives_hold) st.lives_hold = v;
    else if (st.lives_hold != 0U && v < st.lives_hold) (void)wr(h, LIVES, 1U, st.lives_hold);
  }
  if (st.apples != 0U && rd(h, APPLES, 2U, &v) == 0 && digits2(v) < 100U) {
    const uint32_t n = digits2(v);
    if (level_idx != 0U && n + 1U > st.apples_hold) st.apples_hold = n + 1U;
    else if (st.apples_hold != 0U && n + 1U < st.apples_hold) { const uint32_t k = st.apples_hold - 1U; (void)wr(h, APPLES, 2U, ((0x30U + k / 10U) << 8) | (0x30U + k % 10U)); }
  }
  if (st.fire != 0U) {
    uint32_t hp = 0U, full = HEALTH_FULL;
    st.fire = 0U;
    if (rd(h, HEALTH_MAX, 1U, &full) != 0 || full == 0U || full > 16U) full = HEALTH_FULL;
    if (rd(h, HEALTH, 1U, &hp) == 0 && hp != 0U && hp <= full && (hp == full || wr(h, HEALTH, 1U, full) == 0)) st.refilled = 1U;   /* never revives, never lowers */
  }
}

static void frame_end(const SegaModHost *h) {
  const uint32_t p = (scene_idx = classify(h), paused(h));
  st.title = title_menu(h);
  if (st.menu != 0U) { if (p == 0U) st.menu = 0U; return; }   /* unpaused another way: the menu closes */
  if (st.pending != 0U) {
    if (p != 0U) { st.menu = 1U; st.cursor = 0U; st.refilled = 0U; st.pending = 0U; }
    else if (++st.pending > PENDING_FRAMES) st.pending = 0U;
  } else if (st.resume_wait != 0U) {
    if (p == 0U) st.resume_wait = 0U;
    else if (++st.resume_wait > RESUME_FRAMES) { st.resume_wait = 0U; st.menu = 1U; }
  }
}

/* ------------------------------------------------------------------------------------------------------------ the HUD */
/* The HUD's pieces are found in the frame's own sprite table (palette line 3, patterns 0x680..0x7FF, y moved by hud_hide) and grouped by the screen quarter they belong to. Each group is drawn into a fixed
 * rectangle of the picture (all of its pieces fit) and that rectangle is a layer anchored to the same corner: of the picture (CLASSIC) or of the whole presentation (WIDE); at 4:3 both are the original. */
typedef struct HudGroup { int16_t x, y; uint16_t w, h; uint8_t anchor; } HudGroup;
static const HudGroup k_groups[4] = {{8, 4, 144U, 48U, 0U}, {200, 16, 112U, 32U, 2U}, {8, 176, 56U, 40U, 6U}, {224, 184, 88U, 32U, 8U}};
#define HUD_PIX (144U * 48U)
static uint8_t g_hud[4][HUD_PIX * 4U];
typedef struct HudPiece { int16_t x, y; uint8_t w, h; uint16_t attr; } HudPiece;
#define MAX_PIECES 32U
static HudPiece g_pieces[MAX_PIECES];
static uint32_t g_piece_count;

static uint32_t rd16(const uint8_t *p) { return ((uint32_t)p[0] << 8) | (uint32_t)p[1]; }

static void find_pieces(const SegaGenesisFrameView *v) {
  const uint32_t sat = ((uint32_t)v->lines[0].registers[5] & 0x7EU) << 9U;
  uint32_t idx = 0U, n;
  g_piece_count = 0U;
  for (n = 0U; n < 80U; ++n) {
    const uint8_t *e;
    uint32_t y, link, attr, tile;
    if (sat + idx * 8U + 8U > 65536U) break;
    e = v->vram + sat + idx * 8U;
    y = rd16(e) & 0x3FFU; link = e[3] & 0x7FU; attr = rd16(e + 4); tile = attr & 0x7FFU;
    if (((attr >> 13) & 3U) == 3U && tile >= 0x680U && y >= 0x180U && y < 0x180U + PICTURE_H && g_piece_count < MAX_PIECES) {
      HudPiece *pc = &g_pieces[g_piece_count++];
      pc->x = (int16_t)((int32_t)(rd16(e + 6) & 0x1FFU) - 128); pc->y = (int16_t)((int32_t)y - 0x180); pc->w = (uint8_t)(((e[2] >> 2) & 3U) + 1U); pc->h = (uint8_t)((e[2] & 3U) + 1U); pc->attr = (uint16_t)attr;
    }
    if (link == 0U || link >= 80U) break;
    idx = link;
  }
}

/* Draws piece `pc` into an RGBA buffer of `bw` x `bh` whose top-left is picture pixel (ox, oy); `cram` (NULL: the frame's line of each row) gives the colours. The first piece drawn on a pixel wins (sprite order). */
static void draw_piece(const HudPiece *pc, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const uint8_t *cram, uint8_t *buf, int32_t bw, int32_t bh, int32_t ox, int32_t oy) {
  const uint32_t attr = pc->attr, pal = (attr >> 13) & 3U, hf = (attr >> 11) & 1U, vf = (attr >> 12) & 1U;
  int32_t cx, cy, px, py;
  for (cx = 0; cx < pc->w; ++cx)
    for (cy = 0; cy < pc->h; ++cy) {
      const uint32_t tile = ((attr & 0x7FFU) + (uint32_t)(cx * pc->h + cy)) & 0x7FFU;
      const int32_t dcx = hf != 0U ? pc->w - 1 - cx : cx, dcy = vf != 0U ? pc->h - 1 - cy : cy;
      for (py = 0; py < 8; ++py)
        for (px = 0; px < 8; ++px) {
          const int32_t sx = vf != 0U ? 7 - py : py, sxx = hf != 0U ? 7 - px : px;
          const uint8_t b = v->vram[(tile * 32U + (uint32_t)sx * 4U + (uint32_t)sxx / 2U) & 0xFFFFU];
          const uint32_t ci = (sxx & 1) != 0 ? (b & 0x0FU) : (uint32_t)(b >> 4);
          const int32_t x = pc->x + dcx * 8 + px - ox, y = pc->y + dcy * 8 + py - oy, line = pc->y + dcy * 8 + py;
          uint8_t rgb[3], *d;
          if (ci == 0U || x < 0 || y < 0 || x >= bw || y >= bh) continue;
          d = buf + ((size_t)y * (size_t)bw + (size_t)x) * 4U;
          if (d[3] != 0U) continue;
          if (cram == NULL) {
            const uint32_t li = line < 0 ? 0U : (uint32_t)line >= v->line_count ? v->line_count - 1U : (uint32_t)line;
            if (vdp->cram_rgb(v->lines[li].cram, pal * 16U + ci, rgb) != 0) continue;
          } else if (vdp->cram_rgb(cram, pal * 16U + ci, rgb) != 0) continue;
          d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
        }
    }
}

static uint32_t group_of(const HudPiece *pc) { return (pc->x >= 160 ? 1U : 0U) + (pc->y >= 112 ? 2U : 0U); }

/* While the pause menu is open the two right-hand groups share one layer (a column the picture's height at the right edge), so the menu has a layer of its own (four layers at most). */
#define COL_X 200
#define COL_W 112U
static uint8_t g_col[COL_W * (uint32_t)PICTURE_H * 4U];

static void draw_hud(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, uint32_t merge_right) {
  const uint32_t ref = st.hud == HUD_WIDE ? 1U : 0U;
  uint32_t g, i, k, col_any = 0U;
  if (merge_right != 0U) for (k = 0U; k < COL_W * (uint32_t)PICTURE_H * 4U; ++k) g_col[k] = 0U;
  for (g = 0U; g < 4U; ++g) {
    const HudGroup *gr = &k_groups[g];
    const uint32_t right = (g & 1U) != 0U && merge_right != 0U ? 1U : 0U;
    uint32_t any = 0U;
    int32_t dx, dy;
    if (right == 0U) for (k = 0U; k < (uint32_t)gr->w * gr->h * 4U; ++k) g_hud[g][k] = 0U;
    for (i = 0U; i < g_piece_count; ++i)
      if (group_of(&g_pieces[i]) == g) {
        if (right != 0U) draw_piece(&g_pieces[i], v, vdp, NULL, g_col, (int32_t)COL_W, PICTURE_H, COL_X, 0);
        else draw_piece(&g_pieces[i], v, vdp, NULL, g_hud[g], gr->w, gr->h, gr->x, gr->y);
        any = 1U;
      }
    if (right != 0U) { col_any |= any; continue; }
    if (any == 0U) continue;
    dx = (gr->anchor % 3U) == 0U ? gr->x : gr->x + (int32_t)gr->w - PICTURE_W;
    dy = (gr->anchor / 3U) == 0U ? gr->y : gr->y + (int32_t)gr->h - PICTURE_H;
    if (r->overlay_layer_bitmap(g + 1U, gr->anchor, ref, dx, dy, gr->w, gr->h, 0U) != 0 || r->overlay_target(g + 1U) != 0) return;
    (void)r->overlay_bitmap(0, 0, gr->w, gr->h, g_hud[g], (uint32_t)gr->w * 4U);
  }
  if (col_any != 0U && r->overlay_layer_bitmap(2U, 5U, ref, COL_X + (int32_t)COL_W - PICTURE_W, 0, COL_W, PICTURE_H, 0U) == 0 && r->overlay_target(2U) == 0)
    (void)r->overlay_bitmap(0, 0, COL_W, PICTURE_H, g_col, COL_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the pause menu */
#define MENU_W 208
#define MENU_H 150   /* with the HUD layers: 6912 + 25088 + 2240 + 31200 <= 65536 layer pixels */
static uint8_t g_menu[MENU_W * MENU_H * 4];

/* A 5 x 7 pixel font (this package's own), one byte per row, bit 4 = the left column. */
static const char k_glyph_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789<>/-:.+'";
static const uint8_t k_glyphs[][7] = {
  {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
  {14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 2, 18, 12}, {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
  {17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17}, {14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
  {15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4}, {17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4}, {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
  {17, 17, 10, 4, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31}, {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14}, {14, 17, 1, 2, 4, 8, 31}, {31, 2, 4, 2, 1, 17, 14},
  {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14}, {6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8}, {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
  {2, 4, 8, 16, 8, 4, 2}, {8, 4, 2, 1, 2, 4, 8}, {1, 2, 2, 4, 8, 8, 16}, {0, 0, 0, 31, 0, 0, 0}, {0, 12, 12, 0, 12, 12, 0}, {0, 0, 0, 0, 0, 12, 12}, {0, 4, 4, 31, 4, 4, 0}, {4, 4, 8, 0, 0, 0, 0}};

static void put(int32_t x, int32_t y, uint32_t rgba) {
  uint8_t *d;
  if (x < 0 || y < 0 || x >= MENU_W || y >= MENU_H) return;
  d = g_menu + ((size_t)y * MENU_W + (size_t)x) * 4U;
  d[0] = (uint8_t)(rgba >> 24); d[1] = (uint8_t)(rgba >> 16); d[2] = (uint8_t)(rgba >> 8); d[3] = (uint8_t)rgba;
}

static void fill(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) { int32_t i, j; for (j = 0; j < h; ++j) for (i = 0; i < w; ++i) put(x + i, y + j, rgba); }

/* Blends `rgba` (straight alpha) over the panel's own pixels (the panel stays as opaque as it was). */
static void tint(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t rgba) {
  const uint32_t a = rgba & 0xFFU;
  int32_t i, j, k;
  for (j = y; j < y + h; ++j)
    for (i = x; i < x + w; ++i) {
      uint8_t *d;
      if (i < 0 || j < 0 || i >= MENU_W || j >= MENU_H) continue;
      d = g_menu + ((size_t)j * MENU_W + (size_t)i) * 4U;
      for (k = 0; k < 3; ++k) d[k] = (uint8_t)((d[k] * (255U - a) + ((rgba >> (24 - 8 * k)) & 0xFFU) * a + 127U) / 255U);
    }
}

static int32_t text_w(const char *s, int32_t scale) { int32_t n = 0; while (s[n] != 0) ++n; return n == 0 ? 0 : (n * 6 - 1) * scale; }

static void text(int32_t x, int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) {
  for (; *s != 0; ++s, x += 6 * scale) {
    uint32_t gi = 0U;
    int32_t r, c;
    while (k_glyph_chars[gi] != 0 && k_glyph_chars[gi] != *s) ++gi;
    if (k_glyph_chars[gi] == 0) continue;   /* space and anything else: blank */
    for (r = 0; r < 7; ++r)
      for (c = 0; c < 5; ++c)
        if ((k_glyphs[gi][r] >> (4 - c)) & 1U) {
          if (shadow != 0U) fill(x + c * scale + 1, y + r * scale + 1, scale, scale, shadow);
          fill(x + c * scale, y + r * scale, scale, scale, rgba);
        }
  }
}

static void text_center(int32_t y, const char *s, int32_t scale, uint32_t rgba, uint32_t shadow) { text((MENU_W - text_w(s, scale)) / 2, y, s, scale, rgba, shadow); }

static void draw_menu(const SegaModHost *h, const SegaGenesisRenderApi *r) {
  static const char *const hud_names[3] = {"< WIDE >", "< CLASSIC >", "< OFF >"};
  static const char *const labels[MENU_ITEMS] = {"RESUME", "HUD", "APPLE TURBO", "INFINITE LIVES", "INFINITE APPLES", "INVINCIBLE", "REFILL HEALTH"};
  const uint32_t gold = 0xFFD65AFFU, shade = 0x3C1400FFU, white = 0xF4ECD8FFU, dim = 0xB4A0C8FFU;
  char line[40];
  int32_t x, y;
  uint32_t i, n = 0U;
  /* panel: a translucent night-sky gradient, cut corners, a dark / gold / dark-gold frame */
  for (y = 0; y < MENU_H; ++y)
    for (x = 0; x < MENU_W; ++x) {
      const int32_t ex = x < MENU_W - 1 - x ? x : MENU_W - 1 - x, ey = y < MENU_H - 1 - y ? y : MENU_H - 1 - y;
      const uint32_t rr = (uint32_t)(44 - 32 * y / MENU_H), gg = (uint32_t)(18 - 8 * y / MENU_H), bb = (uint32_t)(80 - 40 * y / MENU_H);
      uint32_t c = (rr << 24) | (gg << 16) | (bb << 8) | 0xE6U;
      if (ex + ey < 4) c = 0U;
      else if (ex == 0 || ey == 0 || ex + ey == 4) c = 0x140800FFU;
      else if (ex <= 2 || ey <= 2 || ex + ey <= 6) c = 0xE8B040FFU;
      else if (ex == 3 || ey == 3 || ex + ey == 7) c = 0x8C5A14FFU;
      put(x, y, c);
    }
  text_center(8, "PAUSED", 2, gold, shade);
  if (level_idx >= 1U && level_idx <= LEVELS) {   /* "STAGE 3  AGRABAH ROOFTOPS" */
    const char *name = k_level_name[level_idx - 1U];
    const char *pre = "STAGE ";
    while (*pre != 0) line[n++] = *pre++;
    if (level_idx >= 10U) line[n++] = (char)('0' + level_idx / 10U);
    line[n++] = (char)('0' + level_idx % 10U); line[n++] = ' '; line[n++] = ' ';
    while (*name != 0 && n < sizeof line - 1U) line[n++] = *name++;
    line[n] = 0;
    text_center(26, line, 1, dim, 0U);
  }
  fill(16, 37, MENU_W - 32, 1, 0xE8B040C0U);
  for (i = 0U; i < MENU_ITEMS; ++i) {
    const int32_t iy = 43 + (int32_t)i * 12;
    const uint32_t sel = i == st.cursor ? 1U : 0U, col = sel != 0U ? gold : white;
    const uint32_t on = i == 2U ? st.turbo : i == 3U ? st.lives : i == 4U ? st.apples : st.invincible;
    const char *value = i == 1U ? hud_names[st.hud] : (i >= 2U && i <= 5U) ? (on != 0U ? "< ON >" : "< OFF >") : i == 6U && st.refilled != 0U ? "FULL" : "";
    if (sel != 0U) { tint(10, iy - 2, MENU_W - 20, 11, 0xE8B04050U); text(13 + (int32_t)((h->frame >> 3) & 1U), iy, ">", 1, gold, shade); }
    text(24, iy, labels[i], 1, col, shade);
    text(MENU_W - 14 - text_w(value, 1), iy, value, 1, col, shade);
  }
  fill(16, MENU_H - 19, MENU_W - 32, 1, 0xE8B04080U);
  text_center(MENU_H - 13, "A SELECT   B RESUME", 1, dim, 0U);
  if (r->overlay_layer_bitmap(4U, 4U, 1U, 0, 0, MENU_W, MENU_H, 3U) != 0 || r->overlay_target(4U) != 0) return;
  (void)r->overlay_bitmap(0, 0, MENU_W, MENU_H, g_menu, MENU_W * 4U);
}

/* ------------------------------------------------------------------------------------------------------------ the title menu's LEVEL SELECT */
/* Drawn with the game's own font: character c is pattern 0x7C0 + c - 0x20 (the game's text routine), in the palette line of the title's own text. The rows are found from the game's OPTIONS text on
 * plane A (which also checks the font): LEVEL SELECT two rows below it, the chosen level two rows further, centred. */
#define FONT_BASE 0x7C0U
#define TITLE_W 256
#define TITLE_H 24
static uint8_t g_title[TITLE_W * TITLE_H * 4];

static uint32_t name_word(const SegaGenesisFrameView *v, uint32_t base, uint32_t pw, uint32_t ph, uint32_t col, uint32_t row) {
  const uint32_t a = (base + 2U * ((row % ph) * pw + col % pw)) & 0xFFFFU;
  return a + 1U < 65536U ? rd16(v->vram + a) : 0U;
}

static void glyph(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, char c, uint32_t pal, int32_t x, int32_t y, int32_t screen_y) {
  const uint32_t tile = FONT_BASE + (uint32_t)(uint8_t)c - 0x20U;
  int32_t px, py;
  if ((uint8_t)c < 0x21U || (uint8_t)c > 0x5FU) return;
  for (py = 0; py < 8; ++py)
    for (px = 0; px < 8; ++px) {
      const uint8_t b = v->vram[(tile * 32U + (uint32_t)py * 4U + (uint32_t)px / 2U) & 0xFFFFU];
      const uint32_t ci = (px & 1) != 0 ? (b & 0x0FU) : (uint32_t)(b >> 4);
      const int32_t line = screen_y + py, dx = x + px, dy = y + py;
      uint8_t rgb[3], *d;
      if (ci == 0U || dx < 0 || dy < 0 || dx >= TITLE_W || dy >= TITLE_H || line < 0) continue;
      if (vdp->cram_rgb(v->lines[(uint32_t)line < v->line_count ? (uint32_t)line : v->line_count - 1U].cram, pal * 16U + ci, rgb) != 0) continue;
      d = g_title + ((size_t)dy * TITLE_W + (size_t)dx) * 4U;
      d[0] = rgb[0]; d[1] = rgb[1]; d[2] = rgb[2]; d[3] = 0xFFU;
    }
}

static void draw_title(const SegaGenesisRenderApi *r, const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp) {
  static const char word[] = "OPTIONS";
  const uint16_t *reg = v->lines[0].registers;
  const uint32_t base = ((uint32_t)reg[2] & 0x38U) << 10U, sz = reg[16];
  const uint32_t pw = (sz & 3U) == 3U ? 128U : (sz & 3U) == 1U ? 64U : 32U, ph = ((sz >> 4) & 3U) == 3U ? 128U : ((sz >> 4) & 3U) == 1U ? 64U : 32U;
  uint32_t row, col, k, pal = 0U, found = 0U, n = 0U;
  int32_t hs = 0, vs = 0, sx, sy, ox;
  char value[24];
  for (row = 0U; row < ph && found == 0U; ++row)
    for (col = 0U; col + 7U <= pw && found == 0U; ++col) {
      for (k = 0U; k < 7U; ++k) if ((name_word(v, base, pw, ph, col + k, row) & 0x7FFU) != FONT_BASE + (uint32_t)(uint8_t)word[k] - 0x20U) break;
      if (k == 7U) { found = 1U; pal = (name_word(v, base, pw, ph, col, row) >> 13) & 3U; break; }
    }
  if (found == 0U) return;
  --row;   /* the loop advanced past the found row */
  if (vdp->read_hscroll(v->vram, reg, 0U, 0U, &hs) != 0 || vdp->read_vscroll(v->lines[0].vsram, reg, 0U, 0U, &vs) != 0) return;
  sx = (((int32_t)(col * 8U) + hs) % (int32_t)(pw * 8U) + (int32_t)(pw * 8U)) % (int32_t)(pw * 8U);
  sy = (((int32_t)(row * 8U) - vs) % (int32_t)(ph * 8U) + (int32_t)(ph * 8U)) % (int32_t)(ph * 8U) + 16;   /* LEVEL SELECT: two rows below OPTIONS */
  if (sx < 32 || sx + 12 * 8 > 32 + TITLE_W || sy + TITLE_H > PICTURE_H) return;
  for (k = 0U; k < (uint32_t)(TITLE_W * TITLE_H * 4); ++k) g_title[k] = 0U;
  ox = sx - 32;
  { const char *t = "LEVEL SELECT"; for (k = 0U; t[k] != 0; ++k) glyph(v, vdp, t[k], pal, ox + (int32_t)k * 8, 0, sy); }
  { const char *t = k_level_name[st.lsel]; value[n++] = '<'; value[n++] = ' '; while (*t != 0) value[n++] = *t++; value[n++] = ' '; value[n++] = '>'; }
  for (k = 0U; k < n; ++k) glyph(v, vdp, value[k], pal, (TITLE_W - (int32_t)n * 8) / 2 + (int32_t)k * 8, 16, sy + 16);
  if (r->overlay_layer_bitmap(1U, 0U, 0U, 32, sy, TITLE_W, TITLE_H, 1U) != 0 || r->overlay_target(1U) != 0) return;
  (void)r->overlay_bitmap(0, 0, TITLE_W, TITLE_H, g_title, TITLE_W * 4U);
}

static void provider_render(const SegaModHost *h) {
  static const uint8_t all_rows[FRAME_ROWS / 8U] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
                                                     0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  if (features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  if (scene_idx != 0U) {
    { const char *n = scene_name[scene_idx - 1U]; uint32_t len = 0U; while (n[len] != 0) ++len; (void)render->scene(n, len); }
    (void)render->scenery_generic_rows(0U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    (void)render->scenery_generic_rows(1U, all_rows, FRAME_ROWS, FRAME_ROWS / 8U);
    {
      uint32_t m = 0U;
      if (render->view_margin(&m) == 0 && m != 0U && m <= 96U) (void)render->view_left(placement_left((int32_t)m, picture_left(features)), m);
    }
  }
  /* the HUD, the menu and the title's LEVEL SELECT: any frame (the HUD is wherever the game draws it) */
  if (features->frame != NULL && features->vdp != NULL && features->frame->vram != NULL && features->frame->lines != NULL && features->frame->line_count != 0U) {
    if (st.title != 0U) { draw_title(render, features->frame, features->vdp); return; }
    find_pieces(features->frame);
    if (st.hud != HUD_OFF && g_piece_count != 0U) draw_hud(render, features->frame, features->vdp, st.menu);
    if (st.menu != 0U) draw_menu(h, render);
  }
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { scene_idx = 0U; level_idx = 0U; cam_x = 0; level_w = 0; dispatched = 0U; play_palette = 0xFFFFFFFFUL; state_reset(); }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) frame_end(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

/* The streaming dispatcher's `before` hook: only records that a level frame ran. */
static int provider_hook(void *state, const SegaModHost *h, uint32_t hook_id) {
  (void)state; (void)h; (void)hook_id;
  dispatched = 1U;
  return 0;
}

/* The mod state is the options, the menus and the kept values (21 big-endian words). The view is rebuilt from the guest's RAM once the level loop runs again (one frame later; a level loaded while paused is
 * shown centred until it is resumed). */
static void state_words(uint32_t *w, int out) {
  uint32_t *f[STATE_WORDS] = {&st.hud, &st.turbo, &st.menu, &st.cursor, &st.prev, &st.suppress, &st.pending, &st.fire, &st.refilled, &st.resume_wait, &st.lives, &st.apples, &st.invincible,
                              &st.inv_set, &st.lives_hold, &st.apples_hold, &st.turbo_t, &st.lsel, &st.title, &st.title_count, &st.title_op};
  uint32_t i;
  for (i = 0U; i < STATE_WORDS; ++i) { if (out != 0) w[i] = *f[i]; else *f[i] = w[i]; }
}

static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  uint32_t v[STATE_WORDS], i;
  (void)state;
  if (cap < STATE_WORDS * 4U) return 1;
  state_words(v, 1);
  for (i = 0U; i < STATE_WORDS * 4U; ++i) out[i] = (uint8_t)(v[i / 4U] >> (24U - 8U * (i % 4U)));
  *len = STATE_WORDS * 4U;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  uint32_t v[STATE_WORDS], i;
  (void)state;
  if (len != STATE_WORDS * 4U) return 1;
  for (i = 0U; i < STATE_WORDS; ++i) v[i] = ((uint32_t)in[4U * i] << 24U) | ((uint32_t)in[4U * i + 1U] << 16U) | ((uint32_t)in[4U * i + 2U] << 8U) | (uint32_t)in[4U * i + 3U];
  if (v[0] > HUD_OFF || v[1] > 1U || v[2] > 1U || v[3] >= MENU_ITEMS || v[4] > 0xFFU || v[5] > 0xFFU || v[6] > PENDING_FRAMES || v[7] > 1U || v[8] > 1U || v[9] > RESUME_FRAMES || v[10] > 1U ||
      v[11] > 1U || v[12] > 1U || v[13] > 1U || (v[14] != 0U && (v[14] < 0x30U || v[14] > 0x39U)) || v[15] > 100U || v[16] >= TURBO_PERIOD || v[17] >= LEVELS || v[18] > 1U || v[19] > 0xFFFFU || v[20] > 7U)
    return 1;
  state_words(v, 0);
  scene_idx = 0U; level_idx = 0U; dispatched = 0U; play_palette = 0xFFFFFFFFUL;
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 3U, SEGA_MOD_PLATFORM, "aladdin-widescreen", 1U, provider_init, provider_phase, provider_hook, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
