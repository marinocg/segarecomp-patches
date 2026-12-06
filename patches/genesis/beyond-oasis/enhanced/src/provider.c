/* Beyond Oasis (Genesis, USA): widescreen for the verified maps and chord-selected control options, ONE native ABI 2 provider (strict C11).
 *
 * Widescreen (authored scenery): the picture stays the game's native 320 pixels. The game draws only the cells around the picture, so the plane columns beside it hold another map's leftovers; this provider
 * rebuilds them from the map the game decompressed into work RAM (see "Authored scenery" below) and hands them to the host as scenery windows, and the host composites the sprites the game already
 * submitted. Nothing is copied into the package: every word comes from the running game's own RAM. A map is declared only when it is in the verified list, the player has hit points (work RAM 0x1A72 > 0:
 * zero on the game-over, title and slot screens) and the produced frame passes the self-check; every other screen keeps the host's original presentation. The current map is the word at work RAM 0x0E40
 * (region in the high byte, map in the low byte; the game's own map-entry routine stores it). Verification (README): every reachable map of the game's own map table was entered through its debug
 * map selector in a development build of this provider, from several histories, and walked in four directions; a map is listed when the self-check accepted it and the windows matched the model
 * of that map. The scene id is the map's region.
 *
 * Options (the only code that changes the game's input; every one is OFF in every session and after every reset): the chord A+B+C of pad 1 held for HOLD_FRAMES guest frames together with ONE direction, evaluated when the
 * hold completes (an edge, once per hold): Left = auto-repeat B (B held is delivered as B pressed every other guest frame), Right = B and C swapped, Down = reduced damage (half of the hit points lost are kept, the odd one carried),
 * Up = practice restore (once: hit points to their maximum; a player at 0 is never revived). A short notice in the bottom-left corner shows a change for two seconds, and the option list while the chord is held. They apply while a map is loaded and the player has hit points (any map, verified for widescreen or not). While the chord is held the game sees neither the chord nor the direction. The options live in the mod state (save states, rewind and replay carry them).
 *
 * Guest writes: ONLY the practice restore and the reduced-damage option, both OFF by default, write one declared word (the player's hit points, 0x1A72; found by a state difference and confirmed by
 * a write the game kept and then charged its own damage against). The package has no access to the cartridge SRAM: the game's own save routine is the only writer of the battery save. */
#include <segarecomp_mod_genesis.h>

#define AREA_W0 0x0E40U   /* the current map: region << 8 | map */
#define AREA_W1 0x173CU
#define AREA_W2 0x1D1AU
#define PLAYER_HP 0x1A72U
#define BTN_UP 0x01U
#define BTN_DOWN 0x02U
#define BTN_LEFT 0x04U
#define BTN_RIGHT 0x08U
#define BTN_B 0x10U
#define BTN_C 0x20U
#define BTN_A 0x40U
#define CHORD (BTN_A | BTN_B | BTN_C)
#define DPAD (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT)
#define HOLD_FRAMES 8U
#define OPT_REPEAT 1U
#define OPT_SWAP 2U
#define OPT_DAMAGE 4U
#define PLAYER_HP_MAX 0x1A70U   /* the maximum, the word before the hit points (the status screen shows hp / max) */
#define TOAST_FRAMES 120U

typedef struct ModState {
  uint32_t options;   /* OPT_* bits; 0 = original */
  uint32_t hold;      /* consecutive frames the chord has been held (saturates at HOLD_FRAMES + 1: the action fires once) */
  uint32_t prev_hp;   /* hit points at the previous frame end with a map loaded, 0xFFFF = unknown */
  uint32_t carry;     /* reduced damage: hit points lost but not yet charged (0 or the odd remainder) */
  uint32_t fire;      /* the restore chord completed at `input`; the write happens at `post-input` */
  uint32_t toast;     /* frames left of the option notice */
  uint32_t toast_msg; /* which notice: 1..7 */
} ModState;
static ModState st;
static const char *const toast_text[8] = {"", "AUTO-REPEAT ON", "AUTO-REPEAT OFF", "B/C SWAP ON", "B/C SWAP OFF", "HALF DAMAGE ON", "HALF DAMAGE OFF", "RESTORED"};
static void notify(uint32_t opt_bit, uint32_t base) { st.toast = TOAST_FRAMES; st.toast_msg = (st.options & opt_bit) != 0U ? base : base + 1U; }

