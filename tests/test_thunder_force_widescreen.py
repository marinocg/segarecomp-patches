"""Thunder Force II, III and IV Widescreen (patches/genesis/thunder-force-<number>/widescreen): the contract of the kit they share with the games of test_side_kit.py, and what each has of its own, on FABRICATED
work RAM and VRAM (no ROM, no game data). Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import pathlib, sys, unittest
from unittest import mock
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_side_kit as K
import test_castle_widescreen as W

DOWN, LEFT, RIGHT, C, A = K.DOWN, K.LEFT, K.RIGHT, K.C, K.A
PATCHES, ram, scroll = K.PATCHES, K.ram, K.scroll
GAMES = {"kid-chameleon": "streaming", "thunder-force-ii": "stage", "thunder-force-iii": "stage", "thunder-force-iv": "stage"}
Side = K.KidChameleon.__bases__[0]   # the shared contract; the first game stands for the others that have the kit


class Files(K.Files):
    def setUp(self):
        games = mock.patch.object(K, "GAMES", GAMES)
        games.start()
        self.addCleanup(games.stop)


class ThunderForce(Side):
    """What the three games have in common: the guest code keeps a few words of its own, GO TO and the chooser are orders to it, and the stage goes on beside the picture on both sides from its first step."""
    PLACED = ((600, 64),)
    HELPERS = ("SHIPS", "WEAPONS")
    BAR = 32

    @classmethod
    def setUpClass(cls):
        if cls.PROJECT is None: raise unittest.SkipTest("the shared base")
        super().setUpClass()

    def test_the_status_bar_covers_the_whole_view(self):
        for margin in (39, 64):
            for how in (self.opened(margin=margin), self.on("HUD", margin=margin)):
                out = self.after(self.run_script(how + ["echo MARK"] + self.frame(3000)))
                self.assertEqual([l.split()[6:8] for l in self.pick(out, "lbitmap")], [[str(160 + margin), str(self.BAR)]] * 2)

    def test_a_demonstration_is_wide_but_has_no_menu(self):
        out = self.run_script(self.opened(lines=self.play() + self.DEMONSTRATION) + ["pad 80"] + self.frame(10) + ["pad 0"] + self.PAUSE + self.frames(2, 11))
        self.assertIn("scene stage", out)
        self.assertFalse(self.menu(out) + self.pick(out, "write", "setpad"))

    def test_no_go_to_once_the_game_is_lost(self):
        self.assertFalse(self.writes(self.paused() + self.GONE + ["echo MARK"] + self.select(self.item("GO"), RIGHT, A) + self.UNPAUSE + self.frames(3, 60)))

    def test_an_order_that_the_guest_code_took_is_given_once(self):
        title = self.opened(lines=self.title()) + self.press(C, RIGHT, A) + self.START_NOW
        self.assertFalse(self.writes(title + self.TAKEN + self.frames(2, 80) + ["echo MARK"] + self.title() + self.frames(2, 90)))


class ThunderForce2(ThunderForce):
    PROJECT = PATCHES / "thunder-force-ii/widescreen"
    PLACES, WORD, BAR = 9, "stage", 24
    PAUSE, UNPAUSE = ram(_a004=(2, 1)), ram(_a004=(2, 0))
    FELT = [([], ram(_8000=(1, 3)), "rumble 1 65535 50000 700"), ([], ram(_9808=(4, 500)), "rumble 1 60000 40000 500")]
    WORSE = ram(_981c=(2, 1))
    KEPT = [(("SHIPS",), ram(_981c=(2, 2)), ["write 981c 2 3"]), (("SHIPS",), ram(_981c=(2, 4)), []), (("WEAPONS",), ram(_99ea=(4, 0xFFFF0000)), ["write 99ea 4 ffffffff"]), (("WEAPONS",), ram(_8000=(1, 3), _99ea=(4, 0)), []),
            (("SAFE",), ram(_9a82=(2, 0)), ["write 9a82 2 ff"])]
    DEMONSTRATION, GONE, TAKEN = ram(_9bac=(2, 1)), ram(_8000=(1, 3)), ram(_a006=(2, 0), _a000=(2, 0))

    @staticmethod
    def play(cam=600): return ["reg 17 0", "reg 18 3"] + ram(_a008=(2, 1), _a006=(2, 0), _981a=(2, 1), _981c=(2, 3)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_a008=(2, 0), _a006=(2, 1), _b382=(2, 0xFF00))
    def GO(self, n): return ["write a002 2 %x" % n, "write a000 2 1"]
    START = GO

    def test_no_damage_is_given_back(self):
        self.assertEqual(self.writes(self.on("SAFE") + ["pad 80"] + self.frame(1100) + ["pad 0"] + self.PAUSE + self.frames(2, 1101) + ["echo MARK"] + self.press(*([DOWN] * self.item("SAFE")), LEFT, k=1200) + self.resumed(1900)), ["write 9a82 2 0"])

    def test_the_claws_of_the_part_that_is_played(self):
        for part, at in ((0, "9a00"), (1, "9a04")):
            self.assertEqual(self.writes(self.paused() + ram(_9a38=(2, part)) + ["echo MARK"] + self.select(self.item("CLAWS"), A)), ["write %s 2 2" % at])


class ThunderForce3(ThunderForce):
    PROJECT = PATCHES / "thunder-force-iii/widescreen"
    PLACES, WORD = 8, "stage"
    PAUSE, UNPAUSE = ram(_f386=(2, 1)), ram(_f386=(2, 0))
    FELT = [([], ram(_a802=(2, 2)), "rumble 1 65535 50000 700"), (ram(_a804=(2, 3)), ram(_a804=(2, 2)), "rumble 1 40000 40000 200"), ([], ram(_f2a4=(4, 3000)), "rumble 1 60000 40000 600")]
    WORSE = ram(_f2b4=(2, 1))
    KEPT = [(("SHIPS",), ram(_f2b4=(2, 2)), ["write f2b4 2 3"]), (("SHIPS",), ram(_f2b4=(2, 2), _f318=(2, 1)), []), (("WEAPONS",), ram(_f38c=(2, 0)), ["write f38c 2 1"])]
    DEMONSTRATION, GONE, TAKEN = ram(_f29e=(2, 1)), ram(_f318=(2, 1)), ram(_f388=(2, 0), _f380=(2, 0))

    @staticmethod
    def play(cam=600): return ["reg 17 0", "reg 18 4"] + ram(_f38a=(2, 1), _f388=(2, 0), _f2b4=(2, 3), _f176=(2, 4 * cam), _f17a=(2, 4 * cam)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_f38a=(2, 0), _f388=(2, 1), _8b76=(2, 0xFF01))
    def GO(self, n): return ["write f382 2 %x" % n, "write f384 2 %x" % (((1 << n) - 1 if n >= 5 else 0) << 8), "write f380 2 1"]
    START = GO

    def test_the_columns_ahead_come_from_the_games_own_map(self):
        out = self.pick(self.run_script(self.opened(margin=64)), "window")
        self.assertTrue(out)
        self.assertFalse(self.pick(self.run_script(self.opened(margin=0)), "window"))

    def test_shield_and_claw(self):
        self.assertEqual(self.writes(self.paused() + ["echo MARK"] + self.select(self.item("SHIELD"), A)), ["write a804 2 3"])
        self.assertEqual(self.writes(self.paused() + ["echo MARK"] + self.select(self.item("CLAW"), A)), ["write a802 2 1"])
        self.assertFalse(self.writes(self.paused() + ram(_a802=(2, 2)) + ["echo MARK"] + self.select(self.item("SHIELD"), A)), "never revives")


class ThunderForce4(ThunderForce):
    PROJECT = PATCHES / "thunder-force-iv/widescreen"
    PLACES, WORD = 10, "stage"
    PAUSE, UNPAUSE = ram(_f300=(2, 1)), ram(_f300=(2, 0))
    FELT = [([], ram(_f2fa=(2, 1)), "rumble 1 65535 50000 700"), (ram(_8004=(2, 3)), ram(_8004=(2, 2)), "rumble 1 40000 40000 200"), ([], ram(_f08e=(4, 3000)), "rumble 1 60000 40000 600")]
    WORSE = ram(_f2f0=(2, 1))
    KEPT = [(("SHIPS",), ram(_f2f0=(2, 2)), ["write f2f0 2 3"]), (("SHIPS",), ram(_f2f0=(2, 2), _f2fa=(2, 0xFFFF)), []), (("WEAPONS",), ram(_f2dc=(2, 3)), ["write f2dc 2 ff"])]
    DEMONSTRATION, GONE, TAKEN = ram(_f2fe=(2, 1)), ram(_f2fa=(2, 0xFFFF)), ram(_f38c=(2, 0), _f380=(2, 0))
    NUMBER = [0, 1, 2, 3, 4, 5, 6, 8, 7, 9]

    @staticmethod
    def play(cam=600): return ["reg 17 0", "reg 18 4"] + ram(_f38a=(2, 1), _f38c=(2, 0), _f05c=(4, 0x00010203), _f2f0=(2, 3)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_f38a=(2, 0), _f38c=(2, 1))
    def order(self, n, place, stages): return ["write f382 2 %x" % self.NUMBER[n], "write f384 2 %x" % place, "write f386 4 %x" % stages, "write f380 2 1"]
    def GO(self, n): return self.order(n, min(n, 3), 0x00010203)
    def START(self, n): return self.order(n, 0 if n < 4 else 3, int("".join("%02x" % s for s in [n] * (n < 4) + [s for s in range(4) if s != n]), 16))

    def test_a_stage_keeps_its_place_in_the_players_order(self):
        go = lambda more: self.writes(self.paused() + more + ["echo MARK"] + self.select(self.item("GO"), RIGHT, A) + self.UNPAUSE + self.frames(3, 60))
        self.assertEqual(go(ram(_f05c=(4, 0x03020100))), self.order(1, 2, 0x03020100))
        self.assertEqual(go(ram(_f05c=(4, 0x03030303))), self.order(1, 1, 0x00010203), "no order at all")

    def test_shield_and_claw(self):
        self.assertEqual(self.writes(self.paused() + ["echo MARK"] + self.select(self.item("SHIELD"), A)), ["write 8004 2 3"])
        self.assertEqual(self.writes(self.paused() + ["echo MARK"] + self.select(self.item("CLAW"), A)), ["write 8002 2 1"])

    GATE = 0x182   # the first tile of the gate's six sprites (32 pixels wide and high each; the two in the middle begin 8 pixels further right)

    def last_stage(self, camera, across, *more, margin=39):
        """the last stage with plane B scrolled `across` to the right"""
        lines = ["reg 16 1", "hscrollb %d" % across] + ram(_f0b8=(2, 9), _f27c=(2, camera)) + list(more) + ["echo MARK"] + self.frame(9)
        return self.after(self.run_script(self.opened(margin=margin) + lines))

    def gate(self, *args, **kw):
        out = self.last_stage(*args, "cram 33 e0e0", *("vram %x 4 11111111" % (t * 32 + 4 * k) for t in range(self.GATE, self.GATE + 48) for k in range(8)), **kw)
        return [int(l.split()[5]) for l in self.pick(out, "bitmap") if l.split()[4] == "192"]

    def test_the_gate_stands_whole_beside_the_picture(self):
        whole = 32 * 192 - 2 * 8 * 32   # one half
        self.assertEqual(self.gate(0x1100, 376, margin=64), [whole + 16 * 192], "its middle at 368: the last 16 pixels lie beyond the view")
        self.assertEqual(self.gate(0x1100, 328), [whole], "its middle at the edge of the picture: the right half, turned over")
        for camera, across in ((0x1000, 376), (0x1200, 376), (0x1100, 100)): self.assertFalse(self.gate(camera, across, margin=64), "not yet, the game's own by now, or out of the view")

    def test_the_last_room_is_the_same_on_both_sides(self):
        """The game fills the strip left of the picture in part (cells 32 .. 39 of plane B) and nothing right of it (16 .. 23)."""
        plane = 0xE000
        def cells(rows, filled):
            put = lambda c, l, w: "vram %x 2 %x" % (plane + 2 * (l * 64 + c), w)
            return [put(c, l, 0x4000) for l in range(32) for c in [*range(16, 24), *range(32, 40)] if l not in filled or c < 32] + [put(32 + x, l, 0x6100 + 16 * (l % 4) + x) for l in filled for x in range(8)] + \
                [put(40 + x, l, 0x6200 + 16 * (l % 4) + x) for l in rows for x in range(8)]
        def seen(out):
            (w,) = [l.split() for l in self.pick(out, "window") if l.split()[1] == "1"]
            col, row, wide = int(w[2]), int(w[3]), int(w[4])
            return lambda c, l: int(w[6 + ((l - row) % 32) * wide + (c - col) % 64], 16)
        for filled, strip in ((range(8), lambda x, l: 0x6100 + 16 * (l % 4) + x), ((), lambda x, l: 0x6A00 + 16 * (l % 4) + 7 - x)):
            at = seen(self.last_stage(0x2444, 191, *cells(range(32), filled), margin=64))
            for l in range(32):
                for x in range(8):
                    self.assertEqual(at(32 + x, l), strip(x, l), "shown once, known in every row; never shown, the wall beside it")
                    self.assertEqual(at(23 - x, l), strip(x, l) ^ 0x0800, "the right side is the left one, turned over")
        self.assertFalse([l for l in self.pick(self.last_stage(0x1000, 191), "window") if l.split()[1] == "1"], "not before that room")


del Side, ThunderForce   # the bases hold no game

if __name__ == "__main__": unittest.main()
