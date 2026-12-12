"""Sonic the Hedgehog (Master System) widescreen (patches/master-system/sonic-the-hedgehog/widescreen): the provider's placement and fail-closed rules on a FABRICATED level (no ROM, no game
data: a 16-block floor, invented block mappings, attribute bytes and one level header at the offsets the provider reads), through a mock ABI 2 minor 7 Master System host that serves cartridge
reads only in `render` and only inside one range declared by the project's mod.toml (anything else faults, as the product does).

Needs SEGARECOMP_SDK_DIR (the product's `platforms` directory, at a revision with ABI 2 minor 7 and the `z80.rom` space) and a C compiler; skipped otherwise."""
import os, pathlib, struct, subprocess, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

ROOT = pathlib.Path(__file__).resolve().parent.parent
PROJECT = ROOT / "patches/master-system/sonic-the-hedgehog/widescreen"
SDK, CC = os.environ.get("SEGARECOMP_SDK_DIR"), os.environ.get("SEGARECOMP_CC", "cc")


def sdk_has_rom_space():
    if not SDK: return False
    h = pathlib.Path(SDK) / "master-system/sdk/segarecomp_mod_sms.h"
    return h.is_file() and "SEGA_SMS_SPACE_Z80_ROM" in h.read_text()


HARNESS = r'''
#include <segarecomp_mod_sms.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[8192], vram[16384], regs[16], units[512], *rom; static uint32_t rom_size, margin, nr, ro[8], rl[8], fault, phase_now;
static SegaSmsFrameLine lines[192];
static int in_range(uint32_t off, uint32_t w) { uint32_t i; for (i = 0; i < nr; ++i) if (off >= ro[i] && off + w <= ro[i] + rl[i]) return 1; return 0; }
static int h_read(uint32_t space, uint32_t off, uint32_t w, uint32_t *v) {
  if (space != SEGA_SMS_SPACE_Z80_ROM || phase_now != SEGA_MOD_PHASE_RENDER || (w != 1U && w != 2U) || !in_range(off, w) || off + w > rom_size) { fault = 1; printf("fault read %u %u %u\n", space, off, w); return SEGA_MOD_E_RANGE; }
  *v = w == 1U ? rom[off] : (uint32_t)rom[off] | ((uint32_t)rom[off + 1U] << 8U); return 0; }
static int h_write(uint32_t s, uint32_t o, uint32_t w, uint32_t v) { (void)s; (void)o; (void)w; (void)v; fault = 1; printf("fault write\n"); return SEGA_MOD_E_RANGE; }
static void h_log(const char *s, uint32_t n) { printf("log %.*s\n", (int)n, s); }
static int a_margin(uint32_t *m) { *m = margin; return 0; }
static int a_left(uint32_t l, uint32_t m) { printf("view_left %u %u\n", l, m); return 0; }
static int a_window(int32_t x0, int32_t y0, uint32_t cols, uint32_t rows, const uint16_t *w) { uint32_t i; if (cols == 0U || rows == 0U || cols > 64U || rows > 64U || cols * rows > 4096U) { fault = 1; printf("fault window\n"); return SEGA_MOD_E_RANGE; } printf("window %d %d %u %u", x0, y0, cols, rows); for (i = 0; i < cols * rows; ++i) printf(" %x", w[i]); printf("\n"); return 0; }
static int a_decline(uint32_t c, uint32_t r) { printf("decline %u %u\n", c, r); return 0; }
static int a_scene(const char *s, uint32_t n) { printf("scene %.*s\n", (int)n, s); return 0; }
static int a_layer(uint32_t i, uint32_t a, uint32_t r, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) { printf("layer %u %u %u %d %d %u %u %u\n", i, a, r, dx, dy, w, h, z); return 0; }
static int a_bitmap(uint32_t i, int32_t x, int32_t y, uint32_t w, uint32_t h, const uint8_t *rgba, uint32_t stride) { uint32_t r, c; printf("bitmap %u %d %d %u %u ", i, x, y, w, h); for (r = 0; r < h; ++r) for (c = 0; c < w * 4U; ++c) printf("%02x", rgba[r * stride + c]); printf("\n"); return 0; }
static uint32_t rd32(FILE *f) { uint8_t b[4]; if (fread(b, 1, 4, f) != 4) exit(2); return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24); }
int main(int argc, char **argv) {
  SegaModHost host; SegaMasterSystemFeatures feat; SegaSmsWidescreenApi api; SegaSmsFrameView view; void *state = NULL; uint32_t i, ph, view_flags;
  const SegaModProvider *p = segarecomp_mod_provider(&state);
  FILE *f = fopen(argv[1], "rb"); (void)argc;
  if (f == NULL || fread(ram, 1, sizeof ram, f) != sizeof ram || fread(vram, 1, sizeof vram, f) != sizeof vram || fread(lines, 1, sizeof lines, f) != sizeof lines) return 2;
  rom_size = rd32(f); rom = malloc(rom_size); if (rom == NULL || fread(rom, 1, rom_size, f) != rom_size) return 2;
  margin = rd32(f); nr = rd32(f); for (i = 0; i < nr && i < 8; ++i) { ro[i] = rd32(f); rl[i] = rd32(f); }
  if (fread(regs, 1, sizeof regs, f) != sizeof regs) return 2;
  view_flags = rd32(f);
  if (fread(units, 1, sizeof units, f) != sizeof units) return 2;
  fclose(f);
  memset(&api, 0, sizeof api); api.size = sizeof api; api.scenery_window = a_window; api.view_margin = a_margin; api.view_left = a_left; api.decline = a_decline; api.scene = a_scene; api.overlay_layer = a_layer; api.overlay_bitmap = a_bitmap;
  memset(&view, 0, sizeof view); view.size = sizeof view; view.width = 256; view.height = 192; view.side = margin; view.vram = vram; view.registers = regs; view.lines = lines; view.work_ram = ram; view.flags = view_flags; view.vram_units = units;
  view.requested = SEGA_SMS_COMPONENT_SCENERY | SEGA_SMS_COMPONENT_SPRITES;
  memset(&feat, 0, sizeof feat); feat.size = sizeof feat; feat.work_ram_bytes = 8192; feat.vram_bytes = 16384; feat.cram_bytes = 32; feat.mapper = SEGA_SMS_MAPPER_SEGA; feat.widescreen = &api; feat.frame = &view;
  memset(&host, 0, sizeof host); host.size = sizeof host; host.abi_major = 2; host.abi_minor = 7; host.platform = SEGA_MOD_PLATFORM; host.platform_features = &feat; host.platform_features_size = sizeof feat;
  host.log = h_log; host.read = h_read; host.write = h_write;
  if (p == NULL || p->required_minor != 7U || p->phase == NULL) { printf("bad provider\n"); return 3; }
  for (ph = 0; ph <= SEGA_MOD_PHASE_RENDER; ++ph) { host.phase = phase_now = ph; host.frame = 1; p->phase(state, &host); if (fault) break; }
  printf("end fault=%u\n", fault);
  return 0;
}
'''