static int rd(const SegaModHost *h, uint32_t offset, uint32_t width, uint32_t *value) { return h->read(SEGA_GEN_SPACE_M68K_WORK_RAM, offset, width, value); }

static uint32_t area_words(const SegaModHost *h, uint32_t *a, uint32_t *b, uint32_t *c) {
  return rd(h, AREA_W0, 2U, a) == 0 && rd(h, AREA_W1, 2U, b) == 0 && rd(h, AREA_W2, 2U, c) == 0 ? 1U : 0U;
}

static uint32_t map_loaded(const SegaModHost *h) {
  uint32_t a = 0U, b = 0U, c = 0U;
  return area_words(h, &a, &b, &c) != 0U && a != 0U && c != 0U ? 1U : 0U;
}

static const uint16_t verified_maps[] = {0x0001U, 0x0002U, 0x0003U, 0x0004U, 0x0005U, 0x0006U, 0x0008U, 0x0009U, 0x000AU, 0x000BU, 0x000CU, 0x000DU, 0x000EU, 0x000FU, 0x0010U, 0x0011U, 0x0012U, 0x0013U, 0x0014U, 0x0015U, 0x0016U, 0x0017U, 0x0018U, 0x001AU, 0x001BU, 0x001CU, 0x0101U, 0x0102U, 0x0108U, 0x0109U, 0x0200U, 0x0201U, 0x0202U, 0x0203U, 0x0204U, 0x0205U, 0x0206U, 0x0207U, 0x0208U, 0x0300U, 0x0301U, 0x0302U, 0x0303U, 0x0304U, 0x0305U, 0x0306U, 0x0400U, 0x0500U, 0x0501U, 0x0502U, 0x0503U, 0x0504U, 0x0505U, 0x0506U, 0x0507U, 0x0508U, 0x0509U, 0x050AU, 0x050BU, 0x050CU, 0x050DU, 0x050EU, 0x0600U, 0x0601U, 0x0602U, 0x0603U, 0x0604U, 0x0605U, 0x0606U, 0x0607U, 0x0608U, 0x0609U, 0x060AU, 0x060BU, 0x060CU, 0x060DU, 0x060EU, 0x060FU, 0x0610U, 0x0700U, 0x0701U, 0x0702U, 0x0703U, 0x0704U, 0x0705U, 0x0800U, 0x0801U, 0x0802U, 0x0803U, 0x0804U, 0x0805U, 0x0806U, 0x0900U, 0x0901U, 0x0902U, 0x0903U, 0x0904U, 0x0905U, 0x0906U, 0x0907U, 0x0908U, 0x0909U, 0x090AU, 0x090BU, 0x090CU, 0x0A00U, 0x0A01U, 0x0A02U, 0x0A03U, 0x0A04U, 0x0A05U, 0x0A06U, 0x0A07U, 0x0A08U, 0x0A09U, 0x0A0AU, 0x0A0BU, 0x0A0CU, 0x0A0DU, 0x0A0EU, 0x0A0FU, 0x0A10U, 0x0A11U, 0x0A12U, 0x0B00U, 0x0B01U, 0x0B03U, 0x0B04U, 0x0B05U, 0x0B06U, 0x0B07U, 0x0B08U, 0x0B09U, 0x0B0AU, 0x0B0BU, 0x0B0CU, 0x0B0DU, 0x0B0EU, 0x0C00U, 0x0C01U, 0x0C02U, 0x0C03U, 0x0C04U, 0x0C05U, 0x0C06U, 0x0C07U, 0x0C08U, 0x0C09U, 0x0C0AU, 0x0C0BU, 0x0C0CU, 0x0C0DU, 0x0C0EU, 0x0C0FU, 0x0C10U, 0x0C11U, 0x0C12U, 0x0C13U, 0x0C14U, 0x0C15U, 0x0C16U, 0x0C17U, 0x0E00U, 0x0E01U, 0x0E02U, 0x0E03U, 0x0E04U, 0x0F00U, 0x0F01U, 0x1000U, 0x1100U, 0x1101U, 0x1300U, 0x1400U};
#define VERIFIED_COUNT ((uint32_t)(sizeof verified_maps / sizeof verified_maps[0]))

