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

    room = []   # what makes the stage another width

    def street(self, *cams, margin=64, **kw):
        """A stage that the camera has gone through, 8 pixels a frame: from cams[0] to cams[-1], its planes with it. Every cell of a column shows the column's own word."""
        lines = ["init"] + self.registers() + self.world(cam=cams[0], **kw) + ["margin %d" % margin]
        for n, cam in enumerate(cams): lines += self.table(cam) + self.world(cam=cam, **kw) + self.room + ["hscroll%s %d" % (p, (512 - cam) % 1024 - 512) for p in ("", "b")] + self.frame(20 + n)
        return self.wide(lines, 3000)

    @staticmethod
    def word(c): return 0x100 + c % 0x500

    def table(self, cam):
        """What the game's own drawing leaves in the 64 columns: those from 48 pixels left of the picture on."""
        first = cam // 8 - 6
        return ["vram %x 2 %x" % (plane + row * 128 + c % 64 * 2, self.word(c)) for plane in (S.TABLE_A, S.TABLE_B) for row in (0, 5, 12) for c in range(first, first + 64)]

    def shown(self, out):
        """{plane column: word} of the window of the street, and where the picture stands in the view."""
        left, m = map(int, self.pick(out, "view_left")[0].split()[1:])
        planes = [w for p, ws in self.windows(out).items() for w in ws if len(w[2]) == 29]
        return left, m, [{(x0 + i) % 128: w for i, w in enumerate(rows[5 - y0 % 32])} if len(rows) > 5 else {} for x0, y0, rows in planes]

    def test_a_plane_that_jumps_is_another_street(self):
        """A scene that is being set up shows for a moment cells of somewhere else: they are not taken for the street."""
        cams = [self.END - 320 - 8 * i for i in range(20, -1, -1)]
        cam = cams[-1]
        lines = ["init"] + self.registers() + self.world(cam=cams[0]) + ["margin 64"]
        put = lambda c: ["hscroll%s %d" % (p, (512 - c) % 1024 - 512) for p in ("", "b")]
        for n, c in enumerate(cams): lines += self.table(c) + self.world(cam=c) + self.room + put(c) + self.frame(20 + n)
        junk = ["vram %x 2 7ab" % (plane + 5 * 128 + c * 2) for plane in (S.TABLE_A, S.TABLE_B) for c in range(64)]
        out = self.wide(lines + junk + put(cam - 200) + self.frame(60) + self.table(cam) + put(cam) + self.frame(61) + self.frame(62), 3000)
        for p in self.shown(out)[2]: self.assertNotIn(0x7AB, p.values())

    def test_an_end_of_a_stage_moves_the_view_and_needs_no_wall(self):
        for margin in (39, 64):
            for cams in ([self.FROM], [self.FROM] * 3 + [self.FROM + 8 * i for i in range(1, 6)], [self.END - 320 - 8 * i for i in range(30, -1, -1)]):
                out = self.street(*cams, margin=margin)
                left, m, planes = self.shown(out)
                room = cams[-1] - self.FROM, self.END - 320 - cams[-1]
                self.assertEqual((left, m), (min(max(margin, 2 * margin - room[1]), room[0]), margin), (margin, cams[-1]))
                self.assertFalse(self.walls(out), (margin, cams[-1]))
                self.assertEqual(len(planes) > 0, left > 48 or 2 * margin - left > 80, "the street of its own memory only where the game's tables end")
                for p in planes:
                    for c in range(-(-(cams[-1] - left) // 8), (cams[-1] + 320 + 2 * m - left) // 8): self.assertEqual(p[c % 128], self.word(c), (margin, cams[-1], c))

    def test_what_was_never_shown_is_mirrored(self):
        """A state loaded at the end of a stage: further left than the game's own table goes, the columns beside it stand turned around."""
        cam = (self.END - 320) // 8
        left, _, planes = self.shown(self.street(self.END - 320))
        self.assertEqual(left, 128)
        for p in planes: self.assertEqual([p[c % 128] for c in range(cam - 16, cam - 8)], [self.word(c) | 0x800 for c in range(cam + 3, cam - 5, -1)])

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
    EDITS = [(0xF82, 0x178, 0x198), (0xFB6, 0x7218, 0x721A), (0xFBA, 0x180, 0x1A0), (0x10DC, 0x72FA, 0x72FE), (0x10E0, 0x1A0, 0x1E0), (0xB84C, 0x20, 0)]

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

    def test_a_room_narrower_than_the_view_goes_on_in_its_own_cells(self):
        """The last room is 320 pixels wide, that of stage 6 416: no wall beside them, their own edge turned around."""
        for blocks, first in ((20, 8), (26, 2)):
            self.room = ["ram c202 2 %x" % blocks]
            left, _, planes = self.shown(self.street(0, 0, 0))
            self.assertEqual((left, len(planes)), (first * 8, 1))
            self.assertFalse(self.walls(self.street(0, 0, 0)))
            last = blocks * 2 - 1
            self.assertEqual([planes[0][c % 128] for c in (-first, -1, 0, last, last + 1, last + first)], [self.word(c) | 0x800 * f for c, f in ((first - 1, 1), (0, 1), (0, 0), (last, 0), (last, 1), (last - first + 1, 1))])

    def test_the_crests_of_the_water_go_on(self):
        """Twelve sprites side by side from the picture's first column on: the same two pieces beside it, under the bar or without one."""
        sat = [x for i in range(12) for x in ("vram %x 4 %x" % (S.SAT + i * 8, (128 + 203) << 16 | 0x0E00 | i + 1), "vram %x 4 %x" % (S.SAT + i * 8 + 4, (0x61A8 + 12 * (i & 1)) << 16 | 128 + 32 * i))]
        art = ["vram %x 4 11111111" % (0x1A8 * 32 + 4 * k) for k in range(24 * 8)]
        for options in ((), ("HUD",)):
            base = (self.on(*options) if options else self.opened()) + self.BAR + ["margin 64"]
            pixels = lambda more: sum(int(l.split()[6]) for l in self.pick(self.wide(base + more, 3000), "bitmap"))
            self.assertGreater(pixels(sat + art), pixels(art), options)
            self.assertEqual(pixels(sat[2:] + art), pixels(art), "eleven are something else")

    def test_the_iris_goes_on_beside_the_picture(self):
        """Its cells are the front plane's own: a row that ends in curtain goes on as curtain, another as nothing."""
        out = self.wide(self.opened(margin=39) + ["vram %x 2 855e" % (S.TABLE_A + r * 128 + c * 2) for r in (3, 9) for c in (0, 39)])
        for x0, _, rows in self.windows(out)[0]:
            self.assertIn(x0, (-16, 40))
            self.assertEqual([i for i, r in enumerate(rows) if set(r) == {0x855E}], [3, 9])
            self.assertTrue(all(set(r) == {0} for i, r in enumerate(rows) if i not in (3, 9)))
        self.assertEqual(self.pick(out, "generic"), ["generic 1 224 " + " ".join(["ff"] * 28)])

    def test_the_dragon_wipes_the_trees_at_the_sides_too(self):
        """The highest magic takes the patterns of the thin trees for the dragon and wipes the cells that showed them, in the name table alone."""
        cams = [self.END - 320 - 8 * i for i in range(20, -1, -1)]
        cam = cams[-1]
        lines = ["init"] + self.registers() + self.world(cam=cams[0]) + ["margin 64"]
        for n, c in enumerate(cams): lines += self.table(c) + self.world(cam=c) + ["hscroll%s %d" % (p, (512 - c) % 1024 - 512) for p in ("", "b")] + self.frame(20 + n)
        far = (cam - 120) // 8                                             # remembered, and no longer in the table
        tile = self.word(far) & 0x7FF
        seen = lambda more: [p.get(far % 128) for p in self.shown(self.wide(lines + more + self.frame(60) + self.frame(61), 3000))[2]]
        self.assertTrue(set(seen([])) == {self.word(far)}, seen([]))
        self.assertTrue(set(seen(["ram c104 1 8", "vram %x 4 12345678" % (tile * 32)])) == {0})
        self.assertTrue(set(seen(["ram c104 1 8"])) == {self.word(far)}, "a magic that takes nothing")
        self.assertTrue(set(seen(["vram %x 4 12345678" % (tile * 32)])) == {self.word(far)}, "patterns that move")


@S.needs_sdk
class GoldenAxe2(Axe):
    PROJECT = S.P.ROOT / "patches/genesis/golden-axe-2/widescreen"
    IDENTITY = ("golden-axe-2-widescreen", "0.1.0", ["5fb310a3b4f25121d4340ad9e7d1ca8a305032d74a6a14b151d6911e41dd1005"])
    TITLE, PLAY, FULL, FROM, END, STAGES = "title", 3, 48, 160, 1600, 7
    CAMERAS = (160, 190, 700, 1600 - 340, 1600 - 320)
    EDITS = [(0xBA78, 0x3E, 0x3A), (0xBAA6, 0x5501, 0x5D01), (0xBE06, 0x5501, 0x5D01), (0xBF36, 0x10, 0x18), (0xC0F4, 0x3769, 0x3751), (0xC0F6, 0x0, 0x46), (0xC0F8, 0x46, 0x3752), (0xC0FA, 0x376A, 0x48), (0xC0FC, 0x0, 0x3755), (0xC0FE, 0x48, 0x4E), (0xC100, 0x376D, 0x4251), (0xC102, 0x0, 0x4252), (0xC104, 0x4E, 0x4255), (0xC106, 0x4269, 0x3768), (0xC108, 0x0, 0x2), (0xC10A, 0x426A, 0x4A), (0xC10C, 0x0, 0x3768), (0xC10E, 0x426D, 0x6), (0xC110, 0x0, 0x4C), (0xC112, 0x1768, 0x5828), (0xC114, 0x2, 0x3), (0xC116, 0x4A, 0x48E7), (0xC118, 0x1768, 0x64), (0xC11A, 0x3, 0x6100), (0xC11C, 0x4B, 0xFD98), (0xC11E, 0x1768, 0x300E), (0xC120, 0x6, 0xE318), (0xC122, 0x4C, 0x600), (0xC124, 0x1768, 0x10), (0xC126, 0x7, 0xE218), (0xC128, 0x4D, 0x3740), (0xC12A, 0x48E7, 0x3C), (0xC12C, 0x64, 0x4E71), (0xC12E, 0x6100, 0x4E71), (0xC130, 0xFD84, 0x4E71)]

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
    BAR = ["vram %x 4 11111111" % (0x40 + 4 * k) for k in range(8)] + ["vram %x 2 8002" % (S.TABLE_B + 24 * 128 + c * 2) for c in (2, 36)] + ["vram %x 2 8002" % (S.TABLE_B + 25 * 128 + c * 2) for c in (2, 36)]

    def test_the_first_drawing_moves_on_within_its_row(self):
        """The four cells further right: rol.b #1, addi.b #16, ror.b #1 of the place in the table. A plain addition would go into the next row, and the whole street would stand 8 pixels lower."""
        new = [e[2] for e in self.EDITS]
        self.assertTrue(any(new[i:i + 7] == [0x300E, 0xE318, 0x0600, 0x0010, 0xE218, 0x3740, 0x003C] for i in range(len(new))))
        self.assertNotIn(0x504E, new)
        rol, ror = (lambda b: (b << 1 | b >> 7) & 255), (lambda b: (b >> 1 | b << 7) & 255)
        for place in range(0, 256, 2): self.assertEqual(ror(rol(place) + 16 & 255), place & 0x80 | place + 8 & 0x7F)

    def test_a_stage_that_opens_from_black_opens_at_the_sides_too(self):
        """The game empties its table and opens the picture cell by cell: what it drew first, further right, does not stand there before."""
        cams = [self.FROM] * 3 + [self.FROM + 8 * i for i in (1, 2)]
        lines = ["init"] + self.registers() + self.world(cam=self.FROM) + ["margin 64"]
        for n, c in enumerate(cams): lines += self.table(c) + self.world(cam=c) + ["hscroll%s %d" % (p, -c) for p in ("", "b")] + self.frame(20 + n)
        black = ["vram %x 2 0" % (t + i * 2) for t in (S.TABLE_A, S.TABLE_B) for i in range(64 * 28)]
        beyond = [c % 128 for c in range((cams[-1] + 320 + 80) // 8, (cams[-1] + 320 + 112) // 8)]
        for closed, want in (([], [self.word(c) for c in beyond]), (black, [0] * len(beyond))):
            planes = self.shown(self.wide(lines + closed + self.frame(40), 3000))[2]
            self.assertTrue(planes)
            for p in planes: self.assertEqual([p[c] for c in beyond], want)

    def test_a_game_with_two_players_is_the_same_game(self):
        """It is another part of the program (5, not 4)."""
        two = ["ram 7a0 1 5"] + self.TWO
        out = self.wide(self.opened(rnd=3, margin=64) + two)
        self.assertIn("scene stage-4", out)
        self.assertFalse(self.walls(out))
        self.assertTrue(self.felt(self.TWO_HURT, before=two, who=2))
        title = self.opened(state=self.TITLE)
        self.assertEqual(self.pick(self.after(self.run_script(title + self.press(C, RIGHT, RIGHT) + ["echo MARK"] + self.press(A, k=40) + ["ram 7a0 1 5", "ram 7d6 1 0"] + self.frames(1, 60) + ["ram 7d6 1 1"] + self.frames(2, 80))), "write"), self.START(2))

    def test_the_status_bar_stays_at_the_ends_after_a_magic(self):
        """The game leaves the bar's rows one pixel beside their place then."""
        def bars(hs):
            return self.pick(self.wide(self.opened(margin=64) + self.BAR + ["hscrollb %d" % hs] + self.frame(30), 3000), "bitmap")
        self.assertTrue(bars(0))
        self.assertEqual([l.split()[1:6] for l in bars(-1)], [l.split()[1:6] for l in bars(0)])
        self.assertFalse(bars(-40), "a plane that has gone elsewhere is no bar")

    def test_the_words_of_the_ending_are_no_status_bar(self):
        """They go down through the bar's rows, but leave every second one empty."""
        def bars(before, *row):
            text = ["vram %x 2 8002" % (S.TABLE_B + r * 128 + c * 2) for r in row for c in range(8, 32)]
            return self.pick(self.wide(self.opened(margin=64) + before + text + self.frame(30), 3000), "bitmap")
        self.assertTrue(bars(self.BAR))
        self.assertTrue(bars(self.BAR, 22), "a stage whose scenery lies before the players above the bar")
        self.assertFalse(bars(self.BAR[:8], 22, 24, 26))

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
    EDITS = [(0xCE30, 0x3E, 0x3A), (0xCE5C, 0x5501, 0x5D01), (0xD120, 0x5501, 0x5D01), (0xD258, 0x10, 0x18), (0xD376, 0x47F8, 0x2768), (0xD378, 0xC408, 0x4), (0xD37A, 0x377C, 0x4A), (0xD37C, 0x1, 0x5828), (0xD37E, 0x74, 0x5), (0xD380, 0x2768, 0x377C), (0xD382, 0x10, 0x1), (0xD384, 0x6E, 0x74), (0xD386, 0x2768, 0x3751), (0xD388, 0x14, 0x46), (0xD38A, 0x5A, 0x3769), (0xD38C, 0x2768, 0x10), (0xD38E, 0x18, 0x48), (0xD390, 0x5E, 0x3769), (0xD392, 0x3751, 0x20), (0xD394, 0x46, 0x4E), (0xD396, 0x3769, 0x4251), (0xD398, 0x10, 0x4269), (0xD39A, 0x48, 0x10), (0xD39C, 0x3769, 0x4269), (0xD3A0, 0x4E, 0x2F09), (0xD3A2, 0x4251, 0x4EBA), (0xD3A4, 0x4269, 0xFE38), (0xD3A6, 0x10, 0x300E), (0xD3A8, 0x4269, 0xE318), (0xD3AA, 0x20, 0x600), (0xD3AC, 0x2768, 0x10), (0xD3AE, 0x4, 0xE218), (0xD3B0, 0x4A, 0x3740), (0xD3B2, 0x2F09, 0x3C), (0xD3B4, 0x4EBA, 0x4E71), (0xD3B6, 0xFE36, 0x4E71), (0x2D5A, 0x28, 0x60), (0x2D8A, 0x168, 0x1A0)]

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

    def test_the_first_drawing_moves_on_within_its_row(self):
        """The four cells further right: rol.b #1, addi.b #16, ror.b #1 of the place in the table. A plain addition would go into the next row, and the whole street would stand 8 pixels lower."""
        new = [e[2] for e in self.EDITS]
        self.assertTrue(any(new[i:i + 7] == [0x300E, 0xE318, 0x0600, 0x0010, 0xE218, 0x3740, 0x003C] for i in range(len(new))))
        self.assertNotIn(0x504E, new)
        rol, ror = (lambda b: (b << 1 | b >> 7) & 255), (lambda b: (b >> 1 | b << 7) & 255)
        for place in range(0, 256, 2): self.assertEqual(ror(rol(place) + 16 & 255), place & 0x80 | place + 8 & 0x7F)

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

    def test_a_magic_that_borrows_a_plane_leaves_no_trace(self):
        """It draws itself in the plane behind the street, with a scroll of its own: shown as it is while it runs, and not taken for the street afterwards."""
        cams = [self.FROM + 8 * i for i in range(12)]
        cam, first = cams[-1], cams[-1] // 8 - 6
        lines = ["init"] + self.registers() + self.world(cam=cams[0]) + ["margin 64"]
        for n, c in enumerate(cams): lines += self.table(c) + self.world(cam=c) + ["hscroll%s %d" % (p, -c) for p in ("", "b")] + self.frame(20 + n)
        art = ["vram %x 2 %x" % (S.TABLE_B + 5 * 128 + c * 2, 0x7AA) for c in range(64)]
        magic = lines + ["ram dc4a 1 6", "hscrollb 384"] + art + self.frame(40) + self.frame(41)
        planes = lambda out: self.shown(out)[2]
        self.assertTrue(any(p and set(p.values()) == {0x7AA} for p in planes(self.wide(magic, 3000))), "the magic itself, as wide as the view")
        after = magic + ["hscrollb %d" % -cam] + ["vram %x 2 %x" % (S.TABLE_B + 5 * 128 + c % 64 * 2, self.word(c)) for c in range(first, first + 64)]
        for runs in (7, 0):
            out = self.wide(after + ["ram dc4a 1 %d" % runs] + self.frame(42) + self.frame(43), 3000)
            left, _, shown = self.shown(out)
            self.assertEqual(left, 64)
            for p in shown: self.assertEqual([p[c % 128] for c in range((cam - left) // 8, first)], [self.word(c) for c in range((cam - left) // 8, first)])

    def test_a_row_that_a_magic_wipes_is_wiped_at_the_sides_too(self):
        """The game empties the plane behind the street and brings it back a few rows at a time."""
        cams = [self.FROM + 8 * i for i in range(12)]
        cam = cams[-1]
        lines = ["init"] + self.registers() + self.world(cam=cams[0]) + ["margin 64"]
        for n, c in enumerate(cams): lines += self.table(c) + self.world(cam=c) + ["hscroll%s %d" % (p, -c) for p in ("", "b")] + self.frame(20 + n)
        wipe = lambda row: ["vram %x 2 %x" % (S.TABLE_B + row * 128 + c * 2, 0) for c in range(64)]
        left = lambda out, row: [[rows[(row - y0) % 32][0] for x0, y0, rows in ws if len(rows) == 29] for p, ws in sorted(self.windows(out).items())]
        before, after = (left(self.wide(lines + ["ram dc4a 1 1"] + x + self.frame(40) + self.frame(41), 3000), 5) for x in ([], wipe(5)))
        self.assertEqual(before[0], after[0], "the street itself is as it was")
        self.assertTrue(all(before[1]))
        self.assertEqual(after[1], [0] * len(before[1]))

    def test_a_backdrop_that_stands_still_in_its_middle_is_followed_by_the_games_own_scroll(self):
        """The hills behind the first street move, the rest of their plane does not: the columns the game has written over come from the memory."""
        cams = [self.FROM + 8 * i for i in range(20)]
        lines = ["init"] + self.registers() + self.world(cam=cams[0]) + ["margin 64"]
        split = lambda c: ["ram dc9a 2 %x" % (-c & 0xFFFF), "ram dcba 2 %x" % (-c & 0xFFFF), "hscroll %d" % -c, "hscrollb %d" % -c, "stillb 112"]
        for n, c in enumerate(cams): lines += self.table(c) + self.world(cam=c) + split(c) + self.frame(20 + n)
        out = self.wide(lines, 3000)
        left, m, planes = self.shown(out)
        self.assertEqual(len(planes), 2)
        for p in planes:
            for c in range((cams[-1] - left) // 8, (cams[-1] + 320 + 2 * m - left) // 8): self.assertEqual(p[c % 128], self.word(c), c)

    def test_a_slow_backdrop_has_no_gap_at_its_first_column(self):
        """A backdrop slower than the street still shows its first column when the camera has left the start of a stage: at 16:9 too, what is left of it is the backdrop turned around."""
        cams = [self.FROM + 8 * i for i in range(8)]
        slow = lambda c: -((c - self.FROM) // 2)
        lines = ["init"] + self.registers() + self.world(cam=cams[0]) + ["margin 39"]
        for n, c in enumerate(cams): lines += self.table(c) + self.world(cam=c) + ["ram dc9a 2 %x" % (-c & 0xFFFF), "ram dcba 2 %x" % (slow(c) & 0xFFFF), "hscroll %d" % -c, "hscrollb %d" % slow(c)] + self.frame(20 + n)
        left, _, planes = self.shown(self.wide(lines, 3000))
        self.assertEqual((left, len(planes)), (39, 2))
        self.assertTrue(planes[1][0])
        self.assertEqual([planes[1][c % 128] for c in (-1, -2)], [planes[1][c] ^ 0x800 for c in (0, 1)])

    def test_the_last_fight_is_play_in_the_street_of_the_stage_before(self):
        """The last foe comes back once more: states of their own (0x12 to 0x15) after the scene at the castle (0x11), which is a picture of one screen."""
        view = lambda state: self.wide(["init"] + self.registers() + self.scene() + self.world(state=state, rnd=12, cam=0x9C0) + ["ram c778 2 12", "margin 64"], 3000)
        for state in (0x12, 0x13, 0x14, 0x15): self.assertEqual((self.walls(view(state)), self.pick(view(state), "view_left")), ({}, ["view_left 128 64"]), "the stage ends at the right")
        self.assertEqual(set(self.walls(view(0x11))), {0, 2})
        self.assertEqual(self.writes(self.on("MAGIC") + ["ram c766 1 15", "echo MARK"] + self.set_magic(1) + self.frame(2000)), [self.MAGIC])
        self.assertFalse(self.writes(self.on("MAGIC") + ["ram c766 1 12", "echo MARK"] + self.set_magic(1) + self.frame(2000)))

    def test_go_to_waits_for_a_magic_to_end(self):
        lines = self.paused(rnd=0) + self.select(self.item("STAGE"), RIGHT, A) + ["ram dc4a 1 1"] + self.pause(0) + self.frames(3, 60) + ["echo MARK"]
        self.assertFalse(self.writes(lines + self.frames(3, 70)))
        self.assertEqual(self.writes(lines + ["ram dc4a 1 0"] + self.frames(3, 80)), self.GO(1))


del Axe   # the shared base is no test of its own: collected, it would count as a skipped one

if __name__ == "__main__": S.unittest.main()
