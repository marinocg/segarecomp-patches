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
static int h_hs(const uint8_t v[65536], const uint16_t r[24], unsigned plane, unsigned line, int32_t *out) { (void)v; (void)r; *out = hsv[plane & 1U] + ((int)line == perline ? 8 : 0); return 0; }
static int h_vs(const uint8_t v[80], const uint16_t r[24], unsigned plane, unsigned col, int32_t *out) { (void)v; (void)r; (void)col; *out = vsv[plane & 1U]; return 0; }
static int h_pc(const uint16_t r[24]) { (void)r; return 0; }
static int h_rgb(const uint8_t c[128], unsigned i, uint8_t rgb[3]) { (void)c; (void)i; rgb[0] = rgb[1] = rgb[2] = 0; return 0; }
static void frame_setup(void) {
  unsigned i;
  for (i = 0; i < 224U; ++i) { memset(&flines[i], 0, sizeof flines[i]); flines[i].registers[2] = 0x30U; flines[i].registers[4] = 0x07U; flines[i].registers[16] = 0x01U; }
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
    else if (strncmp(line, "frameview", 9) == 0) frame_on = 1U;
    else if (sscanf(line, "pad2 %x", &a) == 1) pad2 = a;''')
    h = h.replace("      p->phase(state, &host); if (fault) printf(\"FAULT\\n\"); commit();", "      if (host.phase == SEGA_MOD_PHASE_RENDER && frame_on) { frame_setup(); features.frame = &view; features.vdp = &helpers; } else { features.frame = NULL; features.vdp = NULL; }\n      p->phase(state, &host); if (fault) printf(\"FAULT\\n\"); commit();")
    assert "frame_setup(); features.frame" in h and "vfill" in h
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
        self.assertIn("<AUTO:OFF >SWAP:OFF vHALF:OFF ^HEAL", texts(self.run_script(self.hold(CHORD | DOWN, 3) + ["phase render"])))
        self.assertIn("REDUCED DAMAGE ON", texts(self.run_script(self.hold(CHORD | DOWN, 9) + self.frames(0, 1, 9, render=True))))
        self.assertEqual(texts(self.run_script(self.frames(B, 5, 1, self.world(), render=True))), [])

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