WIDTH, MAP, ATTR_PTR, HEADER_PTR = 16, 0x4000, 0x3A80, 72
LEVEL, CAM_X, CAM_Y, LIMITS = 0x123E, 0x125A, 0x125D, 0x1273
BG_CRAM, HUD_CRAM, OTHER_TILE = 0x03, 0x0C, 0x40   # red background, green HUD art, a non-HUD sprite pattern
HUD = [(20, 1, 166), (28, 1, 128), (16, 173, 160), (24, 173, 162)]   # ring icon and a digit (top box), lives icon and the cross (bottom box)


def rgb(c): return ((c & 3) * 85, ((c >> 2) & 3) * 85, ((c >> 4) & 3) * 85)


def block_id(bx, by): return (bx * 7 + by * 3) % 11 + 1


def tile(bid, k): return (bid * 16 + k) & 0xFF


def world_cell(cx, cy, height_blocks=16):
    if cx < 0 or cy < 0 or cx // 4 >= WIDTH or cy // 4 >= height_blocks: return None
    bid = block_id(cx // 4, cy // 4)
    return tile(bid, (cy & 3) * 4 + (cx & 3)) | (0x1000 if bid & 1 else 0)


def fdiv8(v): return v // 8


class Level:
    """One fabricated frame: the layout, tables and header of level 0, the camera, a uniform scroll and the name table the camera implies (optionally shifted or damaged)."""

    def __init__(self, camx=64, camy=32, h=None, v=None, margin=64, left=0, right=256, shift=(0, 0), damage=0, level=0, attr_index=0, lock=None, sprites=()):
        self.ram, self.vram = bytearray(8192), bytearray(16384)
        self.rom = bytearray(0x16000)
        self.h = (256 - camx) & 0xFF if h is None else h
        v = camy % 224 if v is None else v   # the game's vertical scroll: the camera modulo the 28-row plane
        self.v, self.margin = v, margin
        self.flags, self.units = 3, bytearray(512)   # SEGA_SMS_FRAME_VRAM_STABLE | SEGA_SMS_FRAME_REGISTERS_STABLE, no unit written mid-frame
        for by in range(16):
            for bx in range(WIDTH): self.ram[by * WIDTH + bx] = block_id(bx, by)
        struct.pack_into("<H", self.ram, 0x1238, WIDTH); self.ram[LEVEL] = level; struct.pack_into("<H", self.ram, 0x124F, MAP)
        struct.pack_into("<H", self.ram, CAM_X, camx); struct.pack_into("<H", self.ram, CAM_Y, camy); struct.pack_into("<HHHH", self.ram, LIMITS, *((left, right) if lock is None else lock), 0, 0)   # the game's current limits: the header's extent in open play, or a lock
        self.ram[0x12D4] = attr_index
        for i in range(8): struct.pack_into("<H", self.rom, 0x3A65 + i * 2, ATTR_PTR)
        for bid in range(256):
            self.rom[ATTR_PTR + bid] = 0x80 if bid & 1 else 0x00
            for k in range(16): self.rom[0x10000 + bid * 16 + k] = tile(bid, k)
        for lvl in range(36): struct.pack_into("<H", self.rom, 0x15580 + lvl * 2, HEADER_PTR)
        hdr = 0x15580 + HEADER_PTR
        self.rom[hdr] = 0; struct.pack_into("<H", self.rom, hdr + 1, WIDTH); struct.pack_into("<HH", self.rom, hdr + 5, left, right); struct.pack_into("<H", self.rom, hdr + 19, MAP - 0x4000)
        self.ox, self.oy = fdiv8(camx + self.h) + shift[0], fdiv8(camy - v) + shift[1]
        h_, v_ = self.h, v
        c0, c1, r0, r1 = fdiv8(15 - h_), fdiv8(248 - h_), (v_ + 7) // 8, (v_ + 184) // 8
        n = 0
        for r in range(r0, r1 + 1):
            for c in range(c0, c1 + 1):
                w = world_cell(c + self.ox, r + self.oy)
                w = 0 if w is None else w
                if n < damage and r == r0 + 2 and c >= c0 + 3: w ^= 0x55; n += 1
                struct.pack_into("<H", self.vram, 0x3800 + ((r % 28) * 32 + (c & 31)) * 2, w)
        self.cram = bytes([BG_CRAM] + [0] * 16 + [HUD_CRAM] + [0x0F] * 14)   # colour 0 of the background palette, then sprite colours 1 (HUD art) and 2.. (other art)
        self.regs = bytearray([0x26, 0xE2, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0, 0, 0xFF, 0, 0, 0, 0, 0])   # SAT at 0x3F00, sprite patterns from 256, 8x16 sprites
        self.lines = [[self.regs[0], self.regs[1], self.h, v, 0, 1] for _ in range(192)]
        sat = 0x3F00
        for i, (x, y, t) in enumerate(sprites):
            self.vram[sat + i] = (y - 1) & 0xFF; self.vram[sat + 128 + 2 * i] = x; self.vram[sat + 129 + 2 * i] = t
        self.vram[sat + len(sprites)] = 0xD0
        for t in {t & 0xFE for _, _, t in sprites}:
            for half in (0, 1):
                for row in range(8):
                    at = (256 + t + half) * 32 + row * 4
                    self.vram[at:at + 4] = bytes([0xFF, 0, 0, 0]) if t != OTHER_TILE else bytes([0, 0xFF, 0, 0])   # HUD art colour 1, other art colour 2

    def blob(self, ranges):
        out = bytes(self.ram) + bytes(self.vram)
        for l in self.lines: out += bytes([l[0], l[1], l[2], l[3], l[4], l[5], 0, 0]) + self.cram
        out += struct.pack("<I", len(self.rom)) + bytes(self.rom) + struct.pack("<II", self.margin, len(ranges))
        for o, n in ranges: out += struct.pack("<II", o, n)
        return out + bytes(self.regs) + struct.pack("<I", self.flags) + bytes(self.units)

    def name(self, c, r, word):
        struct.pack_into("<H", self.vram, 0x3800 + ((r % 28) * 32 + (c & 31)) * 2, word)

    def set_block(self, bx, by, bid, tiles):
        """Puts block `bid` (even: no priority) with these 16 tile bytes at layout (bx, by), and redraws the name table cells it covers from the model."""
        self.ram[by * WIDTH + bx] = bid
        for k in range(16): self.rom[0x10000 + bid * 16 + k] = tiles[k]
        for k in range(16):
            cx, cy = bx * 4 + (k & 3), by * 4 + k // 4
            self.name(cx - self.ox, cy - self.oy, tiles[k])


@unittest.skipUnless(sdk_has_rom_space() and tomllib is not None, "set SEGARECOMP_SDK_DIR to a product platforms directory with Master System ABI 2 minor 7 (memory.read.z80.rom)")
class SonicSmsWidescreen(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(HARNESS)
        inc = ["-I", str(pathlib.Path(SDK) / "master-system/sdk"), "-I", str(pathlib.Path(SDK) / "sdk")]
        flags = ["-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", "-Wconversion", "-DSEGA_MOD_TARGET_PLATFORM=2", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=7U"] + inc
        r = subprocess.run([CC, *flags, "-c", "-o", str(cls.tmp / "provider.o"), str(PROJECT / "src/provider.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the provider does not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        cls.ranges = [(x["offset"], x["length"]) for x in m["memory"] if x["space"] == "z80.rom"]

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_level(self, lv, ranges=None):
        path = self.tmp / "frame.bin"
        path.write_bytes(lv.blob(self.ranges if ranges is None else ranges))
        r = subprocess.run([str(self.tmp / "t"), str(path)], capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return r.stdout.splitlines()

    def check_windows(self, out, lv, left):
        ws = [l.split() for l in out if l.startswith("window ")]
        self.assertEqual(len(ws), 1 if left == 2 * lv.margin else 2, out)   # no right window when the picture sits at the view's right edge
        spans = [(-left - lv.h, 7 - lv.h), (256 - lv.h, 255 + (2 * lv.margin - left) - lv.h)]
        for w, (px0, px1) in zip(ws, spans):
            x0, y0, cols, rows = int(w[1]), int(w[2]), int(w[3]), int(w[4])
            self.assertEqual((x0, cols), (fdiv8(px0), fdiv8(px1) - fdiv8(px0) + 1))
            self.assertEqual((y0, rows), (lv.v // 8, (lv.v + 191) // 8 - lv.v // 8 + 1))
            words = [int(t, 16) for t in w[5:]]
            for y in range(rows):
                for x in range(cols):
                    want = world_cell(x0 + x + lv.ox, y0 + y + lv.oy)
                    self.assertEqual(words[y * cols + x], 0x4000 if want is None else want, (x, y))

    def test_exact_frame_is_served_centred_with_world_cells_on_both_sides(self):
        lv = Level(camx=64, left=0, right=256)
        out = self.run_level(lv)
        self.assertIn("scene green-hill-1", out)
        self.assertFalse([l for l in out if l.startswith(("decline", "view_left", "fault"))], out)
        self.check_windows(out, lv, lv.margin)
        self.assertEqual(out[-1], "end fault=0")

    def test_original_or_4_3_asks_nothing(self):
        out = self.run_level(Level(margin=0))
        self.assertEqual(out, ["end fault=0"])

    def test_camera_at_the_level_start_moves_the_picture_right(self):
        lv = Level(camx=0, left=0, right=256)
        out = self.run_level(lv)
        self.assertIn("view_left 0 64", out)
        self.check_windows(out, lv, 0)

    def test_camera_at_the_level_end_moves_the_picture_left(self):
        lv = Level(camx=256, left=0, right=256)   # the floor is 512 pixels wide: nothing right of the camera's last position is shown
        out = self.run_level(lv)
        self.assertIn("view_left 128 64", out)
        self.check_windows(out, lv, 128)

    def test_a_locked_camera_moves_the_picture_to_the_right_edge(self):
        # the end of an act, a boss arena, autoscroll: the game locks its limits to the camera; nothing right of the lock is shown, the margin shows what lies left of it
        lv = Level(camx=160, left=0, right=256, lock=(160, 160))
        out = self.run_level(lv)
        self.assertIn("view_left 128 64", out)
        self.check_windows(out, lv, 128)

    def test_a_lock_near_the_world_start_is_declined(self):
        # a lock 16 pixels right of the act's left edge (an autoscroll start): only 16 pixels exist left of the picture, so the view could only be filled with what lies PAST the lock: declined
        lv = Level(camx=16, left=0, right=256, lock=(16, 16))
        out = self.run_level(lv)
        self.assertIn("decline 6 2", out)
        self.assertFalse([l for l in out if l.startswith(("window", "view_left"))], out)
        # with room for the whole margin left of the lock it is served, the view ending at the lock
        lv = Level(camx=128, left=0, right=256, lock=(128, 128))
        out = self.run_level(lv)
        self.assertIn("view_left 128 64", out)
        self.check_windows(out, lv, 128)

    def test_open_limits_inside_the_extent_shift_the_picture(self):
        # the game's current right limit 40 pixels right of the camera: the picture moves right until the view ends at the limit's last picture column
        lv = Level(camx=96, left=0, right=256, lock=(0, 136))
        out = self.run_level(lv)
        self.assertIn("view_left 88 64", out)

    def test_area_narrower_than_the_view_is_declined(self):
        lv = Level(camx=64, left=64, right=64)
        lv.rom[0x15580 + HEADER_PTR + 1] = 0   # the header describes another level: the RAM's locked limits apply
        out = self.run_level(lv)
        self.assertIn("decline 6 2", out)
        self.assertFalse([l for l in out if l.startswith("window")], out)

    def served(self, out):
        return not [l for l in out if l.startswith(("decline", "fault"))] and any(l.startswith("window") for l in out)

    def test_camera_leading_the_frame_by_a_step_is_placed_by_the_unique_exact_neighbour(self):
        # the work RAM copy is taken after the frame: the camera may already be a step (one cell) ahead; exactly one neighbouring alignment reproduces the name table
        for dx, dy in ((8, 0), (-8, 0), (0, 8), (8, -8)):
            lv = Level(camx=64, camy=32)
            struct.pack_into("<H", lv.ram, CAM_X, 64 + dx); struct.pack_into("<H", lv.ram, CAM_Y, 32 + dy)
            out = self.run_level(lv)
            self.assertTrue(self.served(out), (dx, dy, out))
            self.check_windows(out, lv, lv.margin)

    def test_camera_two_cells_from_the_frame_is_declined(self):
        lv = Level(camx=64)
        struct.pack_into("<H", lv.ram, CAM_X, 64 + 16)
        out = self.run_level(lv)
        self.assertFalse(self.served(out), out)
        self.assertTrue(any(l.startswith("decline 6 ") for l in out), out)

    def test_incorrect_camera_a_whole_plane_away_is_declined(self):
        # a camera one plane (256 pixels) away implies another world area: the name table does not match it, the frame is declined (never placed by a wider search)
        lv = Level(camx=64)
        struct.pack_into("<H", lv.ram, CAM_X, 64 + 256)
        self.assertFalse(self.served(self.run_level(lv)))

    def test_name_table_two_cells_off_is_declined(self):
        self.assertFalse(self.served(self.run_level(Level(camx=64, shift=(2, 0)))))
        self.assertFalse(self.served(self.run_level(Level(camx=64, shift=(0, -2)))))

    def test_multiple_plausible_alignments_are_declined(self):
        # a world repeating every 2 cells horizontally, the camera one cell ahead: the alignments one cell left and right both reproduce the name table: ambiguous, never guessed
        lv = Level(camx=64)
        for by in range(16):
            for bx in range(WIDTH): lv.set_block(bx, by, 2, [0x20 + (k & 1) for k in range(16)])
        c0, c1, r0, r1 = fdiv8(15 - lv.h), fdiv8(248 - lv.h), (lv.v + 7) // 8, (lv.v + 184) // 8
        for r in range(r0, r1 + 1):
            for c in range(c0, c1 + 1): lv.name(c, r, 0x20 + ((c + lv.ox + 1) & 1))   # drawn one cell off
        struct.pack_into("<H", lv.ram, CAM_X, 64)
        out = self.run_level(lv)
        self.assertIn("decline 6 6", out)

    def test_repeated_tiles_are_served_at_the_cameras_alignment(self):
        # a uniform world: every alignment reproduces the name table; the camera's own (the fast path) is taken, never another
        lv = Level(camx=64)
        for by in range(16):
            for bx in range(WIDTH): lv.set_block(bx, by, 2, [tile(2, k) for k in range(16)])
        out = self.run_level(lv)
        self.assertTrue(self.served(out), out)
        self.assertEqual([l.split()[0] for l in out if l.startswith("view_left")], [])   # centred: the camera's alignment, no placement change

    def test_any_unexplained_cell_is_declined(self):
        out = self.run_level(Level(camx=64, damage=1))
        self.assertIn("scene green-hill-1", out)
        self.assertIn("decline 6 6", out)
        self.assertFalse([l for l in out if l.startswith("window")], out)
        lv = Level(camx=64)
        lv.vram[0x3800:0x3F00] = bytes([0x55, 0x01]) * 0x380   # a different picture altogether
        out = self.run_level(lv)
        self.assertIn("scene other", out)
        self.assertIn("decline 6 2", out)

    EMPTY = [0] * 16

    def ring_level(self, groups, level=0, model=None, pattern=(0xFC, 0xFD, 0xFE, 0xFF)):
        lv = Level(camx=64, level=level)
        for g in range(groups):
            bx, by = 4 + (g % 4), 2 + g // 4   # visible blocks (world columns 16..31, rows 8..)
            lv.set_block(bx, by, 200 + 2 * g, model if model is not None else self.EMPTY)
            for i in range(4): lv.name(bx * 4 + 1 + (i & 1) - lv.ox, by * 4 + 1 + (i >> 1) - lv.oy, pattern[i])
        return lv

    def test_a_collected_ring_still_drawn_is_explained(self):
        for groups in (1, 4):
            out = self.run_level(self.ring_level(groups))
            self.assertTrue(self.served(out), (groups, out))

    def test_rings_beyond_the_bound_are_declined(self):
        self.assertIn("decline 6 6", self.run_level(self.ring_level(5)))

    def test_a_partial_ring_group_is_declined(self):
        self.assertIn("decline 6 6", self.run_level(self.ring_level(1, pattern=(0xFC, 0xFD, 0xFE, 0x33))))
        self.assertIn("decline 6 6", self.run_level(self.ring_level(1, pattern=(0xFD, 0xFC, 0xFE, 0xFF))))   # the right patterns in the wrong places

    def test_a_ring_where_the_layout_has_a_tile_is_declined(self):
        self.assertIn("decline 6 6", self.run_level(self.ring_level(1, model=[0x22] * 16)))

    FLOWER = [0, 0, 0, 0, 0, 0, 0, 0, 0xF0, 0xF1, 0, 0, 0xE2, 0xF2, 0, 0]   # the layout's pose: the flower on rows 2-3, columns 0-1 of the block

    def flower_level(self, flowers, level=0, shown=((0xF0, 0xF1), (0xE2, 0xF2), (0x2E, 0x2F), (0x2E, 0x2F))):
        lv = Level(camx=64, level=level)
        for n in range(flowers):
            bx, by = 4 + (n % 4), 2 + n // 4
            lv.set_block(bx, by, 220 + 2 * n, self.FLOWER)
            for row, (a, b) in enumerate(shown):   # the other pose: the flower two rows up, its stem below
                lv.name(bx * 4 - lv.ox, by * 4 + row - lv.oy, a); lv.name(bx * 4 + 1 - lv.ox, by * 4 + row - lv.oy, b)
        return lv

    def test_green_hill_flower_pose_is_explained(self):
        for n in (1, 2):
            out = self.run_level(self.flower_level(n))
            self.assertTrue(self.served(out), (n, out))

    def test_flower_rule_is_green_hill_only_and_bounded(self):
        self.assertIn("decline 6 6", self.run_level(self.flower_level(1, level=3)))   # Bridge: no such animation
        self.assertIn("decline 6 6", self.run_level(self.flower_level(3)))            # 24 cells: beyond the bound

    def test_flower_rule_rejects_a_split_or_foreign_pair(self):
        self.assertIn("decline 6 6", self.run_level(self.flower_level(1, shown=((0xF0, 0x33), (0xE2, 0xF2), (0x2E, 0x2F), (0x2E, 0x2F)))))
        self.assertIn("decline 6 6", self.run_level(self.flower_level(1, shown=((0xF1, 0xF0), (0xE2, 0xF2), (0x2E, 0x2F), (0x2E, 0x2F)))))

    def test_name_table_written_during_the_active_display_is_declined(self):
        lv = Level(camx=64)
        lv.flags = 2; lv.units[0x3800 // 32 + 5] = 1   # one name-table unit (row 2) changed mid-frame
        out = self.run_level(lv)
        self.assertIn("decline 6 3", out)
        self.assertFalse([l for l in out if l.startswith("window")], out)

    def test_a_name_table_unit_rewritten_back_to_its_first_bytes_is_declined(self):
        # the journal marks a unit written during the display even if its final bytes equal its first: the final VRAM still is not every line's
        lv = Level(camx=64)
        lv.flags = 2; lv.units[0x3800 // 32 + 50] = 1
        self.assertIn("decline 6 3", self.run_level(lv))

    def test_unrelated_vram_written_mid_frame_stays_served(self):
        # a sprite pattern streamed during the display (the player's animation): not a unit the scenery reads
        lv = Level(camx=64)
        lv.flags = 2; lv.units[300] = 1
        self.assertTrue(self.served(self.run_level(lv)))

    def test_register_change_during_the_display_is_declined(self):
        lv = Level(camx=64)
        lv.flags = 1   # VRAM stable, but R2/R5/R6/R10 did not hold
        self.assertIn("decline 6 3", self.run_level(lv))

    def test_palette_only_changes_stay_served(self):
        lv = Level(camx=64, sprites=HUD)
        lv.cram = bytes([0x30]) + lv.cram[1:]   # colours are per line: a palette change is composed by the host
        out = self.run_level(lv)
        self.assertTrue(self.served(out), out)
        self.assertEqual(len([l for l in out if l.startswith("layer")]), 4)

    def test_split_scroll_is_declined(self):
        lv = Level(camx=64)
        lv.lines[100][2] = (lv.h + 8) & 0xFF
        out = self.run_level(lv)
        self.assertEqual([l for l in out if l.startswith("decline")], ["decline 6 4"])

    def test_display_off_is_declined(self):
        lv = Level(camx=64)
        lv.lines[0][5] = 0
        self.assertIn("decline 6 4", self.run_level(lv))

    def test_unknown_attribute_table_is_declined(self):
        out = self.run_level(Level(camx=64, attr_index=8))
        self.assertIn("scene other", out)
        self.assertIn("decline 6 2", out)

    def test_scene_tokens(self):
        for level, token in ((0, "green-hill-1"), (4, "bridge-2"), (17, "sky-base-3"), (30, "special-stage"), (20, "other-level")):
            out = self.run_level(Level(camx=64, level=level))
            self.assertIn("scene " + token, out, level)

    def test_reads_stay_inside_the_declared_ranges(self):
        # without the header range the provider's first header read faults: the mock enforces exactly the declared ranges, and every passing test above read nothing else
        ranges = [r for r in self.ranges if r[0] != 65536]
        out = self.run_level(Level(camx=64), ranges=ranges)
        self.assertTrue(any(l.startswith("fault read 3") for l in out), out)

    def bitmaps(self, out):
        maps = {}
        for l in out:
            if l.startswith("bitmap "):
                t = l.split(); i, w, h, data = int(t[1]), int(t[4]), int(t[5]), bytes.fromhex(t[6])
                maps[i] = (w, h, {(k % w, k // w): tuple(data[k * 4:k * 4 + 4]) for k in range(w * h) if data[k * 4 + 3]})
        return maps

    def test_hud_moves_to_the_edges_of_the_widened_view(self):
        lv = Level(camx=64, sprites=HUD)
        out = self.run_level(lv)
        self.assertEqual([l for l in out if l.startswith("layer")], ["layer 1 0 0 16 1 40 32 256", "layer 2 0 1 16 1 40 32 257", "layer 3 0 0 16 173 32 16 256", "layer 4 0 1 16 173 32 16 257"])   # z | SEGA_SMS_LAYER_WITH_SCENERY: dropped with the scenery
        maps = self.bitmaps(out)
        top = {(x, y) for x in range(4, 20) for y in range(16)}   # ring icon at x 20, digit at x 28, lines 1..16, relative to the box at (16, 1)
        bottom = {(x, y) for x in range(0, 16) for y in range(16)}
        for index, mask in ((1, top), (2, top), (3, bottom), (4, bottom)):
            self.assertEqual(set(maps[index][2]), mask, index)
        self.assertEqual({v for v in maps[2][2].values()}, {rgb(HUD_CRAM) + (255,)})   # the moved HUD: its own art and line palette
        self.assertEqual({v for v in maps[1][2].values()}, {rgb(BG_CRAM) + (255,)})    # the cover: the background the native picture shows without it
        self.assertEqual(out[-1], "end fault=0")

    def test_hud_stays_when_the_picture_is_at_the_left_edge(self):
        out = self.run_level(Level(camx=0, sprites=HUD))
        self.assertIn("view_left 0 64", out)
        self.assertFalse([l for l in out if l.startswith(("layer", "bitmap"))], out)

    def test_hud_box_without_its_icon_stays(self):
        out = self.run_level(Level(camx=64, sprites=[s for s in HUD if s[2] != 166]))   # no ring icon: the top box is not the HUD
        self.assertEqual([l.split()[1] for l in out if l.startswith("layer")], ["3", "4"])

    def test_time_row_moves_without_the_ring_counter(self):
        # a scene that shows the time but no ring counter: the time colon keys the top box
        out = self.run_level(Level(camx=64, sprites=[(20, 17, 128), (28, 17, 176)]))
        self.assertEqual([l.split()[1] for l in out if l.startswith("layer")], ["1", "2"])
        self.assertEqual(set(self.bitmaps(out)[2][2]), {(x, y) for x in range(4, 20) for y in range(16, 32)})

    def test_only_hud_patterns_move_and_sprites_in_front_stay(self):
        # a non-HUD sprite in the top box ahead of the HUD in table order, overlapping the ring icon's left half
        out = self.run_level(Level(camx=64, sprites=[(16, 1, OTHER_TILE)] + HUD))
        maps = self.bitmaps(out)
        self.assertEqual(set(maps[2][2]), {(x, y) for x in range(4, 20) for y in range(16)})          # the whole HUD moves
        self.assertEqual(set(maps[1][2]), {(x, y) for x in range(8, 20) for y in range(16)})          # the cover leaves the pixels the other sprite shows

    def test_cover_shows_a_sprite_behind_the_hud(self):
        out = self.run_level(Level(camx=64, sprites=HUD + [(20, 1, OTHER_TILE)]))   # behind the ring icon in table order
        maps = self.bitmaps(out)
        self.assertEqual({maps[1][2][(x, y)] for x in range(4, 12) for y in range(16)}, {rgb(0x0F) + (255,)})   # its colour 2 shows where the icon was

    def hud_layers(self, out): return [l.split()[1] for l in out if l.startswith("layer")]

    def test_a_ninth_sprite_on_a_hud_line_keeps_that_box_in_place(self):
        # 8 non-HUD sprites ahead of the HUD on its lines: natively the HUD's own sprites are dropped there (and removing them would reveal others): no provenance, the top box stays
        others = [(100 + 9 * i, 3, OTHER_TILE) for i in range(7)]
        out = self.run_level(Level(camx=64, sprites=others + HUD))
        self.assertEqual(self.hud_layers(out), ["3", "4"])
        self.assertTrue(self.served(out))

    def test_eight_sprites_on_a_line_still_move(self):
        others = [(100 + 9 * i, 3, OTHER_TILE) for i in range(6)]   # 6 + the 2 HUD sprites of the top box = 8
        self.assertEqual(self.hud_layers(self.run_level(Level(camx=64, sprites=others + HUD))), ["1", "2", "3", "4"])

    def test_sprites_after_the_terminator_are_not_the_hud(self):
        lv = Level(camx=64, sprites=[(100, 100, OTHER_TILE)] + HUD)
        lv.vram[0x3F00 + 1] = 0xD0   # the table ends after the first sprite: the HUD sprites are not drawn
        self.assertEqual(self.hud_layers(self.run_level(lv)), [])

    def test_sprite_zoom_keeps_the_hud_in_place(self):
        lv = Level(camx=64, sprites=HUD)
        lv.regs[1] |= 1
        for l in lv.lines: l[1] = lv.regs[1]
        self.assertEqual(self.hud_layers(self.run_level(lv)), [])

    def test_sprite_size_changed_between_lines_keeps_the_hud_in_place(self):
        lv = Level(camx=64, sprites=HUD)
        lv.lines[120][1] = lv.regs[1] & ~2 & 0xFF
        self.assertEqual(self.hud_layers(self.run_level(lv)), [])

    def test_background_priority_in_front_of_the_hud_is_never_covered(self):
        # a priority cell with a non-zero colour hides the HUD sprite natively: the cover must leave it
        lv = Level(camx=64, sprites=HUD)
        c = (20 - lv.h) // 8   # plane column of screen x 20..27 (the ring icon), row of lines 1..7
        word = 0x1000 | 0x30
        lv.name(fdiv8(20 - lv.h), (lv.v + 1) // 8, word)
        lv.vram[0x30 * 32:0x30 * 32 + 32] = bytes([0xFF, 0, 0, 0]) * 8   # colour 1 everywhere
        out = self.run_level(lv)
        if self.served(out):
            maps = self.bitmaps(out)
            covered = set(maps[1][2])
            x0 = (fdiv8(20 - lv.h) * 8 + lv.h) - 16
            for y in range(0, 7):
                for x in range(max(x0, 4), x0 + 8):
                    self.assertNotIn((x, y), covered)
        else:
            self.assertIn("decline 6 6", out)   # the damaged cell is itself a mismatch: nothing is moved either
            self.assertEqual(self.hud_layers(out), [])

    def test_a_wrapped_sprite_in_front_is_never_covered(self):
        # a non-HUD 8x16 sprite starting on line 250 wraps to lines 0..9 and lies in front of the ring icon (lines 1..16): its pixels stay
        out = self.run_level(Level(camx=64, sprites=[(20, 250, OTHER_TILE)] + HUD))
        maps = self.bitmaps(out)
        self.assertEqual({(x, y) for (x, y) in maps[1][2] if x < 12}, {(x, y) for x in range(4, 12) for y in range(9, 16)})

    def test_hud_pattern_written_mid_frame_keeps_the_hud_in_place(self):
        lv = Level(camx=64, sprites=HUD)
        lv.flags = 2; lv.units[256 + 166] = 1
        out = self.run_level(lv)
        self.assertTrue(self.served(out))
        self.assertEqual(self.hud_layers(out), ["3", "4"])

    def test_sprite_table_written_mid_frame_keeps_the_hud_in_place(self):
        lv = Level(camx=64, sprites=HUD)
        lv.flags = 2; lv.units[0x3F00 // 32 + 4] = 1
        out = self.run_level(lv)
        self.assertTrue(self.served(out))
        self.assertEqual(self.hud_layers(out), [])

    def test_pattern_base_follows_r6(self):
        lv = Level(camx=64, sprites=HUD)
        lv.regs[6] = 0xFB   # sprite patterns from 0: the provider must read the HUD art there
        for t in (166, 128, 160, 162):
            for half in (0, 1):
                lv.vram[(t + half) * 32:(t + half) * 32 + 32] = bytes([0, 0, 0xFF, 0]) * 8   # colour 4
        out = self.run_level(lv)
        self.assertEqual({v for v in self.bitmaps(out)[2][2].values()}, {rgb(0x0F) + (255,)})

    def test_manifest_declares_only_what_the_provider_reads(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(sorted(m["capabilities"]["required"]), ["frame.sms_vdp", "frame.work_ram", "memory.read.z80.rom", "overlay.rgba", "scenery.words"])
        self.assertTrue(all(x["access"] == "read" for x in m["memory"]))
        self.assertLessEqual(sum(x["length"] for x in m["memory"] if x["space"] == "z80.rom"), 32768)


if __name__ == "__main__":
    unittest.main()
