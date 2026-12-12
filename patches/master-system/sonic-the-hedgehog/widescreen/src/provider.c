/* Sonic the Hedgehog (Master System, 1991): authored widescreen, native C11 against the segarecomp Master System SDK (ABI 2 minor 7).
 *
 * Presentation only. The provider rebuilds the columns left and right of the native 256-pixel picture from the game's own level data:
 *   - the floor layout the game decompresses into work RAM ($C000-$CFFF, one byte per 32x32-pixel block, row stride = the floor width held at $D238);
 *   - the block mappings (16 tile bytes per block) and the per-block attribute byte (bit 7 = the tile priority bit), read from the user's own cartridge image through the declared `z80.rom` ranges;
 *   - the camera ($D25A, $D25D) and the camera limits ($D273-$D27A) from work RAM, and the exact frame's scroll from the host's frame view.
 * Every frame is self-verified before anything is served: the provider predicts every fully visible cell of the native picture from the same data and compares it with the name table the frame was
 * really drawn from. The alignment is the camera's own; only when that does not match exactly, a unique exact match one cell away (the work RAM copy is taken after the frame and may lead it by one
 * camera step) is taken, never a partial or ambiguous one. Only an exact match serves the widened world, apart from two
 * documented transitions of this game, each bounded and checked cell by cell (see `explained`); anything else (title, map, act tally, a scene this model does not describe, a camera it cannot place)
 * is declined with a stable reason,
 * and the host presents that frame without authored scenery. No guest state can be written: the API has no such entry. No ROM bytes are stored in this file.
 * Strict C11, the SDK include allowlist only. */
#include <segarecomp_mod_sms.h>

/* ---- work RAM (offsets from $C000) ---- */
#define RAM_LAYOUT 0x0000U     /* $C000: floor layout, one block id per byte */
#define RAM_LAYOUT_BYTES 4096U
#define RAM_FLOOR_WIDTH 0x1238U /* $D238: u16 floor width in blocks */
#define RAM_LEVEL 0x123EU      /* $D23E: level number */
#define RAM_BLOCK_MAP 0x124FU  /* $D24F: u16 block mappings pointer (bank 4 paged in slot 1) */
#define RAM_CAM_X 0x125AU      /* $D25A: u16 camera x (world x of the picture's column 0) */
#define RAM_CAM_Y 0x125DU      /* $D25D: u16 camera y */
#define RAM_LIMITS 0x1273U     /* $D273: u16 camera left, right, top, bottom limits */
#define RAM_ATTR_INDEX 0x12D4U /* $D2D4: index of the zone's block attribute table */

/* ---- cartridge image (byte offsets of this revision; declared in mod.toml) ---- */
#define ROM_ATTR_POINTERS 0x3A65U /* 8 little-endian pointers (bank 0) to the block attribute tables */
#define ROM_ATTR_COUNT 8U
#define ROM_ATTR_END 0x4000U
#define ROM_BLOCKS 0x10000U    /* block mappings of every zone (banks 4 and 5) */
#define ROM_BLOCKS_END 0x15580U
#define ROM_HEADERS 0x15580U   /* level header pointer table (36 entries), then the 37-byte level headers */
#define ROM_HEADERS_END 0x15AB4U
#define LEVELS 36U
#define SLOT1 0x4000U

#define LINES 192U
#define NAME_ROWS 28U
#define CELL_PRIORITY 0x1000U
#define LAG_CELLS 1             /* the camera in work RAM may lead the drawn frame by one cell at most (measured on every act: never more) */
#define RING_GROUPS_MAX 4U      /* collected rings the name table may still show (2x2 cells each) */
#define FLOWER_CELLS_MAX 16U    /* Green Hill flower cells the name table may show in another pose */
#define LIMIT 64U               /* mismatch walks stop counting here */

typedef struct Block {
  uint8_t known, priority;
  uint8_t tiles[16];
} Block;

typedef struct World {
  const SegaModHost *host;
  const uint8_t *ram;
  uint32_t width;   /* floor width in blocks */
  uint32_t blocks;  /* ROM offset of the zone's block mappings */
  uint32_t attrs;   /* ROM offset of the zone's attribute table */
  uint32_t attrs_end;
  int failed;       /* a cartridge read was refused or a table index left its range: nothing is served */
  Block cache[256];
} World;

static World g_world;
static uint16_t g_words[SEGA_SMS_SCENERY_WORDS_MAX];

static uint32_t u16(const uint8_t *ram, uint32_t at) { return (uint32_t)ram[at] | ((uint32_t)ram[at + 1U] << 8U); }
static int32_t floor_div8(int32_t v) { return v >= 0 ? v / 8 : -((-v + 7) / 8); }

