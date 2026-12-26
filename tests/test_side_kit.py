"""Kid Chameleon, Sonic Spinball, Gunstar Heroes, Sonic 3D Blast Director's Cut, Rocket Knight Adventures, Sparkster and Ristar Widescreen (patches/genesis/<game>/widescreen): the contract of the kit they share (src/kit.h: pause menu, options, title chooser, side
pictures, rumble, state) and what each has of its own, on FABRICATED work RAM and VRAM (no ROM, no game data), through the mock ABI 2 host of streets_of_rage_provider.py.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import pathlib, re, sys, unittest
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import streets_of_rage_provider as S
import test_castle_widescreen as W

UP, DOWN, LEFT, RIGHT, B, C, A = S.UP, S.DOWN, S.LEFT, S.RIGHT, S.B, S.C, S.A
GAMES = {"kid-chameleon": "streaming", "sonic-spinball": "streaming", "gunstar-heroes": "raster", "sonic-3d-blast-directors-cut": "mailbox", "rocket-knight-adventures": "ram_code", "sparkster": None, "ristar": "ranges"}
PATCHES = S.P.ROOT / "patches/genesis"


def ram(**at): return ["ram %s %d %x" % (k[1:], n, v) for k, (n, v) in at.items()]


class Files(unittest.TestCase):
    """What needs neither the SDK nor a compiler."""
    def test_the_kit_is_the_same_file_in_every_package(self):
        self.assertEqual(len({(PATCHES / g / "widescreen/src/kit.h").read_bytes() for g in GAMES}), 1)

    @unittest.skipIf(S.tomllib is None, "Python 3.11+")
    def test_the_manifests(self):
        for g, asm in GAMES.items():
            root = PATCHES / g / "widescreen"
            m = S.tomllib.loads((root / "mod.toml").read_text())
            self.assertEqual((m["mod"]["id"], m["mod"]["version"], len(m["target"]["revision"])), (g + "-widescreen", "0.1.0", 1))
            self.assertEqual([(s["kind"], s["path"]) for s in m["source"]], [("native-c11", "src/provider.c"), ("native-c11", "src/kit.h")] + [("guest-asm", "src/%s.asm" % asm)] * (asm is not None) + [("rom-edit-set", "edits/widescreen.edits")])
            self.assertEqual((m["geometry"]["aspect_max"], m["abi"]), ("2:1", {"native": 2, "minor": 7}))
            self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "raw", "dither_blending": "checkerboard", **({"processor_speed": "233"} if g == "sonic-spinball" else {})})
            self.assertEqual(m["capabilities"]["optional"], ["output.rumble"])
            self.assertEqual(len(m["scene"]), 3 if g == "ristar" else 2)
            for x in m["memory"]: self.assertTrue(x["access"] == "read" or x["space"] == "m68k.work_ram", (g, x))
            files = sorted(str(p.relative_to(root)) for p in root.rglob("*") if p.is_file())
            self.assertEqual([f for f in files if f != "package.json"], sorted(["README.md", "edits/widescreen.edits", "mod.toml", "src/kit.h", "src/provider.c"] + ["src/%s.asm" % asm] * (asm is not None)))

    def test_the_rom_edits_change_something_and_do_not_overlap(self):
        for g in GAMES:
            taken = set()
            for l in (PATCHES / g / "widescreen/edits/widescreen.edits").read_text().splitlines():
                if not l.strip() or l.startswith("#"): continue
                _, kind, at, old, new = l.split()[:5]
                self.assertEqual(kind, "bytes"); self.assertEqual(len(old), len(new)); self.assertNotEqual(old, new)
                span = set(range(int(at, 16), int(at, 16) + len(new) // 2))
                self.assertFalse(span & taken, (g, l)); taken |= span


@S.needs_sdk
class Side(unittest.TestCase):
    """A game's class sets PROJECT and the names below; `play` and `title` are its fabricated memory."""
    maxDiff = 2000
    PROJECT = None
    HARNESS = S.HARNESS
    frame, after, pick = map(staticmethod, (W.Provider.frame, W.Provider.after, W.Provider.pick))
    frames, press, select, run_script = W.Provider.frames, W.Provider.press, W.Provider.select, S.Common.run_script
    scene, registers, writes, item = staticmethod(S.Common.scene), S.Common.registers, S.Common.writes, S.Common.item
    PALETTE = S.Common.PALETTE
    MORE_REGISTERS, WORD, HERE, START_NOW, AFTER_GO = [], "level", 0, [], []

    @classmethod
    def setUpClass(cls):
        if cls.PROJECT is None: raise unittest.SkipTest("the shared base")
        W.Provider.setUpClass.__func__(cls)
        cls.manifest = S.tomllib.loads((cls.PROJECT / "mod.toml").read_text())
        cls.items = re.findall(r"ITEM_(\w+)", re.search(r"enum \{ (ITEM_RESUME.*?), MENU_ITEMS", (cls.PROJECT / "src/provider.c").read_text())[1])
    tearDownClass = classmethod(W.Provider.tearDownClass.__func__)

    def opened(self, margin=39, n=3, lines=None): return ["init"] + self.registers() + self.MORE_REGISTERS + self.scene() + (self.play() if lines is None else lines) + ["margin %d" % margin] + self.frames(n)
    def paused(self, **kw): return self.opened(**kw) + ["pad 80"] + self.frame(10) + ["pad 0"] + self.PAUSE + self.frames(2, 11)
    def resumed(self, k=60): return self.press(B, k=k) + self.UNPAUSE + self.frames(2, k + 4)
    @classmethod
    def screen(cls): return cls.title()   # a picture with drawn sides
    def on(self, *names, **kw):
        out, at = self.paused(**kw), 0
        for n in names: out += self.press(*([DOWN] * (self.item(n) - at)), RIGHT, k=20 + 60 * at); at = self.item(n)
        return out + self.resumed(1000)
    def menu(self, out): return [l for l in self.pick(out, "lbitmap") if l.split()[6] == "208" and l.endswith(" 3")]
    def sides(self, out): return [l.split() for l in self.pick(out, "lbitmap") if l.split()[7] == "224"]

    # ---- the frame ----
    def test_play_is_a_wide_scene_and_the_title_has_drawn_sides(self):
        for margin in (39, 64):
            self.assertIn("scene " + self.WORD, self.run_script(self.opened(margin=margin)))
            out = self.after(self.run_script(self.opened(margin=margin, lines=self.screen()) + ["echo MARK"] + self.frame(9)))
            self.assertIn("scene screen", out)
            self.assertEqual([s[6] for s in self.sides(out)], [str(margin)] * 2)
            self.assertTrue(all(int(l.split()[6]) > 100000 for l in self.pick(out, "bitmap") if l.split()[4] == "224"), "lit")

    def test_the_sides_are_black_while_the_picture_is(self):
        out = self.after(self.run_script(["init"] + self.registers() + self.MORE_REGISTERS + self.screen() + ["margin 39"] + self.frames(2) + ["echo MARK"] + self.frame(9)))
        self.assertEqual([int(l.split()[6]) for l in self.pick(out, "bitmap") if l.split()[4] == "224"], [0, 0])

    def test_nothing_is_drawn_at_the_original_aspect_and_nothing_written_by_default(self):
        out = self.run_script(self.opened(margin=0) + ["pad 1b"] + self.frames(3, 30))
        self.assertFalse(self.pick(out, "lbitmap", "write", "setpad", "scene", "window", "suppress"))
        self.assertFalse(self.pick(self.run_script(self.opened(margin=64) + ["pad 1b"] + self.frames(3, 30)), "write", "setpad"))

    # ---- the pause menu ----
    def test_the_menu_opens_over_the_games_own_pause_only(self):
        self.assertTrue(self.menu(self.run_script(self.paused())))
        self.assertTrue(self.menu(self.run_script(self.paused(margin=0))), "at the original aspect too")
        out = self.run_script(self.opened() + ["pad 80"] + self.frames(14, 10) + ["pad 0"] + self.frames(2, 40))
        self.assertFalse(self.menu(out) + self.pick(out, "setpad"))
        self.assertFalse(self.menu(self.run_script(self.opened(lines=self.title()) + ["pad 80"] + self.frame(10) + ["pad 0"] + self.PAUSE + self.frames(2, 11))), "not on the title")

    def test_the_paused_game_sees_no_button_and_resume_is_one_start_press(self):
        out = self.after(self.run_script(self.paused() + ["echo MARK"] + self.press(DOWN, UP) + ["echo KEYS"] + self.press(B, k=40) + self.UNPAUSE + self.frames(3, 50) + ["echo END"] + self.frame(60)))
        self.assertEqual(set(self.pick(out[:out.index("KEYS")], "setpad")), {"setpad 1 0"})
        self.assertIn("setpad 1 80", self.after(out, "KEYS"))
        self.assertFalse(self.pick(self.after(out, "END"), "setpad"))

    def test_go_to(self):
        go = lambda way, k=A: self.writes(self.paused() + ["echo MARK"] + self.select(self.item("GO"), way, k) + self.UNPAUSE + self.frames(3, 60) + self.AFTER_GO)
        self.assertEqual(go(RIGHT), self.GO(self.HERE + 1))
        self.assertEqual(go(LEFT), self.GO((self.HERE - 1) % self.PLACES), "before the first comes the last")
        self.assertFalse(go(RIGHT, B), "B stays")

    def test_a_long_list_goes_on_while_the_button_is_held(self):
        out = self.paused() + ["echo MARK"] + self.press(DOWN) + ["pad 8"] + self.frames(60, 100) + ["pad 0"] + self.frame(170) + self.press(A, k=180) + self.UNPAUSE + self.frames(3, 190) + self.AFTER_GO
        self.assertEqual(self.writes(out), self.GO(self.HERE + (1 if self.PLACES < 12 else 10)))

    # ---- the title ----
    def test_the_title_chooser(self):
        title = self.opened(lines=self.title())
        out = self.after(self.run_script(title + ["echo MARK"] + self.press(C, RIGHT, RIGHT, A) + self.START_NOW + self.frame(40)))
        self.assertIn("setpad 1 0", out, "the title does not see the buttons")
        self.assertEqual(self.pick(out, "write")[-len(self.START(2)):], self.START(2))
        self.assertFalse(self.pick(self.run_script(title + self.press(C, RIGHT, B) + self.START_NOW + self.frames(2, 80)), "write"), "B: the game's own start")
        self.assertFalse(self.pick(self.run_script(self.opened() + self.press(C)), "setpad"), "C is the game's own button in play")

    # ---- rumble and state ----
    def felt(self, change, before=()):
        return self.pick(self.after(self.run_script(self.opened() + list(before) + self.frames(2, 20) + ["echo MARK"] + change + self.frames(2, 40))), "rumble")

    def test_rumble(self):
        self.assertFalse(self.felt([]))
        for before, change, expected in self.FELT: self.assertEqual(self.felt(change, before), [expected] if expected else [], change)
        change = self.FELT[0][1]
        self.assertFalse(self.pick(self.after(self.run_script(self.on("RUMBLE") + ["echo MARK"] + change + self.frames(2, 2000))), "rumble"), "RUMBLE OFF")

    def test_the_options_wait_for_play(self):
        self.assertFalse(self.writes(self.on(*self.HELPERS) + self.title() + self.frames(2, 1990) + ["echo MARK"] + self.WORSE + self.frames(4, 2000)))

    def test_the_options_that_keep_something(self):
        for names, change, expected in self.KEPT:
            self.assertEqual(self.writes(self.on(*names) + self.frames(2, 1100) + ["echo MARK"] + change + self.frame(2000)), expected, names)

    def test_state_roundtrip_and_refused_loads(self):
        blob = self.pick(self.run_script(self.on(*self.HELPERS) + ["save"]), "state")[-1].split()[1:]
        self.assertEqual(len(blob), (13 + len(self.items) + 8) * 4)
        out = self.run_script(["init", "load " + " ".join(blob), "save", "load 00", "load " + " ".join(["ff"] * len(blob))])
        self.assertEqual(self.pick(out, "state")[-1].split()[1:], blob)
        self.assertEqual(self.pick(out, "load"), ["load 0", "load 1", "load 1"])
        out = self.run_script(["init", "load " + " ".join(blob), "phase reset", "save", "init", "save"])
        self.assertEqual(*self.pick(out, "state"), "a reset restores the defaults")

    def test_the_view_stays_inside_the_level(self):
        for cam, left in self.PLACED:
            self.assertIn("view_left %d 64" % left, self.run_script(self.opened(margin=64, lines=self.play(cam=cam))), cam)


