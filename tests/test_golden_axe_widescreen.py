"""Golden Axe, II and III Widescreen (patches/genesis/golden-axe*/widescreen): the shared contract of streets_of_rage_provider.py (menu, options, chooser, walls, state) on FABRICATED work RAM and VRAM, and what these three
packages have of their own: the game's name tables as the scenery, the ends of a stage, the status bar drawn again at the ends of the view, the magic."""
import pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import streets_of_rage_provider as S

B, C, A, LEFT, RIGHT = S.B, S.C, S.A, S.LEFT, S.RIGHT
WALL = "224"


class Axe(S.Common):
    WORD, STAGES = "stage", 8
    FROM, EDITS = 0, None
    PICTURE_REGISTERS = []

    def registers(self): return super().registers() + self.PICTURE_REGISTERS

    def test_every_round_has_its_own_scene(self):
        for r in range(self.STAGES): self.assertIn("scene stage-%d" % (r + 1), self.run_script(self.opened(rnd=r)))
        self.assertEqual([s["id"] for s in self.manifest["scene"]][:self.STAGES], ["stage-%d" % (i + 1) for i in range(self.STAGES)])
        self.assertEqual([s["id"] for s in self.manifest["scene"]][self.STAGES:], self.MORE_SCENES)

    MORE_SCENES = []

    def test_go_to_uses_the_games_own_way_into_a_round(self):
        go = lambda way, k=A: self.writes(self.paused(rnd=0) + self.select(self.item("STAGE"), way, k) + ["echo MARK"] + self.pause(0) + self.frames(3, 60))
        self.assertEqual(go(RIGHT), self.GO(1))
        self.assertEqual(go(LEFT), self.GO(self.STAGES - 1), "before the first comes the last")
        self.assertFalse(go(RIGHT, B), "B stays")

    def test_the_options_wait_for_play(self):
        self.assertFalse(self.writes(self.on("LIVES", "INVINCIBLE", "MAGIC") + self.world(state=self.TITLE, energy=9, lives=1) + self.frames(2, 1990) + ["echo MARK"] + self.frames(4, 2000)))

    def test_the_manifest(self):
        m = self.manifest
        self.assertEqual((m["mod"]["id"], m["mod"]["version"], [r["sha256"] for r in m["target"]["revision"]]), self.IDENTITY)
        self.assertEqual([s["kind"] for s in m["source"]], ["native-c11", "rom-edit-set"])
        self.assertEqual((m["geometry"]["aspect_max"], m["abi"]), ("2:1", {"native": 2, "minor": 7}))
        self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "raw", "dither_blending": "checkerboard"})
        self.assertEqual(m["capabilities"]["optional"], ["output.rumble"])
        self.assertEqual({x["space"] for x in m["memory"]}, {"m68k.work_ram"})
        files = sorted(str(p.relative_to(self.PROJECT)) for p in self.PROJECT.rglob("*") if p.is_file())
        self.assertEqual([f for f in files if f != "package.json"], ["README.md", "edits/scenery.edits", "mod.toml", "src/provider.c"])

    def test_the_rom_edits_only_widen_the_sprite_window(self):
        """... and the strip of the street that the game draws."""
        lines = [l.split() for l in (self.PROJECT / "edits/scenery.edits").read_text().splitlines() if l.strip() and not l.startswith("#")]
        self.assertEqual([(l[1], int(l[2], 16), int(l[3], 16), int(l[4], 16)) for l in lines], [("u16",) + e for e in self.EDITS])

    # ---- the view ----
    def walls(self, out): return {int(l.split()[2]): int(l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == WALL}

    def test_the_view_stays_inside_the_stage_and_walls_cover_only_what_is_beyond_it(self):
        for margin in (39, 64):
            for cam in self.CAMERAS:
                out = self.wide(self.on("HUD", cam=cam) + ["margin %d" % margin], 3000)   # CLASSIC: the bar shares no layer with a wall
                left, m = map(int, self.pick(out, "view_left")[0].split()[1:])
                right = 2 * m - left
                self.assertTrue(m == margin and 0 <= left <= 80 and 0 <= right <= 80, (margin, cam, left))
                self.assertEqual(self.walls(out), {k: v for k, v in ((0, max(self.FROM - (cam - left), 0)), (2, max(cam + 320 + right - self.END, 0))) if v}, (margin, cam))
                if margin == 39: self.assertFalse(self.walls(out), "a 16:9 view of a street never needs one")

    def test_the_walls_are_cut_from_the_view_at_4_3(self):
        self.assertFalse(self.pick(self.run_script(self.opened(state=self.TITLE, margin=0)), "scene", "generic", "window"))

    def test_a_page_of_text_on_black_stays_black_to_both_sides(self):
        """200 cells of letters are no picture; 300 are. A backdrop that shines alone is a sky in III and a flash between two pages in the others."""
        for cells, sky, lit in ((200, 0, False), (300, 0, True), (0, 1, self.SKY), (0, 2, self.SKY)):
            words = ["vram %x 2 1" % (S.TABLE_A + (6 + i // 40) * 128 + i % 40 * 2) for i in range(cells)] + ["vram %x 4 11111111" % (32 + 4 * k) for k in range(8)]
            out = self.after(self.run_script(["init"] + self.registers() + ["reg 7 %d" % (sky & 1)] + ["cram 0 e0e0"] * (sky >> 1) + self.world(state=self.TITLE) + self.NO_TITLE + words + ["margin 39"] + self.frames(2) + ["echo MARK"] + self.frame(9)))
            self.assertEqual([int(l.split()[6]) > 0 for l in self.pick(out, "bitmap") if l.split()[4] == WALL], [lit] * 2)

    NO_TITLE, SKY = [], False

    def test_the_magic_stays_full(self):
        self.assertEqual(self.writes(self.on("MAGIC") + ["echo MARK"] + self.set_magic(1) + self.frame(2000)), [self.MAGIC])
        self.assertEqual(self.felt(self.set_magic(0), before=self.set_magic(3)), ["rumble 1 60000 45000 700"])

    def test_player_two_has_a_gamepad_of_their_own(self):
        self.assertTrue(self.felt(self.TWO_HURT, before=self.TWO, who=2))
        self.assertFalse(self.felt(self.TWO_HURT, before=self.TWO, who=1))
        self.assertFalse(self.felt(self.foe(10), before=self.TWO + self.foe(16)), "with two players a blow has no name on it")

    def bar(self, margin, *options):
        """The layers that hold the bar, as (anchor, width, height)."""
        out = self.wide((self.on(*options) if options else self.opened()) + self.BAR + ["margin %d" % margin], 3000)
        return [(l.split()[2], l.split()[6], l.split()[7]) for l in self.pick(out, "lbitmap") if l.split()[7] != WALL], out

    def test_the_status_bar_goes_to_the_ends_of_the_view_unless_classic(self):
        for margin in (39, 64):
            shown, out = self.bar(margin)
            self.assertEqual(sorted({a for a, _, _ in shown}), ["0", "2"])
            self.assertEqual(sum(int(w) for a, w, h in shown if h == shown[0][2]), 320 + 2 * margin, "the two halves cover the view")
            self.assertEqual(self.pick(out, "suppress"), self.TAKEN)
        self.assertFalse(self.bar(39, "HUD")[0])
        self.assertFalse(self.pick(self.bar(39, "HUD")[1], "suppress"))

    TAKEN = []


@S.needs_sdk
class GoldenAxe(Axe):
    PROJECT = S.P.ROOT / "patches/genesis/golden-axe/widescreen"
    IDENTITY = ("golden-axe-widescreen", "0.1.0", ["e9f5340ecf8151253eb6fcda136c4d4d8940e373340ce2eeb2bf24f9f6c1004d"])
    TITLE, PLAY, FULL, END = 0x8004, 0x800C, 0x30, 1536
    CAMERAS = (0, 30, 600, 1536 - 340, 1536 - 320)
    EDITS = [(0xF82, 0x178, 0x198), (0xFB6, 0x7218, 0x721A), (0xFBA, 0x180, 0x1A0), (0x10DC, 0x72FA, 0x72FB), (0x10E0, 0x1A0, 0x1B0), (0xB84C, 0x20, 0)]

    @staticmethod
    def world(state=PLAY, rnd=0, cam=600, energy=FULL, lives=3, magic=3):
        return ["ram %x %d %x" % x for x in ((0xC172, 2, state), (0xFE2C, 2, rnd), (0xC210, 2, cam), (0xC202, 2, 96), (0xC104, 2, 2), (0xC1A0, 1, 0), (0xFE34, 2, 0), (0xFE7C, 1, lives), (0xFE7E, 1, energy), (0xFE80, 1, magic), (0xFE83, 1, 0))]

    pause = staticmethod(lambda on: ["ram c175 1 %x" % (0xFF * on)])
    set_energy = staticmethod(lambda v: ["ram fe7e 1 %x" % v])
    set_lives = staticmethod(lambda v: ["ram fe7c 1 %x" % v])
    set_magic = staticmethod(lambda v: ["ram fe80 1 %x" % v])
    foe = staticmethod(lambda v: ["ram d180 2 b1", "ram d1e4 1 %x" % v])
    new_game = lambda self: ["ram c172 2 8008"] + self.frames(1, 60) + ["ram c172 2 800c"]
    ENERGY, LIVES, MAGIC = staticmethod(lambda v: "write fe7e 1 %x" % v), staticmethod(lambda v: "write fe7c 1 %x" % v), "write fe80 1 6"
    GO, START = staticmethod(lambda r: ["write fe2c 2 %x" % r, "write c170 2 c"]), staticmethod(lambda r: ["write fe2c 2 %x" % r])
    TWO, TWO_HURT = ["ram c104 2 12", "ram fe8c 1 3", "ram fe8e 1 30"], ["ram fe8e 1 10"]
    BAR = ["vram %x 4 11111111" % (0x40 + 4 * k) for k in range(8)] + ["vram c102 2 2", "vram cc9c 2 2"]

    def test_the_iris_goes_on_beside_the_picture(self):
        """Its cells are the front plane's own: a row that ends in curtain goes on as curtain, another as nothing."""
        out = self.wide(self.opened(margin=64) + ["vram %x 2 855e" % (S.TABLE_A + r * 128 + c * 2) for r in (3, 9) for c in (0, 39)])
        for x0, _, rows in self.windows(out)[0]:
            self.assertIn(x0, (-12, 40))
            self.assertEqual([i for i, r in enumerate(rows) if set(r) == {0x855E}], [3, 9])
            self.assertTrue(all(set(r) == {0} for i, r in enumerate(rows) if i not in (3, 9)))
        self.assertEqual(self.pick(out, "generic"), ["generic 1 224 " + " ".join(["ff"] * 28)])


@S.needs_sdk
class GoldenAxe2(Axe):
    PROJECT = S.P.ROOT / "patches/genesis/golden-axe-2/widescreen"
    IDENTITY = ("golden-axe-2-widescreen", "0.1.0", ["5fb310a3b4f25121d4340ad9e7d1ca8a305032d74a6a14b151d6911e41dd1005"])
    TITLE, PLAY, FULL, FROM, END, STAGES = "title", 3, 48, 160, 1600, 7
    CAMERAS = (160, 190, 700, 1600 - 340, 1600 - 320)
    EDITS = [(0xBA78, 0x3E, 0x3A), (0xBAA6, 0x5501, 0x5D01), (0xBE06, 0x5501, 0x5D01), (0xBF36, 0x10, 0x18)]

    @staticmethod
    def world(state=PLAY, rnd=0, cam=700, energy=FULL, lives=3, magic=3):
        title = state == "title"
        return (["ram %x %d %x" % x for x in ((0x7A0, 1, 0x0C if title else 4), (0x7D6, 1, 0 if title else state), (0x7E6, 2, rnd), (0x1FDE, 2, cam), (0x1FD2, 2, 220), (0x78D, 1, 0), (0x78E, 1, 1), (0x7F4, 1, 1),
                (0x7F4 + 0x83, 1, 0), (0x7F4 + 0x8C, 1, lives), (0x7F4 + 0x8E, 1, magic))] + GoldenAxe2.set_energy(energy))

    pause = staticmethod(lambda on: ["ram 7 1 %x" % on])
    bars = staticmethod(lambda at, v: ["ram %x 2 %x" % (at + 0x4A, ((v + 15) // 16) << 8 | (v - ((v + 15) // 16 - 1) * 16 if v else 0))])
    set_energy = staticmethod(lambda v: GoldenAxe2.bars(0x7F4, v))
    set_lives = staticmethod(lambda v: ["ram 880 1 %x" % v])
    set_magic = staticmethod(lambda v: ["ram 882 1 %x" % v])
    foe = staticmethod(lambda v: ["ram 93c 1 1"] + GoldenAxe2.bars(0x93C, v))
    new_game = lambda self: ["ram 7a0 1 4", "ram 7d6 1 0"] + self.frames(1, 60) + ["ram 7d6 1 1"]
    ENERGY, LIVES, MAGIC = staticmethod(lambda v: "write 83e 2 %x" % (v // 16 << 8 | 16)), staticmethod(lambda v: "write 880 1 %x" % v), "write 882 1 8"
    GO, START = staticmethod(lambda r: ["write 7e6 2 %x" % ((r - 1) & 0xFFFF), "write 3f0a 1 0", "write 78e 1 1", "write 7d6 1 d"]), staticmethod(lambda r: ["write 7e6 2 %x" % r])
    TWO, TWO_HURT = ["ram 78e 1 3", "ram 898 1 1", "ram 924 1 3", "ram 8e2 2 310"], ["ram 8e2 2 110"]
    BAR = ["vram %x 4 11111111" % (0x40 + 4 * k) for k in range(8)] + ["vram %x 2 8002" % (S.TABLE_B + 24 * 128 + c * 2) for c in (2, 36)]

    def test_a_game_with_two_players_is_the_same_game(self):
        """It is another part of the program (5, not 4)."""
        two = ["ram 7a0 1 5"] + self.TWO
        out = self.wide(self.opened(rnd=3, margin=64) + two)
        self.assertIn("scene stage-4", out)
        self.assertFalse(self.walls(out))
        self.assertTrue(self.felt(self.TWO_HURT, before=two, who=2))
        title = self.opened(state=self.TITLE)
        self.assertEqual(self.pick(self.after(self.run_script(title + self.press(C, RIGHT, RIGHT) + ["echo MARK"] + self.press(A, k=40) + ["ram 7a0 1 5", "ram 7d6 1 0"] + self.frames(1, 60) + ["ram 7d6 1 1"] + self.frames(2, 80))), "write"), self.START(2))

    def test_the_chooser_is_there_on_the_title_and_in_its_menu(self):
        shown = lambda lines: [l for l in self.pick(self.wide(self.opened(state="title", margin=0) + self.scene() + lines), "lbitmap")]
        self.assertTrue(shown([]), "who skips the story lands in the menu")
        self.assertTrue(shown(["ram 7a0 1 7", "ram 2702 4 732a8"]))
        self.assertFalse(shown(["ram 7a0 1 7"]), "the story")


@S.needs_sdk
class GoldenAxe3(Axe):
    PROJECT = S.P.ROOT / "patches/genesis/golden-axe-3/widescreen"
    IDENTITY = ("golden-axe-3-widescreen", "0.1.0", ["bee1df2f62794c14eedbf8bd0a61da5d9944c0a8e01807fdd3cad812e02638c7"])
    TITLE, PLAY, FULL, FROM, END, STAGES = "title", 3, 0x33, 256, 0x9C0, 13
    CAMERAS = (256, 290, 900, 0x9C0 - 340, 0x9C0 - 320)
    MORE_SCENES = ["title"]
    EDITS = [(0xCE30, 0x3E, 0x3A), (0xCE5C, 0x5501, 0x5D01), (0xD120, 0x5501, 0x5D01), (0xD258, 0x10, 0x18), (0x2D5A, 0x28, 0x60), (0x2D8A, 0x168, 0x1A0)]

    @staticmethod
    def world(state=PLAY, rnd=0, cam=900, energy=FULL, lives=3, magic=3):
        title = state == "title"
        return ["ram %x %d %x" % x for x in ((0xC766, 1, 0 if title else state), (0xC6F2, 4, 0x14F16 if title else 0), (0xC72A, 2, 0 if title else 0x8100), (0xC776, 2, rnd), (0xC778, 2, 0), (0xC77A, 2, 0), (0xDCA4, 2, cam), (0xDC4A, 1, 0),
                (0xC7A4, 1, 0 if title else 1), (0xC7A4 + 0x13C, 1, lives), (0xC7A4 + 0x140, 1, magic), (0xC7A4 + 0x142, 1, energy), (0xC7A4 + 0x144, 1, 0))]

    pause = staticmethod(lambda on: ["ram c008 1 %x" % on])
    set_energy = staticmethod(lambda v: ["ram c8e6 1 %x" % v])
    set_lives = staticmethod(lambda v: ["ram c8e0 1 %x" % v])
    set_magic = staticmethod(lambda v: ["ram c8e4 1 %x" % v])
    foe = staticmethod(lambda v: ["ram ca64 1 1", "ram cba6 1 %x" % v])
    new_game = lambda self: ["ram c6f2 4 0", "ram c72a 2 100"] + self.frames(1, 60) + ["ram c766 1 1"]
    ENERGY, LIVES, MAGIC = staticmethod(lambda v: "write c8e6 1 %x" % v), staticmethod(lambda v: "write c8e0 1 %x" % v), "write c8e4 1 6"
    GO, START = staticmethod(lambda r: ["write c776 2 %x" % r, "write c77a 2 ffff", "write dc64 2 0", "write c766 1 7"]), staticmethod(lambda r: ["write c776 2 %x" % r])
    TWO, TWO_HURT = ["ram c904 1 1", "ram ca40 1 3", "ram ca46 1 33"], ["ram ca46 1 10"]
    BAR = ["vram %x 4 11111111" % (0x31E * 32 + 4 * k) for k in range(8)] + ["vram f800 4 8c0001", "vram f804 4 831e0090", "vram f808 4 8c0002", "vram f80c 4 831e0190", "vram f810 4 f00000", "vram f814 4 100100"]
    TAKEN = ["suppress 0 1"]
    NO_TITLE, SKY = ["ram c6f2 4 0"], True

    def test_the_water_behind_the_title_goes_on(self):
        for call in (0x14F16, 0x15054):
            out = self.after(self.run_script(["init"] + self.registers() + self.scene() + self.world(state="title") + ["ram c6f2 4 %x" % call, "margin 64"] + self.frames(2) + ["echo MARK"] + self.frame(9)))
            self.assertIn("scene title", out)
            self.assertEqual(len(self.pick(out, "generic")), 2)
            self.assertFalse(self.walls(out))

    def test_the_title_and_the_menus_stand_between_two_lit_walls(self):
        """The other pictures of one screen: not the title, whose water goes on."""
        self.shut = True
        super().test_the_title_and_the_menus_stand_between_two_lit_walls()

    def test_the_walls_are_black_while_the_picture_is(self):
        self.shut = True
        super().test_the_walls_are_black_while_the_picture_is()

    def frames(self, *a, **k): return (["ram c6f2 4 0"] if getattr(self, "shut", False) else []) + super().frames(*a, **k)

    def test_the_last_fight_is_play_in_the_street_of_the_stage_before(self):
        """The last foe comes back once more: states of their own (0x12 to 0x15) after the scene at the castle (0x11), which is a picture of one screen."""
        view = lambda state: self.wide(["init"] + self.registers() + self.scene() + self.world(state=state, rnd=12, cam=0x9C0) + ["ram c778 2 12", "margin 64"], 3000)
        for state in (0x12, 0x13, 0x14, 0x15): self.assertEqual(set(self.walls(view(state))), {2}, "the stage ends at the right, whatever the plane holds there")
        self.assertEqual(set(self.walls(view(0x11))), {0, 2})
        self.assertEqual(self.writes(self.on("MAGIC") + ["ram c766 1 15", "echo MARK"] + self.set_magic(1) + self.frame(2000)), [self.MAGIC])
        self.assertFalse(self.writes(self.on("MAGIC") + ["ram c766 1 12", "echo MARK"] + self.set_magic(1) + self.frame(2000)))

    def test_go_to_waits_for_a_magic_to_end(self):
        lines = self.paused(rnd=0) + self.select(self.item("STAGE"), RIGHT, A) + ["ram dc4a 1 1"] + self.pause(0) + self.frames(3, 60) + ["echo MARK"]
        self.assertFalse(self.writes(lines + self.frames(3, 70)))
        self.assertEqual(self.writes(lines + ["ram dc4a 1 0"] + self.frames(3, 80)), self.GO(1))


del Axe   # the shared base is no test of its own: collected, it would count as a skipped one

if __name__ == "__main__": S.unittest.main()