static uint32_t alive(const SegaModHost *h) { uint32_t hp = 0U; return rd(h, PLAYER_HP, 2U, &hp) == 0 && hp != 0U ? 1U : 0U; }


static void intercept(const SegaModHost *h) {
  uint32_t pad = 0U, out;
  if (st.toast != 0U) --st.toast;
  if (h->input_get(1U, &pad) != 0) return;
  if (map_loaded(h) == 0U || alive(h) == 0U) { st.hold = 0U; return; }
  if ((pad & CHORD) == CHORD) {
    if (st.hold <= HOLD_FRAMES) ++st.hold;
    if (st.hold == HOLD_FRAMES) {
      const uint32_t d = pad & DPAD;
      if (d == BTN_LEFT) { st.options ^= OPT_REPEAT; notify(OPT_REPEAT, 1U); }
      else if (d == BTN_RIGHT) { st.options ^= OPT_SWAP; notify(OPT_SWAP, 3U); }
      else if (d == BTN_DOWN) { st.options ^= OPT_DAMAGE; notify(OPT_DAMAGE, 5U); }
      else if (d == BTN_UP) st.fire = 1U;
    }
    (void)h->input_set(1U, pad & ~(CHORD | DPAD));
    return;
  }
  st.hold = 0U;
  out = pad;
  if ((st.options & OPT_SWAP) != 0U) {
    out &= ~(BTN_B | BTN_C);
    if ((pad & BTN_B) != 0U) out |= BTN_C;
    if ((pad & BTN_C) != 0U) out |= BTN_B;
  }
  if ((st.options & OPT_REPEAT) != 0U && (h->frame & 1U) != 0U) out &= ~BTN_B;   /* auto-repeat: B is released on every odd guest frame while it is held */
  if (out != pad) (void)h->input_set(1U, out);
}

/* ---- Practice and reduced damage: the only guest writes (one declared word, the player's hit points at 0x1A72; the game copies it to its HUD) ---- */
static int hp_read(const SegaModHost *h, uint32_t *hp, uint32_t *max) { return rd(h, PLAYER_HP, 2U, hp) == 0 && rd(h, PLAYER_HP_MAX, 2U, max) == 0 && *max != 0U && *max <= 999U && *hp <= *max ? 1 : 0; }

static void post_input(const SegaModHost *h) {
  uint32_t hp = 0U, max = 0U;
  if (st.fire == 0U) return;
  st.fire = 0U;
  if (map_loaded(h) == 0U || !hp_read(h, &hp, &max) || hp == 0U) return;   /* a player at 0 is never revived */
  if (hp < max && h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, PLAYER_HP, 2U, max) == 0) { st.prev_hp = max; st.toast = TOAST_FRAMES; st.toast_msg = 7U; }
}

static void assist(const SegaModHost *h) {
  uint32_t hp = 0U, max = 0U;
  if (map_loaded(h) == 0U || !hp_read(h, &hp, &max)) { st.prev_hp = 0xFFFFU; return; }
  if ((st.options & OPT_DAMAGE) != 0U && st.prev_hp <= max && hp < st.prev_hp && hp != 0U) {
    const uint32_t d = st.prev_hp - hp, charged = (st.carry + d) / 2U, kept = st.prev_hp - charged;
    if (kept == hp || h->write(SEGA_GEN_SPACE_M68K_WORK_RAM, PLAYER_HP, 2U, kept) == 0) { hp = kept; st.carry = (st.carry + d) % 2U; }
  }
  st.prev_hp = hp;
}

