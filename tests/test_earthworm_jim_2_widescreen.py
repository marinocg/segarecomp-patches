"""Earthworm Jim 2 Widescreen (patches/genesis/earthworm-jim-2/widescreen): the shared contract of menu_kit_provider.py, and what only this game has: the digits it keeps its numbers in, the order of its levels, the ends of a level,
the backdrops carried on, the figures at the ends of the view and the curtain."""
import pathlib, re, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import menu_kit_provider as S

LEVELS = [0, 1, 10, 2, 9, 5, 3, 6, 7, 8, 14, 15, 4, 11, 13, 12, 16]   # in the order of the game
ENTER = [0x273400, 0x273D0E, 0x273470, 0x273472, 0x273474, 0x273476, 0x273478, 0x27347A, 0x27347C, 0x27448D, 0x273480, 0x27340A, 0x273484, 0x273486, 0x273428, 0x27343C, 0x27348C]
SAT = 0xF800
digits = lambda n: int.from_bytes(b"%04d" % n, "big")


@S.needs_sdk
class Provider(S.Common):
    PROJECT = S.P.ROOT / "patches/genesis/earthworm-jim-2/widescreen"
    IDENTITY = ("earthworm-jim-2-widescreen", "0.1.1", ["2ad42010f092b7f481bd0079a385e8bc3e856eb29d8977803208d2bda81cf755"])
    SOURCES = [("native-c11", "src/provider.c"), ("rom-edit-set", "edits/earthworm-jim-2.edits"), ("guest-asm", "src/streaming.asm")]
    FULL, STAGES, MENU_W = 100, 17, 224
    SCENES = ["level-%02d" % l for l in LEVELS]

    @staticmethod
    def world(stage=0, cam=1000, width=200, energy=FULL, lives=3, ammo=1000):
        return ["ram %x %d %x" % x for x in ((0xA20E, 1, 1), (0xA222, 4, 0x1234), (0xA1A6, 1, LEVELS[stage]), (0xA16A, 2, width), (0xA172, 2, cam), (0xA1EA, 1, 0x30 + lives), (0xFAD9, 1, 0), (0xFADE, 4, digits(ammo)), (0xFAFC, 4, digits(energy)),
                                              (0xFF30, 4, 0x27346E))]

    @staticmethod
    def title(): return ["ram a20e 1 0", "ram a222 4 0", "ram a2ea 4 0", "ram a358 4 85001040", "ram a3c6 4 85001050"]
    STRIPES = ["vram %x 4 22222222" % (3 * 32 + 4 * k) for k in range(8)] + ["vram %x 2 3" % (S.TABLE_A + r * 128 + c * 2) for r in range(0, 28, 2) for c in range(64)]
    walled = lambda self: self.title() + self.STRIPES + ["cram 2 0"]
    pause = staticmethod(lambda on: ["ram feff 1 %x" % on])
    set_energy = staticmethod(lambda v: ["ram fafc 4 %x" % digits(v)])
    set_lives = staticmethod(lambda v: ["ram a1ea 1 %x" % (0x30 + v)])
    ENERGY, LIVES = staticmethod(lambda v: "write fafc 4 %x" % digits(v)), staticmethod(lambda v: "write a1ea 1 %x" % (0x30 + v))
    new_game = lambda self: self.press(S.START, k=50) + ["ram a2ea 1 1"] + self.frames(3, 60) + self.world(stage=2)
    GO = staticmethod(lambda s: ["write ff30 4 %x" % ENTER[s], "write fc98 1 1", "write fbcf 1 1"])
    START = staticmethod(lambda s: ["write a1a6 1 %x" % LEVELS[s], "write ff30 4 %x" % (0x27346E + 2 * s)])

    def registers(self): return ["reg 1 64", "reg 2 30", "reg 3 2c", "reg 4 7", "reg 5 7c", "reg 12 81", "reg 16 1"] + self.PALETTE

    def view(self, *extra, **kw):
        cam = kw.get("cam", 1000)
        return self.wide(self.opened(**kw) + self.picture() + ["hscroll %d" % S.D.L.sx(-cam)] + list(extra))
    def left(self, out): return int(self.pick(out, "view_left")[0].split()[1])

    def test_the_view_stays_inside_the_level_and_the_curtain_hangs_past_it(self):
        for margin in (39, 64):
            for cam, width in ((16, 200), (40, 200), (1000, 200), (200 * 16 - 16 - 320, 200), (16, 22), (24, 24)):
                out = self.view(cam=cam, width=width, margin=margin)
                left, end = self.left(out), width * 16 - 16
                self.assertEqual(self.walls(out), {k: v for k, v in ((0, max(left - (cam - 16), 0)), (2, max(cam + 320 + 2 * margin - left - end, 0))) if v}, (margin, cam, width))
                if width == 200: self.assertEqual(self.walls(out), {}, "a long level fills the view")

    def test_the_second_column_of_lorenzens_soil_is_left_out(self):
        self.assertEqual(self.left(self.view(stage=2, cam=32, margin=64)), 0)

    def test_after_go_to_the_order_goes_on_behind_the_level(self):
        """The game reads on behind the address it was sent to; every level is put back into the order."""
        for s in range(17):
            out = self.writes(self.opened(stage=s) + ["echo MARK", "ram ff30 4 %x" % (ENTER[s] + 2)] + self.frames(1, 60))
            self.assertEqual(out, [] if ENTER[s] + 2 == 0x27346E + 2 * s else ["write ff30 4 %x" % (0x27346E + 2 * s)], s)
        self.assertFalse(self.writes(self.opened(stage=3) + ["echo MARK", "ram ff30 4 27346e"] + self.frames(3, 60)), "an order the game chose stays")

    def test_endless_ammo_is_kept_weapon_by_weapon(self):
        on = self.on("SPECIAL")
        shot = lambda n: ["ram fade 4 %x" % digits(n)]
        self.assertEqual(self.writes(on + ["echo MARK"] + shot(997) + self.frame(2000)), ["write fade 4 %x" % digits(1000)])
        self.assertFalse(self.writes(on + ["echo MARK", "ram fad9 1 2"] + shot(20) + self.frame(2000)), "another weapon has its own rounds")

    def test_the_guns_kick(self):
        self.assertEqual(self.felt(["ram fade 4 %x" % digits(999)]), ["rumble 1 7000 17000 45"])
        self.assertFalse(self.felt(["ram fade 4 %x" % digits(20)]), "rounds taken away are no shot")

    def test_a_backdrop_of_one_screen_goes_on_in_its_mirror(self):
        words = [0x4100 + c for c in range(64)]
        out = self.view(*["hscrollb 0"] + ["vram %x 2 %x" % (S.TABLE_B + r * 128 + c * 2, w) for r in range(32) for c, w in enumerate(words)], stage=0, margin=64)
        (x0, _, rows), = self.windows(out)[1]
        got = [rows[5][c - x0] for c in range(-16, 56)]
        want = [words[c] if 0 <= c < 40 else None for c in range(-16, 56)]
        for k in range(14): want[15 - k] = words[k] ^ 0x800; want[56 + k] = words[39 - k] ^ 0x800
        for k in range(14, 16): want[15 - k] = words[27 - k]; want[56 + k] = words[39 - 27 + k]
        self.assertEqual(got, want)
        self.assertNotIn(1, self.windows(self.view("hscrollb 0", stage=2, margin=64)), "a backdrop that fills its plane is the game's own")

    def test_the_figures_go_to_the_ends_of_the_view_and_the_black_strip_is_left_out(self):
        def entry(i, x, y, size, link, word): return ["vram %x 2 %x" % (SAT + 8 * i, y + 128), "vram %x 2 %x" % (SAT + 8 * i + 2, size << 8 | link), "vram %x 2 %x" % (SAT + 8 * i + 4, word), "vram %x 2 %x" % (SAT + 8 * i + 6, x + 128)]
        table = entry(0, 24, 40, 0, 1, 0xA680) + entry(1, 0, 0, 15, 2, 0xA68C) + entry(2, 8, 8, 5, 3, 0xA500) + entry(3, 150, 100, 5, 0, 0xA500)
        out = self.view(*table, margin=64)
        self.assertEqual(self.pick(out, "suppress"), ["suppress 0 1 2"], "Jim himself stays")
        self.assertEqual([l.split()[3:5] for l in out if l.startswith("vs ")], [["-40", "40"], ["-56", "8"]])
        out = self.wide(self.on("HUD", margin=64) + self.picture() + ["hscroll %d" % S.D.L.sx(-1000)] + table, 3000)
        self.assertEqual([l.split()[3:5] for l in out if l.startswith("vs ")], [["24", "40"], ["8", "8"]], "CLASSIC")

    def test_a_picture_that_reaches_its_edge_stands_in_the_curtain(self):
        cows = ["init"] + self.registers() + self.picture() + ["ram a20e 1 0", "hscroll 0", "margin 64"] + self.frames(2)
        self.assertEqual(self.walls(self.wide(cows + self.STRIPES)), {0: 64, 2: 64})
        self.assertEqual(self.walls(self.wide(cows)), {}, "one colour goes on by itself")


