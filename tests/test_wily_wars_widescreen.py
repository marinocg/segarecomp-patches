"""Mega Man: The Wily Wars Widescreen (patches/genesis/mega-man-the-wily-wars/widescreen): the shared contract of menu_kit_provider.py for a picture of 256 pixels, and what only this game has: the section of rooms and its
ends, the doors and the ways up and down, the bars and the score, figures far outside, and the way into its fifty stages."""
import pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import menu_kit_provider as S

IDS = [*range(10), *range(20, 34), *range(40, 59), *range(60, 67)]
SAT = 0xF800
PLAY, WALK, RIGHT_, UP_, NOTHING = 0xCDAA, 0x2C78, 0x2F52, 0x31B0, 0x32E
WEAPONS = [0xCB40 + 4 * i for i in range(30) if i != 12]

TOWER_SET = ["write %x 2 %x" % (0xCBBE + 2 * i, v) for i, v in enumerate([5, 2, 15, 12, 11, 21, 24, 27, 28, 30, 18])]
OWN = lambda *ids: ["write %x 1 1" % (0xCB3E + 4 * i) for i in ids if i != 13]
TOWER_SET = [x for l in TOWER_SET for x in (l, *OWN(int(l.split()[3], 16)))]


@S.needs_sdk
class Provider(S.Common):
    PROJECT = S.P.ROOT / "patches/genesis/mega-man-the-wily-wars/widescreen"
    IDENTITY = ("mega-man-the-wily-wars-widescreen", "0.1.1", ["98f36274e4d73feefaba0e812024a6cecda2d864a2cbed7363b9d357f2e6a582"])
    SOURCES = [("native-c11", "src/provider.c"), ("rom-edit-set", "edits/the-wily-wars.edits"), ("guest-asm", "src/world.asm")]
    FULL, STAGES, MENU_W = 0x1C, 50, 224
    SCENES = ["game-%d" % (i // 20 + 1) for i in IDS]

    @staticmethod
    def world(stage=0, cam=600, section=(0, 2048), energy=FULL, lives=3, camera=WALK, drawn=None):
        first, last = drawn or (max(section[0], cam - 112) // 16, min(section[1], cam + 256 + 112) // 16)
        return ["ram %x %d %x" % x for x in ((0xA15A, 4, PLAY), (0xA1DA, 4, camera), (0xA220, 2, cam), (0xCA42, 4, 0), (0xCA78, 2, IDS[stage]), (0xCB38, 2, lives), (0xA3FE, 1, energy),
                                              (0xF800, 2, first), (0xF802, 2, last), (0xF808, 2, section[0]), (0xF80A, 2, section[1]))]

    title = staticmethod(lambda: ["ram a15a 4 17124", "ram a1da 4 0"])
    walled = lambda self: self.title() + ["cram %d 0" % i for i in range(64)]
    pause = staticmethod(lambda on: ["ram ca42 4 %x" % (0x20003 if on else 0)])
    set_energy, set_lives = staticmethod(lambda v: ["ram a3fe 1 %x" % v]), staticmethod(lambda v: ["ram cb38 2 %x" % v])
    ENERGY, LIVES = staticmethod(lambda v: "write a3fe 1 %x" % v), staticmethod(lambda v: "write cb38 2 %x" % v)
    new_game = lambda self: self.press(S.START, k=50) + self.frames(60, 60) + ["ram a15a 4 1164a"] + self.frames(2, 200)
    GO = staticmethod(lambda s: ["write %x 4 0" % (0xACBA + 4 * i) for i in range(8)] + ["write ca76 2 %x" % (IDS[s] // 20), "write ca78 2 %x" % IDS[s], "write ca7a 2 0", "write cc48 2 0", "write dd14 2 0"] + (TOWER_SET if IDS[s] >= 60 else []) + [
                                                                                          "write a1da 4 32e", "write a2da 4 32e", "write a15a 4 cfde"])
    START = staticmethod(lambda s: Provider.GO(s) + ([] if s >= 43 else OWN(*[range(1, 8), range(8, 20), range(20, 31)][IDS[s] // 20])) + ["write cb38 2 2"] + ["write %x 1 1c" % a for a in WEAPONS])

    def test_the_tower_has_weapons(self):
        """Without the game's own question the list is empty (zeros), which its weapon menu cannot show."""
        chosen = ["ram %x 2 %x" % (0xCBBE + 2 * i, v) for i, v in enumerate([3, 0xFFFF, 4, 5, 6, 8, 9, 10, 7, 0xFFFF, 0xFFFF])]
        for ram, want in (([], TOWER_SET), (chosen, OWN(3, 4, 5, 6, 8, 9, 10, 7))):
            out = self.writes(self.paused(stage=44) + ram + ["echo MARK"] + self.press(S.DOWN, S.LEFT, S.RIGHT, S.A) + self.pause(0) + self.frames(6, 80))
            self.assertEqual([l for l in out if l.startswith("write cb")], want)

    def registers(self): return self.picture() + ["width 256", "reg 1 64", "reg 2 30", "reg 3 2c", "reg 4 7", "reg 5 7c", "reg 12 0", "reg 16 1"] + self.PALETTE

    def view(self, *extra, margin=96, n=40, **kw): return self.wide(self.opened(margin=margin, **kw) + ["hscroll %d" % S.D.L.sx(-kw.get("cam", 600))] + list(extra) + self.frames(n, 100))
    def left(self, out): return int(self.pick(out, "view_left")[0].split()[1])

    def test_the_view_stays_inside_the_section_and_the_steel_stands_past_it(self):
        for cam, left in ((600, 96), (0, 0), (50, 50), (2048 - 256, 192), (2048 - 256 - 20, 172)):
            out = self.view(cam=cam, drawn=(0, 128))
            self.assertEqual((self.left(out), self.walls(out)), (left, {}), cam)
        out = self.view(cam=512, section=(512, 768))
        self.assertEqual((self.left(out), self.walls(out)), (96, {0: 96, 2: 96}), "a room that stands alone")

    def test_through_a_door_the_picture_comes_to_the_middle_and_upwards_it_stands_still(self):
        start = self.opened(margin=96, cam=0, drawn=(0, 128)) + ["hscroll 0"] + self.frames(5, 100)
        def lefts(camera, n): return [int(l.split()[1]) for l in self.pick(self.after(self.run_script(start + ["ram a1da 4 %x" % camera, "echo MARK"] + self.frames(n, 200))), "view_left")]
        self.assertEqual(lefts(RIGHT_, 18), [6 * i for i in range(1, 17)] + [96, 96])
        self.assertEqual(set(lefts(UP_, 18)), {0})

    def test_a_stage_stays_until_it_is_dark(self):
        lost = self.opened(margin=96) + ["hscroll %d" % S.D.L.sx(-600), "ram a1da 4 %x" % NOTHING]
        self.assertEqual(self.walls(self.wide(lost)), {}, "a life is lost")
        self.assertEqual(self.walls(self.wide(lost + ["cram %d 0" % i for i in range(64)] + self.frames(2, 50) + self.PALETTE)), {0: 96, 2: 96}, "after the dark it is another picture")

    def entry(self, i, x, y, size, link, word): return ["vram %x 2 %x" % (SAT + 8 * i + o, v) for o, v in ((0, y + 128), (2, size << 8 | link), (4, word), (6, x + 128 & 0x1FF))]
    def figures(self, out): return [(int(l.split()[3]), int(l.split()[4])) for l in out if l.startswith("vs ")]

    def test_the_bars_and_the_score(self):
        table = self.entry(0, 16, 16, 3, 1, 0x8550) + self.entry(1, 104, 8, 0, 2, 0x85BA) + self.entry(2, 100, 100, 5, 0, 0x8300)
        out = self.view(*table)
        self.assertEqual((self.pick(out, "suppress"), self.figures(out)), (["suppress 0 1"], [(16 - 96, 16), (104, 8)]))
        out = self.view(*table, cam=0, drawn=(0, 128))
        self.assertEqual(self.figures(out), [(16, 16), (104 + 96, 8)], "at the left end of a section the picture is at the left end of the view")
        out = self.view(*table, cam=512, section=(512, 768))
        self.assertEqual((self.pick(out, "suppress"), self.figures(out)), ([], []), "in a room of its own they stay")
        self.assertEqual(self.pick(self.wide(self.on("HUD", margin=96) + ["hscroll %d" % S.D.L.sx(-600)] + table, 3000), "suppress"), [], "CLASSIC")

    def test_a_figure_far_outside_does_not_come_back_on_the_other_side(self):
        """512 positions for a view of 448 pixels and figures up to 32 wide: past the end of the nine bits the console puts it on the other side."""
        out = self.wide(self.on("HUD", margin=96) + ["hscroll %d" % S.D.L.sx(-600)] + self.entry(0, -110, 50, 15, 1, 0x0300) + self.entry(1, 370, 60, 5, 2, 0x0300) + self.entry(2, 100, 70, 5, 0, 0x0300), 3000)
        for x, y in self.figures(out): self.assertTrue(-128 <= x < 384, (x, y))
        out = self.view(*self.entry(0, 370, 60, 5, 0, 0x0300), cam=0, drawn=(0, 128))
        self.assertEqual(self.figures(out), [], "inside a view that reaches 448: the console's own")
        out = self.view(*self.entry(0, 380, 60, 5, 0, 0x0300), cam=2048 - 256, drawn=(0, 128))
        self.assertEqual(self.figures(out), [(380 - 512, 60)], "a view that begins at -192")

    def test_endless_weapons(self):
        full = ["ram %x 1 1c" % a for a in WEAPONS]
        on = self.on("SPECIAL") + full + self.frame(1500)
        self.assertEqual(self.writes(on + ["echo MARK", "ram cb44 1 19"] + self.frame(2000)), ["write cb44 1 1c"])
        self.assertFalse(self.writes(on + ["echo MARK", "ram cb70 1 2"] + self.frame(2000)), "the thirteenth number is not a weapon")

    def test_a_door_is_felt(self):
        self.assertEqual(self.felt(["ram a1da 4 %x" % RIGHT_]), ["rumble 1 14000 22000 60"])

    def test_the_menu_and_two_wide_walls_fit(self):
        """The layers hold 65536 pixels: with the menu open the left wall stands on the overlay instead."""
        out = self.wide(self.paused(margin=96, cam=512, section=(512, 768)))
        self.assertTrue(self.pick(out, "lbitmap"))
        self.assertLessEqual(sum(int(l.split()[6]) * int(l.split()[7]) for l in self.pick(out, "lbitmap")), 65536)
        self.assertEqual(self.walls(out), {2: 96})
        self.assertTrue([w for w in self.pick(out, "bitmap") if "96 224" in w], "the left one")


class Doors(S.unittest.TestCase):
    def test_the_two_rooms_the_game_looks_at_are_looked_at_every_frame(self):
        """A door and what starts its boss stand past the end of a section, where the line of figures is cut off. The game looks 24 pixels to the left and 264 to the right of its camera whether the picture moves or not."""
        asm = (Provider.PROJECT / "src/world.asm").read_text()
        code = [l.split(";")[0].strip() for l in asm[asm.index("\nframe:\n"):].splitlines()]
        code = [l for l in code if l]
        self.assertEqual(code[1:8], ["bsr limits", "move.w 0xffa220,d1", "subi.w #24,d1", "bsr specials", "move.w 0xffa220,d1", "addi.w #264,d1", "bsr specials"], "before anything can leave the routine")
        body = code[code.index("specials:"):code.index("set_out_line:")]
        self.assertFalse([l for l in body if "0xfff808" in l or "0xfff80a" in l or l.startswith("b")], "not cut off at the ends of the section")


if __name__ == "__main__": S.unittest.main()
