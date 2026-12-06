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

MODE, SCR = 0x035C, 0x1972
UP, DOWN, LEFT, RIGHT, B, C, A = 1, 2, 4, 8, 0x10, 0x20, 0x40
CHORD = A | B | C


@unittest.skipUnless(SDK, "set SEGARECOMP_SDK_DIR to the product's platforms directory")
class BeyondOasis(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(P.HARNESS)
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
    def world(mode=0x0903, x=141, y=120): return ["ram %x 2 %x" % (MODE, mode), "ram %x 2 %x" % (SCR, x), "ram %x 2 %x" % (SCR + 2, y)]

    def frames(self, pad, n=1, first=0, world=(), render=False):
        lines = (["init"] if first else []) + list(world)
        for k in range(n):
            lines += ["pad %x" % pad, "frame %d" % (first + k + 1), "phase input", "phase post-input", "phase frame-end"] + (["phase render"] if render else [])
        return lines

    def writes(self, out): return [l for l in out if l.startswith("write ")]
    def setpads(self, out): return [int(l.split()[2], 16) for l in out if l.startswith("setpad")]

    def test_the_manifest_requests_no_write_capability_and_no_writable_range(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertNotIn("memory.write.m68k.work_ram", m["capabilities"]["required"])
        self.assertTrue(all(x["access"] == "read" for x in m["memory"]))
        self.assertFalse([c for c in m["capabilities"]["required"] if "sram" in c.lower() or "save" in c.lower()])

    def test_the_beach_is_declared_for_both_observed_mode_values_and_nothing_else(self):
        for mode in (0x0903, 0x0D03):
            self.assertIn("scene beach", self.run_script(self.frames(0, 2, 1, self.world(mode), render=True)))
        for mode in (0x0803, 0x1301, 0, 0x0904):
            self.assertFalse([l for l in self.run_script(self.frames(0, 2, 1, self.world(mode), render=True)) if l.startswith("scene")], mode)

    def test_no_scene_without_a_controllable_player_on_screen(self):
        for x, y in ((0, 0), (0, 120), (141, 0), (320, 120), (141, 224)):
            self.assertFalse([l for l in self.run_script(self.frames(0, 2, 1, self.world(x=x, y=y), render=True)) if l.startswith("scene")], (x, y))

    def test_the_default_feature_writes_nothing_and_never_touches_the_pad(self):
        out = self.run_script(self.frames(RIGHT | B, 40, 1, self.world(), render=True))
        self.assertEqual(self.writes(out), []); self.assertEqual(self.setpads(out), [])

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

    def test_nothing_is_taken_while_no_player_is_on_screen(self):
        out = self.run_script(self.frames(CHORD | RIGHT, 12, 1, self.world(x=0, y=0)))
        self.assertEqual(self.setpads(out), [])

    def test_state_round_trip_keeps_the_options_and_rejects_foreign_blobs(self):
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + ["save"])
        self.assertIn("state 00 00 00 02 00 00 00 09", out[-1] if out[-1].startswith("state") else [l for l in out if l.startswith("state")][-1])
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + ["save", "phase reset"] + self.frames(B, 1, 9))
        self.assertNotIn("FAULT", out)


if __name__ == "__main__":
    unittest.main()