static int rom_read(World *w, uint32_t offset, uint32_t width, uint32_t *value) {
  if (w->host->read(SEGA_SMS_SPACE_Z80_ROM, offset, width, value) != SEGA_MOD_OK) {
    w->failed = 1;
    return 0;
  }
  return 1;
}

/* The zone's block `id`: 16 tile bytes and the priority bit, read once per frame (the cache is cleared every render: no history). */
static const Block *block(World *w, uint32_t id) {
  Block *b = &w->cache[id & 255U];
  uint32_t i, v;
  if (b->known) return b;
  if (w->blocks + id * 16U + 16U > ROM_BLOCKS_END || w->attrs + id >= w->attrs_end) {
    w->failed = 1;
    return 0;
  }
  for (i = 0U; i < 16U; i += 2U) {
    if (!rom_read(w, w->blocks + id * 16U + i, 2U, &v)) return 0;
    b->tiles[i] = (uint8_t)(v & 0xFFU);
    b->tiles[i + 1U] = (uint8_t)(v >> 8U);
  }
  if (!rom_read(w, w->attrs + id, 1U, &v)) return 0;
  b->priority = (uint8_t)((v >> 7U) & 1U);
  b->known = 1U;
  return b;
}

/* The name-table word of world cell (cx, cy), or SEGA_SMS_CELL_UNAVAILABLE outside the floor. */
static uint32_t world_cell(World *w, int32_t cx, int32_t cy) {
  uint32_t bx, by, index;
  const Block *b;
  if (cx < 0 || cy < 0) return SEGA_SMS_CELL_UNAVAILABLE;
  bx = (uint32_t)cx >> 2U;
  by = (uint32_t)cy >> 2U;
  if (bx >= w->width) return SEGA_SMS_CELL_UNAVAILABLE;
  index = by * w->width + bx;
  if (index >= RAM_LAYOUT_BYTES) return SEGA_SMS_CELL_UNAVAILABLE;
  b = block(w, w->ram[RAM_LAYOUT + index]);
  if (b == 0) return SEGA_SMS_CELL_UNAVAILABLE;
  return (uint32_t)b->tiles[((uint32_t)cy & 3U) * 4U + ((uint32_t)cx & 3U)] | (b->priority ? CELL_PRIORITY : 0U);
}

static uint32_t table_word(const SegaSmsFrameView *fv, int32_t c, int32_t r) {
  const uint32_t at = (((uint32_t)fv->registers[2] & 0x0EU) << 10U) + ((((uint32_t)r % NAME_ROWS) * 32U + ((uint32_t)c & 31U)) * 2U);
  return ((uint32_t)fv->vram[at] | ((uint32_t)fv->vram[at + 1U] << 8U)) & 0x1FFFU;
}

/* The two name-table transitions of this game the model does not describe, measured on every act and special stage (private qualification, SEG-147-T014):
 *   ring:   a collected ring's four cells (patterns fc fd / fe ff, no flags) are still in the name table where the layout already holds the empty block (all four model cells 0): the game erases
 *           them a frame or two later. Explained only as the whole 2x2 group, at most RING_GROUPS_MAX groups.
 *   flower: Green Hill (levels 0-2) animates its flowers by rewriting name-table cells: a 2-cell row pair of the flower (f0 f1, e2 f2), its stem (2e 2f) or empty (0 0) shows another of those pairs
 *           than the layout's pose. Explained only as a whole pair whose shown AND model pairs are both flower pairs, at most FLOWER_CELLS_MAX cells.
 * Everything else (an unknown pattern, a pair split by an unrelated cell, a ring the layout still has, more than the bound) stays a mismatch. Margins always show the layout (the ring gone, the flower in
 * its layout pose): the transition is the native picture's, never invented in the margin. */
