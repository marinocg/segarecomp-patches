"""Earthworm Jim Special Edition Widescreen (patches/sega-cd/earthworm-jim-se/widescreen): the provider's contract on an INVENTED level (no disc, no BIOS, no game data), through a mock Sega CD
ABI 2 minor 8 host. The map, block table and name table are generated here from arithmetic patterns and only have the shape the provider documents; every word of the submitted window is
compared with this file's own model of the level.

Needs SEGARECOMP_SDK_DIR (a product `platforms` directory that has the `frame.sub_ram` capability, product ADR 0405) and a C compiler; skipped otherwise."""
import os, pathlib, shutil, struct, subprocess, tempfile, tomllib, unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
PROVIDER = ROOT / "patches/sega-cd/earthworm-jim-se/widescreen/src/provider.c"
SDK, CC = os.environ.get("SEGARECOMP_SDK_DIR"), os.environ.get("SEGARECOMP_CC", "cc")
HEADER = pathlib.Path(SDK or "") / "sega-cd/sdk/segarecomp_mod_scd.h"
READY = bool(SDK) and HEADER.is_file() and "SEGA_SCD_SPACE_SUB_WORD_RAM" in HEADER.read_text() and shutil.which(CC)

W, H = 100, 40                    # the invented map, in 16 px blocks
CAM_X, CAM_Y = 341, 130
DEFS = 0x1000                     # offset of the block table in Word RAM
SIDE = 53
LEVEL, NO_DAMAGE, ENERGY, PAUSED, PROGRAM = 0x2A280, 0x2A298, 0x2F422, 0x2F624, 0x7A02
TITLE, CONTINUE = 0x87FE, 0x81BE
DOWN, RIGHT, B, C, A, START = 0x02, 0x08, 0x10, 0x20, 0x40, 0x80


def digits(text):
    return int.from_bytes(text.encode("ascii"), "big")