/* The option notice, drawn into the host's fixed HUD overlay: 128 x 256 pixels from the picture's top-left corner, and nothing outside it is shown, so every box and line stays within x 0..127
 * (a notice centred across the 320-pixel picture was clipped to its first characters). Bottom-left of the picture: one line for two seconds after a change, and the option list while the chord is held.
 * Nothing is drawn otherwise; the game's HUD is never covered. */
static void draw_notice(const SegaGenesisRenderApi *render) {
  if (render->overlay_rect == NULL || render->overlay_text == NULL) return;
  if (st.hold != 0U && st.hold < HOLD_FRAMES + 1U) {   /* the option list: four lines, at most 13 characters (112 pixels with the box) */
    const char *rows[4];
    uint32_t i;
    rows[0] = (st.options & OPT_REPEAT) ? "<REPEAT ON" : "<REPEAT OFF";
    rows[1] = (st.options & OPT_SWAP) ? ">B/C SWAP ON" : ">B/C SWAP OFF";
    rows[2] = (st.options & OPT_DAMAGE) ? "vHALF DMG ON" : "vHALF DMG OFF";
    rows[3] = "^RESTORE";
    (void)render->overlay_rect(0, 166, 112, 52, 0x000000B0U);
    for (i = 0U; i < 4U; ++i) { uint32_t n = 0U; while (rows[i][n] != 0) ++n; (void)render->overlay_text(4, 168 + 12 * (int32_t)i, rows[i], n, 0xFFFFFFFFU); }
  } else if (st.toast != 0U && st.toast_msg >= 1U && st.toast_msg <= 7U) {   /* one line, at most 15 characters (128 pixels with the box) */
    const char *t = toast_text[st.toast_msg];
    uint32_t n = 0U;
    while (t[n] != 0 && n < 15U) ++n;
    (void)render->overlay_rect(0, 206, (int32_t)n * 8 + 8, 12, 0x000000B0U);
    (void)render->overlay_text(4, 208, t, n, 0xFFFFFFFFU);
  }
}

/* ---- Authored scenery (exact-frame render: presentation only, reads the frame's own copies, writes nothing) ----
 * The game decompresses the current map into work RAM when it enters a map (loader at ROM 0xD406) and keeps, for each plane, a scroll record (plane A at 0x1716, plane B at 0x173E):
 *   +0 camera x, +4 camera y (pixels)   +14 the VDP horizontal scroll value, +16 the vertical one   +22 map address (long)   +32 map width, +34 height (cells)   +36 row stride (1 << value bytes)
 *   +39 flags: bit 0 the plane is drawn from its map (otherwise the game fills it with the blank tile 0x0780).
 * The game copies map words to the plane verbatim and wraps around the map, but it fills only the 41 x 29 cells around the picture, so the cells beside the picture keep the previous map's leftovers.
 * This provider rebuilds those cells from the same map and hands them to the host as two scenery windows per plane (left and right of the picture). The camera is clamped by the game to
 * [0, (width - 40) * 8], so every map column is world the game itself can show; the view is placed inside the map (aligned left at its first column, right at its last).
 * Everything is read from the frame view of the exact frame being produced (its work-RAM copy and VRAM). Before anything is declared, the provider checks its own model against that frame:
 * every visible cell of both planes, the partially visible edge cells of an unaligned scroll included, must equal what the model predicts; the scroll must be one value for the whole picture
 * (no per-line or per-column scroll, horizontal or vertical) and the plane layout the same on every line (no raster change of the registers this model reads); the view must stay inside the map; and the
 * two windows built for the placement must hold every cell the host will look up beside the picture (left and right of an asymmetric view alike). A frame that fails any check (a transition, a fade, the
 * game-over screen, a raster effect this model does not describe) declares nothing and keeps the original presentation. */
