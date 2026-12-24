"""Castle of Illusion Widescreen (patches/genesis/castle-of-illusion/widescreen): the provider's contract on FABRICATED work RAM and VRAM (no ROM, no game data), through the mock ABI 2 host of
test_castle_provider.py as extended by test_dynamite_headdy_widescreen.py: the screens with scenery and those with walls, the pause menu, the stage choice, the options, rumble, the state, the manifest
and the guest routine it shares with the 21:9 activation package.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, re, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P
import test_lion_king_widescreen as L
import test_dynamite_headdy_widescreen as D

ROOT = P.ROOT
PROJECT = ROOT / "patches/genesis/castle-of-illusion/widescreen"
SIBLING = ROOT / "patches/genesis/castle-of-illusion/activation-21x9"
SDK, CC = P.SDK, P.CC
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Castle of Illusion widescreen tests would be skipped")

MODE, HUD_SLOTS, POWER, TRIES, HUD_FLAGS, DEMO, PAUSE, STAGE = 0xF300, 0xF244, 0xF322, 0xF324, 0xF409, 0xF40A, 0xF41D, 0xFF42
UP, DOWN, LEFT, RIGHT, B, C, A, START = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
TITLE, OPTIONS, LOAD, PLAY, STORY = 4, 0x0A, 0x0C, 0x0E, 0x28
MENU = "200 146 3"
RESUME, GO, BAR, RUMBLE, TRIES_ITEM, INVINCIBLE, REFILL = range(7)


@unittest.skipUnless(SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")
class Provider(unittest.TestCase):
    PROJECT, HARNESS = PROJECT, D.HARNESS

    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(cls.HARNESS)
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk"), "-I", str(cls.PROJECT)]
        defs = ["-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=7U"]
        r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", *defs, *inc, "-c", "-o", str(cls.tmp / "provider.o"), str(cls.PROJECT / "src/provider.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the provider does not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", *defs[:2], *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, lines):
        m = tomllib.loads((self.PROJECT / "mod.toml").read_text())
        head = ["range %x %d %d" % (x["offset"], x["length"], 1 if x["access"] == "read-write" else 0) for x in m["memory"]]
        r = subprocess.run([str(self.tmp / "t")], input="\n".join(head + [x for l in lines for x in ([l, l.replace("margin", "side")] if l.startswith("margin") else [l])]) + "\n", capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertNotIn("FAULT", r.stdout, "a read or write outside the declared memory")
        self.assertNotIn("BAD-", r.stdout)
        return r.stdout.splitlines()

    frame, after, pick = staticmethod(D.Provider.frame), staticmethod(D.Provider.after), staticmethod(D.Provider.pick)
    def frames(self, n, k=1): return [x for i in range(n) for x in self.frame(k + i)]

    @staticmethod
    def world(mode=PLAY, stage=1, cam=600, power=3, tries=3, **ram):
        r = P.Ram(cam=cam, **ram)
        for off, w, v in ((MODE, 2, mode), (STAGE, 2, stage), (POWER, 2, power), (TRIES, 2, tries)): r.w(off, w, v)
        out = ["ram %x 4 %x" % (o, r.r(o, 4)) for o in range(0, 65536, 4) if r.r(o, 4)]
        return out + ["ram %x 2 %x" % (MODE, mode), "ram %x 2 %x" % (POWER, power), "reg 1 64", "reg 12 81", "cram 1 e0e0", "hscroll %d" % L.sx(-cam)]

    def opened(self, margin=39, **kw): return ["init"] + self.world(**kw) + ["margin %d" % margin] + self.frames(3)

    def paused(self, **kw):
        """the menu open: START, then the game's own pause flag"""
        return self.opened(**kw) + ["pad 80"] + self.frame(10) + ["pad 0", "ram %x 1 1" % PAUSE] + self.frames(2, 11)

    def press(self, *buttons, k=20):
        out = []
        for i, b in enumerate(buttons): out += ["pad %x" % b] + self.frame(k + 2 * i) + ["pad 0"] + self.frame(k + 1 + 2 * i)
        return out

    def select(self, item, *buttons): return self.press(*([DOWN] * item), *buttons)

    def resumed(self, k=60): return self.press(B, k=k) + ["ram %x 1 0" % PAUSE] + self.frames(2, k + 4)

    # ---- the picture ----
    def test_a_level_is_declared_wide_and_the_view_stays_inside_it(self):
        for margin in (39, 64, 101):
            for cam in (0, 600, 240 * 16 - 320):
                out = self.run_script(self.opened(margin=margin, cam=cam))
                self.assertIn("scene a16x240-b16", out, (margin, cam))
                left, m = map(int, self.pick(out, "view_left")[-1].split()[1:])
                self.assertEqual(m, margin)
                self.assertTrue(0 <= left <= 2 * margin and cam - left >= 0 and cam - left + 320 + 2 * margin <= 240 * 16, (margin, cam, left))

    def test_the_status_bars_band_covers_the_whole_view_in_both_layouts(self):
        # the band is one or two layers, anchored to the view's bottom corners; CLASSIC only keeps the four values where the game has them
        for lines in (self.opened(margin=64), self.paused(margin=64) + self.select(BAR, RIGHT) + self.resumed()):
            bar = self.pick(self.after(self.run_script(lines + ["reg 18 98", "echo MARK"] + self.frame(90))), "lbitmap")
            self.assertEqual({l.split()[7] for l in bar}, {"32"})
            self.assertGreaterEqual(sum(int(l.split()[6]) for l in bar), 320 + 128)

    def test_every_other_screen_stands_between_two_walls(self):
        for mode in (TITLE, OPTIONS, STORY):
            out = self.after(self.run_script(self.opened(mode=mode) + ["echo MARK"] + self.frame(9)))
            self.assertEqual([l.split()[6:8] for l in self.pick(out, "lbitmap")][:2], [["39", "224"]] * 2, mode)
            self.assertFalse(self.pick(out, "scene"), mode)

    def test_nothing_is_drawn_at_the_original_aspect_and_nothing_written_by_default(self):
        out = self.run_script(self.opened(margin=0) + ["pad 1b"] + self.frames(3, 30))
        self.assertFalse(self.pick(out, "lbitmap", "write", "setpad"))

    # ---- the words beside the picture ----
    def windows(self, lines):
        """{plane: [(x0, y0, rows of words)]} of the last frame"""
        out = {}
        for l in self.pick(self.after(self.run_script(lines + ["echo MARK"] + self.frame(90))), "window"):
            f = l.split(); w = int(f[4])
            out.setdefault(int(f[1]), []).append((int(f[2]), int(f[3]), [[int(x, 16) for x in f[6 + r * w:6 + r * w + w]] for r in range(int(f[5]))]))
        return out

    def test_the_sides_follow_the_scroll_of_the_picture_when_work_ram_is_a_frame_ahead_at_a_wrap(self):
        # the 10-bit scroll wraps where the camera passes 512 and 1536: the records may already be past it while the picture was still drawn before it, and the other way round
        for cam, shown in ((513, 511), (511, 513), (1537, 1535), (600, 598)):
            hs = L.sx(-shown)
            x0, _, rows = self.windows(["init"] + self.world(cam=cam) + ["hscroll %d" % hs, "margin 39"] + self.frames(2))[0][0]
            self.assertTrue(x0 * 8 <= -hs - 39 and x0 * 8 + 1024 >= -hs + 320 + 39, (cam, shown, x0, "the window covers the view the picture was drawn with"))

    TURNED = 0x9801

    def toys(self, turned, mode=PLAY, window=0):
        return ["init"] + self.world(mode=mode, rows=14, cols=320, brows=14) + ["ram %x 1 %x" % (self.TURNED, turned), "reg 18 %x" % window, "reg 16 11", "reg 4 7", "margin 39"] + self.frames(2)

    def test_the_toy_room_stands_on_its_head_beside_the_picture_too(self):
        up, down = (self.windows(self.toys(t))[0][0] for t in (0, 1))
        self.assertEqual(up[:2], down[:2])
        y0 = up[1]; checked = 0
        for r, row in enumerate(down[2]):
            other = 23 - (y0 + r) - y0   # plane row y shows row 23 - y of the room, mirrored
            if 0 <= y0 + r < 24 and 0 <= other < len(up[2]):
                self.assertEqual(row, [w ^ 0x1000 for w in up[2][other]], y0 + r); checked += 1
        self.assertGreater(checked, 16)

    def test_while_the_room_turns_the_plane_is_empty_outside_it_and_the_sides_are_never_left_out(self):
        for turned in (0, 1):
            wins = self.windows(self.toys(turned, mode=0x10))[0]
            self.assertEqual([(w[1], len(w[2])) for w in wins], [(-8, 32), (24, 32)])
            for _, y0, rows in wins:
                for r, row in enumerate(rows):
                    if not 0 <= y0 + r < 24: self.assertEqual(set(row), {0}, y0 + r)
        # the picture edge on: a window plane over all of it, and the backdrop is drawn at both sides instead, over their full height
        out = self.after(self.run_script(self.toys(1, mode=0x10, window=0x80) + ["echo MARK"] + self.frame(90)))
        self.assertEqual([l.split()[2] for l in self.pick(out, "lbitmap") if l.split()[7] == "224"], ["0", "2"])

    # ---- the pause menu ----
    def test_the_menu_opens_over_the_games_own_pause_only(self):
        self.assertTrue([l for l in self.pick(self.run_script(self.paused()), "lbitmap") if l.endswith(MENU)])
        out = self.run_script(self.opened() + ["pad 80"] + self.frames(12, 10) + ["pad 0"] + self.frames(2, 30))
        self.assertFalse([l for l in self.pick(out, "lbitmap") if l.endswith(MENU)], "the game did not pause: no menu")
        self.assertFalse(self.pick(out, "setpad"))

    def test_the_paused_game_sees_no_button_and_resume_is_one_start_press(self):
        out = self.run_script(self.paused() + ["echo MARK"] + self.press(DOWN, UP) + ["echo KEYS"] + self.press(B, k=40) + ["ram %x 1 0" % PAUSE] + self.frames(3, 50) + ["echo END"] + self.frame(60))
        keys = self.after(out)[:self.after(out).index("KEYS")]
        self.assertEqual(set(self.pick(keys, "setpad")), {"setpad 1 0"})
        self.assertIn("setpad 1 80", self.after(out, "KEYS"))
        self.assertFalse(self.pick(self.after(out, "END"), "lbitmap 2 4", "setpad"))

    def test_go_to_stage_writes_the_stage_then_the_loading_mode(self):
        out = self.after(self.run_script(self.paused(stage=1) + ["echo MARK"] + self.select(GO, RIGHT, A) + ["ram %x 1 0" % PAUSE] + self.frames(3, 60)))
        self.assertEqual(self.pick(out, "write"), ["write %x 2 2" % STAGE, "write %x 2 %x" % (MODE, LOAD)])

    def test_refill_and_invincible_fill_the_power_as_the_game_does_and_never_revive(self):
        full = ["write %x 2 5" % POWER] + ["write %x 2 807c" % (HUD_SLOTS + 2 * i) for i in range(5)] + ["write %x 1 1" % HUD_FLAGS]
        self.assertEqual(self.pick(self.run_script(self.paused(power=2) + self.select(REFILL, A)), "write"), full)
        on = self.paused(power=5) + self.select(INVINCIBLE, RIGHT) + self.resumed() + ["echo MARK"]
        self.assertEqual(self.pick(self.after(self.run_script(on + ["ram %x 2 4" % POWER] + self.frame(90))), "write"), full)
        self.assertFalse(self.pick(self.after(self.run_script(on + ["ram %x 2 0" % POWER] + self.frames(3, 90))), "write"))

    def test_infinite_tries_give_a_lost_try_back(self):
        out = self.after(self.run_script(self.paused(tries=3) + self.select(TRIES_ITEM, RIGHT) + self.resumed() + ["echo MARK", "ram %x 2 2" % TRIES] + self.frames(2, 90)))
        self.assertEqual(self.pick(out, "write"), ["write %x 2 3" % TRIES])

    def test_the_options_screen_has_a_stage_chooser(self):
        out = self.run_script(self.opened(mode=OPTIONS, stage=0) + self.press(C, RIGHT, RIGHT, A))
        self.assertEqual(self.pick(out, "write"), ["write %x 2 2" % STAGE])
        self.assertFalse(self.pick(self.run_script(self.opened(mode=OPTIONS, stage=0) + self.press(C, RIGHT, B)), "write"))

    def test_the_demo_is_left_alone(self):
        out = self.run_script(["init"] + self.world() + ["ram %x 1 1" % DEMO, "margin 39"] + self.frames(3) + ["pad 80"] + self.frame(10) + ["ram %x 1 1" % PAUSE] + self.frames(3, 11))
        self.assertFalse(self.pick(out, "write", "setpad", "rumble"))

    # ---- rumble and state ----
    def test_rumble_follows_the_games_events(self):
        for what, change, want in (("a hit", ["ram %x 2 2" % POWER], True), ("a lost life", ["ram %x 2 0" % POWER], True), ("nothing", [], False)):
            out = self.after(self.run_script(self.opened() + ["echo MARK"] + change + self.frames(2, 40)))
            self.assertEqual(bool(self.pick(out, "rumble")), want, what)
        out = self.after(self.run_script(self.paused() + self.select(RUMBLE, RIGHT) + self.resumed() + ["echo MARK", "ram %x 2 2" % POWER] + self.frames(2, 90)))
        self.assertFalse(self.pick(out, "rumble"), "RUMBLE OFF")

    def test_state_roundtrip_and_refused_loads(self):
        out = self.run_script(self.paused() + self.select(BAR, RIGHT) + ["save"])
        blob = self.pick(out, "state")[-1].split()[1:]
        self.assertEqual(len(blob), 72)
        out = self.run_script(["init", "load " + " ".join(blob), "save", "load 00", "load " + " ".join(["ff"] * 72)])
        self.assertEqual(self.pick(out, "state")[-1].split()[1:], blob)
        self.assertEqual(self.pick(out, "load"), ["load 0", "load 1", "load 1"])