static int ring_cell(uint32_t word) { return word >= 0xFCU && word <= 0xFFU; }
static int flower_pair(uint32_t l, uint32_t r) { return (l == 0xF0U && r == 0xF1U) || (l == 0xE2U && r == 0xF2U) || (l == 0x2EU && r == 0x2FU) || (l == 0U && r == 0U); }
typedef struct Explain { uint32_t rings, flowers; } Explain;   /* explained cells so far */
static int explained(World *w, const SegaSmsFrameView *fv, int32_t c, int32_t r, int32_t ox, int32_t oy, uint32_t level, Explain *e) {
  const uint32_t shown = table_word(fv, c, r);
  if (ring_cell(shown)) {
    const int32_t gc = c - (int32_t)((shown - 0xFCU) & 1U), gr = r - (int32_t)((shown - 0xFCU) >> 1U);
    int32_t i;
    for (i = 0; i < 4; ++i)
      if (table_word(fv, gc + (i & 1), gr + (i >> 1)) != 0xFCU + (uint32_t)i || world_cell(w, gc + (i & 1) + ox, gr + (i >> 1) + oy) != 0U) return 0;
    return ++e->rings <= RING_GROUPS_MAX * 4U;   /* counted in cells: at most RING_GROUPS_MAX whole groups */
  }
  if (level <= 2U) {   /* the cell is the left or the right half of a pair whose shown and model halves are flower pairs, and they differ */
    int32_t a;
    for (a = c - 1; a <= c; ++a) {
      const uint32_t sl = table_word(fv, a, r), sr = table_word(fv, a + 1, r), ml = world_cell(w, a + ox, r + oy), mr = world_cell(w, a + 1 + ox, r + oy);
      if (w->failed) return 0;
      if (flower_pair(sl, sr) && flower_pair(ml, mr) && (sl != ml || sr != mr)) return ++e->flowers <= FLOWER_CELLS_MAX;
    }
  }
  return 0;
}

/* How many fully visible cells of the frame's name table does the world, placed at cell offset (ox, oy) from the unwrapped plane, fail to reproduce (after the documented transitions)? */
static uint32_t mismatches(World *w, const SegaSmsFrameView *fv, uint32_t h, uint32_t v, int32_t ox, int32_t oy, uint32_t level) {
  const int32_t c0 = floor_div8(8 + 7 - (int32_t)h), c1 = floor_div8(248 - (int32_t)h);
  const int32_t r0 = ((int32_t)v + 7) / 8, r1 = ((int32_t)v + (int32_t)LINES - 8) / 8;
  Explain e = {0U, 0U};
  int32_t c, r;
  uint32_t n = 0U;
  for (r = r0; r <= r1; ++r)
    for (c = c0; c <= c1; ++c) {
      const uint32_t want = world_cell(w, c + ox, r + oy);
      if (w->failed) return LIMIT;
      if (want != table_word(fv, c, r) && !explained(w, fv, c, r, ox, oy, level, &e) && ++n >= LIMIT) return n;
    }
  return w->failed ? LIMIT : n;
}

/* Every listed VRAM unit was drawn with the same bytes on every active line. */
static int units_stable(const SegaSmsFrameView *fv, uint32_t first, uint32_t count) {
  uint32_t u;
  if ((fv->flags & SEGA_SMS_FRAME_VRAM_STABLE) != 0U) return 1;
  if (fv->size < sizeof *fv || fv->vram_units == 0) return 0;
  for (u = first; u < first + count; ++u) if (fv->vram_units[u & 511U] != 0U) return 0;
  return 1;
}

/* One scenery window: plane columns px0..px1 (pixels, unwrapped) of every line. */
static int window(World *w, const SegaSmsWidescreenApi *ws, uint32_t v, int32_t px0, int32_t px1, int32_t ox, int32_t oy) {
  const int32_t x0 = floor_div8(px0), x1 = floor_div8(px1), y0 = (int32_t)v / 8, y1 = ((int32_t)v + (int32_t)LINES - 1) / 8;
  const uint32_t cols = (uint32_t)(x1 - x0 + 1), rows = (uint32_t)(y1 - y0 + 1);
  int32_t x, y;
  if (cols > 64U || rows > 64U || cols * rows > SEGA_SMS_SCENERY_WORDS_MAX) return 0;
  for (y = y0; y <= y1; ++y)
    for (x = x0; x <= x1; ++x) g_words[(uint32_t)(y - y0) * cols + (uint32_t)(x - x0)] = (uint16_t)world_cell(w, x + ox, y + oy);
  return !w->failed && ws->scenery_window(x0, y0, cols, rows, g_words) == SEGA_MOD_OK;
}

/* The level's own camera extent (left, right) from its header, used only when the header describes the level the RAM describes (same block mappings, attribute table and floor width); otherwise the
 * game's current limits. The current limits can be locked to one position (autoscroll, boss arenas): the static extent keeps the widened view on the level's real world. */