#define REC_A 0x1716U
#define REC_B 0x173EU
#define BLANK_TILE 0x0780U
#define WC 16U          /* columns per side window (one of slack before the first needed column): every placement of a 16:9 view (at most 2 x 40 pixels on one side) fits with room to spare */
#define WR 30U          /* 28 visible rows, one of slack on each side */
#define RAMP_DEN 6
typedef struct Plane { int32_t x, y, hs, vs, kx, ky, vhs, vvs; uint32_t ptr, w, h, stride, drawn, full; } Plane;   /* kx, ky: world cell - plane cell; vhs, vvs: the scroll the produced frame shows */
static uint16_t win[2][2][WC * WR];   /* [plane][side] */
static int32_t win_x0[2][2], win_y0[2];

static uint32_t ru16(const uint8_t *m, uint32_t o) { return ((uint32_t)m[o & 0xFFFFU] << 8) | m[(o + 1U) & 0xFFFFU]; }
static int32_t fdiv8(int32_t v) { return v >= 0 ? v / 8 : -((-v + 7) / 8); }
static int32_t wrap10(int32_t v) { return ((v + 512) & 1023) - 512; }
static int32_t imod(int32_t v, int32_t m) { const int32_t r = v % m; return r < 0 ? r + m : r; }

static int read_plane(const uint8_t *ram, uint32_t base, Plane *p) {
  const uint32_t w = ru16(ram, base + 32U), hh = ru16(ram, base + 34U), sh = ru16(ram, base + 36U), fl = ram[base + 39U];
  const uint32_t ptr = (ru16(ram, base + 22U) << 16) | ru16(ram, base + 24U);
  p->x = (int32_t)(int16_t)ru16(ram, base); p->y = (int32_t)(int16_t)ru16(ram, base + 4U);
  p->hs = wrap10((int32_t)ru16(ram, base + 14U)); p->vs = wrap10((int32_t)ru16(ram, base + 16U));
  p->drawn = fl & 1U; p->full = (fl >> 1) & 1U;
  /* the plane's origin in the world: the game keeps its scroll value and its camera in step (the work-RAM copy may already hold the next frame's pair; the offset between them does not change) */
  if (((p->x + p->hs) & 7) != 0 || ((p->y - p->vs) & 7) != 0) return 0;
  p->kx = fdiv8(p->x + p->hs); p->ky = fdiv8(p->y - p->vs);
  if (!p->drawn) return 1;   /* a cleared plane: every cell is the blank tile */
  if ((w != 32U && w != 64U && w != 128U && w != 256U) || hh < 8U || hh > 256U || sh > 15U || (1U << sh) < 2U * w || (ptr >> 16) != 0xFFU) return 0;
  p->ptr = ptr & 0xFFFFU; p->w = w; p->h = hh; p->stride = 1U << sh;
  return p->ptr >= 0x2000U && p->ptr + p->h * p->stride <= 0x10000U;
}

/* the model: the word the game puts at the plane cell that shows world cell (wx, wy) */
static uint32_t model_word(const uint8_t *ram, const Plane *p, int32_t wx, int32_t wy) {
  if (!p->drawn) return BLANK_TILE;
  return ru16(ram, p->ptr + (uint32_t)imod(wy, (int32_t)p->h) * p->stride + 2U * (uint32_t)imod(wx, (int32_t)p->w));
}

/* the view [-left, 320 + 2 * side - left) must lie inside the plane's world (a plane the game draws whole, with its own wrap, is exempt) */
static int view_inside(const Plane *p, int32_t left, int32_t side) {
  int32_t cam;
  if (!p->drawn || p->full) return 1;
  cam = (p->kx + fdiv8(-p->vhs)) * 8 + imod(-p->vhs, 8);   /* the world x of the picture's left edge in the produced frame */
  return cam - left >= 0 && cam + 320 + 2 * side - left <= (int32_t)p->w * 8;
}

/* does the produced frame show the map at world offset (kx, ky) in every visible cell? The plane cells under screen pixels 0..319 and lines 0..223: 40 x 28 when the scroll is cell-aligned, up to 41 x 29 with the
 * partially visible edge cells when it is not (every one of them is checked). */