def scroll(cam, wide): return ["hscroll %d" % ((wide // 2 - cam) % wide - wide // 2)]


class KidChameleon(Side):
    PROJECT = PATCHES / "kid-chameleon/widescreen"
    PLACES = 103
    PAUSE, UNPAUSE = ram(_fad0=(1, 0xFF)), ram(_fad0=(1, 0))
    PLACED = ((0, 0), (600, 64), (2240, 128))
    FELT = [([], ram(_fc40=(2, 1)), "rumble 1 42000 52000 220"), ([], ram(_fc40=(2, 0)), "rumble 1 65535 32000 700"), ([], ram(_fc42=(2, 5)), "rumble 1 0 18000 45"), ([], ram(_fc3e=(2, 4)), "rumble 1 12000 40000 160"),
            ([], ram(_fc46=(2, 3)), "rumble 1 30000 46000 420")]
    HELPERS = ("LIVES", "INVINCIBLE", "TIME")
    WORSE = ram(_fc3e=(2, 1), _fc40=(2, 1), _fc1c=(2, 1))
    KEPT = [(("LIVES",), ram(_fc3e=(2, 2)), ["write fc3e 2 3"]), (("INVINCIBLE",), ram(_fc40=(2, 1)), ["write fc40 2 2"]), (("INVINCIBLE",), ram(_fc40=(2, 0)), []), (("INVINCIBLE",), ram(_fc46=(2, 6), _fc40=(2, 1)), ["write fc40 2 5"]),
            (("TIME",), ram(_fc1c=(2, 1)), ["write fc1c 2 3c"])]

    @staticmethod
    def play(cam=600): return ram(_fbca=(2, 0xC), _fc3e=(2, 3), _fc40=(2, 2), _f81c=(2, cam), _f89a=(2, 2560), _fb48=(1, 1)) + scroll(cam, 1024)
    @staticmethod
    def title(): return ram(_fbca=(2, 0x2C))
    @staticmethod
    def level(n): return n + (n >= 0x38) + (n >= 0x46)   # the two numbers that cannot be played
    def GO(self, n): return ["write fc44 2 %x" % self.level(n), "write fc3e 2 4", "write fbca 2 8", "write fad1 1 1"]
    def START(self, n): return ["write %s 2 %x" % (at, self.level(n)) for at in ("fc5a", "fc70")]

    def test_a_helmet_is_put_on_as_the_game_does_it(self):
        self.assertEqual(self.writes(self.paused() + ["echo MARK"] + self.select(self.item("HELMET"), RIGHT, RIGHT, A)), ["write fbd0 2 3", "write fbcf 1 ff"])
        self.assertFalse(self.writes(self.paused() + ram(_fa6d=(1, 1)) + ["echo MARK"] + self.select(self.item("HELMET"), A)), "not while he changes")

    def test_the_status_sprites_move_to_the_ends_or_go(self):
        lines = self.play() + sprites((16, 16, 5, 0x100), (280, 16, 5, 0x100), (100, 100, 5, 0x100))
        shown = lambda how: self.after(self.run_script(how + ["echo MARK"] + self.frame(3000)))
        wide, classic = shown(self.opened(margin=64, lines=lines)), shown(self.on("HUD", margin=64, lines=lines))
        self.assertEqual((self.pick(wide, "suppress"), len(self.pick(wide, "lbitmap"))), (["suppress 0 1"], 2))
        self.assertFalse(self.pick(classic, "suppress", "lbitmap"))
        for margin in (0, 64):
            off = shown(self.on("HUD", "HUD", margin=margin, lines=lines))
            self.assertEqual((self.pick(off, "suppress"), [l.split()[6:8] for l in self.pick(off, "lbitmap")]), (["suppress 0 1"], [["1", "1"]]), "sprites are only left out where something is drawn")

    def test_a_level_as_wide_as_the_screen_has_sides(self):
        out = self.run_script(self.opened(margin=39, lines=self.play(cam=0) + ram(_f89a=(2, 320))))
        self.assertEqual([s[6] for s in self.sides(out)][:2], ["39", "39"])


class SonicSpinball(Side):
    PROJECT = PATCHES / "sonic-spinball/widescreen"
    PLACES, WORD = 4, "table"
    PAUSE, UNPAUSE = ram(_7838=(1, 0xFF)), ram(_7838=(1, 0))
    PLACED = ((0, 0), (600, 64), (1280, 128))
    FELT = [([], ram(_579e=(1, 2)), "rumble 1 65535 30000 700"), ([], ram(_579f=(1, 1)), "rumble 1 36000 52000 450"), ([], ram(_5776=(4, 0x80000)), "rumble 1 30000 60000 110"), ([], ram(_5776=(4, 0x1000)), None)]
    HELPERS = ("BALLS",)
    WORSE = ram(_579e=(1, 1))
    KEPT = [(("BALLS",), ram(_579e=(1, 2)), ["write 579e 1 3"])]

    @staticmethod
    def play(cam=600): return ["reg 18 3"] + ram(_3cb6=(2, 2), _579e=(1, 3), _8=(2, cam), _5748=(2, 1280)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_3cb6=(2, 0), _5968=(4, 0x00990124))
    @staticmethod
    def GO(n): return ["write f900 2 %x" % (0xA550 + n)]
    @staticmethod
    def START(n): return ["write f902 2 %x" % (0xA550 + n)]

    def test_one_more_ball_and_the_players_turn(self):
        self.assertEqual(self.writes(self.paused() + ["echo MARK"] + self.select(self.item("BALL"), A)), ["write 579e 1 4"])
        self.assertEqual(self.writes(self.paused() + ram(_5736=(2, 1), _57ea=(1, 2)) + ["echo MARK"] + self.select(self.item("BALL"), A)), ["write 57ea 1 3"])
        self.assertFalse(self.writes(self.paused() + ram(_579e=(1, 9)) + ["echo MARK"] + self.select(self.item("BALL"), A)))

    def test_the_scoreboard_goes_on_to_both_ends_or_black_does(self):
        cells = ["vram %x 4 11111111" % (t * 32 + 4 * k) for t in (0x1E, 0x26, 0x2A) for k in range(8)] + ["cram %d e0e0" % i for i in range(33, 48)]
        def board(lines):
            out = self.after(self.run_script(lines + cells + ["margin 64", "echo MARK"] + self.frame(3000)))
            return [l.split()[6] for l in self.pick(out, "lbitmap") if l.split()[7] == "24"], [int(l.split()[6]) > 0 for l in self.pick(out, "bitmap") if l.split()[4] == "24"]
        self.assertEqual(board(self.opened()), (["64", "64"], [True, True]))
        self.assertEqual(board(self.on("BOARD")), (["64", "64"], [False, False]))


class GunstarHeroes(Side):
    PROJECT = PATCHES / "gunstar-heroes/widescreen"
    PLACES, WORD = 13, "stage"
    PAUSE, UNPAUSE = ram(_f705=(1, 0x80)), ram(_f705=(1, 0))
    PLACED = ((0, 0), (600, 64), (7872, 128))
    FELT = [([], ram(_a424=(2, 90)), "rumble 1 45000 30000 180"), ([], ram(_a424=(2, 0)), "rumble 1 65535 50000 800"), ([], ram(_a010=(2, 10)), "rumble 1 34000 16000 160")]
    HELPERS = ("VITALITY",)
    WORSE = ram(_a424=(2, 5))
    KEPT = [(("VITALITY",), ram(_a424=(2, 50)), ["write a424 2 64"]), (("VITALITY",), ram(_a424=(2, 0)), [])]
    START_NOW = ram(_a284=(2, 0x28))
    WHERE = [(s, p) for s in (0, 4, 8, 12) for p in (0, 4)] + [(16, 0), (20, 0), (20, 4), (24, 0), (24, 4)]

    @staticmethod
    def play(cam=600): return ["reg 17 0", "reg 18 3"] + ram(_a284=(2, 0x38), _a400=(2, 1), _a424=(2, 100), _a900=(2, cam), _a920=(2, cam)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_a284=(2, 8))
    def GO(self, n):
        stage, start = self.WHERE[n]
        return ["write a204 2 %x" % stage, "write %x 2 %x" % (0xA212 + stage // 2, start)] + ["write a208 1 f"] * (stage >= 16) + ["write a284 2 34", "write a286 2 0"]
    START = GO

    def test_a_map_camera_behind_the_picture_still_shows_the_map_ahead(self):
        """On the deck of the airship and in deep space the map's camera of plane A stands 64 pixels behind the picture: what is right of the picture is not in the plane, only in the map."""
        def planes(behind, more=()):
            lines = self.play(1600) + ram(_a920=(2, 1600 - behind)) + list(more)
            return [l for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"]
        ahead = ["ram 7007 1 1"] + ["ram %x 1 1" % (0x6040 + i) for i in range(64)] + ["ram %x 2 7ff" % (0x4020 + 2 * i) for i in range(16)]   # the screen from world pixel 1792 on, which reaches the right end of the view
        self.assertTrue(planes(64), "the plane is served from the map")
        self.assertNotEqual(planes(64), planes(64, ahead))
        self.assertEqual(planes(200), [], "any other distance is a plane that moves on its own")

    def test_a_weapon_is_given_once_and_a_picked_one_stays(self):
        out = self.run_script(self.paused() + self.select(self.item("WEAPON_1"), RIGHT, RIGHT) + self.resumed(200) + self.frames(5, 300))
        self.assertEqual(self.pick(out, "write"), ["write a46e 2 4"])

    def test_the_status_bar_covers_the_whole_view(self):
        for how in (self.opened(margin=64), self.on("HUD", margin=64)):
            out = self.after(self.run_script(how + ["echo MARK"] + self.frame(3000)))
            self.assertEqual([l.split()[6] for l in self.pick(out, "lbitmap") if l.split()[7] == "24"], ["224", "224"])


class Sonic3DBlast(Side):
    """The margins need the level's blocks, which the guest routine hands over: `frame` answers for the first piece, all the fabricated level uses."""
    PROJECT = PATCHES / "sonic-3d-blast-directors-cut/widescreen"
    PLACES, HERE = 22, 3
    MORE_REGISTERS = ["reg 16 1", "reg 11 0"]
    PAUSE, UNPAUSE = ram(_bb0=(2, 0x8000)), ram(_bb0=(2, 0))
    PLACED = ((0, 0), (600, 64), (7840, 128))
    FELT = [([], ram(_aa2=(2, 0)), "rumble 1 60000 40000 350"), ([], ram(_6ba=(2, 2)), "rumble 1 65535 30000 700"), ([], ram(_c372=(2, 9)), "rumble 1 26000 52000 150")]
    HELPERS = ("LIVES", "SAFE", "TIME")
    WORSE = ram(_6ba=(2, 1), _aa4=(2, 599))
    KEPT = [(("LIVES",), ram(_6ba=(2, 2)), ["write 6ba 2 3"]), (("SAFE",), ram(_c3d4=(2, 100)), ["write c3d4 2 12c"]), (("TIME",), ram(_aa4=(2, 540)), ["write aa4 2 21b"])]
    LEVELS = [1, 2, 3, 7, 6, 8, 15, 16, 17, 9, 10, 11, 13, 12, 14, 4, 5, 18, 20, 19, 21, 22]
    AFTER_GO = ram(_404=(2, 0x5E8C)) + ["phase post-input"]
    LEVEL = ram(_c46=(1, 0), _404=(2, 0x5F02), _6b2=(2, 7), _6b8=(2, 4), _6ba=(2, 3), _aa2=(2, 10), _a34=(4, 0x40000), _a3c=(4, 0x10000))

    @staticmethod
    def frame(k):   # the clock of the main menu runs, and the guest routine answers
        f = W.Provider.frame(k)
        return ram(_c4a=(2, k & 0xFFFF)) + f[:-1] + ["ram f180 4 0", "ram f188 4 10000"] + f[-1:]
    def opened(self, margin=39, n=24, lines=None): return super().opened(margin, n, lines)
    def run_script(self, lines, raw=False): return [l for l in S.Common.run_script(self, lines) if raw or not l.startswith(("write f180 ", "write f184 "))]

    @classmethod
    def play(cls, cam=600): return cls.LEVEL + ram(_896=(2, cam)) + scroll(cam, 512)
    @staticmethod
    def title(): return ram(_404=(2, 0x5E8C), _6b2=(2, 0), _c46=(1, 1), _f7fc=(2, 0xA0))
    def GO(self, n): return ["write c39a 2 1", "write 6b8 2 %x" % (n + 1), "write 6b2 2 %x" % self.LEVELS[n], "write 6ba 2 4"] + ["write %x 2 0" % a for a in (0x6EA, 0x6E6, 0x6E8, 0x6F0, 0x6F2, 0x6F4, 0x6F6, 0x6F8, 0x6FA)]
    @staticmethod
    def START(n): return ["write f7f0 2 %x" % (0xA550 + n)]

    def test_the_mailbox(self):
        """The first piece is asked for and drawn from; the next one is asked for until it comes; at the original aspect nothing is."""
        out = self.pick(self.run_script(self.opened(margin=64), raw=True), "write")
        self.assertEqual(out[:2], ["write f184 4 10000", "write f180 4 4d41494c"])
        self.assertEqual(set(out[2:]), {"write f184 4 %x" % (0x10000 + 1600), "write f180 4 4d41494c"})
        self.assertFalse(self.pick(self.run_script(self.opened(margin=0), raw=True), "write"))

    def test_fifty_rings(self):
        self.assertEqual(self.writes(self.paused() + ["echo MARK"] + self.select(self.item("RINGS"), A)), ["write aa2 2 3c", "write a9e 2 60"])

    def test_the_main_menu_is_known_by_its_running_clock(self):
        still = ["init"] + self.registers() + self.scene() + self.title() + ["margin 39"]
        self.assertFalse(self.pick(self.run_script(still + W.Provider.frames(self, 0) + [x for k in range(20) for x in W.Provider.frame(k)] + ["pad 20"] + W.Provider.frame(30)), "setpad"))


def sprites(*list_):
    """The sprite table at 0xF800, linked in order: (x, y, size, cell)."""
    return [l for n, (x, y, size, cell) in enumerate(list_) for l in ("vram %x 4 %04x%02x%02x" % (0xF800 + 8 * n, y + 128, size, (n + 1) % len(list_)), "vram %x 4 %04x%04x" % (0xF804 + 8 * n, cell, x + 128))]


class RocketKnight(Side):
    PROJECT = PATCHES / "rocket-knight-adventures/widescreen"
    PLACES, WORD = 28, "stage"
    PAUSE, UNPAUSE = ram(_b014=(1, 1)), ram(_b014=(1, 0))
    PLACED = ((0, 0), (600, 64), (3776, 128))
    FELT = [([], ram(_c040=(2, 0x35)), "rumble 1 44000 32000 200"), ([], ram(_c040=(2, 0)), "rumble 1 65535 50000 800"), ([], ram(_b3aa=(4, 0x10000)), "rumble 1 36000 18000 240")]
    HELPERS = ("LIFE", "LIVES")
    WORSE = ram(_c040=(2, 5), _fb0c=(2, 1))
    KEPT = [(("LIFE",), ram(_c040=(2, 0x20)), ["write c040 2 3f"]), (("LIFE",), ram(_c040=(2, 0)), []), (("LIFE",), ram(_c040=(2, 0x20), _c002=(2, 0x24)), []), (("LIVES",), ram(_fb0c=(2, 2)), ["write fb0c 2 3"])]
    START_NOW = ram(_b002=(2, 4), _b028=(2, 3), _fb12=(2, 0x2C))
    SECTIONS = [0x01, 0x02, 0x03, 0x04, 0x05, 0x25, 0x06, 0x07, 0x0B, 0x0C, 0x28, 0x29, 0x2A, 0x2B, 0x0D, 0x0E, 0x0F, 0x17, 0x10, 0x12, 0x15, 0x19, 0x1A, 0x1B, 0x1C, 0x1F, 0x20, 0x22]

    @staticmethod
    def play(cam=600, section=1): return ["reg 17 0", "reg 18 4"] + ram(_b002=(2, 4), _b028=(2, 3), _fb12=(2, section), _b1d0=(2, 2), _b1ec=(2, 0x80), _b1e4=(2, 0xFE0), _b1d2=(2, cam), _c040=(2, 0x3F), _fb0c=(2, 3)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_b002=(2, 1), _b004=(2, 1))
    def GO(self, n): return ["write fb12 2 %x" % self.SECTIONS[n], "write b05a 2 0", "write fb14 2 3f", "write e000 4 0", "write b028 4 0"]
    START = GO

    def test_the_status_bar_covers_the_whole_view(self):
        for how in (self.opened(margin=64), self.on("HUD", margin=64)):
            out = self.after(self.run_script(how + ["echo MARK"] + self.frame(3000)))
            self.assertEqual([l.split()[6] for l in self.pick(out, "lbitmap") if l.split()[7] == "32"], ["224", "224"])

    def test_what_the_games_mask_hides_stays_hidden(self):
        """In a scene without the bar two sprites at the hardware's mask position hide what stands behind the bar. Those are left out of the picture, with one clear pixel drawn, at the original aspect too."""
        lines = self.play(section=0x2C) + ["reg 18 0"] + sprites((-120, 0, 0xF, 0), (-128, 0, 0xF, 0), (0, -8, 0xD, 1), (100, 100, 0xF, 1))
        for margin in (0, 64):
            out = self.after(self.run_script(self.opened(margin=margin, lines=lines) + ["echo MARK"] + self.frame(9)))
            self.assertEqual((self.pick(out, "suppress"), [l.split()[6:8] for l in self.pick(out, "lbitmap")]), (["suppress 2"], [["1", "1"]]))

    def test_the_machine_of_the_throne_has_drawn_sides(self):
        out = self.run_script(self.opened(margin=64, lines=self.play(section=0x16)))
        self.assertEqual([s[6] for s in self.sides(out)][:2], ["64", "64"])


class Sparkster(Side):
    PROJECT = PATCHES / "sparkster/widescreen"
    PLACES, WORD = 21, "stage"
    PAUSE, UNPAUSE = ram(_ad44=(2, 0x8000)), ram(_ad44=(2, 0))
    PLACED = ((0, 0), (600, 64), (6144, 128))
    FELT = [([], ram(_d2a2=(2, 8)), "rumble 1 50000 34000 220"), ([], ram(_d280=(2, 4)), "rumble 1 65535 50000 800"), ([], ram(_cb01=(1, 0x80)), "rumble 1 36000 18000 260")]
    HELPERS = ("LIFE", "LIVES")
    WORSE = ram(_d2a2=(2, 1), _ad38=(2, 1))
    KEPT = [(("LIFE",), ram(_d2a2=(2, 4)), ["write d2a2 2 a"]), (("LIFE",), ram(_d2a2=(2, 0)), []), (("LIFE",), ram(_d2a2=(2, 4), _d280=(2, 8)), []), (("LIVES",), ram(_ad38=(2, 2)), ["write ad38 2 3"])]
    START_NOW = ram(_f0fe=(2, 0x6394), _f1fe=(2, 0x5BE8), _ad30=(2, 0x19))
    SECTIONS = [2, 3, 4, 5, 6, 7, 9, 10, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24]

    @staticmethod
    def play(cam=600): return ["reg 17 0", "reg 18 4"] + ram(_f0fe=(2, 0x6394), _f1fe=(2, 0x5BE8), _ad30=(2, 2), _ad00=(2, cam), _ae3c=(2, 0x200), _d2a2=(2, 10), _ad38=(2, 3)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_f0fe=(2, 0x637E), _f1fe=(2, 0x6700))
    def GO(self, n): return ["write d2a2 2 a", "write ad52 4 0", "write ae42 2 %x" % self.SECTIONS[n], "write d2c2 1 20"]
    START = GO

    def test_the_status_bar_covers_the_whole_view(self):
        for how in (self.opened(margin=64), self.on("HUD", margin=64)):
            out = self.after(self.run_script(how + ["echo MARK"] + self.frame(3000)))
            self.assertEqual([l.split()[6] for l in self.pick(out, "lbitmap") if l.split()[7] == "32"], ["224", "224"])


class Ristar(Side):
    PROJECT = PATCHES / "ristar/widescreen"
    PLACES, WORD = 21, "stage"
    PAUSE, UNPAUSE = ram(_e596=(1, 1)), ram(_e596=(1, 0))
    PLACED = ((0, 0), (600, 64), (5816, 128))
    FELT = [([], ram(_c038=(1, 3)), "rumble 1 52000 36000 260"), ([], ram(_aeec=(1, 1)), "rumble 1 65535 50000 800")]
    HELPERS = ("LIFE", "LIVES")
    WORSE = ram(_c038=(1, 1), _e578=(1, 1))
    KEPT = [(("LIFE",), ram(_c038=(1, 2)), ["write c038 1 4"]), (("LIFE",), ram(_c038=(1, 0)), []), (("LIFE",), ram(_c038=(1, 2), _aeec=(1, 1)), []), (("LIVES",), ram(_e578=(1, 2)), ["write e578 1 3"])]
    START_NOW = ram(_ea00=(2, 0xC), _ea02=(2, 1))

    @staticmethod
    def play(cam=600, stage=0): return ram(_ea00=(2, 0xC), _ea02=(2, 5), _e57d=(1, stage), _f020=(2, cam), _c038=(1, 4), _e578=(1, 3)) + scroll(cam, 512)
    @staticmethod
    def title(): return ram(_ea00=(2, 0x54), _ea02=(2, 1), _e57d=(1, 3))
    @staticmethod
    def screen(): return ram(_ea00=(2, 0x54), _ea02=(2, 1), _e57d=(1, 1))
    def GO(self, n): return ["write e57d 1 %x" % n, "write e57e 2 %x" % n, "write fe98 2 %x" % n, "write e5bb 1 0", "write e5bd 1 0", "write ea02 2 1"]
    START = GO

    def test_the_title_and_the_flight_have_the_whole_sky(self):
        for scene, left in ((3, "view_left 0 64"), (5, None)):
            out = self.after(self.run_script(self.opened(margin=64, lines=self.title() + ram(_e57d=(1, scene))) + ["echo MARK"] + self.frame(9)))
            self.assertIn("scene sky", out)
            self.assertFalse(self.sides(out))
            if left: self.assertIn(left, out)

    def test_the_hint_waits_while_the_options_are_open(self):
        hint = lambda more: [l for l in self.pick(self.after(self.run_script(self.opened(lines=self.title() + more) + ["echo MARK"] + self.frame(9))), "lbitmap") if l.split()[7] != "224"]
        self.assertTrue(hint([])); self.assertFalse(hint(ram(_f024=(2, 0xF8))))

    def test_the_course_of_bosses_has_no_go_to(self):
        self.assertFalse(self.writes(self.paused() + ram(_fe04=(1, 0x40)) + ["echo MARK"] + self.select(self.item("GO"), RIGHT, A) + self.UNPAUSE + self.frames(3, 60)))

    def test_the_display_moves_to_the_ends_or_goes(self):
        lines = self.play() + sprites((80, 8, 5, 0x3B), (232, 8, 5, 0x84), (100, 100, 5, 0x3B))
        shown = lambda how: self.after(self.run_script(how + ["echo MARK"] + self.frame(3000)))
        wide, classic, off = shown(self.opened(margin=64, lines=lines)), shown(self.on("HUD", margin=64, lines=lines)), shown(self.on("HUD", "HUD", margin=64, lines=lines))
        self.assertEqual((self.pick(wide, "suppress"), len(self.pick(wide, "lbitmap"))), (["suppress 0 1"], 2))
        self.assertFalse(self.pick(classic, "suppress", "lbitmap"))
        self.assertEqual((self.pick(off, "suppress"), [l.split()[6:8] for l in self.pick(off, "lbitmap")]), (["suppress 0 1"], [["1", "1"]]), "sprites are only left out where something is drawn")
        old = shown(self.on("HUD", "HUD", margin=0, lines=lines))
        self.assertEqual((self.pick(old, "suppress"), len(self.pick(old, "lbitmap"))), (["suppress 0 1"], 1), "at the original aspect too")


del Side   # the base holds no game


if __name__ == "__main__": unittest.main()