static void camera_extent(World *w, uint32_t level, uint32_t map, uint32_t attr_index, int32_t *left, int32_t *right) {
  uint32_t ptr, at, a, b, c, d, e, g;
  *left = (int32_t)u16(w->ram, RAM_LIMITS);
  *right = (int32_t)u16(w->ram, RAM_LIMITS + 2U);
  if (level >= LEVELS || !rom_read(w, ROM_HEADERS + level * 2U, 2U, &ptr)) return;
  at = ROM_HEADERS + ptr;
  if (ptr < LEVELS * 2U || at + 37U > ROM_HEADERS_END) return;
  if (!rom_read(w, at, 1U, &a) || !rom_read(w, at + 1U, 2U, &b) || !rom_read(w, at + 19U, 2U, &c) || !rom_read(w, at + 5U, 2U, &d) || !rom_read(w, at + 7U, 2U, &e)) return;
  if (a != attr_index || b != w->width || c != map - SLOT1 || d > e) return;
  g = u16(w->ram, RAM_CAM_X);
  if (g < d || g > e) return;   /* the camera outside the extent: not the header's level */
  *left = (int32_t)d;
  *right = (int32_t)e;
}

static const char *scene_name(uint32_t level) {
  static const char *const zones[6] = {"green-hill", "bridge", "jungle", "labyrinth", "scrap-brain", "sky-base"};
  static char token[24];
  const char *z;
  uint32_t n = 0U;
  if (level >= 28U && level <= 35U) return "special-stage";
  if (level >= 18U) return "other-level";
  z = zones[level / 3U];
  while (*z != '\0') token[n++] = *z++;
  token[n++] = '-';
  token[n++] = (char)('1' + level % 3U);
  token[n] = '\0';
  return token;
}

static uint32_t length_of(const char *s) {
  uint32_t n = 0U;
  while (s[n] != '\0') ++n;
  return n;
}

static void decline(const SegaSmsWidescreenApi *ws, const char *scene, uint32_t reason) {
  (void)ws->scene(scene, length_of(scene));
  (void)ws->decline(SEGA_SMS_COMPONENT_SCENERY | SEGA_SMS_COMPONENT_SPRITES, reason);
}


/* ---- HUD relocation (presentation only) ----
 * The game draws its HUD with hardware sprites at fixed places of the native picture: the ring and time counters in two sprite rows at the top left, the lives counter at the bottom left. On a served
 * frame the provider redraws those sprites, from this frame's own VRAM and line palettes, at the same inset from the edge of the WIDENED view, and covers their original pixels with what the native picture
 * would show without them. Only sprites whose place and pattern match the HUD layout move; a box with none of its key patterns (the ring icon or the time colon; the lives icon) stays as the game drew it.
 * The pixels follow the platform renderer's rules, line by line: the sprite table up to its 0xD0 terminator, the first 8 sprites of the line in table order (sprite y + 1 = first line, wrapping at 256),
 * 8x8 or 8x16 (R1 bit 1, the pattern pair from an even index), the pattern base (R6 bit 2), the 8-pixel left shift (R0 bit 3), the first opaque sprite in table order in front, background cells with the
 * priority bit and a non-zero colour in front of every sprite, the blanked left column showing the backdrop. A box stays where the game drew it whenever its provenance is not exact: a line of the box
 * with more than 8 sprites (removing the HUD would let the 9th appear), sprite zoom (R1 bit 0), R0/R1 sprite bits that change between lines, the vertical-scroll lock, or any unit it reads (the sprite
 * table, the patterns, the name table) written during the active display. Only pixels where the native picture shows a HUD sprite are covered: other sprites and the background stay untouched. */
#define HUD_BOXES 2U
#define HUD_W 40
#define HUD_H 32
#define SPRITE_PATTERNS_BASE 256U
#define SPRITES_PER_LINE 8U
typedef struct HudBox { int32_t x, y, w, h; uint32_t key[2]; } HudBox;
static const HudBox g_hud_box[HUD_BOXES] = {{16, 1, 40, 32, {166U, 176U}}, {16, 173, 32, 16, {160U, 160U}}};
static uint8_t g_erase[HUD_W * HUD_H * 4], g_moved[HUD_W * HUD_H * 4];

typedef struct Sprite { int32_t x, y; uint32_t tile; uint8_t hud; } Sprite;

static int hud_tile(uint32_t t) { return (t >= 128U && t <= 146U && (t & 1U) == 0U) || t == 160U || t == 162U || t == 164U || t == 166U || t == 168U || t == 176U; }

static int unit_ok(const SegaSmsFrameView *fv, uint32_t unit) { return units_stable(fv, unit & 511U, 1U); }

/* Colour index (0 = transparent) of pattern `pattern` at row `r`, column `c` (no flips). */
static uint32_t pattern_index(const uint8_t *vram, uint32_t pattern, uint32_t r, uint32_t c) {
  const uint8_t *row = &vram[((pattern & 511U) * 32U + r * 4U) & 0x3FFFU];
  const uint32_t bit = 7U - c;
  return ((row[0] >> bit) & 1U) | (((row[1] >> bit) & 1U) << 1U) | (((row[2] >> bit) & 1U) << 2U) | (((row[3] >> bit) & 1U) << 3U);
}