static int agrees_at(const SegaGenesisFrameView *v, const uint8_t *ram, const Plane *p, uint32_t base, uint32_t pw, uint32_t ph, int32_t kx, int32_t ky) {
  const int32_t cx0 = fdiv8(-p->vhs), cx1 = fdiv8(319 - p->vhs), cy0 = fdiv8(p->vvs), cy1 = fdiv8(223 + p->vvs);
  int32_t pcx, pcy;
  for (pcy = cy0; pcy <= cy1; ++pcy)
    for (pcx = cx0; pcx <= cx1; ++pcx) {
      const uint32_t at = base + 2U * ((uint32_t)imod(pcy, (int32_t)ph) * pw + (uint32_t)imod(pcx, (int32_t)pw));
      const uint32_t got = ((uint32_t)v->vram[at & 0xFFFFU] << 8) | v->vram[(at + 1U) & 0xFFFFU];
      if (got != model_word(ram, p, pcx + kx, pcy + ky)) return 0;
    }
  return 1;
}

/* The registers this model reads (plane A and B name tables, scroll modes, display width and interlace, horizontal scroll table, plane size, window) must hold one value for the whole picture: the layout is
 * read once (line 112) and a raster change of any of them is not described by this model. */
static int layout_steady(const SegaGenesisFrameView *v) {
  static const struct { uint8_t reg, mask; } used[] = {{2U, 0x38U}, {4U, 0x07U}, {11U, 0x07U}, {12U, 0x87U}, {13U, 0x3FU}, {16U, 0x33U}, {17U, 0x9FU}, {18U, 0x9FU}};
  const uint16_t *ref = v->lines[112].registers;
  uint32_t line, i;
  for (line = 0U; line < 224U; ++line)
    for (i = 0U; i < sizeof used / sizeof used[0]; ++i)
      if (((v->lines[line].registers[used[i].reg] ^ ref[used[i].reg]) & used[i].mask) != 0U) return 0;
  return 1;
}

/* The self-check against the produced frame: one horizontal scroll for the whole picture, and every visible cell equal to the map at one world offset. The offset comes from the scroll record; the
 * work-RAM copy can be one camera step ahead of the frame's VRAM, so the eight neighbouring cell offsets are tried too and the frame itself decides (the map's content is what is matched, in every visible cell). */
