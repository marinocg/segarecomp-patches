"""Earthworm Jim Special Edition Widescreen (patches/sega-cd/earthworm-jim-se/widescreen): the provider's contract on an INVENTED level (no disc, no BIOS, no game data), through a mock Sega CD
ABI 2 minor 8 host. The map, block table and name table are generated here from arithmetic patterns and only have the shape the provider documents; every word of the submitted window is
compared with this file's own model of the level.

Needs SEGARECOMP_SDK_DIR (a product `platforms` directory that has the `frame.sub_ram` capability, product ADR 0405) and a C compiler; skipped otherwise."""
import os, pathlib, shutil, struct, subprocess, tempfile, unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
PROVIDER = ROOT / "patches/sega-cd/earthworm-jim-se/widescreen/src/provider.c"
SDK, CC = os.environ.get("SEGARECOMP_SDK_DIR"), os.environ.get("SEGARECOMP_CC", "cc")
HEADER = pathlib.Path(SDK or "") / "sega-cd/sdk/segarecomp_mod_scd.h"
READY = bool(SDK) and HEADER.is_file() and "SEGA_SCD_SPACE_SUB_WORD_RAM" in HEADER.read_text() and shutil.which(CC)

W, H = 100, 40                    # the invented map, in 16 px blocks
CAM_X, CAM_Y = 341, 130
DEFS = 0x1000                     # offset of the block table in Word RAM
SIDE = 53

HARNESS = r'''
#include <segarecomp_mod_scd.h>
#include <stdio.h>
#include <stdlib.h>
static uint8_t prg[524288], word[262144], vram[65536];
static SegaGenesisFrameLine lines[224];
static SegaModHost host; static SegaCdFeatures features; static SegaGenesisRenderApi api; static SegaGenesisFrameView view; static SegaGenesisVdpHelpers helpers;
static int mread(uint32_t space, uint32_t off, uint32_t w, uint32_t *v) {
  const uint8_t *m = space == SEGA_SCD_SPACE_SUB_PRG_RAM ? prg : space == SEGA_SCD_SPACE_SUB_WORD_RAM ? word : NULL;
  uint32_t i, x = 0;
  if (m == NULL || w != 2U || (off & 1U) != 0U) { printf("FAULT read\n"); return SEGA_MOD_E_RANGE; }
  if (space == SEGA_SCD_SPACE_SUB_PRG_RAM && (off < 0x20000U || off + w > 0x2B000U)) { printf("FAULT undeclared\n"); return SEGA_MOD_E_RANGE; }
  for (i = 0; i < w; ++i) x = x << 8 | m[off + i];
  *v = x; return SEGA_MOD_OK; }
static int mwrite(uint32_t s, uint32_t o, uint32_t w, uint32_t v) { (void)s; (void)o; (void)w; (void)v; printf("FAULT write\n"); return SEGA_MOD_E_READONLY; }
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
static void slurp(const char *name, void *p, size_t n) { FILE *f = fopen(name, "rb"); if (f == NULL || fread(p, 1, n, f) != n) { printf("FAULT input\n"); exit(2); } fclose(f); }
const SegaModProvider *segarecomp_mod_provider(void **state_out);
int main(void) {
  const SegaModProvider *p;
  slurp("prg.bin", prg, sizeof prg); slurp("word.bin", word, sizeof word); slurp("vram.bin", vram, sizeof vram); slurp("lines.bin", lines, sizeof lines);
  host.size = sizeof host; host.abi_major = 2; host.abi_minor = 8; host.platform = SEGA_MOD_PLATFORM; host.platform_features = &features; host.platform_features_size = sizeof features;
  host.read = mread; host.write = mwrite; host.phase = SEGA_MOD_PHASE_RENDER;
  features.size = sizeof features; features.render = &api; features.frame = &view; features.vdp = &helpers;
  api.size = sizeof api; api.scene = a_scene; api.scenery_window = a_window; api.scenery_row_origin = a_origin; api.decline = a_decline; api.view_left = a_left; api.view_bound = a_bound;
  api.overlay_rect = a_rect; api.suppress_sprites = a_suppress; api.scenery_column_scroll = a_columns; api.scenery_approximate = a_approx;
  helpers.size = sizeof helpers; helpers.read_hscroll = h_hscroll; helpers.read_vscroll = h_vscroll; helpers.vscroll_is_per_column = h_percol;
  view.size = sizeof view; view.width = 320; view.height = 224; view.side = 53; view.vram = vram; view.lines = lines; view.line_count = 224;
  p = segarecomp_mod_provider(NULL);
  p->phase(NULL, &host);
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


def machine(cam_x=CAM_X, cam_y=CAM_Y, mask=False, spoil=False, reg18=0x9C):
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
        subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic", f"-I{sdk / 'sdk'}", f"-I{sdk / 'sega-cd/sdk'}", f"-I{sdk / 'genesis/sdk'}", str(cls.tmp / "host.c"), str(PROVIDER),
                        "-o", str(cls.tmp / "host")], check=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_frame(self, **kw):
        for name, data in machine(**kw).items():
            (self.tmp / name).write_bytes(data)
        out = subprocess.run([str(self.tmp / "host")], cwd=self.tmp, check=True, capture_output=True, text=True).stdout.splitlines()
        self.assertFalse([line for line in out if line.startswith("FAULT")])
        return {line.split()[0]: line.split()[1:] for line in out}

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


if __name__ == "__main__":
    unittest.main()