static uint32_t rgb_of(uint8_t cram) { return ((uint32_t)(cram & 3U) * 85U) | (((uint32_t)(cram >> 2U) & 3U) * 85U) << 8U | (((uint32_t)(cram >> 4U) & 3U) * 85U) << 16U; }

static void put(uint8_t *px, uint32_t rgb) {
  px[0] = (uint8_t)(rgb & 0xFFU);
  px[1] = (uint8_t)((rgb >> 8U) & 0xFFU);
  px[2] = (uint8_t)((rgb >> 16U) & 0xFFU);
  px[3] = 255U;
}

/* The background pixel of the native picture at (x, line), whether it hides sprites (priority and a non-zero colour), and whether its pattern unit is exact. */
static uint32_t background(const SegaSmsFrameView *fv, int32_t x, uint32_t line, int *over, int *ok) {
  const SegaSmsFrameLine *l = &fv->lines[line];
  const uint32_t table = ((uint32_t)fv->registers[2] & 0x0EU) << 10U;
  const uint32_t px = ((uint32_t)x - l->hscroll) & 255U, py = (line + l->vscroll) % (NAME_ROWS * 8U);
  const uint32_t at = table + ((py >> 3U) * 32U + (px >> 3U)) * 2U;
  const uint32_t word = (uint32_t)fv->vram[at] | ((uint32_t)fv->vram[at + 1U] << 8U);
  const uint32_t r = (word & 0x400U) ? 7U - (py & 7U) : py & 7U, c = (word & 0x200U) ? 7U - (px & 7U) : px & 7U;
  const uint32_t index = pattern_index(fv->vram, word, r, c);
  if (!unit_ok(fv, word & 511U)) *ok = 0;
  if ((l->flags & SEGA_SMS_LINE_LEFT_BLANK) != 0U && x < 8) {
    *over = 1;   /* the backdrop: no sprite shows there */
    return rgb_of(l->backdrop);
  }
  *over = (word & CELL_PRIORITY) != 0U && index != 0U;
  return rgb_of(l->cram[index + ((word & 0x800U) ? 16U : 0U)]);
}

