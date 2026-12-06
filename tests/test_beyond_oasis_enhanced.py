"""Beyond Oasis Enhanced (patches/genesis/beyond-oasis/enhanced): the provider's contract on FABRICATED work RAM (no ROM, no game data), through the same mock ABI 2 host as test_castle_provider.py (declared ranges
enforced). Needs SEGARECOMP_SDK_DIR and a C compiler; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P

ROOT = P.ROOT
PROJECT = ROOT / "patches/genesis/beyond-oasis/enhanced"
SDK, CC = P.SDK, P.CC
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Beyond Oasis tests would be skipped")

W0, W1, W2, HP, HPMAX = 0x0E40, 0x173C, 0x1D1A, 0x1A72, 0x1A70
REC_A, REC_B, MAP_A = 0x1716, 0x173E, 0x3FAC
UP, DOWN, LEFT, RIGHT, B, C, A = 1, 2, 4, 8, 0x10, 0x20, 0x40
CHORD = A | B | C


# The shared mock host, extended with an exact-frame view (ADR 0320): a fabricated VRAM, per-plane scroll values the VDP helpers return, the planned margin, and an optional line with a different horizontal scroll.
FRAME_EXT = r'''
static uint8_t vram[65536]; static SegaGenesisFrameView view; static SegaGenesisFrameLine flines[224]; static SegaGenesisVdpHelpers helpers;
static int32_t hsv[2], vsv[2]; static int perline = -1; static unsigned frame_on, sidev;
static unsigned ovn, ov_line[16], ov_kind[16], ov_idx[16], ov_val[16];   /* kind 0: register idx = val on that line; kind 1: VSRAM word of plane idx = val on that line */
static int h_hs(const uint8_t v[65536], const uint16_t r[24], unsigned plane, unsigned line, int32_t *out) { (void)v; (void)r; *out = hsv[plane & 1U] + ((int)line == perline ? 8 : 0); return 0; }
static int h_vs(const uint8_t v[80], const uint16_t r[24], unsigned plane, unsigned col, int32_t *out) { (void)r; (void)col; *out = (int16_t)(((unsigned)v[2U * (plane & 1U)] << 8) | v[2U * (plane & 1U) + 1U]); return 0; }
static int h_pc(const uint16_t r[24]) { (void)r; return 0; }
static int h_rgb(const uint8_t c[128], unsigned i, uint8_t rgb[3]) { (void)c; (void)i; rgb[0] = rgb[1] = rgb[2] = 0; return 0; }
static void frame_setup(void) {
  unsigned i;
  for (i = 0; i < 224U; ++i) {
    unsigned k;
    memset(&flines[i], 0, sizeof flines[i]); flines[i].registers[2] = 0x30U; flines[i].registers[4] = 0x07U; flines[i].registers[12] = 0x81U; flines[i].registers[16] = 0x01U;
    for (k = 0; k < 2U; ++k) { flines[i].vsram[2U * k] = (uint8_t)((unsigned)vsv[k] >> 8); flines[i].vsram[2U * k + 1U] = (uint8_t)vsv[k]; }
  }
  for (i = 0; i < ovn; ++i) {
    if (ov_kind[i] == 0U) flines[ov_line[i]].registers[ov_idx[i]] = (uint16_t)ov_val[i];
    else { flines[ov_line[i]].vsram[2U * ov_idx[i]] = (uint8_t)(ov_val[i] >> 8); flines[ov_line[i]].vsram[2U * ov_idx[i] + 1U] = (uint8_t)ov_val[i]; }
  }
  memset(&view, 0, sizeof view); view.size = sizeof view; view.width = 320U; view.height = 224U; view.side = sidev; view.work_ram = ram; view.vram = vram; view.lines = flines; view.line_count = 224U;
  helpers.size = sizeof helpers; helpers.read_hscroll = h_hs; helpers.read_vscroll = h_vs; helpers.vscroll_is_per_column = h_pc; helpers.cram_rgb = h_rgb;
}
'''
def harness():
    h = P.HARNESS
    h = h.replace("int main(int argc, char **argv) {", FRAME_EXT + "int main(int argc, char **argv) {")
    h = h.replace('    else if (sscanf(line, "pad2 %x", &a) == 1) pad2 = a;', '''    else if (sscanf(line, "vram %x %x", &a, &b) == 2) { vram[a & 0xFFFFU] = (uint8_t)(b >> 8); vram[(a + 1U) & 0xFFFFU] = (uint8_t)b; }
    else if (sscanf(line, "vfill %x %u %x", &a, &b, &c) == 3) { unsigned k; for (k = 0; k < b; ++k) { vram[(a + 2U * k) & 0xFFFFU] = (uint8_t)(c >> 8); vram[(a + 2U * k + 1U) & 0xFFFFU] = (uint8_t)c; } }
    else if (sscanf(line, "hs %u %d", &a, (int *)&b) == 2) hsv[a & 1U] = (int32_t)(int)b;
    else if (sscanf(line, "vs %u %d", &a, (int *)&b) == 2) vsv[a & 1U] = (int32_t)(int)b;
    else if (sscanf(line, "side %u", &a) == 1) sidev = a;
    else if (sscanf(line, "perline %d", (int *)&a) == 1) perline = (int)a;
    else if (sscanf(line, "lreg %u %u %x", &a, &b, &c) == 3 && ovn < 16U && a < 224U && b < 24U) { ov_line[ovn] = a; ov_kind[ovn] = 0U; ov_idx[ovn] = b; ov_val[ovn++] = c; }
    else if (sscanf(line, "lvs %u %u %x", &a, &b, &c) == 3 && ovn < 16U && a < 224U && b < 2U) { ov_line[ovn] = a; ov_kind[ovn] = 1U; ov_idx[ovn] = b; ov_val[ovn++] = c; }
    else if (strncmp(line, "frameview", 9) == 0) frame_on = 1U;
    else if (sscanf(line, "pad2 %x", &a) == 1) pad2 = a;''')
    h = h.replace("      p->phase(state, &host); if (fault) printf(\"FAULT\\n\"); commit();", "      if (host.phase == SEGA_MOD_PHASE_RENDER && frame_on) { frame_setup(); features.frame = &view; features.vdp = &helpers; } else { features.frame = NULL; features.vdp = NULL; }\n      p->phase(state, &host); if (fault) printf(\"FAULT\\n\"); commit();")
    assert "frame_setup(); features.frame" in h and "vfill" in h and "lvs %u" in h
    return h


@unittest.skipUnless(SDK, "set SEGARECOMP_SDK_DIR to the product's platforms directory")
class BeyondOasis(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(harness())
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk")]
        flags = ["-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U"] + inc
        r = subprocess.run([CC, *flags, "-c", "-o", str(cls.tmp / "provider.o"), str(PROJECT / "src/provider.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the provider does not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, lines):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        head = ["range %x %d %d" % (x["offset"], x["length"], 1 if x["access"] in ("write", "read-write") else 0) for x in m["memory"]]
        r = subprocess.run([str(self.tmp / "t")], input="\n".join(head + lines) + "\n", capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        return r.stdout.splitlines()

    @staticmethod
    def world(area=(0x0C01, 3, 20), hp=200, hpmax=200): return ["ram %x 2 %x" % (a, v) for a, v in zip((W0, W1, W2), area)] + ["ram %x 2 %x" % (HP, hp), "ram %x 2 %x" % (HPMAX, hpmax)]

    @staticmethod
    def mapword(col, row): return 0x2000 | ((row * 64 + col) & 0x7FF)   # fabricated, distinct, never the blank tile

    def scenery(self, x=100, hs=-4, side=39, corrupt=False, perline=-1, area=(0x0C01, 3, 20), hp=200, vshift=0):
        """A fabricated running map: plane A drawn from a 64 x 32 map in work RAM, plane B cleared, and a produced frame whose VRAM agrees with the model."""
        L = self.world(area, hp=hp)
        rec = lambda base, flag: ["ram %x 2 %x" % (base, x & 0xFFFF), "ram %x 2 0" % (base + 4), "ram %x 2 %x" % (base + 14, hs & 0x3FF), "ram %x 2 0" % (base + 16), "ram %x 4 %x" % (base + 22, 0xFF0000 | MAP_A),
                                  "ram %x 2 40" % (base + 32), "ram %x 2 20" % (base + 34), "ram %x 2 7" % (base + 36), "ram %x 1 %x" % (base + 39, flag)]
        L += rec(REC_A, 1) + rec(REC_B, 0)
        for row in range(32):
            L += ["ram %x 2 %x" % (MAP_A + row * 128 + 2 * col, self.mapword(col, row)) for col in range(64)]
        kx = (x + hs) // 8
        for pr in range(32):
            for pc in range(64):
                w = self.mapword((pc + kx + vshift) % 64, pr % 32)
                if corrupt and (pr, pc) == (5, (8 // 8 - hs // 8) % 64): w ^= 1
                L.append("vram %x %x" % (0xC000 + 2 * (pr * 64 + pc), w))
        L += ["vfill e000 2048 780", "hs 0 %d" % hs, "hs 1 0", "vs 0 0", "vs 1 0", "side %d" % side, "perline %d" % perline, "frameview"]
        return L

    def frames(self, pad, n=1, first=0, world=(), render=False):
        lines = (["init"] if first else []) + list(world)
        for k in range(n):
            lines += ["pad %x" % pad, "frame %d" % (first + k + 1), "phase input", "phase post-input", "phase frame-end"] + (["phase render"] if render else [])
        return lines

    def writes(self, out): return [l for l in out if l.startswith("write ")]
    def setpads(self, out): return [int(l.split()[2], 16) for l in out if l.startswith("setpad")]


    def verified(self):
        import re
        return [int(x, 16) for x in re.findall(r"0x([0-9A-F]{4})U", (PROJECT / "src/provider.c").read_text().split("verified_maps[] = {")[1].split("}")[0])]





    def hold(self, pad, n=10, **kw): return self.frames(pad, n, 1, self.world(**kw))

    def test_a_short_chord_changes_nothing_but_is_never_seen_by_the_game(self):
        out = self.run_script(self.hold(CHORD | LEFT, 7) + self.frames(B, 2, 7))
        self.assertEqual(self.setpads(out), [0] * 7)

    def test_swap_is_chosen_by_the_right_direction(self):
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + self.frames(B, 1, 9))
        self.assertEqual(self.setpads(out)[-1], C)
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + self.frames(C | LEFT, 1, 9))
        self.assertEqual(self.setpads(out)[-1], B | LEFT)

    def test_auto_repeat_releases_b_on_odd_frames_only(self):
        out = self.run_script(self.hold(CHORD | LEFT, 9) + self.frames(B | RIGHT, 2, 9))   # frames 10 (even) and 11 (odd)
        self.assertEqual(self.setpads(out)[9:], [RIGHT])

    def test_the_options_toggle_off_again_and_other_directions_do_nothing(self):
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + self.frames(0, 2, 9) + self.frames(CHORD | RIGHT, 9, 11) + self.frames(B, 1, 20))
        self.assertEqual(self.setpads(out)[-1:], [0])    # the last setpad belongs to the second chord: B on frame 21 is untouched
        for d in (UP, DOWN, 0, UP | DOWN):
            out = self.run_script(self.hold(CHORD | d, 9) + self.frames(B, 1, 9))
            self.assertEqual(self.setpads(out)[9:], [], d)

    def test_nothing_is_taken_while_no_map_is_loaded(self):
        out = self.run_script(self.frames(CHORD | RIGHT, 12, 1, self.world((0, 0, 0), hp=0)))
        self.assertEqual(self.setpads(out), [])

    def test_the_options_work_in_any_loaded_map_but_the_village_gets_no_scene(self):
        out = self.run_script(self.frames(CHORD | RIGHT, 9, 1, self.world((0x0001, 1, 10))) + self.frames(B, 1, 9, render=True))
        self.assertEqual(self.setpads(out)[-1], C)
        self.assertFalse([l for l in out if l.startswith("scene")])


    # ---- exact-frame authored scenery ----
    def windows(self, out): return [l.split() for l in out if l.startswith("window ")]

    def test_a_consistent_frame_declares_the_region_places_the_view_and_serves_the_map(self):
        out = self.run_script(["init"] + self.scenery() + ["phase render"])
        self.assertIn("scene region-0c", out)
        self.assertIn("view_left 41 39", out)          # camera 100 of 192: inside the ramp
        ws = self.windows(out)
        self.assertEqual(len(ws), 4)                   # two per plane
        kx = (100 - 4) // 8
        for wnd in ws:
            plane, x0, y0, cols, rows = map(int, wnd[1:6]); words = [int(v, 16) for v in wnd[6:]]
            for r in range(rows):
                for c in range(cols):
                    want = self.mapword((x0 + c + kx) % 64, (y0 + r) % 32) if plane == 0 else 0x0780
                    self.assertEqual(words[r * cols + c], want, (plane, x0, r, c))

    def test_the_view_is_aligned_left_at_the_first_column_and_right_at_the_last(self):
        self.assertIn("view_left 0 39", self.run_script(["init"] + self.scenery(x=0, hs=0) + ["phase render"]))
        self.assertIn("view_left 78 39", self.run_script(["init"] + self.scenery(x=192, hs=0) + ["phase render"]))

    def test_the_world_offset_is_calibrated_from_the_frame_when_the_ram_copy_is_one_step_ahead(self):
        out = self.run_script(["init"] + self.scenery(vshift=1) + ["phase render"])
        self.assertIn("scene region-0c", out)
        wnd = [l.split() for l in out if l.startswith("window 0 ")][1]
        x0, y0, cols = int(wnd[2]), int(wnd[3]), int(wnd[4])
        self.assertEqual(int(wnd[6], 16), self.mapword((x0 + 12 + 1) % 64, y0 % 32))   # served at the offset the frame shows
        out = self.run_script(["init"] + self.scenery(vshift=3) + ["phase render"])
        self.assertFalse([l for l in out if l.startswith("scene")])                   # more than one cell apart: not trusted

    def test_a_frame_that_disagrees_with_the_model_declares_nothing(self):
        out = self.run_script(["init"] + self.scenery(corrupt=True) + ["phase render"])
        self.assertFalse([l for l in out if l.startswith("scene") or l.startswith("window")])

    def test_per_line_scroll_declares_nothing(self):
        out = self.run_script(["init"] + self.scenery(perline=100) + ["phase render"])
        self.assertFalse([l for l in out if l.startswith("scene") or l.startswith("window")])

    def test_unverified_maps_game_over_and_original_presentation_declare_nothing(self):
        for kw in (dict(area=(0x0B0F, 3, 20)), dict(area=(0x0807, 1, 10)), dict(area=(0x0D00, 1, 10)), dict(hp=0), dict(side=0)):
            out = self.run_script(["init"] + self.scenery(**kw) + ["phase render"])
            self.assertFalse([l for l in out if l.startswith("scene") or l.startswith("window")], kw)

    def test_a_view_that_would_leave_the_map_declares_nothing(self):
        out = self.run_script(["init"] + self.scenery(side=100) + ["phase render"])   # 320 + 200 > 512 pixels of map
        self.assertFalse([l for l in out if l.startswith("scene")])

    # ---- both planes populated and independently scrolled (fabricated maps; unaligned horizontal AND vertical scroll on each plane) ----
    MAP_B = 0x6000

    @staticmethod
    def mapword_b(col, row): return 0x4000 | ((row * 97 + col * 3) & 0x7FF)   # a second fabricated map, distinct from plane A's

    def two_planes(self, a=(100, -4, 10, 2), b=(67, -3, 13, 5), width=64, side=39, corrupt=None, extra=()):
        """Plane A and plane B each drawn from its own width x 32 map in work RAM. a/b = (camera x, VDP hscroll, camera y, VDP vscroll) with (x + hs) and (y - vs) multiples of 8, as the game keeps them.
        The produced frame's VRAM agrees with the model for every plane cell; `corrupt` = (plane, plane cell column, plane cell row) flips one word."""
        L = self.world()
        words = (self.mapword, self.mapword_b)
        for k, (base, mp, (x, hs, y, vs)) in enumerate(((REC_A, MAP_A, a), (REC_B, self.MAP_B, b))):
            L += ["ram %x 2 %x" % (base, x & 0xFFFF), "ram %x 2 %x" % (base + 4, y & 0xFFFF), "ram %x 2 %x" % (base + 14, hs & 0x3FF), "ram %x 2 %x" % (base + 16, vs & 0x3FF),
                  "ram %x 4 %x" % (base + 22, 0xFF0000 | mp), "ram %x 2 %x" % (base + 32, width), "ram %x 2 20" % (base + 34), "ram %x 2 %x" % (base + 36, 8 if width == 128 else 7), "ram %x 1 1" % (base + 39)]
            stride = 256 if width == 128 else 128
            for row in range(32):
                L += ["ram %x 2 %x" % (mp + row * stride + 2 * col, words[k](col, row)) for col in range(width)]
            kx, ky = (x + hs) // 8, (y - vs) // 8
            cx0, cy0 = (-hs) // 8, vs // 8
            for pr in range(cy0, cy0 + 32):
                for pc in range(cx0, cx0 + 64):
                    w = words[k]((pc + kx) % width, (pr + ky) % 32)
                    if corrupt == (k, pc, pr): w ^= 1
                    L.append("vram %x %x" % ((0xC000, 0xE000)[k] + 2 * ((pr % 32) * 64 + pc % 64), w))
            L += ["hs %d %d" % (k, hs), "vs %d %d" % (k, vs)]
        return L + list(extra) + ["side %d" % side, "frameview"]

    def lookups_covered(self, out, a, b, width=64):
        """Every cell the host looks up beside the picture (screen x in [-left, 0) and [320, 320 + 2 * side - left), every line, plane x = x - hscroll, plane y = line + vscroll) is in a window and holds the model's word."""
        left, side = map(int, [l for l in out if l.startswith("view_left ")][0].split()[1:])
        wins = {0: [], 1: []}
        for wnd in self.windows(out):
            plane, x0, y0, cols, rows = map(int, wnd[1:6]); wins[plane].append((x0, y0, cols, rows, [int(v, 16) for v in wnd[6:]]))
        words = (self.mapword, self.mapword_b)
        for k, (x, hs, y, vs) in enumerate((a, b)):
            kx, ky = (x + hs) // 8, (y - vs) // 8
            cols = {(sx - hs) // 8 for sx in list(range(-left, 0)) + list(range(320, 320 + 2 * side - left))}
            cells = {(c, (line + vs) // 8) for c in cols for line in range(224)}
            for cx, cy in cells:
                hit = [ws[(cy - y0) * nc + (cx - x0)] for x0, y0, nc, nr, ws in wins[k] if x0 <= cx < x0 + nc and y0 <= cy < y0 + nr]
                if not hit: return "plane %d cell (%d, %d) is outside both windows (left %d, side %d)" % (k, cx, cy, left, side)
                if hit[0] != words[k]((cx + kx) % width, (cy + ky) % 32): return "plane %d cell (%d, %d) holds the wrong word" % (k, cx, cy)
        return None

    def overlay_within_the_fixed_hud(self, out):
        """Every box and line lies inside the host's fixed HUD overlay (128 x 256 pixels from the picture's top-left corner; nothing outside it is shown) and inside the 224-line picture."""
        bad = []
        for l in out:
            if l.startswith("rect "):
                x, y, w, h = map(int, l.split()[1:5])
                if x < 0 or y < 0 or x + w > 128 or y + h > 224: bad.append(l)
            elif l.startswith("text "):
                x, y, s = l.split(" ", 3)[1], l.split(" ", 3)[2], l.split(" ", 3)[3]
                if int(x) < 0 or int(x) + 8 * len(s) > 128 or int(y) + 8 > 224: bad.append(l)
        return bad

    def declared(self, out): return [l for l in out if l.startswith("scene") or l.startswith("window") or l.startswith("view_left")]

    def test_both_planes_populated_and_independently_scrolled_are_served_from_their_own_maps(self):
        a, b = (100, -4, 10, 2), (67, -3, 13, 5)
        out = self.run_script(["init"] + self.two_planes(a, b) + ["phase render"])
        self.assertIn("scene region-0c", out)
        self.assertEqual(sorted(int(w[1]) for w in self.windows(out)), [0, 0, 1, 1])
        self.assertIsNone(self.lookups_covered(out, a, b))

    def test_a_partially_visible_edge_cell_is_part_of_the_self_check(self):
        a, b = (100, -4, 10, 2), (67, -3, 13, 5)
        # the last plane column (screen 316..319 of plane A: plane x 320..323 -> cell 40) and the last plane row of plane B (lines 219..223 + 5 -> cell row 28) are only partly visible
        for corrupt in ((0, 40, 5), (0, 0, 28), (1, 10, 28), (1, 40, 3), (1, 0, 0)):
            self.assertEqual(self.declared(self.run_script(["init"] + self.two_planes(a, b, corrupt=corrupt) + ["phase render"])), [], corrupt)
        # a cell just outside the visible area does not matter
        self.assertIn("scene region-0c", self.run_script(["init"] + self.two_planes(a, b, corrupt=(0, 41, 5)) + ["phase render"]))
        self.assertIn("scene region-0c", self.run_script(["init"] + self.two_planes(a, b, corrupt=(1, 5, 29)) + ["phase render"]))

    def test_a_raster_change_of_vertical_scroll_or_of_the_plane_layout_declares_nothing(self):
        a, b = (100, -4, 10, 2), (67, -3, 13, 5)
        for extra in (["lvs 150 0 3"], ["lvs 0 1 d"], ["lvs 223 1 0"], ["lreg 120 2 28"], ["lreg 30 4 6"], ["lreg 200 16 11"], ["lreg 60 11 2"], ["lreg 60 11 4"], ["lreg 100 12 0"], ["lreg 10 13 2f"], ["lreg 180 17 85"], ["lreg 5 18 9c"]):
            self.assertEqual(self.declared(self.run_script(["init"] + self.two_planes(a, b, extra=extra) + ["phase render"])), [], extra)
        # registers this model does not read may change (backdrop colour, shadow/highlight, auto-increment)
        for extra in (["lreg 100 7 3f"], ["lreg 100 12 89"], ["lreg 30 15 4"]):
            self.assertIn("scene region-0c", self.run_script(["init"] + self.two_planes(a, b, extra=extra) + ["phase render"]), extra)

    def test_every_asymmetric_placement_of_a_16_9_view_is_covered_by_the_windows(self):
        b = (99, -3, 13, 5)   # plane B's own camera keeps every placement inside its map (each plane's view is checked against its own map)
        for side in (39, 40):
            for x, hs in ((0, 0), (3, -3), (40, 0), (100, -4), (150, -6), (188, -4), (191, -7), (192, 0)):
                a = (x, hs, 10, 2)
                out = self.run_script(["init"] + self.two_planes(a, b, side=side) + ["phase render"])
                self.assertIn("scene region-0c", out, (side, x))
                self.assertIsNone(self.lookups_covered(out, a, b), (side, x))
            self.assertIn("view_left 0 %d" % side, self.run_script(["init"] + self.two_planes((0, 0, 10, 2), b, side=side) + ["phase render"]))
            self.assertIn("view_left %d %d" % (2 * side, side), self.run_script(["init"] + self.two_planes((192, 0, 10, 2), b, side=side) + ["phase render"]))

    def test_a_placement_the_windows_cannot_cover_declares_nothing(self):
        # a margin wider than the package declares (a 128-cell map keeps the view inside the world): when the placement puts more columns on one side than a window holds, nothing is declared
        b = (67, -3, 13, 5)
        for side in (56, 60, 80, 100):
            for x, hs in ((4, -4), (500, -4), (699, -3)):
                a = (x, hs, 10, 2)
                out = self.run_script(["init"] + self.two_planes(a, b, width=128, side=side) + ["phase render"])
                if [l for l in out if l.startswith("view_left ")]: self.assertIsNone(self.lookups_covered(out, a, b, width=128), (side, x))
        out = self.run_script(["init"] + self.two_planes((0, 0, 10, 2), b, width=128, side=100) + ["phase render"])   # 200 pixels left of nothing, all right of the picture: 26 columns
        self.assertEqual(self.declared(out), [])

    # ---- practice, reduced damage, notices ----
    def hp_to(self, v, frame): return ["ram %x 2 %x" % (HP, v)] + self.frames(0, 1, frame)

    def test_practice_restore_tops_up_hit_points_once_and_never_revives(self):
        out = self.run_script(self.hold(CHORD | UP, 12, hp=60))
        self.assertEqual([l for l in out if l.startswith("write ")], ["write %x 2 %x" % (HP, 200)])
        self.assertEqual([l for l in self.run_script(self.hold(CHORD | UP, 12, hp=0)) if l.startswith("write ")], [])

    def test_reduced_damage_halves_losses_with_carry_and_never_touches_a_drop_to_zero(self):
        base = self.hold(CHORD | DOWN, 9, hp=100)
        out = self.run_script(base + self.hp_to(96, 9))                 # a hit of 4 costs 2
        self.assertEqual([l for l in out if l.startswith("write ")][-1], "write %x 2 %x" % (HP, 98))
        out = self.run_script(base + self.hp_to(0, 9))
        self.assertEqual([l for l in out if l.startswith("write ")], [])
        out = self.run_script(self.hold(CHORD, 9, hp=100) + self.hp_to(96, 9))
        self.assertEqual([l for l in out if l.startswith("write ")], [])

    def test_a_notice_shows_a_change_and_the_list_while_the_chord_is_held(self):
        texts = lambda out: [l.split(" ", 3)[3] for l in out if l.startswith("text ")]
        self.assertEqual(texts(self.run_script(self.hold(CHORD | DOWN, 3) + ["phase render"])), ["<REPEAT OFF", ">B/C SWAP OFF", "vHALF DMG OFF", "^RESTORE"])
        self.assertIn("HALF DAMAGE ON", texts(self.run_script(self.hold(CHORD | DOWN, 9) + self.frames(0, 1, 9, render=True))))
        self.assertEqual(texts(self.run_script(self.frames(B, 5, 1, self.world(), render=True))), [])

    def test_every_notice_fits_the_fixed_hud_overlay(self):
        cases = [self.hold(CHORD | d, 3) + ["phase render"] for d in (LEFT, RIGHT, DOWN, UP)]
        cases += [self.hold(CHORD | d, 9) + self.frames(0, 1, 9, render=True) for d in (LEFT, RIGHT, DOWN)]
        cases += [self.hold(CHORD | d, 9) + self.frames(0, 2, 9) + self.hold(CHORD | d, 9)[1:] + self.frames(0, 1, 20, render=True) for d in (LEFT, RIGHT, DOWN)]   # the OFF notices
        on = self.hold(CHORD | LEFT, 9) + self.frames(0, 2, 9) + self.frames(CHORD | RIGHT, 9, 11) + self.frames(0, 2, 20) + self.frames(CHORD | DOWN, 9, 22) + self.frames(0, 2, 31)
        cases += [on + self.frames(CHORD, 3, 33) + ["phase render"]]                                                          # the list with every option on
        cases += [self.hold(CHORD | UP, 12, hp=60) + ["phase render"]]                                                         # the restore notice
        seen = set()
        for lines in cases:
            out = self.run_script(lines)
            self.assertEqual(self.overlay_within_the_fixed_hud(out), [])
            seen |= {l.split(" ", 3)[3] for l in out if l.startswith("text ")}
        self.assertTrue({"AUTO-REPEAT ON", "AUTO-REPEAT OFF", "B/C SWAP ON", "B/C SWAP OFF", "HALF DAMAGE ON", "HALF DAMAGE OFF", "RESTORED", "<REPEAT ON", ">B/C SWAP ON", "vHALF DMG ON"} <= seen, seen)

    def test_the_manifest_declares_the_exact_frame_capabilities_and_one_writable_word(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(m["abi"].get("minor"), 1)
        for c in ("frame.vdp", "frame.work_ram", "overlay.rgba"): self.assertIn(c, m["capabilities"]["required"])
        self.assertEqual([(x["offset"], x["length"]) for x in m["memory"] if x["access"] == "read-write"], [(HP, 2)])
        self.assertFalse([c for c in m["capabilities"]["required"] if "sram" in c.lower() or "save" in c.lower()])

    def test_the_default_feature_writes_nothing_and_never_touches_the_pad(self):
        out = self.run_script(self.frames(RIGHT | B, 40, 1, self.world(hp=150), render=True))
        self.assertEqual([l for l in out if l.startswith("write ")], []); self.assertEqual(self.setpads(out), [])

    def test_state_round_trip_keeps_the_options_and_rejects_foreign_blobs(self):
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + ["save"])
        st = [l for l in out if l.startswith("state")][-1].split()[1:]
        self.assertEqual(len(st), 28); self.assertEqual(int("".join(st[0:4]), 16), 2)
        self.assertIn("load 1", self.run_script(["init", "load 00 00 00 02"]))

    def test_every_verified_map_is_declared_under_a_listed_region(self):
        import re
        src = (PROJECT / "src/provider.c").read_text()
        maps = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{4})U", src.split("verified_maps[] = {")[1].split("}")[0])]
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(sorted(x["id"] for x in m["scene"]), sorted({"region-%02x" % (v >> 8) for v in maps}))
        self.assertEqual(len(maps), len(set(maps)))


if __name__ == "__main__":
    unittest.main()