class Manifest(unittest.TestCase):
    @unittest.skipIf(tomllib is None, "Python 3.11+")
    def test_the_manifest(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual([r["sha256"] for r in m["target"]["revision"]], ["2d535ff7eda650a64a9093ba6fabf8d5ac87801b898a76b591db41a1c8e47c4f"])
        self.assertEqual(sorted(s["kind"] for s in m["source"]), ["guest-asm", "native-c11", "rom-edit-set"])
        self.assertEqual(m["presentation"]["widescreen"], "enhanced_gameplay")
        self.assertLessEqual(len(m["scene"]), 32)

    def test_the_guest_routine_and_the_edits_are_the_21x9_activation_packages(self):
        self.assertEqual((PROJECT / "src/retry.asm").read_text(), (SIBLING / "src/retry.asm").read_text())
        strip = lambda p: [l.split("#")[0].strip() for l in (p / "edits/activation.edits").read_text().splitlines() if l.split("#")[0].strip()]
        self.assertEqual(strip(PROJECT), strip(SIBLING))

    def test_only_the_package_files(self):
        self.assertEqual(sorted(str(p.relative_to(PROJECT)) for p in PROJECT.rglob("*") if p.is_file()), ["README.md", "edits/activation.edits", "mod.toml", "package.json", "src/provider.c", "src/retry.asm"])


if __name__ == "__main__": unittest.main()