/* One box: 1 = the layers were submitted, 0 = the box stays as drawn, -1 = the host refused a layer. */
static int hud_box(const SegaSmsWidescreenApi *ws, const SegaSmsFrameView *fv, const Sprite *sp, uint32_t n, uint32_t b, uint32_t tall, uint32_t base) {
  const HudBox *box = &g_hud_box[b];
  uint8_t sel[HUD_H][SPRITES_PER_LINE];
  uint32_t count[HUD_H], i;
  int icon = 0, ok = 1, x, y;
  for (i = 0U; i < n; ++i) {
    if (sp[i].hud != b + 1U) continue;
    if (sp[i].tile == box->key[0] || sp[i].tile == box->key[1]) icon = 1;
    if (!unit_ok(fv, base + sp[i].tile) || (tall == 16U && !unit_ok(fv, base + sp[i].tile + 1U))) return 0;
  }
  if (!icon) return 0;
  /* the renderer's per-line selection on every line of the box; a line with a 9th candidate keeps the box in place */
  for (y = 0; y < box->h; ++y) {
    const uint32_t line = (uint32_t)(box->y + y);
    count[y] = 0U;
    if ((fv->lines[line].flags & SEGA_SMS_LINE_VSCROLL_LOCK) != 0U) return 0;
    for (i = 0U; i < n; ++i) {
      if (((line - (uint32_t)(sp[i].y)) & 255U) >= tall) continue;
      if (count[y] == SPRITES_PER_LINE) return 0;
      sel[y][count[y]++] = (uint8_t)i;
    }
  }
  for (y = 0; y < box->h; ++y)
    for (x = 0; x < box->w; ++x) {
      const int32_t px = box->x + x;
      const uint32_t line = (uint32_t)(box->y + y);
      uint8_t *e = &g_erase[((uint32_t)y * (uint32_t)box->w + (uint32_t)x) * 4U], *m = &g_moved[((uint32_t)y * (uint32_t)box->w + (uint32_t)x) * 4U];
      int front = -1, cover = -1, own = -1, over;
      uint32_t cover_index = 0U, own_index = 0U, k, bg;
      e[0] = e[1] = e[2] = e[3] = 0U;
      m[0] = m[1] = m[2] = m[3] = 0U;
      for (k = 0U; k < count[y]; ++k) {
        const Sprite *s = &sp[sel[y][k]];
        const int32_t sx = px - s->x, sy = (int32_t)((line - (uint32_t)s->y) & 255U);
        uint32_t index, pattern;
        if (sx < 0 || sx >= 8) continue;
        pattern = base + (tall == 16U ? s->tile + (uint32_t)sy / 8U : s->tile);
        if (!unit_ok(fv, pattern)) ok = 0;
        index = pattern_index(fv->vram, pattern, (uint32_t)sy & 7U, (uint32_t)sx);
        if (index == 0U) continue;
        if (front < 0) front = (int)sel[y][k];
        if (s->hud == b + 1U) { if (own < 0) { own = (int)sel[y][k]; own_index = index; } }
        else if (cover < 0) { cover = (int)sel[y][k]; cover_index = index; }
      }
      if (own >= 0) put(m, rgb_of(fv->lines[line].cram[16U + own_index]));
      if (front < 0 || sp[front].hud != b + 1U) continue;   /* the native pixel is not the HUD's: untouched */
      bg = background(fv, px, line, &over, &ok);
      if (over) continue;   /* the background (or the blanked column) is in front: the HUD was not visible here */
      put(e, cover >= 0 ? rgb_of(fv->lines[line].cram[16U + cover_index]) : bg);
    }
  if (!ok) return 0;
  /* layer 2b+1 covers the original HUD on the picture, layer 2b+2 shows it at the edge of the widened view: both only with this frame's served scenery (the widened geometry) */
  if (ws->overlay_layer(2U * b + 1U, 0U, 0U, box->x, box->y, (uint32_t)box->w, (uint32_t)box->h, 0U | SEGA_SMS_LAYER_WITH_SCENERY) != SEGA_MOD_OK ||
      ws->overlay_bitmap(2U * b + 1U, 0, 0, (uint32_t)box->w, (uint32_t)box->h, g_erase, (uint32_t)box->w * 4U) != SEGA_MOD_OK ||
      ws->overlay_layer(2U * b + 2U, 0U, 1U, box->x, box->y, (uint32_t)box->w, (uint32_t)box->h, 1U | SEGA_SMS_LAYER_WITH_SCENERY) != SEGA_MOD_OK ||
      ws->overlay_bitmap(2U * b + 2U, 0, 0, (uint32_t)box->w, (uint32_t)box->h, g_moved, (uint32_t)box->w * 4U) != SEGA_MOD_OK)
    return -1;
  return 1;
}

static void hud(const SegaSmsWidescreenApi *ws, const SegaSmsFrameView *fv, int32_t left) {
  const uint8_t *vram = fv->vram, *reg = fv->registers;
  const uint32_t sat = ((uint32_t)reg[5] & 0x7EU) << 7U, base = (reg[6] & 4U) ? SPRITE_PATTERNS_BASE : 0U, tall = (reg[1] & 2U) ? 16U : 8U;
  const int32_t shift = (reg[0] & 8U) ? -8 : 0;
  Sprite sp[64];
  uint32_t n = 0U, b, i;
  if (left <= 0) return;   /* the picture sits at the view's left edge: the HUD already is where it would move */
  if ((reg[1] & 1U) != 0U || !units_stable(fv, sat >> 5U, 8U)) return;
  for (i = 0U; i < fv->height; ++i)
    if (((fv->lines[i].r1 ^ reg[1]) & 3U) != 0U || ((fv->lines[i].r0 ^ reg[0]) & 8U) != 0U) return;
  for (i = 0U; i < 64U && vram[sat + i] != 0xD0U; ++i) {
    sp[n].x = (int32_t)vram[sat + 128U + i * 2U] + shift;
    sp[n].y = (int32_t)(((uint32_t)vram[sat + i] + 1U) & 255U);   /* first line; the renderer wraps at 256 */
    sp[n].tile = vram[sat + 129U + i * 2U] & (tall == 16U ? 0xFEU : 0xFFU);
    sp[n].hud = 0U;
    ++n;
  }
  for (b = 0U; b < HUD_BOXES; ++b) {
    const HudBox *box = &g_hud_box[b];
    for (i = 0U; i < n; ++i) {
      const int32_t y = sp[i].y > 240 ? sp[i].y - 256 : sp[i].y;
      if (sp[i].hud == 0U && sp[i].x >= box->x && sp[i].x + 8 <= box->x + box->w && y >= box->y && y + (int32_t)tall <= box->y + box->h && hud_tile(sp[i].tile)) sp[i].hud = (uint8_t)(b + 1U);
    }
  }
  for (b = 0U; b < HUD_BOXES; ++b)
    if (hud_box(ws, fv, sp, n, b, tall, base) < 0) return;
}