HARNESS = r'''
#include <segarecomp_mod_scd.h>
#include <stdio.h>
#include <stdlib.h>
static uint8_t prg[524288], word[262144], vram[65536];
static SegaGenesisFrameLine lines[224];
static SegaModHost host; static SegaCdFeatures features; static SegaGenesisRenderApi api; static SegaGenesisFrameView view; static SegaGenesisVdpHelpers helpers;
#include "ranges.h"
static int declared(uint32_t space, uint32_t off, uint32_t w, int writing) {
  size_t i;
  for (i = 0; i < sizeof k_ranges / sizeof k_ranges[0]; ++i)
    if (k_ranges[i].space == space && off >= k_ranges[i].offset && off + w <= k_ranges[i].offset + k_ranges[i].length && (!writing || k_ranges[i].write)) return 1;
  return 0; }
static int mread(uint32_t space, uint32_t off, uint32_t w, uint32_t *v) {
  const uint8_t *m = space == SEGA_SCD_SPACE_SUB_PRG_RAM ? prg : space == SEGA_SCD_SPACE_SUB_WORD_RAM ? word : NULL;
  uint32_t i, x = 0;
  if (m == NULL || (w != 1U && w != 2U && w != 4U) || (w > 1U && (off & 1U) != 0U)) { printf("FAULT read\n"); return SEGA_MOD_E_RANGE; }
  if (!declared(space, off, w, 0)) { printf("FAULT undeclared\n"); return SEGA_MOD_E_RANGE; }
  for (i = 0; i < w; ++i) x = x << 8 | m[off + i];
  *v = x; return SEGA_MOD_OK; }
static int mwrite(uint32_t s, uint32_t o, uint32_t w, uint32_t v) {
  uint32_t i;
  if (s != SEGA_SCD_SPACE_SUB_PRG_RAM || !declared(s, o, w, 1)) { printf("FAULT write\n"); return SEGA_MOD_E_READONLY; }
  for (i = 0; i < w; ++i) prg[o + i] = (uint8_t)(v >> (8U * (w - 1U - i)));
  printf("write %u %u %u\n", o, w, v); return 0; }
static uint32_t g_pad;
static int a_get(uint32_t port, uint32_t *b) { (void)port; *b = g_pad; return 0; }
static int a_set(uint32_t port, uint32_t b) { (void)port; printf("pad %u\n", b); return 0; }
static int a_layer(uint32_t i, uint32_t anchor, uint32_t ref, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) { (void)i; (void)z; printf("layer %u %u %d %d %u %u\n", anchor, ref, dx, dy, w, h); return 0; }
static int a_target(uint32_t i) { (void)i; return 0; }
static int a_bitmap(int32_t x, int32_t y, uint32_t w, uint32_t h, const uint8_t *p, uint32_t stride) { (void)x; (void)y; (void)w; (void)h; (void)p; (void)stride; return 0; }
static int h_cram(const uint8_t c[128], unsigned index, uint8_t rgb[3]) { (void)c; rgb[0] = rgb[1] = rgb[2] = (uint8_t)index; return 0; }
static int a_scene(const char *id, uint32_t n) { printf("scene %.*s\n", (int)n, id); return 0; }
static int a_window(uint32_t plane, int32_t x0, int32_t y0, uint32_t cols, uint32_t rows, const uint16_t *w) {
  uint32_t i; printf("window %u %d %d %u %u", plane, x0, y0, cols, rows); for (i = 0; i < cols * rows; ++i) printf(" %u", w[i]); printf("\n"); return 0; }
static int a_origin(uint32_t p, const int16_t *d, uint32_t rows, uint32_t bytes) { (void)bytes; printf("origin %u %u %d %d\n", p, rows, d[0], d[rows - 1]); return 0; }
static int a_decline(uint32_t c, uint32_t r) { printf("decline %u %u\n", c, r); return 0; }
static int a_left(uint32_t l, uint32_t m) { printf("view_left %u %u\n", l, m); return 0; }
static int a_bound(uint32_t c) { printf("view_bound %u\n", c); return 0; }
static int a_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) { (void)x; (void)y; (void)w; (void)h; printf("rect %u\n", c); return 0; }
static int a_suppress(const uint8_t *e, uint32_t n) { uint32_t i; printf("suppress"); for (i = 0; i < n; ++i) printf(" %u", e[i]); printf("\n"); return 0; }
static int a_columns(uint32_t p, int32_t first, const int16_t *v, uint32_t n) { uint32_t i; printf("columns %u %d %u", p, first, n); for (i = 0; i < n; ++i) printf(" %d", v[i]); printf("\n"); return 0; }
static int a_approx(uint32_t p, const uint8_t *m, uint32_t r, uint32_t b) { (void)m; (void)b; printf("approximate %u %u\n", p, r); return 0; }
static int h_hscroll(const uint8_t v[65536], const uint16_t r[24], unsigned plane, unsigned line, int32_t *out) {
  const unsigned at = ((unsigned)(r[13] & 0x3FU) << 10) + ((r[11] & 3U) == 3U ? line * 4U : 0U) + plane * 2U;
  *out = (int32_t)(((v[at] << 8 | v[at + 1U]) & 0x3FF) ^ 0x200) - 0x200; return 0; }
static int h_vscroll(const uint8_t s[80], const uint16_t r[24], unsigned plane, unsigned col, int32_t *out) {
  const unsigned at = ((r[11] & 4U) != 0U ? (col / 2U) * 4U : 0U) + plane * 2U; *out = (s[at] << 8 | s[at + 1U]) & 0x3FF; return 0; }
static int h_percol(const uint16_t r[24]) { return (r[11] & 4U) != 0U; }
static int a_vsprites(const GenesisVirtualSpriteSet *s) {
  uint32_t i, j, lit = 0;
  for (i = 0; i < s->count; ++i)
    for (j = 0; j < 16U * 32U; ++j) { const uint8_t two = s->authored_vram[s->sprites[i].tile_index * 32U + j]; lit += ((two >> 4) != 0) + ((two & 15) != 0); }
  printf("art %u %u %u", s->space, s->count, lit); for (i = 0; i < s->count; ++i) printf(" %d,%d", s->sprites[i].x, s->sprites[i].y); printf("\n"); return 0; }
static void slurp(const char *name, void *p, size_t n) { FILE *f = fopen(name, "rb"); if (f == NULL || fread(p, 1, n, f) != n) { printf("FAULT input\n"); exit(2); } fclose(f); }
const SegaModProvider *segarecomp_mod_provider(void **state_out);
int main(void) {
  const SegaModProvider *p;
  slurp("prg.bin", prg, sizeof prg); slurp("word.bin", word, sizeof word); slurp("vram.bin", vram, sizeof vram); slurp("lines.bin", lines, sizeof lines);
  host.size = sizeof host; host.abi_major = 2; host.abi_minor = 8; host.platform = SEGA_MOD_PLATFORM; host.platform_features = &features; host.platform_features_size = sizeof features;
  host.read = mread; host.write = mwrite; host.phase = SEGA_MOD_PHASE_RENDER;
  features.size = sizeof features; features.render = &api; features.frame = &view; features.vdp = &helpers;
  api.size = sizeof api; api.scene = a_scene; api.scenery_window = a_window; api.scenery_row_origin = a_origin; api.decline = a_decline; api.view_left = a_left; api.view_bound = a_bound;
  api.virtual_sprites = a_vsprites;
  host.input_get = a_get; host.input_set = a_set; api.overlay_layer_bitmap = a_layer; api.overlay_target = a_target; api.overlay_bitmap = a_bitmap; helpers.cram_rgb = h_cram;
  api.overlay_rect = a_rect; api.suppress_sprites = a_suppress; api.scenery_column_scroll = a_columns; api.scenery_approximate = a_approx;
  helpers.size = sizeof helpers; helpers.read_hscroll = h_hscroll; helpers.read_vscroll = h_vscroll; helpers.vscroll_is_per_column = h_percol;
  view.size = sizeof view; view.width = 320; view.height = 224; view.side = 53; view.vram = vram; view.lines = lines; view.line_count = 224;
  {
    void *state = NULL;
    static uint8_t saved[1024];
    uint32_t saved_len = 0;
    char op[16];
    unsigned a, b, c;
    FILE *script = fopen("script.txt", "r");
    p = segarecomp_mod_provider(&state);
    if (script == NULL) return 2;
    while (fscanf(script, "%15s %u %u %u", op, &a, &b, &c) == 4) {
      printf("op %s\n", op);
      if (op[0] == 'i') { g_pad = a; host.phase = SEGA_MOD_PHASE_INPUT; }
      else if (op[0] == 'p' && op[1] == 'o' && op[2] == 's') host.phase = SEGA_MOD_PHASE_POST_INPUT;
      else if (op[0] == 'p') { uint32_t i; for (i = 0; i < b; ++i) prg[a + i] = (uint8_t)(c >> (8U * (b - 1U - i))); continue; }
      else if (op[0] == 'r' && op[2] == 'n') host.phase = SEGA_MOD_PHASE_RENDER;
      else if (op[0] == 'r') host.phase = SEGA_MOD_PHASE_RESET;
      else if (op[0] == 's') { if (p->save_state(state, saved, sizeof saved, &saved_len) != 0) printf("FAULT save\n"); continue; }
      else if (op[0] == 'l') { if (p->load_state(state, saved, saved_len) != 0) printf("FAULT load\n"); continue; }
      p->phase(state, &host);
    }
    fclose(script);
  }
  return 0;
}
'''