class Waking(S.unittest.TestCase):
    """What stands in a level wakes when the game loads its column or row. Only what depends on nothing but its place may wake earlier, for the wide picture."""
    ASM = (S.P.ROOT / "patches/genesis/earthworm-jim-2/widescreen/src/streaming.asm").read_text()
    EDITS = (S.P.ROOT / "patches/genesis/earthworm-jim-2/widescreen/edits/earthworm-jim-2.edits").read_text()
    CODE = [l for l in (l.split(";")[0].strip() for l in ASM.splitlines()) if l]

    def routine(self, name, end): return self.CODE[self.CODE.index(name + ":"):self.CODE.index(end + ":")]

    def test_the_four_edges_lead_to_their_own_routine(self):
        entries = re.findall(r"^usa bytes 0x(\w+) 33fc(\w{4})00fffe(f[24]) 4ef9(\w{8})4e71$", self.EDITS, re.M)
        self.assertEqual(entries, [("00256510", "0ff0", "f2", "002ff000"), ("0025651a", "1150", "f2", "002ff004"), ("002565b4", "0ff0", "f4", "002ff008"), ("002565be", "10e0", "f4", "002ff00c")])
        at = self.CODE.index("org usa 0x002ff000")
        self.assertEqual(self.CODE[at + 1:at + 5], ["bra.w wake_left", "bra.w wake_right", "bra.w wake_top", "bra.w wake_bottom"], "four bytes each")

    def test_every_thing_wakes_at_the_games_own_columns_and_rows(self):
        for name, end, place in (("game_left", "wake_right", "move.w #0x0ff0,0xfffef2"), ("game_right", "game_column", "move.w #0x1150,0xfffef2"),
                                 ("wake_top", "wake_bottom", "move.w #0x0ff0,0xfffef4"), ("wake_bottom", "wake_row", "move.w #0x10e0,0xfffef4")):
            self.assertIn(place, self.routine(name, end))
        self.assertIn("jsr @wake_column", self.routine("game_column", "place"))
        self.assertIn("jsr @wake_row_game", self.routine("wake_row", "early_row"))
        self.assertNotIn("usa u16 0x002565fc", self.EDITS, "a row of the game's own length")

    def test_only_simple_kinds_wake_early_and_only_with_room_to_spare(self):
        kinds = [int(n) for l in self.CODE[self.CODE.index("kinds:") + 1:] for n in l.replace("dc.b", "").split(",")]
        self.assertEqual(len(kinds), 256)
        self.assertLessEqual(set(kinds), {0, 1, 2, 3})
        self.assertEqual([kinds[k] for k in (0x71, 0x77, 0x4B)], [3, 2, 2], "the lift chair, the cats, and what stands with the chair")
        self.assertEqual(kinds[0], 0)
        early = self.routine("early_here", "put_back")
        self.assertIn("cmpi.w #1,d1", early)
        self.assertEqual(self.CODE.count("bsr.s early_here") + self.CODE.count("bsr.w early_here"), 2, "asked in the row and in the column")


if __name__ == "__main__": S.unittest.main()