static void render(const SegaModHost *host) {
  const SegaMasterSystemFeatures *f = (const SegaMasterSystemFeatures *)host->platform_features;
  const SegaSmsWidescreenApi *ws;
  const SegaSmsFrameView *fv;
  World *w = &g_world;
  uint32_t margin = 0U, h, v, i, level, map, attr_index, ptr, best;
  int32_t base_x, base_y, ox, oy, cam_left, lim_left, lim_right, soft_left, soft_right, soft_lo, soft_hi, lo, hi, left;
  const char *scene;
  if (f == NULL || f->size < sizeof *f || f->widescreen == NULL) return;
  ws = f->widescreen;
  fv = f->frame;
  if (fv == NULL || fv->work_ram == NULL || fv->vram == NULL || fv->registers == NULL || fv->lines == NULL) return; /* no exact frame: nothing authored */
  if (ws->view_margin(&margin) != SEGA_MOD_OK || margin == 0U || margin != fv->side) return;   /* Original or 4:3 */
  for (i = 0U; i < sizeof w->cache / sizeof w->cache[0]; ++i) w->cache[i].known = 0U;
  w->host = host;
  w->ram = fv->work_ram;
  w->failed = 0;
  level = w->ram[RAM_LEVEL];
  scene = scene_name(level);
  if (fv->height != LINES) { decline(ws, "other", SEGA_SMS_REASON_UNSUPPORTED_SCENE); return; }
  h = fv->lines[0].hscroll;
  v = fv->lines[0].vscroll;
  for (i = 0U; i < fv->height; ++i)
    if (fv->lines[i].hscroll != h || fv->lines[i].vscroll != v || (fv->lines[i].flags & SEGA_SMS_LINE_DISPLAY) == 0U) { decline(ws, "other", SEGA_SMS_REASON_BAD_SCROLL); return; }
  /* the name table must be the one every line was drawn from: its base register and its 56 units unchanged during the active display (palette writes are fine: colours are per line) */
  if ((fv->flags & SEGA_SMS_FRAME_REGISTERS_STABLE) == 0U || !units_stable(fv, ((uint32_t)fv->registers[2] & 0x0EU) << 5U, NAME_ROWS * 64U / 32U)) {
    decline(ws, scene, SEGA_SMS_REASON_BAD_STATE);
    return;
  }
  /* the zone's tables, from the game's own pointers; any value outside the declared ranges is not a level this provider describes */
  w->width = u16(w->ram, RAM_FLOOR_WIDTH);
  map = u16(w->ram, RAM_BLOCK_MAP);
  attr_index = w->ram[RAM_ATTR_INDEX];
  if (level > 35U || w->width == 0U || w->width > 256U || map < SLOT1 || ROM_BLOCKS + (map - SLOT1) >= ROM_BLOCKS_END || attr_index >= ROM_ATTR_COUNT) { decline(ws, "other", SEGA_SMS_REASON_UNSUPPORTED_SCENE); return; }
  w->blocks = ROM_BLOCKS + (map - SLOT1);
  if (!rom_read(w, ROM_ATTR_POINTERS + attr_index * 2U, 2U, &ptr) || ptr < ROM_ATTR_POINTERS + ROM_ATTR_COUNT * 2U || ptr >= ROM_ATTR_END) { decline(ws, "other", SEGA_SMS_REASON_UNSUPPORTED_SCENE); return; }
  w->attrs = ptr;
  w->attrs_end = ROM_ATTR_END;
  /* plane -> world, in cells: the game's camera implies (camx + hscroll, camy - vscroll); the name table must confirm it */
  base_x = floor_div8((int32_t)u16(w->ram, RAM_CAM_X) + (int32_t)h);
  base_y = floor_div8((int32_t)u16(w->ram, RAM_CAM_Y) - (int32_t)v);
  /* the alignment: the camera's own, when the name table matches it exactly; otherwise the work RAM copy (taken after the frame) may lead the drawn frame by one camera step, so exactly one of the
   * 8 alignments one cell away must match exactly (two or more: ambiguous, declined; none: declined). Never a search further away, never a partial match. */
  ox = base_x;
  oy = base_y;
  best = mismatches(w, fv, h, v, ox, oy, level);
  if (best != 0U && !w->failed) {
    uint32_t exact = 0U, m;
    int32_t k, j, fx = 0, fy = 0;
    for (j = -LAG_CELLS; j <= LAG_CELLS && !w->failed; ++j)
      for (k = -LAG_CELLS; k <= LAG_CELLS && !w->failed; ++k) {
        if (k == 0 && j == 0) continue;
        m = mismatches(w, fv, h, v, base_x + k, base_y + j, level);
        if (m == 0U) { ++exact; fx = base_x + k; fy = base_y + j; }
        else if (m < best) best = m;
      }
    if (exact == 1U) { ox = fx; oy = fy; best = 0U; }
    else if (exact > 1U) best = 1U;   /* ambiguous: reported as a mismatch */
  }
  if (w->failed) { decline(ws, scene, SEGA_SMS_REASON_BAD_STATE); return; }
  if (best != 0U) { decline(ws, best < LIMIT ? scene : "other", best < LIMIT ? SEGA_SMS_REASON_MISMATCH : SEGA_SMS_REASON_UNSUPPORTED_SCENE); return; }
  (void)ws->scene(scene, length_of(scene));
  /* placement. Hard limits: the act's whole camera extent (its level header, else the game's limits), never left: outside them the world is not the act's. Soft limits: the game's CURRENT camera limits
   * (equal to the extent in open play; locked at the end of an act, in boss arenas and during autoscroll). The picture is centred when the soft limits allow it, otherwise moved toward the side the game
   * shows (at a lock it moves to the right edge, so the widened view shows only what lies left of it). A lock narrower than the view whose left side the act's extent cannot fill is declined. */
  cam_left = ox * 8 - (int32_t)h;   /* world x of picture column 0 */
  camera_extent(w, level, map, attr_index, &lim_left, &lim_right);
  if (w->failed) { (void)ws->decline(SEGA_SMS_COMPONENT_SCENERY | SEGA_SMS_COMPONENT_SPRITES, SEGA_SMS_REASON_BAD_STATE); return; }
  soft_left = (int32_t)u16(w->ram, RAM_LIMITS);
  soft_right = (int32_t)u16(w->ram, RAM_LIMITS + 2U);
  if (lim_left > cam_left) lim_left = cam_left;   /* what the game shows is always inside the extent */
  if (lim_right < cam_left) lim_right = cam_left;
  if (soft_left < lim_left) soft_left = lim_left;   /* the soft limits lie inside the extent and around what the game shows */
  if (soft_left > cam_left) soft_left = cam_left;
  if (soft_right > lim_right) soft_right = lim_right;
  if (soft_right < cam_left) soft_right = cam_left;
  lo = 2 * (int32_t)margin - (lim_right - cam_left);
  hi = cam_left - lim_left;
  if (lo < 0) lo = 0;
  if (hi > 2 * (int32_t)margin) hi = 2 * (int32_t)margin;
  if (lo > hi) { decline(ws, scene, SEGA_SMS_REASON_UNSUPPORTED_SCENE); return; }   /* the act is narrower than the widened view */
  soft_lo = 2 * (int32_t)margin - (soft_right - cam_left);
  soft_hi = cam_left - soft_left;
  left = (int32_t)margin;
  if (soft_lo > soft_hi) left = soft_lo;   /* a lock narrower than the view: show what lies left of it */
  else {
    if (left < soft_lo) left = soft_lo;
    if (left > soft_hi) left = soft_hi;
  }
  if (left < lo) left = lo;
  if (left > hi) left = hi;
  /* a lock narrower than the view that the act's extent does not let the view cover from the left (the start of an autoscroll, a stage frozen at its left edge): the view would show the world
   * beyond the place where the game's own view stops. Declined: the original picture, never what lies past the lock. */
  if (soft_lo > soft_hi && left < soft_lo) { decline(ws, scene, SEGA_SMS_REASON_UNSUPPORTED_SCENE); return; }
  if (left != (int32_t)margin && ws->view_left((uint32_t)left, margin) != SEGA_MOD_OK) return;
  /* two windows: everything left of the picture plus its blanked column 0..7, and everything right of it (none when the picture sits at the view's right edge) */
  if (!window(w, ws, v, -left - (int32_t)h, 7 - (int32_t)h, ox, oy) || (left < 2 * (int32_t)margin && !window(w, ws, v, 256 - (int32_t)h, 255 + (2 * (int32_t)margin - left) - (int32_t)h, ox, oy))) {
    (void)ws->decline(SEGA_SMS_COMPONENT_SCENERY | SEGA_SMS_COMPONENT_SPRITES, w->failed ? SEGA_SMS_REASON_BAD_STATE : SEGA_SMS_REASON_UNSUPPORTED_SCENE);
    return;
  }
  hud(ws, fv, left);
}

static void phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RENDER) render(host);
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 7U, SEGA_MOD_PLATFORM, "sonic-sms-widescreen", 1U, NULL, phase, NULL, NULL, NULL, {NULL}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = NULL;
  return &provider;
}