def block(bx, by):
    return ((bx * 7 + by * 13) % 61) * 8


def word_at(offset):
    return 0x0100 + offset // 2 % 0x600


def cell(cx, cy):
    if not (0 <= cx < 2 * W and 0 <= cy < 2 * H):
        return 0
    return word_at(block(cx // 2, cy // 2) + ((cy & 1) * 2 + (cx & 1)) * 2)


def machine(cam_x=CAM_X, cam_y=CAM_Y, mask=False, spoil=False, reg18=0x9C, status=False):
    prg, word, vram, lines = bytearray(524288), bytearray(262144), bytearray(65536), bytearray()
    for by in range(H):
        for bx in range(W):
            struct.pack_into(">H", prg, 0x20000 + by * 2 * W + bx * 2, block(bx, by))
    for off in range(0, 61 * 8, 2):
        struct.pack_into(">H", word, DEFS + off, word_at(off))
    for at, value in ((0x2A25A, 2 * W), (0x2A25C, W), (0x2A260, H), (0x2A264, cam_x), (0x2A266, cam_y)):
        struct.pack_into(">H", prg, at, value)
    struct.pack_into(">I", prg, 0x2A2AC, 0x80000 + DEFS)
    for py in range(cam_y // 8, cam_y // 8 + 29):
        for px in range(cam_x // 8, cam_x // 8 + 41):
            struct.pack_into(">H", vram, 0xC000 + ((py % 32) * 64 + px % 64) * 2, 0x7FF if spoil else cell(px, py))
    struct.pack_into(">H", vram, 0xF000, -cam_x & 0x3FF)
    if mask:   # seven 16 x 32 priority sprites down the left edge, after one ordinary sprite
        entries = [(200, 0x05, 0x0001, 300)] + [(128 + 32 * i, 0x07, 0xE6BC, 128) for i in range(7)]
        for i, (y, size, attr, x) in enumerate(entries):
            struct.pack_into(">HBBHH", vram, 0xF400 + 8 * i, y, size, i + 1 if i + 1 < len(entries) else 0, attr, x)
    if status:   # one status figure (top left) after nothing else
        struct.pack_into(">HBBHH", vram, 0xF400, 128 + 20, 0x09, 0, 0xE68C, 128 + 16)
    regs = [0] * 24
    regs[1], regs[2], regs[5], regs[12], regs[13], regs[16], regs[18] = 0x64, 0x30, 0x7A, 0x81, 0x3C, 0x01, reg18
    vsram = struct.pack(">H", cam_y & 0xFF).ljust(80, b"\0")
    for _ in range(224):
        lines += struct.pack("<24H", *regs) + bytes(128) + vsram
    return {"prg.bin": prg, "word.bin": word, "vram.bin": vram, "lines.bin": lines}


@unittest.skipUnless(READY, "SEGARECOMP_SDK_DIR with frame.sub_ram and a C compiler are needed")
class Provider(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "host.c").write_text(HARNESS)
        sdk = pathlib.Path(SDK)
        manifest = tomllib.loads((PROVIDER.parent.parent / "mod.toml").read_text())
        spaces = {"sub.prg_ram": "SEGA_SCD_SPACE_SUB_PRG_RAM", "sub.word_ram": "SEGA_SCD_SPACE_SUB_WORD_RAM"}
        (cls.tmp / "ranges.h").write_text("static const struct { uint32_t space, offset, length; int write; } k_ranges[] = {%s};\n" % ", ".join(
            "{%s, %dU, %dU, %d}" % (spaces[m["space"]], m["offset"], m["length"], m["access"] == "read-write") for m in manifest["memory"]))
        subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic", f"-I{sdk / 'sdk'}", f"-I{sdk / 'sega-cd/sdk'}", f"-I{sdk / 'genesis/sdk'}", str(cls.tmp / "host.c"), str(PROVIDER), str(PROVIDER.parent / "art.c"),
                        "-o", str(cls.tmp / "host")], check=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, script, **kw):
        data = machine(**kw)
        for name, content in data.items():
            (self.tmp / name).write_bytes(content)
        (self.tmp / "script.txt").write_text("".join(" ".join(map(str, (list(step) + [0, 0, 0])[:4])) + "\n" for step in script))
        out = subprocess.run([str(self.tmp / "host")], cwd=self.tmp, check=True, capture_output=True, text=True).stdout.splitlines()
        self.assertFalse([line for line in out if line.startswith("FAULT")])
        return out

    def run_frame(self, **kw):
        return {line.split()[0]: line.split()[1:] for line in self.run_script([("render",)], **kw)}

    def check_window(self, out, cam_x, cam_y):
        plane, x0, y0, cols, rows, *words = map(int, out["window"])
        self.assertEqual(plane, 0)
        hs = ((-cam_x & 0x3FF) ^ 0x200) - 0x200
        left = int(out["view_left"][0])
        self.assertLessEqual(x0, (-left - hs) // 8)
        self.assertGreaterEqual(x0 + cols - 1, (319 + 2 * SIDE - left - hs) // 8)
        shift_x, shift_y = (cam_x + hs) // 8, (cam_y - (cam_y & 0xFF)) // 8
        for r in range(rows):
            for c in range(cols):
                self.assertEqual(words[r * cols + c], cell(x0 + c + shift_x, y0 + r + shift_y), (c, r))

    def test_margins_are_the_level(self):
        out = self.run_frame()
        self.assertNotIn("decline", out)
        self.assertEqual(out["view_left"], [str(SIDE), str(SIDE)])
        self.check_window(out, CAM_X, CAM_Y)

    def test_view_stops_at_the_first_column(self):
        out = self.run_frame(cam_x=20)
        self.assertEqual(out["view_left"], ["20", str(SIDE)])
        self.check_window(out, 20, CAM_Y)

    def test_a_picture_the_level_does_not_explain_is_declined(self):
        out = self.run_frame(spoil=True)
        self.assertIn("decline", out)
        self.assertNotIn("window", out)

    def test_a_window_on_the_picture_is_declined(self):
        self.assertIn("decline", self.run_frame(reg18=0x04))

    def test_the_mask_column_is_left_out_only_when_whole(self):
        out = self.run_frame(mask=True)
        self.assertEqual(out["suppress"], [str(i) for i in range(1, 8)])
        self.assertIn("rect", out)
        self.assertNotIn("suppress", self.run_frame())

    def test_status_figures_move_to_the_ends_of_the_view(self):
        out = self.run_script([("render",)], status=True)
        self.assertIn("layer 0 1 16 20 24 16", out)
        self.assertIn("suppress 0", out)

    def art(self, script, **kw):
        return [line.split()[1:] for line in self.run_script(script, **kw) if line.startswith("art ")]

    def test_an_asteroid_level_has_art_on_both_sides_of_a_centred_picture(self):
        script = [("poke", LEVEL, 1, 16), ("render",)]
        out = self.run_script(script, cam_x=20)                                  # a level that would otherwise sit off centre at its first column
        self.assertIn("view_left %d %d" % (SIDE, SIDE), out)
        (space, count, lit, *at), = self.art(script)
        self.assertEqual(space, "1")
        self.assertEqual({int(a.split(",")[0]) for a in at}, {-64, -32, 320, 352})
        self.assertGreater(int(lit), 20000)
        (_, _, cut, *_), = self.art(script, status=True)                         # the status figure that moves into the margin is the package's own drawing: it cuts nothing
        self.assertEqual(cut, lit)

    def test_only_the_named_levels_have_art_and_it_can_be_turned_off(self):
        self.assertFalse(self.art([("render",)]))
        pause = [("input", START), ("post",), ("poke", PAUSED, 1, 0xFF), ("input", 0), ("post",)]
        off = [("input", DOWN), ("input", 0)] * 8 + [("input", A), ("input", 0), ("poke", LEVEL, 1, 16), ("render",)]
        self.assertFalse(self.art(pause + off))

    def test_nothing_is_written_until_the_player_chooses(self):
        out = self.run_script([("poke", ENERGY, 4, digits("0050")), ("input", 0), ("post",), ("render",)] * 3)
        self.assertFalse([line for line in out if line.startswith(("write", "pad"))])

    def test_the_menu_opens_over_the_pause_and_options_write(self):
        pause = [("input", START), ("post",), ("poke", PAUSED, 1, 0xFF), ("input", 0), ("post",), ("render",)]
        down = [("input", DOWN), ("input", 0)]
        out = self.run_script([("poke", ENERGY, 4, digits("0050"))] + pause + down * 5 + [("input", A), ("save",), ("reset",), ("load",), ("input", 0), ("input", B),
                              ("poke", PAUSED, 1, 0), ("post",)])
        self.assertIn("pad 0", out)                                  # the paused game sees no button
        self.assertIn("pad %d" % START, out)                         # leaving the menu unpauses with the game's own button
        self.assertIn("write %d 1 255" % NO_DAMAGE, out)             # INVINCIBLE, kept across a save and load of the mod state

    def test_a_level_chosen_on_the_title_is_held(self):
        out = self.run_script([("poke", PROGRAM, 4, TITLE), ("input", C), ("input", 0), ("input", RIGHT), ("input", 0), ("input", A), ("input", 0), ("input", START), ("post",)])
        self.assertIn("write %d 1 1" % LEVEL, out)

    def test_go_to_level_answers_the_continue_screen(self):
        pause = [("input", START), ("post",), ("poke", PAUSED, 1, 0xFF), ("post",)]
        choose = [("input", DOWN), ("input", 0), ("input", RIGHT), ("input", 0), ("input", A)]
        leave = [("poke", PAUSED, 1, 0), ("post",), ("poke", PROGRAM, 4, CONTINUE), ("post",)] + [("input", 0), ("post",)] * 120
        out = self.run_script(pause + choose + leave)
        self.assertIn("write %d 1 1" % LEVEL, out)
        self.assertIn("write %d 2 %d" % (ENERGY, 0x3030), out)
        self.assertIn("pad %d" % RIGHT, out)
        self.assertIn("pad %d" % START, out)


if __name__ == "__main__":
    unittest.main()