static int frame_agrees(const SegaGenesisFrameView *v, const SegaGenesisVdpHelpers *vdp, const uint8_t *ram, Plane *p, unsigned plane) {
  static const int32_t order[9][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
  const uint16_t *reg = v->lines[112].registers;
  const uint32_t base = plane == 0U ? ((uint32_t)(reg[2] & 0x38U) << 10) : ((uint32_t)(reg[4] & 0x07U) << 13);
  static const uint32_t sizes[4] = {32U, 64U, 0U, 128U};
  const uint32_t pw = sizes[reg[16] & 3U], ph = sizes[(reg[16] >> 4) & 3U];
  int32_t hs = 0, vs = 0, h2 = 0;
  uint32_t line, k;
  if (pw == 0U || ph == 0U || vdp->vscroll_is_per_column(reg) != 0 || !layout_steady(v)) return 0;
  if (vdp->read_hscroll(v->vram, reg, plane, 0U, &hs) != 0 || vdp->read_vscroll(v->lines[112].vsram, reg, plane, 0U, &vs) != 0) return 0;
  for (line = 0U; line < 224U && line < v->line_count; ++line) {   /* per-line scroll, horizontal or vertical (a raster write to VSRAM): not described by this model */
    if (vdp->read_hscroll(v->vram, v->lines[line].registers, plane, line, &h2) != 0 || h2 != hs) return 0;
    if (vdp->read_vscroll(v->lines[line].vsram, v->lines[line].registers, plane, 0U, &h2) != 0 || h2 != vs) return 0;
  }
  p->vhs = wrap10(hs); p->vvs = wrap10(vs);
  if (!p->drawn) return agrees_at(v, ram, p, base, pw, ph, 0, 0);
  for (k = 0U; k < 9U; ++k)
    if (agrees_at(v, ram, p, base, pw, ph, p->kx + order[k][0], p->ky + order[k][1])) { p->kx += order[k][0]; p->ky += order[k][1]; return 1; }
  return 0;
}

/* the windows, in the host's plane coordinates of the produced frame (screen x = 8 * column + its horizontal scroll) */
static void build(const uint8_t *ram, const Plane *p, uint32_t k, int32_t left) {
  uint32_t side, c, r;
  win_y0[k] = fdiv8(p->vvs) - 1;
  win_x0[k][0] = fdiv8(-left - p->vhs) - 1;
  win_x0[k][1] = fdiv8(320 - p->vhs) - 1;
  for (side = 0U; side < 2U; ++side)
    for (r = 0U; r < WR; ++r)
      for (c = 0U; c < WC; ++c) win[k][side][r * WC + c] = (uint16_t)model_word(ram, p, win_x0[k][side] + (int32_t)c + p->kx, win_y0[k] + (int32_t)r + p->ky);
}

/* do the two windows of plane k hold every cell the host looks up beside the picture for this placement? (screen x in [-left, 0) and [320, 320 + 2 * side - left) on lines 0..223, at plane x = x - hscroll,
 * plane y = line + vscroll; the scroll is one value for the picture, checked above) */
static int windows_cover(const Plane *p, uint32_t k, int32_t left, int32_t side) {
  const int32_t right = 2 * side - left, y0 = fdiv8(p->vvs), y1 = fdiv8(223 + p->vvs);
  if (left < 0 || right < 0 || y0 < win_y0[k] || y1 >= win_y0[k] + (int32_t)WR) return 0;
  if (left > 0 && (fdiv8(-left - p->vhs) < win_x0[k][0] || fdiv8(-1 - p->vhs) >= win_x0[k][0] + (int32_t)WC)) return 0;
  if (right > 0 && (fdiv8(320 - p->vhs) < win_x0[k][1] || fdiv8(320 + right - 1 - p->vhs) >= win_x0[k][1] + (int32_t)WC)) return 0;
  return 1;
}

static int32_t placement(int32_t cam, int32_t range, int32_t margin) {
  int64_t zone, lo, hi;
  if (cam < 0) cam = 0;
  if (range < 2 * margin) return cam < margin ? cam : margin;
  if (cam > range) cam = range;
  zone = range / 2 < (int64_t)RAMP_DEN * margin ? range / 2 : (int64_t)RAMP_DEN * margin;
  lo = cam < zone ? cam : zone;
  hi = range - cam < zone ? range - cam : zone;
  return (int32_t)(((int64_t)margin * lo) / zone + (int64_t)margin - ((int64_t)margin * hi) / zone);
}

/* 0, or 1 + the region of a verified map in the frame's own RAM copy, with a living player */
static uint32_t frame_scene(const uint8_t *ram) {
  const uint32_t map = ru16(ram, AREA_W0), hp = ru16(ram, PLAYER_HP);
  uint32_t i;
  if (map == 0U || hp == 0U) return 0U;
  for (i = 0U; i < VERIFIED_COUNT; ++i) if (verified_maps[i] == map) return (map >> 8) + 1U;
  return 0U;
}

static void provider_render(const SegaModHost *h) {
  static const char hx[] = "0123456789abcdef";
  char name[10] = {'r', 'e', 'g', 'i', 'o', 'n', '-', '0', '0', 0};
  const SegaGenesisFeatures *features = (const SegaGenesisFeatures *)h->platform_features;
  const SegaGenesisRenderApi *render;
  const SegaGenesisFrameView *v;
  Plane pa, pb;
  int32_t side, left;
  uint32_t scene, k, s2;
  if (features == NULL || features->size < sizeof(SegaGenesisFeatures) || features->render == NULL) return;
  render = features->render;
  draw_notice(render);
  v = features->frame;
  if (v == NULL || features->vdp == NULL || v->work_ram == NULL || v->vram == NULL || v->lines == NULL || v->height != 224U || v->line_count < 224U) return;
  side = (int32_t)v->side;
  if (side <= 0 || side > 100 || render->view_left == NULL) return;   /* Original, exact 4:3, or wider than this package declares: original presentation (windows_cover below decides the rest) */
  scene = frame_scene(v->work_ram);
  if (scene == 0U || !read_plane(v->work_ram, REC_A, &pa) || !read_plane(v->work_ram, REC_B, &pb) || (!pa.drawn && !pb.drawn)) return;
  if (!frame_agrees(v, features->vdp, v->work_ram, &pa, 0U) || !frame_agrees(v, features->vdp, v->work_ram, &pb, 1U)) return;
  {
    const Plane *lead = pa.drawn ? &pa : &pb;
    const int32_t cam = (lead->kx + fdiv8(-lead->vhs)) * 8 + imod(-lead->vhs, 8);
    left = placement(cam, ((int32_t)lead->w - 40) * 8, side);
  }
  if (!view_inside(&pa, left, side) || !view_inside(&pb, left, side)) return;
  build(v->work_ram, &pa, 0U, left);
  build(v->work_ram, &pb, 1U, left);
  if (!windows_cover(&pa, 0U, left, side) || !windows_cover(&pb, 1U, left, side)) return;
  name[7] = hx[((scene - 1U) >> 4) & 15U];
  name[8] = hx[(scene - 1U) & 15U];
  (void)render->scene(name, 9U);
  (void)render->view_left((uint32_t)left, (uint32_t)side);
  for (k = 0U; k < 2U; ++k)
    for (s2 = 0U; s2 < 2U; ++s2) (void)render->scenery_window(k, win_x0[k][s2], win_y0[k], WC, WR, win[k][s2]);
}

static int provider_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && host->platform_features != NULL ? 0 : 1;
}

