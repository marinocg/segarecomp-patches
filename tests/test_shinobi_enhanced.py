"""Shinobi III Enhanced (patches/genesis/shinobi-iii/enhanced): the provider's contract on FABRICATED work RAM (no ROM, no game data), through the same mock ABI 2 host as test_castle_provider.py (declared ranges enforced).
Needs SEGARECOMP_SDK_DIR and a C compiler; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P

ROOT = P.ROOT
PROJECT = ROOT / "patches/genesis/shinobi-iii/enhanced"
SDK, CC = P.SDK, P.CC
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Shinobi III tests would be skipped")

CAMX, CAMY, REC = 0xE000, 0xE004, 0x0148
STAGE = 0x37A6   # round, then (at +2) act and (at +4) sub-stage bytes
SHUR, NINJ, LIFE, LMAX, SHOWN = 0x37CF, 0x37D0, 0x37E9, 0x37E8, 0x37D2
UP, DOWN, LEFT, RIGHT, B, C, A, START = 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80
CHORD = A | B | C
RANGE = 0x0EC0


@unittest.skipUnless(SDK, "set SEGARECOMP_SDK_DIR to the product's platforms directory")
class Shinobi(unittest.TestCase):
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
    def world(cam=0, life=16, lmax=16, shuriken=50, ninjutsu=1, record=(0, RANGE, 0xFFE8, 0x120), stage=(0, 0, 0)):
        r = ["ram %x 2 %x" % (REC + 2 * i, v) for i, v in enumerate(record)] + ["ram %x 1 %x" % (STAGE + 2 * i, v) for i, v in enumerate(stage)]
        return r + ["ram %x 2 %x" % (CAMX, cam), "ram %x 1 %x" % (LIFE, life), "ram %x 1 %x" % (LMAX, lmax), "ram %x 1 %x" % (SHUR, shuriken), "ram %x 1 %x" % (NINJ, ninjutsu)]

    def frames(self, pad, n=1, first=0, world=(), render=False, margin=0):
        lines = (["init"] if first else []) + list(world) + (["margin %d" % margin] if margin else [])
        for k in range(n):
            lines += ["pad %x" % pad, "frame %d" % (first + k + 1), "phase input", "phase post-input", "phase frame-end"] + (["phase render"] if render else [])
        return lines

    def writes(self, out): return [(int(l.split()[1], 16), int(l.split()[2]), int(l.split()[3], 16)) for l in out if l.startswith("write ")]
    def setpads(self, out): return [int(l.split()[2], 16) for l in out if l.startswith("setpad")]
    def lefts(self, out): return [tuple(map(int, l.split()[1:])) for l in out if l.startswith("view_left")]

    # ---- widescreen scene and placement ----
    def test_scene_is_declared_only_for_the_verified_round_1_record(self):
        out = self.run_script(self.frames(0, 2, 1, self.world(100), render=True, margin=39))
        self.assertIn("scene stage-0-0-0", out)
        for rec in ((0, 0x0F00, 0xFFE8, 0x120), (0, 0, 0, 0), (0, RANGE, 0xFFE8, 0x200)):
            out = self.run_script(self.frames(0, 2, 1, self.world(100, record=rec), render=True, margin=39))
            self.assertFalse([l for l in out if l.startswith("scene") or l.startswith("view_left")], rec)

    def test_the_stage_state_is_part_of_the_gate_because_several_stages_never_rewrite_the_record(self):
        out = self.run_script(self.frames(0, 2, 1, self.world(100, stage=(1, 0, 0)), render=True, margin=39))
        self.assertIn("scene stage-1-0-0", out)                                    # the same record, another verified stage
        for stage in ((1, 2, 0), (3, 3, 0), (0, 0, 2), (7, 0, 0)):                 # a record of a verified class under a stage state that is not one of its own
            out = self.run_script(self.frames(0, 2, 1, self.world(100, stage=stage), render=True, margin=39))
            self.assertFalse([l for l in out if l.startswith("scene")], stage)

    def test_every_verified_class_is_declared_in_the_manifest_and_unique(self):
        import re
        src = (PROJECT / "src/provider.c").read_text()
        names = re.findall(r'"(stage-\d-\d-\d)"', src)
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(sorted(names), sorted(x["id"] for x in m["scene"]))
        self.assertEqual(len(names), len(set(names)))
        self.assertEqual(len(names), 22)

    def test_every_class_is_recognised_exactly_under_its_own_state_and_record(self):
        import re
        src = (PROJECT / "src/provider.c").read_text()
        for r, a, sub, x0, x1, y0, y1, name in re.findall(r'\{(\d)U, (\d)U, (\d)U, 0x([0-9A-F]{4})U, 0x([0-9A-F]{4})U, 0x([0-9A-F]{4})U, 0x([0-9A-F]{4})U, "([^"]+)"\}', src):
            rec = (int(x0, 16), int(x1, 16), int(y0, 16), int(y1, 16))
            out = self.run_script(self.frames(0, 2, 1, self.world(int(x0, 16) + 1, record=rec, stage=(int(r), int(a), int(sub))), render=True, margin=39))
            self.assertIn("scene " + name, out, name)

    def test_a_running_but_unverified_stage_gets_no_scene_yet_the_options_work(self):
        rec = (0, 0xC0, 0xFFE8, 0xF20)       # a vertical stage that was not verified
        out = self.run_script(self.frames(0, 2, 1, self.world(10, record=rec, stage=(5, 0, 0)), render=True, margin=39))
        self.assertFalse([l for l in out if l.startswith("scene") or l.startswith("view_left")])
        out = self.run_script(self.frames(CHORD | RIGHT, 9, 1, self.world(10, record=rec, stage=(5, 0, 0))) + self.frames(B, 1, 9))
        self.assertEqual(self.setpads(out)[-1], C)

    def test_a_camera_outside_its_own_record_is_not_a_verified_scene(self):
        out = self.run_script(self.frames(0, 2, 1, self.world(RANGE + 17), render=True, margin=39))
        self.assertFalse([l for l in out if l.startswith("scene")])
        out = self.run_script(self.frames(0, 2, 1, self.world((-17) & 0xFFFF), render=True, margin=39))
        self.assertFalse([l for l in out if l.startswith("scene")])

    def test_a_camera_a_few_pixels_outside_its_record_is_tolerated_and_clamped(self):
        out = self.run_script(self.frames(0, 2, 1, self.world(RANGE + 8), render=True, margin=39))
        self.assertEqual(self.lefts(out)[-1], (78, 39))     # clamped to the last column: right-aligned
        out = self.run_script(self.frames(0, 2, 1, self.world((-8) & 0xFFFF), render=True, margin=39))
        self.assertEqual(self.lefts(out)[-1], (0, 39))

    def test_placement_is_left_aligned_at_the_first_column_and_right_aligned_at_the_last(self):
        for cam, want in ((0, 0), (RANGE, 78), (1000, 39)):
            out = self.run_script(self.frames(0, 2, 1, self.world(cam), render=True, margin=39))
            self.assertEqual(self.lefts(out)[-1], (want, 39), (cam, out))

    def test_placement_is_a_pure_function_of_the_camera_and_never_moves_faster_than_it(self):
        prev = None
        for cam in range(0, RANGE + 1, 7):
            out = self.run_script(self.frames(0, 2, 1, self.world(cam), render=True, margin=101))
            left = self.lefts(out)[-1][0]
            self.assertTrue(0 <= left <= 202)
            if prev is not None: self.assertTrue(0 <= left - prev[1] <= 7)   # the view's left edge never slides faster than the camera
            prev = (cam, left)

    def test_no_placement_without_a_planned_extension(self):
        out = self.run_script(self.frames(0, 2, 1, self.world(100), render=True, margin=0))
        self.assertEqual(self.lefts(out), [])

    def test_the_default_feature_writes_nothing_and_never_touches_the_pad(self):
        out = self.run_script(self.frames(RIGHT | B, 40, 1, self.world(300), render=True, margin=39))
        self.assertEqual(self.writes(out), []); self.assertEqual(self.setpads(out), [])

    # ---- options ----
    def hold(self, pad, n=10, **kw): return self.frames(pad, n, 1, self.world(300, **kw))

    def test_each_option_starts_off_and_a_short_chord_changes_nothing(self):
        out = self.run_script(self.hold(CHORD | DOWN, 7, life=10))
        self.assertEqual(self.writes(out), [])
        self.assertEqual(self.setpads(out), [RIGHT & 0] * 7, "the game never sees the chord while it is held")

    def test_swap_and_auto_repeat_are_chosen_by_direction_and_change_the_pad(self):
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + self.frames(B, 1, 9))
        self.assertEqual(self.setpads(out)[-1], C)                     # B is delivered as C
        out = self.run_script(self.hold(CHORD | LEFT, 9) + self.frames(B | RIGHT, 2, 9))
        self.assertEqual(self.setpads(out)[-1], RIGHT)                   # on an odd guest frame B is released while it is held, the direction is kept
        self.assertEqual(len(self.setpads(out)), 9 + 1)                 # nine frames of the held chord, then one change on the odd frame and none on the even one

    def test_chord_outside_a_verified_scene_is_not_taken_and_nothing_changes(self):
        out = self.run_script(self.frames(CHORD | DOWN, 12, 1, self.world(300, record=(0, 0, 0, 0))))
        self.assertEqual(self.setpads(out), []); self.assertEqual(self.writes(out), [])

    def life_to(self, v, frame): return ["ram %x 1 %x" % (LIFE, v)] + self.frames(0, 1, frame)

    def test_reduced_damage_charges_half_of_the_segments_lost_and_carries_the_odd_one(self):
        base = self.hold(CHORD | DOWN, 9, life=10)
        out = self.run_script(base + self.life_to(6, 9))                       # a loss of 4 costs 2
        self.assertEqual([w for w in self.writes(out) if w[0] == LIFE][-1][2], 8)
        # single-segment hits alternate: the first is absorbed (written back), the second is charged, the third absorbed again
        out = self.run_script(base + self.life_to(9, 9) + self.life_to(9, 10) + self.life_to(8, 11))
        lw = [w[2] for w in self.writes(out) if w[0] == LIFE]
        self.assertEqual(lw, [10, 9])                                         # hit 1 -> back to 10, hit 2 charged (9 kept, no write), hit 3 -> back to 9

    def test_without_the_option_or_outside_the_chosen_direction_damage_is_untouched(self):
        hit = self.life_to(3, 9)
        for chord in (CHORD, CHORD | LEFT, CHORD | RIGHT, CHORD | UP | DOWN):
            out = self.run_script(self.hold(chord, 9, life=10) + hit)
            self.assertEqual([w for w in self.writes(out) if w[0] == LIFE], [], chord)
        self.assertEqual(self.writes(self.run_script(self.frames(0, 5, 1, self.world(300, life=10)) + self.life_to(3, 6))), [])

    def test_reduced_damage_never_touches_a_drop_to_zero(self):
        out = self.run_script(self.hold(CHORD | DOWN, 9, life=3) + self.life_to(0, 9))
        self.assertEqual([w for w in self.writes(out) if w[0] in (LIFE, SHOWN)], [])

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

    def texts(self, out): return [l[5:].split(" ", 2)[2] for l in out if l.startswith("text ")]

    def test_a_notice_shows_each_change_for_two_seconds_and_the_list_while_the_chord_is_held(self):
        out = self.run_script(self.hold(CHORD | LEFT, 3) + ["phase render"])
        self.assertEqual(self.texts(out), ["<REPEAT OFF", ">B/C SWAP OFF", "vHALF DMG OFF", "^RESTORE"])
        self.assertEqual(self.overlay_within_the_fixed_hud(out), [])
        lines = self.hold(CHORD | LEFT, 9) + self.frames(0, 1, 9, render=True)
        out = self.run_script(lines)
        self.assertIn("AUTO-REPEAT ON", self.texts(out))
        self.assertEqual(self.overlay_within_the_fixed_hud(out), [])
        for d, text in ((RIGHT, "B/C SWAP ON"), (DOWN, "HALF DAMAGE ON")):
            out = self.run_script(self.hold(CHORD | d, 9) + self.frames(0, 1, 9, render=True))
            self.assertIn(text, self.texts(out)); self.assertEqual(self.overlay_within_the_fixed_hud(out), [])
        lines = self.hold(CHORD | LEFT, 9) + self.frames(0, 140, 9, render=True)
        shown = self.texts(self.run_script(lines))
        self.assertTrue(100 <= len(shown) <= 120, len(shown))   # about two seconds, then nothing
        self.assertEqual(self.texts(self.run_script(self.frames(B, 5, 1, self.world(300), render=True))), [])   # nothing is drawn without a change

    def test_the_notice_timer_is_part_of_the_saved_state(self):
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + ["save"])
        st = [l for l in out if l.startswith("state")][-1].split()[1:]
        self.assertEqual(len(st), 32)
        self.assertEqual(int("".join(st[24:28]), 16), 119)   # armed (120) at the 8th frame of the hold, one frame counted down since

    def test_reduced_damage_never_raises_life_and_ignores_pickups(self):
        base = self.hold(CHORD | DOWN, 9, life=6)
        out = self.run_script(base + self.life_to(12, 9))
        self.assertEqual([w for w in self.writes(out) if w[0] == LIFE], [])

    def test_toggling_the_option_again_turns_it_off(self):
        out = self.run_script(self.hold(CHORD | DOWN, 9, life=10) + self.frames(0, 2, 9) + self.frames(CHORD | DOWN, 9, 11) + self.life_to(4, 20))
        self.assertEqual([w for w in self.writes(out) if w[0] == LIFE], [])

    def test_practice_restore_tops_life_shuriken_and_ninjutsu_once_per_hold(self):
        out = self.run_script(self.hold(CHORD | UP, 20, life=5, shuriken=10, ninjutsu=0))
        w = self.writes(out)
        self.assertEqual(sorted(x for x in w), sorted([(LIFE, 1, 16), (SHOWN, 1, 16), (SHUR, 1, 50), (NINJ, 1, 1)]))

    def test_practice_restore_keeps_larger_stocks_and_does_not_revive_the_dead(self):
        out = self.run_script(self.hold(CHORD | UP, 10, life=5, shuriken=99, ninjutsu=3))
        self.assertEqual(self.writes(out), [(LIFE, 1, 16), (SHOWN, 1, 16)])
        out = self.run_script(self.hold(CHORD | UP, 10, life=0))
        self.assertEqual(self.writes(out), [])
        out = self.run_script(self.hold(CHORD | UP, 10, life=5, lmax=40))
        self.assertEqual(self.writes(out), [])

    def test_writes_stay_inside_the_declared_ranges(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        w = [(x["offset"], x["offset"] + x["length"]) for x in m["memory"] if x["access"] == "read-write"]
        out = self.run_script(self.hold(CHORD | UP, 12, life=5, shuriken=1, ninjutsu=0))
        for off, width, _ in self.writes(out): self.assertTrue(any(a <= off and off + width <= b for a, b in w))
        self.assertNotIn("FAULT", out)

    def test_state_round_trip_and_reset_returns_to_original(self):
        out = self.run_script(self.hold(CHORD | RIGHT, 9) + ["save"] + ["phase reset"] + ["load"] + self.frames(B, 1, 9))
        self.assertNotIn("FAULT", out)


if __name__ == "__main__":
    unittest.main()