static void provider_phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) { st.options = 0U; st.hold = 0U; st.prev_hp = 0xFFFFU; st.carry = 0U; st.fire = 0U; st.toast = 0U; st.toast_msg = 0U; }
  else if (host->phase == SEGA_MOD_PHASE_INPUT) intercept(host);
  else if (host->phase == SEGA_MOD_PHASE_POST_INPUT) post_input(host);
  else if (host->phase == SEGA_MOD_PHASE_FRAME_END) assist(host);
  else if (host->phase == SEGA_MOD_PHASE_RENDER) provider_render(host);
}

static int provider_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  const uint32_t v[7] = {st.options, st.hold, st.prev_hp, st.carry, st.fire, st.toast, st.toast_msg};
  uint32_t i;
  (void)state;
  if (cap < 28U) return 1;
  for (i = 0U; i < 28U; ++i) out[i] = (uint8_t)(v[i / 4U] >> (24U - 8U * (i % 4U)));
  *len = 28U;
  return 0;
}

static int provider_load(void *state, const uint8_t *in, uint32_t len) {
  uint32_t v[7], i;
  (void)state;
  if (len != 28U) return 1;
  for (i = 0U; i < 7U; ++i) v[i] = ((uint32_t)in[4U * i] << 24U) | ((uint32_t)in[4U * i + 1U] << 16U) | ((uint32_t)in[4U * i + 2U] << 8U) | (uint32_t)in[4U * i + 3U];
  if (v[0] > 7U || v[1] > HOLD_FRAMES + 1U || (v[2] > 999U && v[2] != 0xFFFFU) || v[3] > 1U || v[4] > 1U || v[5] > TOAST_FRAMES || v[6] > 7U) return 1;
  st.options = v[0]; st.hold = v[1]; st.prev_hp = v[2]; st.carry = v[3]; st.fire = v[4]; st.toast = v[5]; st.toast_msg = v[6];
  return 0;
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 1U, SEGA_MOD_PLATFORM, "beyond-oasis-enhanced", 1U, provider_init, provider_phase, NULL, provider_save, provider_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &st;
  return &provider;
}
