"""Kid Chameleon, Sonic Spinball, Gunstar Heroes, Sonic 3D Blast Director's Cut, Ecco the Dolphin, Ecco: The Tides of Time, Toy Story, Rocket Knight Adventures, Sparkster, Ristar, Altered Beast, Sunset Riders, Contra: Hard Corps, Alien Storm, QuackShot and Mega Turrican - Director's Cut Widescreen (patches/genesis/<game>/widescreen): the contract of the kit they share (src/kit.h: pause menu, options, title chooser, side
pictures, rumble, state) and what each has of its own, on FABRICATED work RAM and VRAM (no ROM, no game data), through the mock ABI 2 host of streets_of_rage_provider.py.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import pathlib, re, sys, unittest
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import streets_of_rage_provider as S
import test_castle_widescreen as W

UP, DOWN, LEFT, RIGHT, B, C, A = S.UP, S.DOWN, S.LEFT, S.RIGHT, S.B, S.C, S.A
GAMES = {"kid-chameleon": "streaming", "sonic-spinball": "streaming", "gunstar-heroes": "raster", "sonic-3d-blast-directors-cut": "mailbox",
         "ecco-the-dolphin": "widescreen", "ecco-the-tides-of-time": "widescreen", "toy-story": "widescreen",
         "rocket-knight-adventures": "ram_code", "sparkster": None, "ristar": "ranges",
         "altered-beast": "columns", "sunset-riders": "columns", "contra-hard-corps": "ram_code",
         "alien-storm": "columns", "quackshot": "pieces", "mega-turrican-directors-cut": "pieces"}
PATCHES = S.P.ROOT / "patches/genesis"
HARNESS = S.HARNESS.replace("static int a_suppress(",   # a line's own origin (ABI minor 3)
    "static int a_origin(uint32_t p, const int16_t *d, uint32_t rows, uint32_t bytes) { uint32_t i; if (p > 1U || d == NULL || bytes != rows * 2U) { printf(\"BAD-ORIGIN\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"origin %u\", p); for (i = 0; i < rows; ++i) printf(\" %d\", d[i]); printf(\"\\n\"); return 0; }\n"
    "static int a_suppress(", 1).replace("api.scene = a_scene;", "api.scene = a_scene; api.scenery_row_origin = a_origin;", 1)
HARNESS = (HARNESS.replace("static int h_hscroll(", "static int32_t band_from, band_to, band_at;\nstatic int h_hscroll(", 1)   # "banda FROM TO AT": plane A of those lines stands at AT
    .replace("*out = plane == 0U ? hscroll_a :", "*out = plane == 0U ? ((int32_t)line >= band_from && (int32_t)line < band_to ? band_at : hscroll_a) :", 1)
    .replace("    else if (sscanf(line, \"hscrollb %d\"", "    else if (sscanf(line, \"banda %d %d %d\", (int *)&band_from, (int *)&band_to, (int *)&band_at) == 3) { }\n    else if (sscanf(line, \"hscrollb %d\"", 1))
assert "? band_at :" in HARNESS and "banda %d" in HARNESS
HARNESS = HARNESS.replace("staged[64]", "staged[1024]").replace("nstaged >= 64", "nstaged >= 1024")   # the writes the host takes from one callback
assert "scenery_row_origin = a_origin" in HARNESS and "static int a_origin" in HARNESS and "static int a_columns" in HARNESS and "nocolumns" in HARNESS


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
            self.assertEqual((m["mod"]["id"], m["mod"]["version"], len(m["target"]["revision"])), (g + "-widescreen", {"gunstar-heroes": "0.1.1"}.get(g, "0.1.0"), 1))
            self.assertEqual([(s["kind"], s["path"]) for s in m["source"]], [("native-c11", "src/provider.c"), ("native-c11", "src/kit.h")] + [("guest-asm", "src/%s.asm" % asm)] * (asm is not None) + [("rom-edit-set", "edits/widescreen.edits")])
            self.assertEqual((m["geometry"]["aspect_max"], m["abi"]), ("2:1", {"native": 2, "minor": 7}))
            self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "raw", "dither_blending": "checkerboard", **({"processor_speed": {"sonic-spinball": "233", "mega-turrican-directors-cut": "140"}[g]} if g in ("sonic-spinball", "mega-turrican-directors-cut") else {})})
            self.assertEqual(m["capabilities"]["optional"], ["output.rumble"])
            self.assertEqual(len(m["scene"]), 3 if g in ("ecco-the-tides-of-time", "ristar") else 2)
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
    HARNESS = HARNESS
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

    def test_the_view_ends_with_the_steps_of_the_pyramid(self):
        """The map holds nothing right of the steps (world pixel 4352); on the top it goes on, and the view glides back without a jump."""
        def left(part, cam): return [l for l in self.run_script(self.opened(margin=64, lines=self.play(cam) + ram(_a950=(2, part)))) if l.startswith("view_left")][-1]
        for part, cam, at in ((0x18, 3900, 64), (0x1C, 3900, 64), (0x1C, 4000, 96), (0x20, 4032, 128), (0x28, 4032, 128), (0x2C, 4032, 128), (0x2C, 4064, 96), (0x2C, 4096, 64), (0x2C, 4300, 64), (0x30, 4352, 64)):
            self.assertEqual(left(part, cam), "view_left %d 64" % at, (hex(part), cam))

    def test_the_view_ends_with_the_map_in_the_other_stages(self):
        """The hull of the airship and the starship of the space port end in the map; along the hull the view glides back to its place while the picture rises to the deck."""
        def left(stage, part, cam, y=0): return [l for l in self.run_script(self.opened(margin=64, lines=self.play(cam) + ram(_a204=(2, stage), _a950=(2, part), _a904=(2, y)))) if l.startswith("view_left")][-1]
        for stage, part, cam, y, at in ((8, 0, 512, 0, 128), (8, 0x10, 1536, 0, 128), (8, 0x18, 4096, 0, 128), (8, 0x1C, 4096, 768, 128), (8, 0x20, 4096, 664, 96), (8, 0x24, 4096, 560, 64), (8, 0x28, 4096, 560, 64),
                                        (16, 0x34, 6017, 0, 64), (16, 0x3C, 6112, 0, 96), (16, 0x3C, 6144, 0, 128)):
            self.assertEqual(left(stage, part, cam, y), "view_left %d 64" % at, (stage, hex(part), cam, y))

    def test_invisible_makers_of_enemies_keep_the_place_where_they_begin(self):
        """The stage calls its next entries 88 pixels earlier. Each invisible one stands 88 pixels further on, and two pointers that change place change with each other: the lists hold what they held."""
        edits = [l.split() for l in (self.PROJECT / "edits/widescreen.edits").read_text().splitlines() if l.startswith("usa bytes 0x0001a") or l.startswith("usa bytes 0x0001b")]
        lists = [(int(a, 16), int(old, 16), int(new, 16)) for _, _, a, old, new in edits if 0x1AE0A <= int(a, 16)]
        moved = [(old, new) for a, old, new in lists if old & 0xFFFF == 0]; swapped = [(old, new) for a, old, new in lists if old >> 16 == 1]
        self.assertEqual((len(moved), len(swapped), len(lists)), (13, 6, 19))
        for old, new in moved: self.assertEqual(new - old, 88 << 16, hex(old))
        self.assertEqual(sorted(o for o, _ in swapped), sorted(n for _, n in swapped)); self.assertEqual({(n, o) for o, n in swapped}, set(swapped))

    def test_the_sky_of_the_space_port_stands_still(self):
        """From the starship on the game lets the map's camera of that plane run on, the sky does not move with it."""
        def sky(stage, cam): return [l for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=self.play(512) + ram(_a204=(2, stage), _a928=(2, cam)) + ["hscrollb 0"]) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "1"]
        self.assertTrue(sky(16, 0)); self.assertEqual(sky(16, 0), sky(16, 900)); self.assertNotEqual(sky(8, 0), sky(8, 900))

    def test_deep_space_takes_what_lies_behind_the_picture_from_the_map(self):
        """The plane there is only filled on the side of the flight: map words beside the picture, on the way out (the picture 64 pixels ahead of the camera of the map) and back (96 behind it)."""
        for ahead in (64, -96):
            lines = self.play(2048 + ahead) + ram(_a204=(2, 20), _a950=(2, 0x14), _a920=(2, 2048)) + ["ram %x 1 1" % (0x7000 + r * 32 + c) for r in range(8) for c in range(32)]
            lines += ["ram %x 1 5" % (0x6040 + i) for i in range(64)] + ["ram %x 2 %x" % (0x4000 + 5 * 32 + 2 * i, 0x100 | i) for i in range(16)] + ["vram %x 2 777" % (0xC000 + 2 * i) for i in range(2048)]
            _, _, at, _, cols, _, *w = [l for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"][-1].split()
            row, first = [int(x, 16) for x in w[:int(cols)]], 8
            self.assertEqual({x & 0xFF0 for x in row[:first]} | {x & 0xFF0 for x in row[first + 41:]}, {0x100}, ahead); self.assertEqual(set(row[first:first + 40]), {0x777}, ahead)

    def test_the_view_stays_on_the_hall_of_the_last_fortress(self):
        for hall, part, at in ((512, 0, 64), (512, 0x24, 64), (512, 0x30, 64), (480, 0x38, 32), (544, 0x40, 96), (2048, 0x44, 64)):
            lines = self.play(5200) + ram(_a204=(2, 24), _a950=(2, part), _a928=(2, hall)) + ["hscrollb %d" % ((256 - hall) % 512 - 256)]
            self.assertEqual(self.pick(self.run_script(self.opened(margin=64, lines=lines) + self.frame(9)), "view")[-1].split()[1], str(at), (hall, part))

    def test_the_floor_around_the_core_is_the_same_on_both_sides(self):
        """The game draws it from 20 cells left to 32 cells right of its middle: the view stands around the middle, and the missing cells at the left are the mirror image of the right."""
        lines = self.play(3072) + ram(_a204=(2, 20), _a950=(2, 0x3C)) + ["vram %x 2 %x" % (0xE000 + (r * 64 + c) * 2, 0x100 + c if c < 52 else 0) for r in range(32) for c in range(64)]
        lines += ["vram %x 4 11111111" % ((0x100 + c) * 32) for c in range(52)]
        out = self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9)))
        self.assertEqual([l.split()[1] for l in self.pick(out, "view")][-1:], ["64"])
        _, _, at, _, cols, _, *w = [l for l in self.pick(out, "window") if l.split()[1] == "1"][-1].split()
        first = (int(at) + 32) % 64 - 32
        self.assertLessEqual(first, -8); self.assertGreaterEqual(first + int(cols), 48)
        self.assertEqual([int(x, 16) for x in w[:int(cols)]], [0x100 + c if c >= 0 else 0x900 + 39 - c for c in range(first, first + int(cols))])

    def test_the_fight_with_seven_force_shows_the_place_the_picture_shows(self):
        """The game jumps 1024 pixels back in the map there, the planes stay: beside the picture the map is read at the old place."""
        def beside(part):
            lines = self.play(2688) + ram(_a204=(2, 20), _a950=(2, part), _a920=(2, 2624)) + ["ram %x 1 %d" % (0x7000 + r * 32 + c, c >= 14) for r in range(8) for c in range(32)]
            lines += ["ram %x 1 5" % (0x6040 + i) for i in range(64)] + ["ram %x 2 111" % (0x4000 + 5 * 32 + 2 * i) for i in range(16)] + ["vram %x 2 777" % (0xC000 + 2 * i) for i in range(2048)]
            _, _, _, _, cols, _, *w = [l for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"][-1].split()
            return set(w[:8]) | set(w[49:int(cols)])
        self.assertEqual((beside(0x30), beside(0x28)), ({"0111"}, {"0000"}))

    def test_enemies_of_deep_space_come_from_outside_the_wide_view(self):
        """Every place of an enemy in the lists of that stage lies 88 pixels further out than the old edge (15 pixels beside the picture)."""
        edits = [l.split() for l in (self.PROJECT / "edits/widescreen.edits").read_text().splitlines() if l.startswith("usa bytes 0x00049") or l.startswith("usa bytes 0x0004a")]
        moved = {(e[3][i:i + 4], e[4][i:i + 4]) for e in edits for i in range(0, len(e[3]), 4) if e[3][i:i + 4] != e[4][i:i + 4]}
        self.assertEqual(moved, {("0071", "0019"), ("01cf", "0227"), ("01c0", "0218")})

    def test_the_starship_that_takes_off_goes_on_as_its_mirror_image(self):
        """The game holds the lifting ship only as wide as the picture (world pixel 6144 to 6464), from 256 pixels down in the map on. The same place higher up and the same map in another stage stay as they are."""
        def line(stage, y):
            lines = self.play(6144) + ram(_a204=(2, stage), _a950=(2, 0x44), _a924=(2, y)) + ["ram %x 1 1" % (0x7000 + r * 32 + 24) for r in range(8)]
            lines += ["ram %x 1 5" % (0x6040 + i) for i in range(64)] + ["ram %x 2 %x" % (0x4000 + 5 * 32 + 2 * i, 0x100 | i) for i in range(16)]
            lines += ["vram %x 2 0" % (at + 2 * i) for at in (0xC000, 0xE000) for i in range(2048)]
            _, _, _, _, cols, _, *w = [l for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"][-1].split()
            return [int(x, 16) for x in w[:int(cols)]]
        words, room = line(16, 256), 16   # the view ends with the ship, so all 128 pixels of the margin lie left of it
        self.assertEqual(words[:room], [0x0900 | 3 - c % 4 for c in range(room)])
        self.assertEqual({x & 0x0800 for x in line(16, 0)}, {0}); self.assertEqual({x & 0x0800 for x in line(8, 512)}, {0})

    def test_the_aeroplane_and_the_deck_below_it_each_come_from_the_map(self):
        """The two are scrolled apart, a whole plane or more: beside the picture both show the map's empty cells, not the plane that repeats."""
        plane = ["vram %x 2 77" % (at + (r * 64 + c) * 2) for at in (0xC000, 0xE000) for r in range(32) for c in range(64)]
        def windows(part): return [l.split()[2:] for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=self.play(5760) + ram(_a204=(2, 8), _a950=(2, part)) + plane + ["banda 190 224 384"]) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"]
        both = windows(0x38); self.assertEqual(len(both), 2); self.assertNotEqual(both[0][0], both[1][0])
        for at, _, cols, rows, *w in both:
            for r in range(int(rows)):
                line = w[r * int(cols):(r + 1) * int(cols)]
                self.assertEqual({x for x in line[10:48]}, {"0077"}); self.assertEqual({x for x in line[:8] + line[50:]}, {"0000"}, (at, r))
        self.assertNotEqual(windows(0x28), both, "only where the aeroplane is alone in the plane")

    def test_the_black_pieces_over_the_first_column_are_left_out(self):
        """The game covers the console's garbage column with black pieces; the wide view has the column whole. The same pieces elsewhere, or in another stage, stay."""
        def hidden(stage, x, part=0x38):
            pieces = ["vram %x 2 %x" % (0xF800 + 8 * i + 2 * k, v) for i in range(2) for k, v in enumerate((128 + 32 * i, 0x0700 | (i + 1) % 2, 0x828E, 128 + x))]
            return self.pick(self.after(self.run_script(self.opened(margin=64, lines=self.play(5760) + ram(_a204=(2, stage), _a950=(2, part)) + pieces) + ["echo MARK"] + self.frame(9))), "suppress")
        for x in (-16, 0, 8): self.assertEqual(hidden(8, x), ["suppress 0 1"], x)
        self.assertEqual(hidden(8, 40), []); self.assertEqual(hidden(16, 0), []); self.assertEqual(hidden(8, 0, 0x28), [])

    def test_the_walls_of_a_railway_shaft_go_on_beside_the_picture(self):
        """Screen 2 holds a wall in its first block column, screen 0 (left of it) is empty: beside the picture the wall's two panels alternate; any other block, any other stage and the picture itself stay as they are."""
        def words(block, stage=4):
            lines = self.play(512) + ram(_a204=(2, stage)) + ["ram 7002 1 2"] + ["ram %x 1 %x" % (0x6080 + 8 * i, block) for i in range(8)]
            lines += ["ram %x 2 %x" % (0x4000 + b * 32 + 2 * i, b << 8 | i) for b in (5, 9, 10) for i in range(16)]
            return [l for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"]
        for wall, other in ((5, 10), (10, 5)):   # the view begins two blocks left of the wall
            _, _, _, top, cols, rows, *w = words(wall)[-1].split()
            for r in range(int(rows)): self.assertEqual(w[r * int(cols):r * int(cols) + 8], ["%04x" % (p << 8 | (int(top) + r & 3) * 4 + c) for p in (wall, other) for c in range(4)], r)
        bare, a, b = words(9), words(5), words(10)
        self.assertTrue(bare); self.assertNotEqual(a, bare); self.assertNotEqual(b, bare); self.assertNotEqual(a, b)
        self.assertEqual(words(5, 8), words(10, 8), "no other stage")

    def test_a_shaft_the_map_does_not_describe_goes_on_with_what_the_picture_shows(self):
        """While the boss is fought the map holds other rows than the planes: the panels at the two ends of the picture itself go on."""
        panels = ["ram %x 2 %x" % (0x4000 + b * 32 + 2 * i, b << 8 | i) for b in (5, 10) for i in range(16)]
        def words(stage, shown=5):
            plane = ["vram %x 2 %x" % (at + (r * 64 + c) * 2, shown << 8 | (r & 3) * 4 + (c & 3)) for at in (0xC000, 0xE000) for r in range(32) for c in range(64)]
            lines = self.play(512) + ram(_a204=(2, stage)) + panels + plane
            return [l for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"][-1].split()[4:]
        for shown, other in ((5, 10), (10, 5)):
            cols, _, *w = words(4, shown); cols = int(cols)
            for r in (0, 5): self.assertEqual([int(x[:2], 16) for x in w[r * cols:r * cols + 56:4]], [shown, other] + [shown] * 10 + [other, shown], (shown, r))   # two blocks of the margin, ten of the picture, two of the margin
        self.assertEqual({x[:2] for x in words(8)[2:] if x.startswith(("05", "0a"))}, {"05"}, "no other stage")

    def test_the_railway_where_its_planes_move_by_themselves(self):
        """In a corridor that turns round the plane is shown as it is; in the shaft with the train the plane scrolls in columns and its walls go on."""
        panels = ["ram %x 2 %x" % (0x4000 + b * 32 + 2 * i, b << 8 | i) for b in (5, 10) for i in range(16)]
        plane = ["vram %x 2 %x" % (at + (r * 64 + c) * 2, 0x500 | (r & 3) * 4 + (c & 3)) for at in (0xC000, 0xE000) for r in range(32) for c in range(64)]
        def windows(part, columns): return [l.split()[4:] for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=self.play(512) + ram(_a204=(2, 4), _a950=(2, part)) + panels + plane + (["reg 11 4"] if columns else [])) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"]
        self.assertEqual(windows(0x50, False), []); self.assertTrue(windows(0x54, False))
        cols, _, *w = windows(0x30, True)[-1]
        self.assertEqual([int(x[:2], 16) for x in w[:56:4]], [5, 10] + [5] * 10 + [10, 5])

    def test_the_stones_of_the_steps_go_on_right_of_the_picture(self):
        """Screen 3 holds stones in its first two block columns and nothing after them: from there on a cell repeats the one eight to the left and one above, on the way up only."""
        def words(part, block=0x57):
            lines = self.play(512) + ram(_a950=(2, part)) + ["ram 7003 1 3", "ram 7004 1 0"] + ["ram %x 1 %x" % (0x60C0 + 8 * i + k, block + k) for i in range(8) for k in range(8)]
            lines += ["ram %x 1 0" % (0x60C0 + 8 * i + k) for i in range(8) for k in range(2, 8)] + ["ram %x 2 %x" % (0x4000 + b * 32 + 2 * i, b << 8 | i) for b in (block, block + 1) for i in range(16)]
            return [l for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"]
        _, _, _, top, cols, rows, *w = words(0x1C)[-1].split(); cols = int(cols)   # the view begins at world pixel 448, the stones at 768, the empty blocks at 832
        for r in range(1, int(rows)): self.assertEqual(w[r * cols + 48:r * cols + 56], ["%04x" % ((0x57 + c // 4) << 8 | ((int(top) + r - 1) & 3) * 4 + c % 4) for c in range(8)], r)
        self.assertNotEqual(words(0x1C), words(0x34)); self.assertEqual(words(0x1C, 0x20)[-1].split()[6 + 48:6 + 56], words(0x34, 0x20)[-1].split()[6 + 48:6 + 56], "no other block")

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


class EccoTheDolphin(Side):
    PROJECT = PATCHES / "ecco-the-dolphin/widescreen"
    PLACES = 23
    MORE_REGISTERS = ["reg 16 1"]
    PAUSE, UNPAUSE = ram(_b818=(2, 0x80)), ram(_b818=(2, 0))
    PLACED = ((0, 0), (600, 64), (2240, 128))
    HP, AIR = "_b634", "_b636"
    WORLD = {"_a450": (4, 0x71C8C), "_a582": (2, 0x20)}
    HELPERS = ("HEALTH", "AIR")
    IDS = [0, 1, 2, 3, 5, 8, 26, 25, 24, 4, 6, 21, 22, 20, 23, 12, 13, 14, 15, 16, 18, 17, 27]
    START_NOW = ram(_a61c=(1, 0xFF), _a450=(4, 0x71C8C), _a582=(2, 0x20))
    FELT = [([], ram(_b634=(2, 0)), "rumble 1 65535 32000 700"), ([], ram(_b634=(2, 0x20)), "rumble 1 40000 52000 220"), ([], ram(_b634=(2, 0x2F)), "rumble 1 26000 12000 120"), ([], ram(_b634=(2, 0x38)), "rumble 1 0 24000 70"),
            ([], ram(_b636=(2, 0x380)), "rumble 1 12000 20000 110"), ([], ram(_b636=(2, 0x2FF)), None), ([], ram(_b5f6=(2, 0x100), _b634=(2, 0)), None)]
    WORSE = ram(_b634=(2, 5), _b636=(2, 5))
    KEPT = [(("HEALTH",), ram(_b634=(2, 9)), ["write b634 2 38"]), (("AIR",), ram(_b636=(2, 9)), ["write b636 2 380"]), (("HEALTH", "AIR"), ram(_b634=(2, 0), _b636=(2, 9)), [])]

    @classmethod
    def play(cls, cam=600): return ram(**cls.WORLD, _a61c=(1, 0), _b5f6=(2, 0), _b634=(2, 0x30), _b636=(2, 0x300), _b6d0=(4, cam), _b876=(2, 20)) + scroll(cam, 512)
    @staticmethod
    def title(): return ram(_a450=(4, 0xCB55C))
    def GO(self, n): return ["write a61c 1 %x" % self.IDS[n], "write a61e 4 ffffffff", "write b632 2 3000"]
    def START(self, n): return ["write a61c 1 ff", "write a61e 4 %x" % ((0x4000 | self.IDS[n]) << 16 | 0xFFFF), "write b632 2 3000"]

    def test_the_refill_never_revives(self):
        act = lambda *more: self.writes(self.paused() + list(more) + ["echo MARK"] + self.select(self.item("REFILL"), A))
        self.assertEqual(act(), ["write %s 2 38" % self.HP[1:], "write %s 2 380" % self.AIR[1:]])
        self.assertFalse(act(*ram(**{self.HP: (2, 0)})))
        dead = self.paused() + ["echo MARK"] + self.select(self.item("GO"), RIGHT, A) + ram(**{self.HP: (2, 0)}) + self.UNPAUSE + self.frames(3, 60)
        self.assertFalse(self.writes(dead), "GO TO waits for the next try")
        self.assertEqual(self.writes(dead + ram(**{self.HP: (2, 0x38)}) + self.frames(2, 70)), self.GO(1))


class EccoTheTidesOfTime(Side):
    PROJECT = PATCHES / "ecco-the-tides-of-time/widescreen"
    PLACES = 37
    MORE_REGISTERS = ["reg 16 1"]
    PAUSE, UNPAUSE = ram(_add7=(1, 1)), ram(_add7=(1, 0))
    PLACED = ((0, 0), (600, 64), (2240, 128))
    HP, AIR = "_aa16", "_aa18"
    HELPERS = ("HEALTH", "AIR")
    IDS = [14, 16, 17, 9, 20, 28, 25, 24, 23, 22, 21, 13, 12, 15, 11, 18, 3, 29, 2, 46, 1, 5, 4, 38, 26, 37, 7, 39, 40, 45, 35, 30, 27, 33, 34, 31, 32]
    HERE = 0
    # the cave of the title, whose clock runs from one frame to the next
    START_NOW = ram(_a7d0=(1, 8), _a570=(4, 0x10B946), _ae50=(1, 1), _a7c8=(2, 0x20)) + W.Provider.frame(38) + ram(_a7c8=(2, 0x21))
    FELT = [([], ram(_aa16=(2, 0)), "rumble 1 65535 32000 700"), ([], ram(_aa16=(2, 0x20)), "rumble 1 40000 52000 220"), ([], ram(_aa16=(2, 0x2F)), "rumble 1 26000 12000 120"), ([], ram(_aa16=(2, 0x38)), "rumble 1 0 24000 70"),
            ([], ram(_aa18=(2, 0x380)), "rumble 1 12000 20000 110"), ([], ram(_aa18=(2, 0x2FF)), None), ([], ram(_ae50=(1, 1), _aa16=(2, 0)), None)]
    WORSE = ram(_aa16=(2, 5), _aa18=(2, 5))
    KEPT = [(("HEALTH",), ram(_aa16=(2, 9)), ["write aa16 2 38"]), (("AIR",), ram(_aa18=(2, 9)), ["write aa18 2 380"]), (("HEALTH", "AIR"), ram(_aa16=(2, 0), _aa18=(2, 9)), [])]
    STAGE = ram(_a58a=(4, 0xD87CC), _d62a=(2, 0x100))

    @staticmethod
    def scene(plane=S.TABLE_A, tile=1): return S.Common.scene(plane, tile) + S.Common.scene(S.TABLE_B, tile)   # one-screen pictures stand on the backdrop's plane
    @staticmethod
    def play(cam=600): return ram(_a570=(4, 0x100000), _a7d0=(1, 14), _a7e6=(1, 0), _ae50=(1, 0), _aa16=(2, 0x30), _aa18=(2, 0x300), _ad9c=(2, cam), _dce0=(2, 20)) + scroll(cam, 512)
    @staticmethod
    def title(): return ram(_a570=(4, 0))
    @staticmethod
    def leave(level): return ["write a7d0 1 %x" % level, "write adcc 4 ffffffff", "write add0 4 ffffffff", "write add4 2 ffff"]
    def GO(self, n): return self.leave(self.IDS[n]) + ["write aa14 2 3000"]
    def START(self, n): return ["write a7ee 2 %x" % (0x4000 | self.IDS[n])] + self.leave(0xFE) + ["write aa14 2 3000"]

    test_the_refill_never_revives = EccoTheDolphin.test_the_refill_never_revives

    def test_a_stage_has_its_own_health(self):
        """Seen from behind the dolphin: 1024 pixels of sea on the plane, another health, and a way out of the stage into any level."""
        stage = self.play() + self.STAGE + ["reg 16 3"]
        self.assertIn("scene stage", self.run_script(self.opened(lines=stage)))
        self.assertEqual(self.writes(self.paused(lines=stage) + ["echo MARK"] + self.select(self.item("REFILL"), A)), ["write d62a 2 140", "write aa18 2 380"])
        self.assertEqual(self.writes(self.paused(lines=stage) + ["echo MARK"] + self.select(self.item("GO"), RIGHT, A) + self.UNPAUSE + self.frames(3, 60)),
                         self.leave(16) + ["write a7e0 1 10", "write d30e 2 1010", "write d62a 2 0"])

    def test_the_echo_map_goes_on_with_its_own_edge(self):
        """Its picture is on the front plane; the backdrop behind it is hidden and must not show beside it."""
        front = ["vram %x 4 22222222" % (2 * 32 + 4 * k) for k in range(8)] + ["vram %x 4 20002" % (S.TABLE_A + a) for a in range(0, 0x1000, 4)] + ["cram 2 0", "reg 5 54"]
        def sides(more):
            out = self.after(self.run_script(self.opened(lines=self.play() + ["hscroll 0"] + more) + ["echo MARK"] + self.frame(9)))
            return "scene screen" in out, [l.split()[6] for l in self.pick(out, "bitmap") if l.split()[4] == "224"]
        self.assertEqual(sides([]), (False, []), "the level itself")
        self.assertEqual(sides(front), (True, ["17472"] * 2), "its own dark colour (2 in each of 39 x 224 pixels for this host), not the bright one behind it")
        self.assertFalse(sides(front[:-1])[0], "a level behind a wall of rock is no map")

    def test_the_strip_at_the_edge_scrolls_like_its_neighbour(self):
        """A level that scrolls in strips: the VDP has no scroll for the strip partly shown at the left edge, which the game hides behind plain sprites."""
        def columns(more):
            return self.pick(self.after(self.run_script(self.opened(lines=self.play() + more) + ["echo MARK"] + self.frame(9))), "columns")
        strips = ["column 0 0 328", "column 0 1 7", "column 0 19 9", "column 1 0 310"]
        self.assertEqual(columns(strips), ["columns 0 -1 328", "columns 1 -1 310"])
        self.assertFalse(columns([]), "a level that scrolls as a whole"); self.assertFalse(columns(strips + ["nocolumns"]), "a host that cannot be told")

    def test_the_wide_sea_is_a_title_after_a_demonstration_too(self):
        sea = self.play() + ram(_ae50=(1, 1)) + ["reg 16 3"]
        self.assertIn("setpad 1 0", self.after(self.run_script(self.opened(lines=sea) + ["echo MARK"] + self.press(C, RIGHT))))


class ToyStory(Side):
    PROJECT = PATCHES / "toy-story/widescreen"
    PLACES = 18
    PAUSE, UNPAUSE = ram(_650=(2, 0x8000)), ram(_650=(2, 0))
    PLACED = ((0, 0), (600, 64), (2240, 128))
    HELPERS = ("LIVES", "INVINCIBLE")
    FELT = [([], ram(_4a0=(2, 2)), "rumble 1 65535 32000 700"), ([], ram(_4a2=(2, 2)), "rumble 1 42000 52000 220"), ([], ram(_4a0=(2, 4)), "rumble 1 12000 40000 160"), ([], ram(_4a2=(2, 4)), "rumble 1 8000 26000 100"),
            ([], ram(_49e=(2, 1)), "rumble 1 0 18000 45"), ([], ram(_416=(2, 1), _4a0=(2, 2)), None)]
    WORSE = ram(_4a0=(2, 1), _4a2=(2, 1))
    KEPT = [(("LIVES",), ram(_4a0=(2, 2)), ["write 4a0 2 3"]), (("INVINCIBLE",), ram(_4a2=(2, 1)), ["write 4a2 2 4", "write 4a4 2 4000"])]

    def run_script(self, lines, raw=False): return [l for l in S.Common.run_script(self, lines) if raw or not l.startswith("write 686 ")]
    @staticmethod
    def play(cam=600): return ram(_400=(4, 0x23DE), _404=(4, 0x23A4), _498=(2, 1), _49a=(2, 1), _4a0=(2, 3), _4a2=(2, 3), _4a4=(2, 0x4000), _5b4=(2, cam), _5c2=(2, 80), _5ec=(2, 0), _5f0=(2, 2240)) + scroll(cam, 512)
    @staticmethod
    def title(): return ram(_400=(4, 0x2392), _404=(4, 0x23AE), _498=(4, 0), _4a0=(2, 0), _686=(2, 0x100), _69a=(2, 1))
    @staticmethod
    def GO(n): return ["write 49a 2 %x" % (0x4000 | n), "write 61e 2 1"]
    @staticmethod
    def START(n): return ["write 410 2 %x" % n]

    def test_the_title_waits_while_the_chooser_is_open(self):
        title = self.opened(lines=self.title())
        self.assertIn("write 686 2 200", self.run_script(title + self.press(C), raw=True))
        self.assertFalse(self.pick(self.run_script(title, raw=True), "write"))

    def test_go_to_waits_for_a_scene_to_end(self):
        self.assertFalse(self.writes(self.paused() + ram(_634=(2, 1)) + ["echo MARK"] + self.select(self.item("GO"), RIGHT, A) + self.UNPAUSE + self.frames(3, 60)))

    def test_a_level_fades_out_with_its_own_sides(self):
        """The page routine is back before the fade: the sides stay the level's until the picture is dark, and no longer than a second."""
        lit = ["vram %x 4 22222222" % (2 * 32 + 4 * k) for k in range(8)] + ["vram %x 4 20002" % (S.TABLE_A + a) for a in range(0, 0x1000, 4)] + ["cram 2 eee"]
        page = ram(_400=(4, 0x2392))
        scenes = lambda lines: [l.split()[1] for l in self.pick(self.after(self.run_script(lines)), "scene")]
        level = self.opened(lines=self.play() + lit) + ["echo MARK"] + page
        self.assertEqual(scenes(level + self.frames(3, 10) + ["cram 2 0"] + self.frames(2, 13) + ["cram 2 eee"] + self.frame(15)), ["level"] * 3 + ["screen"] * 3)
        out = scenes(level + self.frames(70, 10))
        self.assertEqual((out[59], out[60]), ("level", "screen"))
        self.assertEqual(scenes(level + ram(_498=(2, 2)) + self.frame(10)), ["screen"], "the next level's page")

    def test_the_dog_runs_at_the_edge_of_the_view(self):
        """The game's drawing of the dog ends flat: hook_dog and hook_bite read how far the view reaches beyond the picture. No reach at 4:3, without the dog or in another level."""
        def reach(margin, level=12, time=2, old=0):
            lines = self.play() + ram(_498=(2, level), _ade=(2, time), _af4=(2, old))
            return [l for l in self.pick(self.run_script(self.opened(margin=margin, lines=lines) + self.frames(3, 20)), "write") if l.startswith("write af4 ")]
        self.assertEqual(reach(39)[-1], "write af4 2 27"); self.assertEqual(reach(64)[-1], "write af4 2 40")
        self.assertFalse(reach(0)); self.assertFalse(reach(39, time=0)); self.assertFalse(reach(39, level=1))
        self.assertEqual(reach(39, time=0, old=39)[-1], "write af4 2 0", "the dog is gone")

    def test_the_level_is_read_from_the_games_map(self):
        """Beside the picture stands what the map in work memory says, not what the plane still holds there."""
        def plane(block):
            lines = self.play(0) + ["ram 58dc 1 0"] + ["ram %x 4 10001" % (0x38DC + 2 * i) for i in range(0, 16, 2)] + ["ram %x 4 20002" % (0x38DC + 32 + 2 * i) for i in range(0, 16, 2)] + ["ram %x 1 %x" % (0x58DC + row * 80 + 11, block) for row in range(8)]
            return [l.split()[6:] for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "0"]
        self.assertTrue(plane(0)); self.assertNotIn("0002", plane(0)[0]); self.assertIn("0002", plane(1)[0])

    def test_the_race_and_the_maze_have_their_own_pause(self):
        for level, at in ((0x32, "_774"), (0x3C, "_b14")):
            self.assertFalse(self.menu(self.run_script(self.opened(lines=self.play() + ram(_498=(2, level))) + ["pad 80"] + self.frame(10) + ["pad 0"] + self.PAUSE + self.frames(2, 11))))
            self.assertTrue(self.menu(self.run_script(self.opened(lines=self.play() + ram(_498=(2, level))) + ["pad 80"] + self.frame(10) + ["pad 0"] + ram(**{at: (2, 1)}) + self.frames(2, 11))))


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

    def test_the_view_stands_still_on_the_slide_that_goes_around(self):
        """The slide's camera falls back to 0 about once a second. The view does not follow it to the end of the map: left of it stands the same slope, one chunk further down."""
        slope = ram(_a400=(1, 1), _a441=(1, 1), _a482=(1, 1), _a440=(1, 2)) + ram(**{"_%x" % (512 + 15 * 2): (2, 1)}) + ram(_800a=(2, 0x77))   # beside the first chunk the second one's block 1, whose upper right cell is 0x77
        on = lambda stage, cam: self.run_script(self.opened(margin=64, lines=self.play(cam=cam, stage=stage) + slope))
        cells = lambda out: " ".join(self.pick(out, "window")).lower().split()
        for cam in (0, 8, 504): self.assertIn("view_left 64 64", on(12, cam), cam)
        self.assertIn("view_left 0 64", on(9, 0), "the start of every other stage")
        self.assertIn("view_left 0 64", self.run_script(self.opened(margin=64, lines=self.play(cam=0, stage=12) + slope + ram(_a482=(1, 3)))), "the stage behind the slide has a map of its own")
        self.assertTrue([w for w in cells(on(12, 0)) if w.endswith("77")]); self.assertFalse([w for w in cells(on(9, 0)) if w.endswith("77")])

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




class NoSides:
    """Beside the title of these games stands the scenery of its own plane or a mirror of it, whatever the plane holds."""
    def test_play_is_a_wide_scene_and_the_title_has_drawn_sides(self):
        for margin in (39, 64):
            self.assertIn("scene " + self.WORD, self.run_script(self.opened(margin=margin)))
            self.assertIn("scene screen", self.after(self.run_script(self.opened(margin=margin, lines=self.title()) + ["echo MARK"] + self.frame(9))))

    def test_the_sides_are_black_while_the_picture_is(self):
        out = self.after(self.run_script(["init"] + self.registers() + self.MORE_REGISTERS + self.screen() + ["margin 39"] + self.frames(2) + ["echo MARK"] + self.frame(9)))
        self.assertFalse([l for l in self.pick(out, "bitmap") if int(l.split()[6]) != 0])

    def bars(self, height, how):
        out = self.after(self.run_script(how + ["echo MARK"] + self.frame(3000)))
        return [l.split()[6] for l in self.pick(out, "lbitmap") if l.split()[7] == str(height)]


class AlteredBeast(NoSides, Side):
    PROJECT = PATCHES / "altered-beast/widescreen"
    PLACES, WORD = 5, "stage"
    PAUSE, UNPAUSE = ram(_b143=(1, 1)), ram(_b143=(1, 0))
    PLACED = ((0, 0), (600, 64), (1728, 128))
    FELT = [([], ram(_cf10=(1, 8)), "rumble 1 38000 34000 200"), ([], ram(_cf10=(1, 0)), "rumble 1 65535 50000 700"), ([], ram(_d02a=(2, 1)), "rumble 1 30000 44000 260"), ([], ram(_d02a=(2, 3)), "rumble 1 60000 44000 900")]
    HELPERS = ("LIFE", "LIVES")
    WORSE = ram(_cf10=(1, 2), _b120=(1, 1))
    KEPT = [(("LIFE",), ram(_cf10=(1, 4)), ["write cf10 1 c", "write b15c 1 8"]), (("LIFE",), ram(_cf10=(1, 0)), []), (("LIVES",), ram(_b120=(1, 2)), ["write b120 1 3", "write b15c 1 20"])]

    @staticmethod
    def play(cam=600): return ["reg 17 0", "reg 18 99"] + ram(_b140=(1, 0xFF), _b141=(1, 0x88), _b104=(1, 4), _b206=(2, 2048), _b214=(2, 2048 - cam), _cf10=(1, 12), _fe07=(1, 12), _b120=(1, 3), _d02a=(2, 0)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 9c"] + ram(_b140=(1, 0xFF), _b141=(1, 0x84), _fe14=(2, 0))
    @staticmethod
    def GO(n): return ["write fe14 2 %x" % n, "write b140 1 8"]
    @staticmethod
    def START(n): return ["write fe14 2 %x" % n]

    def test_a_beast_at_once(self):
        """The form and then the scene of the change, as the third orb does it, once the pause is left."""
        change = lambda *keys: self.writes(self.paused() + ["echo MARK"] + self.select(self.item("BEAST"), *keys, A) + self.UNPAUSE + self.frames(3, 900))
        self.assertEqual(change(RIGHT, RIGHT), ["write b174 2 1", "write d02a 2 4", "write b140 1 c"])
        self.assertEqual(change(), ["write b174 2 0", "write d02a 2 3", "write b140 1 c"], "the round's own")

    def test_the_wall_of_the_status_bar_covers_the_whole_view(self):
        for how in (self.opened(margin=64), self.on("HUD", margin=64)): self.assertEqual(self.bars(24, how), ["224", "224"])


class SunsetRiders(NoSides, Side):
    PROJECT = PATCHES / "sunset-riders/widescreen"
    PLACES, WORD = 11, "stage"
    MORE_REGISTERS = ["reg 12 0", "width 256"]
    PAUSE, UNPAUSE = ram(_b014=(2, 1)), ram(_b014=(2, 0))
    PLACED = ((0, 0), (600, 96), (2816, 192))
    FELT = [([], ram(_ca02=(2, 3)), "rumble 1 62000 50000 600"), ([], ram(_ca42=(1, 1)), "rumble 1 20000 36000 160"), ([], ram(_ca42=(1, 0)), None)]
    HELPERS = ("HURT", "LIVES", "ARMED")
    WORSE = ram(_ca4f=(1, 0), _b098=(2, 1), _ca42=(1, 0))
    KEPT = [(("HURT",), ram(_ca4f=(1, 0)), ["write ca4f 1 2"]), (("HURT",), ram(_ca4f=(1, 0), _ca02=(2, 3)), []), (("LIVES",), ram(_b098=(2, 2)), ["write b098 2 3", "write b092 2 3"])]
    RIDER = ["write %x 2 0" % (0xCA00 + i) for i in range(2, 0x80, 2) if i not in (0x40, 0x42)] + ["write ca42 1 0", "write ca1e 1 1"]

    def opened(self, margin=39, n=3, lines=None): return super().opened({39: 56, 64: 96}.get(margin, margin), n, lines)
    @staticmethod
    def play(cam=600): return ["reg 17 0", "reg 18 4"] + ram(_b002=(2, 6), _b080=(2, 2), _b082=(2, 0), _b088=(2, 0), _b184=(2, cam), _b098=(2, 3), _ca00=(2, 1), _ca02=(2, 1), _ca4f=(1, 9)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_b002=(2, 1), _b080=(2, 0))
    def GO(self, n): return self.RIDER + ["write b088 2 %x" % n] + ["write b0fa 2 2"] * (n in (2, 5, 8)) + ["write b080 2 1"]
    @staticmethod
    def START(n): return ["write b088 2 %x" % n]
    START_NOW = ram(_b002=(2, 6), _b080=(2, 1), _ca00=(2, 0))

    def test_the_view_stays_inside_the_level(self):
        for cam, left in self.PLACED:
            self.assertIn("view_left %d 96" % left, self.run_script(self.opened(margin=64, lines=self.play(cam=cam))), cam)

    def test_a_duel_has_its_street_on_both_sides_and_no_menu(self):
        duel = self.play() + ram(_b064=(2, 1))
        out = self.run_script(self.opened(margin=64, lines=duel))
        self.assertIn("scene screen", out)
        self.assertEqual([s[6] for s in self.sides(out)][:2], ["96", "96"])
        self.assertFalse(self.menu(self.run_script(self.paused(lines=duel))))

    def test_the_status_bar_covers_the_whole_view(self):
        for how in (self.opened(margin=64), self.on("HUD", margin=64)): self.assertEqual(self.bars(32, how), ["224", "224"])

    def test_the_last_mans_house_goes_on_at_the_end_of_its_stage(self):
        """There the game loads other tiles over the scenery its own picture no longer shows, so both planes show the picture's cells turned around to the left."""
        served = lambda stage, cam: [l.split()[1] for l in self.pick(self.run_script(self.opened(margin=64, n=1, lines=self.play(cam=cam) + ram(_b088=(2, stage)))), "window")]
        for stage in (1, 10):
            self.assertEqual(served(stage, 0xB00), ["0", "1"])
            self.assertEqual(served(stage, 0xAFF), [])
        self.assertEqual(served(9, 0xB00), [], "any other stage shows what stands there")

    def test_the_best_guns(self):
        self.assertEqual(self.writes(self.paused() + ["echo MARK"] + self.select(self.item("ARM"), A)), ["write ca42 1 3", "write b092 2 3"])


class ContraHardCorps(NoSides, Side):
    PROJECT = PATCHES / "contra-hard-corps/widescreen"
    PLACES, WORD = 18, "stage"
    PAUSE, UNPAUSE = ram(_a083=(1, 1)), ram(_a083=(1, 0))
    PLACED = ((0, 0), (600, 64), (3776, 128))
    FELT = [([], ram(_d758=(2, 0xFFFF)), "rumble 1 65535 50000 700"), ([], ram(_fa11=(1, 1)), "rumble 1 56000 40000 500"), ([], ram(_fa0f=(1, 6)), "rumble 1 20000 36000 160")]
    HELPERS = ("HURT", "LIVES", "ARMED")
    WORSE = ram(_d758=(2, 0), _fa0c=(1, 1))
    KEPT = [(("HURT",), ram(_d758=(2, 0)), ["write d758 2 2", "write d71c 1 2"]), (("HURT",), ram(_d758=(2, 0), _d702=(2, 0x22)), []), (("LIVES",), ram(_fa0c=(1, 2)), ["write fa0c 1 3"])]
    START_NOW = ram(_a002=(2, 0xD), _a080=(1, 1), _fa48=(1, 0x30))
    SCENES = [0x0C, 0x11, 0x44, 0x13, 0x14, 0x15, 0x01, 0x06, 0x0A, 0x19, 0x1B, 0x1D, 0x20, 0x23, 0x26, 0x29, 0x2E, 0x2C]
    WINDOW = ["vram %x 4 80018001" % (0xB000 + a) for a in range(0, 0x280, 4)]

    @staticmethod
    def play(cam=600, scene=0x0C): return ["reg 17 0", "reg 18 5"] + ram(_a002=(2, 0xD), _a080=(1, 1), _a081=(1, 1), _a086=(1, 3), _a09c=(1, 2), _a0e8=(2, cam), _a108=(2, cam), _a110=(2, 0xFE0), _a112=(2, 0xE0), _a13e=(2, 0x4000), _a142=(2, 0x6000),
                                                                      _fa48=(1, scene), _d700=(2, 1), _d702=(2, 1), _d758=(2, 9), _fa0c=(1, 3), _fa0f=(1, 2), _fa11=(1, 2)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_a002=(2, 4), _a004=(2, 6))
    def GO(self, n): return ["write fa48 1 %x" % self.SCENES[n], "write a020 2 1"]
    START = GO

    def test_the_status_bar_covers_the_whole_view(self):
        for how in (self.opened(margin=64), self.on("HUD", margin=64)): self.assertEqual(self.bars(40, how), ["224", "224"])

    def test_what_the_games_mask_hides_stays_hidden(self):
        """Two sprites at the hardware's mask position hide what rises behind the bar. The bar is drawn whole then, at the original aspect too; what stands before the mask in the list stays, and before a window cell with priority if it has priority itself."""
        def lit(*pieces, margin=0):
            out = self.after(self.run_script(self.opened(margin=margin, lines=self.play() + ["cram 1 0"] + ["vram %x 4 22222222" % (0x40 + 4 * k) for k in range(8)] + sprites(*pieces)) + ["echo MARK"] + self.frame(9)))
            return self.bars_of(out)
        mask = (-128, 0, 0xF, 0)
        self.assertEqual(lit((8, 8, 0, 0x8002)), [], "without the mask the viewer's own bar stands")
        behind, before = lit(mask, (8, 8, 0, 0x8002)), lit((8, 8, 0, 0x8002), mask)
        self.assertEqual((len(behind), len(before)), (2, 2))
        self.assertNotEqual(behind[0], before[0])
        self.assertEqual(behind, lit(mask), "nothing is seen of what comes after the mask")

    def bars_of(self, out):
        return [b for l, b in zip(self.pick(out, "lbitmap"), self.pick(out, "bitmap")) if l.split()[7] == "40"]

    def test_a_room_as_wide_as_the_picture_stays_in_the_middle(self):
        self.assertIn("view_left 64 64", self.run_script(self.opened(margin=64, lines=self.play(cam=0x100, scene=0x2C))))

    def test_all_weapons(self):
        out = self.writes(self.paused() + ["echo MARK"] + self.select(self.item("ARM"), A))
        self.assertEqual(out[:2], ["write fa0f 1 1e", "write fa0e 1 1"])
        self.assertTrue(all(l.split()[1].startswith("a1f") or l.split()[1].startswith("a2") for l in out[2:]), out)


class AlienStorm(NoSides, Side):
    PROJECT = PATCHES / "alien-storm/widescreen"
    PLACES, WORD = 22, "stage"
    PANEL = ["vram %x 4 000b000b" % (0x5000 + 22 * 128), "vram %x 4 000f000f" % (0x5000 + 23 * 128), "reg 3 14"]
    ORDER = (1, 3, 4, 6, 7, 9, 10, 12, 13, 15, 16, 18, 19, 21, 22, 24, 25, 26, 27, 28, 30, 34)
    PAUSE, UNPAUSE = ram(_f335=(1, 1)), ram(_f335=(1, 0))
    PLACED = ((0, 0), (200, 64), (640, 128))
    FELT = [([], ram(_ce0b=(1, 5)), "rumble 1 38000 34000 200"), ([], ram(_ce0b=(1, 0)), "rumble 1 65535 50000 700"), ([], ram(_f34a=(1, 0xFF)), "rumble 1 60000 44000 900")]
    HELPERS = ("LIFE", "ENERGY", "CREDITS")
    WORSE = ram(_ce0b=(1, 2), _ce0c=(2, 0x1000), _f312=(1, 1))
    KEPT = [(("LIFE",), ram(_ce0b=(1, 4)), ["write ce0b 1 10"]), (("LIFE",), ram(_ce0b=(1, 0)), []), (("ENERGY",), ram(_ce0c=(2, 0x1000)), ["write ce0c 2 f000"]),
            (("ENERGY",), ram(_f34a=(1, 1), _ce0c=(2, 0x1000)), []), (("CREDITS",), ram(_f312=(1, 2)), ["write f312 1 3"])]

    @staticmethod
    def play(cam=200):
        return ["reg 17 0", "reg 18 96"] + ram(_f30c=(1, 4), _ff0e=(1, 0), _ff20=(1, 2), _ff14=(1, 1), _ff0c=(1, 1), _ff07=(1, 16), _ce0b=(1, 16), _ce0c=(2, 0xF000), _f312=(1, 3), _f388=(2, 0x1000 + cam), _f348=(2, 0x1280)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_f30c=(1, 4), _ff0e=(1, 1), _ff20=(1, 0), _ff14=(1, 0), _ff0c=(1, 0))
    def GO(self, n): return ["write f351 1 0", "write ff14 1 %x" % (self.ORDER[n] - 1), "write ff0e 1 20"]
    def START(self, n): return ["write ff14 1 %x" % (self.ORDER[n] - 1)]
    START_NOW = ram(_ff0e=(1, 0x20), _ff20=(1, 0), _ff14=(1, 0))

    def test_go_to_waits_while_a_special_attack_runs(self):
        out = self.paused() + ["echo MARK"] + self.select(self.item("GO"), RIGHT, A) + ram(_f34a=(1, 0xFF)) + self.UNPAUSE + self.frames(3, 60)
        self.assertEqual(self.writes(out), [])
        self.assertEqual(self.writes(out + ram(_f34a=(1, 0)) + self.frames(3, 70)), self.GO(1))

    def test_a_demonstration_drops_the_chosen_scene(self):
        out = self.opened(lines=self.title()) + ["echo MARK"] + self.press(C, RIGHT, A) + ram(_f30c=(1, 12)) + self.frames(2, 40) + ram(_f30c=(1, 4)) + self.START_NOW + self.frames(2, 50)
        self.assertEqual(self.writes(out), [])

    def test_refill_both(self):
        hurt = ram(_ce0b=(1, 3), _ce0c=(2, 0x20))
        self.assertEqual(self.writes(self.paused() + hurt + ["echo MARK"] + self.select(self.item("REFILL"), A)), ["write ce0b 1 10", "write ce0c 2 f000"], "only who plays")

    def test_the_status_panel_covers_the_whole_view(self):
        for how in (self.opened, lambda **kw: self.on("HUD", **kw)): self.assertEqual(self.bars(48, how(margin=64, lines=self.play() + self.PANEL)), ["224", "224"])

    def test_a_room_is_wide_in_both_planes(self):
        out = self.after(self.run_script(self.opened(margin=64, lines=self.play() + ram(_f30b=(1, 1)) + ["reg 16 3"]) + ["echo MARK"] + self.frame(9)))
        self.assertEqual([l.split()[1:6] for l in self.pick(out, "window")], [[p, str(x), "0", "92", "22"] for p in "01" for x in (-72, 20)])
        self.assertIn("view_left 64 64", out)

    def test_the_street_of_two_players_goes_on_turned_around(self):
        arena = self.play(cam=0) + ram(_ff14=(1, 0x39), _f348=(2, 0x1000)) + ["vram c000 2 1234"] + self.PANEL
        words = self.pick(self.after(self.run_script(self.opened(margin=64, lines=arena) + ["echo MARK"] + self.frame(9))), "window")[0].split()[1:]
        self.assertEqual(words[:5], ["0", "-9", "0", "58", "22"])
        self.assertEqual((words[5 + 8], words[5 + 9]), ("1a34", "1234"), "left of its first cell: that cell, turned around")

    def test_a_duel_has_the_menu_and_its_names_are_a_screen(self):
        duel = self.play() + ram(_f30c=(1, 0), _ff14=(1, 0x26))
        self.assertTrue(self.menu(self.run_script(self.paused(lines=duel))))
        self.assertIn("scene screen", self.run_script(self.opened(lines=duel)), "no status panel: who fights next")
        self.assertFalse(self.writes(self.paused(lines=duel) + ["echo MARK"] + self.select(self.item("GO"), RIGHT, A) + self.UNPAUSE + self.frames(3, 60)), "GO TO is for the missions")

    def test_the_score_has_a_stadium_on_both_sides(self):
        cells = ["vram %x 4 %x" % (0xE000 + 18 * 128 + 4 * k, v) for k, v in enumerate((0x20F420F5, 0x20F620F7))]
        out = self.after(self.run_script(self.opened(margin=64, lines=self.play() + ["reg 18 0"] + cells) + ["echo MARK"] + self.frame(9)))
        self.assertIn("scene screen", out)
        self.assertEqual([l.split()[1:6] for l in self.pick(out, "window")], [["1", "-9", "0", "58", "28"]])

    def test_the_light_of_a_special_attack_and_the_ship_stand_in_their_own_place(self):
        """The light goes on at both sides; anything else in that plane is shown once, where its scroll value in full says."""
        def served(at):
            lines = self.play() + ram(_f34a=(1, 0xFF)) + ["reg 13 3f", "vram fc00 4 0000%04x" % (at & 0xFFFF)]
            return [l.split()[2] for l in self.pick(self.after(self.run_script(self.opened(margin=64, lines=lines) + ["echo MARK"] + self.frame(9))), "window") if l.split()[1] == "1"]
        self.assertEqual(served(320), ["-60", "0"])
        self.assertEqual(served(-176), ["2", "62"])


class QuackShot(NoSides, Side):
    PROJECT = PATCHES / "quackshot/widescreen"
    PLACES, WORD, HERE = 47, "stage", 3
    UNPAUSE = ram(_ff18=(2, 5))
    PLACED = ((0, 0), (600, 64), (1728, 128))
    FELT = [([], ram(_8f96=(2, 5)), "rumble 1 40000 34000 250"), ([], ram(_ee58=(1, 1)), "rumble 1 65535 50000 700"), ([], ram(_8f9a=(2, 5)), "rumble 1 48000 52000 900")]
    HELPERS = ("POWER", "LIVES", "AMMO")
    WORSE = ram(_8f96=(2, 2), _8f98=(2, 1), _8f90=(2, 3))
    KEPT = [(("POWER",), ram(_8f96=(2, 4)), ["write 8f96 2 8"]), (("POWER",), ram(_8f96=(2, 0)), []), (("LIVES",), ram(_8f98=(2, 2)), ["write 8f98 2 3"]),
            (("AMMO",), ram(_8f90=(2, 98)), ["write 8f90 2 63", "write ee5b 1 1"]), (("AMMO",), ram(_eee7=(1, 1), _8f92=(2, 98)), ["write 8f92 2 63", "write ee5b 1 1"])]
    AWAY = ["write %x 1 0" % at for at in range(0xEEBF, 0xEECC)]
    WAYS = [(w, n) for w, count in ((1, 3), (2, 4), (3, 7), (4, 5), (5, 4), (6, 9), (7, 6), (8, 5), (9, 4)) for n in range(count)]
    WAYS[2] = (1, 3)

    @property
    def PAUSE(self): return ram(_ff18=(2, 0x8008), _8fa4=(2, 1)) + self.frames(2, 5) + self.press(B, k=7)   # the screen of Donald's things, and B there
    @staticmethod
    def play(cam=600):
        return ["reg 17 0", "reg 18 98"] + ram(_ff18=(2, 5), _8f34=(2, 2), _8f36=(2, 0), _8f96=(2, 8), _8f9a=(2, 0), _8f98=(2, 3), _8f90=(2, 99), _8f92=(2, 99), _8500=(2, 1728), _8504=(2, 0), _8524=(2, cam)) + scroll(cam, 512)
    @staticmethod
    def title(): return ["reg 18 0"] + ram(_ff18=(2, 0x800B), _ee5e=(1, 0))
    def GO(self, n): return self.AWAY + ["write 8f34 2 %x" % self.WAYS[n][0], "write 8f74 2 %x" % self.WAYS[n][1], "write 8fa6 2 3c", "write ee61 1 1", "write ff18 2 4"]
    def START(self, n): return self.AWAY + ["write 8f34 2 %x" % self.WAYS[n][0], "write 8f74 2 %x" % self.WAYS[n][1]]
    START_NOW = ram(_ff18=(2, 3))

    def test_the_menu_opens_over_the_games_own_pause_only(self):
        """The game pauses with the screen of Donald's things: that one stays as it is until B is pressed there."""
        things = self.opened() + ["pad 80"] + self.frame(10) + ["pad 0"] + ram(_ff18=(2, 0x8008), _8fa4=(2, 1)) + self.frames(2, 11)
        self.assertFalse(self.menu(self.run_script(things)))
        for margin in (0, 39): self.assertTrue(self.menu(self.run_script(self.paused(margin=margin))))
        self.assertFalse(self.menu(self.run_script(self.opened() + self.press(B) + self.frames(2, 40))), "B is the game's own button in play")
        self.assertFalse(self.menu(self.run_script(things + ram(_8fa4=(2, 2)) + self.press(B) + self.frames(2, 40))), "nor while the screen goes away")

    def test_the_resume_press_is_not_an_answer_to_a_demonstration(self):
        self.assertFalse(self.menu(self.run_script(self.paused(lines=self.play() + ram(_ee5e=(1, 1))))))

    def test_refill_all(self):
        self.assertEqual(self.writes(self.paused() + ram(_8f96=(2, 1), _8f90=(2, 5)) + ["echo MARK"] + self.select(self.item("REFILL"), A)), ["write 8f96 2 8", "write 8f90 2 63", "write ee5b 1 1"])

    def test_the_level_beside_the_picture_comes_from_the_map(self):
        out = self.after(self.run_script(self.opened(margin=64) + ["echo MARK"] + self.frame(9)))
        self.assertEqual([l.split()[1] for l in self.pick(out, "window")], ["0", "1"])

    def test_the_status_panel_covers_the_whole_view(self):
        for how in (self.opened(margin=64), self.on("HUD", margin=64)): self.assertEqual(self.bars(32, how), ["224", "224"])


class MegaTurrican(NoSides, Side):
    PROJECT = PATCHES / "mega-turrican-directors-cut/widescreen"
    PLACES, WORD = 7, "stage"
    PAUSE, UNPAUSE = ram(_bc6c=(1, 0x80)), ram(_bc6c=(1, 0))
    MAP = ram(_dfd4=(2, 600 - 16), _dfd6=(2, -16 & 0xFFFF), _dfdc=(2, 128), _dfde=(2, 16), _dfe4=(4, 0xFFFF1000), _dfe8=(4, 0xFFFF3000), _3000=(4, 0x10001), _3004=(4, 0x10001))   # the block that the whole picture shows
    FELT = [([], ram(_bf20=(1, 0x3F)), "rumble 1 36000 30000 200"), ([], ram(_bcfb=(1, 1)), "rumble 1 65535 50000 700"), ([], ram(_bd0d=(1, 2)), "rumble 1 52000 40000 500"), ([], ram(_bd0d=(1, 1)), None)]
    HELPERS = ("ENERGY", "LIVES", "TIME")
    WORSE = ram(_bf20=(1, 1), _bf26=(1, 1))
    KEPT = [(("ENERGY",), ram(_bf20=(1, 0x20)), ["write bf22 1 1"]), (("ENERGY",), ram(_bf20=(1, 0x20), _bcfb=(1, 1)), []), (("LIVES",), ram(_bf26=(1, 2)), ["write bf26 1 3"]), (("TIME",), [], ["write bf27 1 3b"])]
    PLACED = ((0, 0), (600, 64), (1728, 128))

    @classmethod
    def play(cls, cam=600, every=0x1D14):
        place = ram(_dfce=(2, (cam - 16) & 511), _dfd0=(2, -16 & 0xFFFF), _dfd4=(2, (cam - 16) & 0xFFFF))
        return ["reg 17 0", "reg 18 0", "reg 16 1"] + cls.MAP + place + ram(_bc14=(4, every), _bc70=(1, 0), _bc50=(4, 0x1000), _bf1e=(2, 0), _bf20=(1, 0x40), _bf26=(1, 3), _bd0d=(1, 3), _bc6c=(1, 0)) + scroll(cam, 512)
    @staticmethod
    def title(): return ram(_bc14=(4, 0x6C42), _bc5a=(4, 0x7E64), _bc50=(4, 0), _bc70=(1, 0), _bc6c=(1, 0))
    def frame(self, k=1, ticks=True): return ram(_086c=(4, 0x1000 + k)) * ticks + W.Provider.frame(k)   # the title counts
    def frames(self, n, k=1): return [x for i in range(n) for x in self.frame(k + i)]
    @staticmethod
    def GO(n): return ["write bc6c 1 %x" % ((n + 1) << 4), "write bd26 1 ff"]
    @staticmethod
    def START(n): return ["write bc6c 1 %x" % ((n + 1) << 4)]

    def test_both_copies_of_the_game(self):
        """SCORE ATTACK is a second copy with its own code."""
        out = self.run_script(self.paused(lines=self.play(every=0x121D48)))
        self.assertIn("scene stage", out)
        self.assertTrue(self.menu(out))
        title = self.title() + ram(_bc14=(4, 0x126CC0), _bc5a=(4, 0x127EB0))
        self.assertEqual(self.writes(self.opened(lines=title) + ["echo MARK"] + self.press(C, RIGHT, A))[-1:], self.START(1))

    def test_another_screen_with_the_titles_colours_has_no_chooser(self):
        still = ["init"] + self.registers() + self.scene() + self.title() + ["margin 39"] + [x for k in range(1, 9) for x in self.frame(k, False)]
        self.assertFalse(self.pick(self.run_script(still + ["pad 20"] + self.frame(20, False)), "setpad"))

    def test_the_chosen_stage_outlives_a_demonstration(self):
        out = self.opened(lines=self.title()) + self.press(C, RIGHT, A) + self.play() + ram(_bc70=(1, 1), _bc6c=(1, 0x20)) + ["echo DEMO"] + self.frames(2, 40) + self.title() + ["echo MARK"] + self.frame(50)
        out = self.run_script(out)
        self.assertEqual(self.pick(self.after(out, "MARK"), "write"), self.START(1))
        self.assertEqual(self.pick(self.after(out, "DEMO"), "write")[0], "write bc6c 1 0")

    def test_refill_all(self):
        self.assertEqual(self.writes(self.paused() + ram(_bf20=(1, 9), _bd0d=(1, 0)) + ["echo MARK"] + self.select(self.item("REFILL"), A)), ["write bf22 1 1", "write bd0d 1 3"])

    def test_the_figures_stand_at_the_ends_or_together_or_are_left_out(self):
        first = {0: (16, 16, 5, 0x1DF), 1: (40, 16, 5, 0x1DF), 2: (150, 16, 5, 0x1D0), 3: (160, 16, 5, 0x1D0), 4: (240, 16, 5, 0x1DB)}
        table = sprites(*[first.get(i, (20, 200, 0, 0x1E0) if i < 8 else (150, 24, 0, 0x1E0) if i < 14 else (250, 200, 0, 0x1E0)) for i in range(23)])
        lines = self.play() + ["reg 5 7c"] + table
        def shown(how):
            out = self.after(self.run_script(how + ["echo MARK"] + self.frame(3000)))
            return [int(l.split()[4]) for l in self.pick(out, "lbitmap") if l.endswith(" 2")], self.pick(out, "suppress")
        hud = self.press(DOWN, DOWN)
        wide, gone = shown(self.opened(margin=64, lines=lines))
        self.assertEqual(wide, [16, 150 + 64, 240 + 128]); self.assertEqual(len(gone), 1)
        pair = [x + 64 for x in (16, 150, 240)]
        self.assertEqual(shown(self.on("HUD", margin=64, lines=lines)), (pair, gone), "CLASSIC")
        off = self.paused(margin=64, lines=lines) + hud + self.press(RIGHT, RIGHT, k=40) + self.resumed(1000)
        self.assertEqual(shown(off), ([], gone), "OFF")

    def test_the_stage_beside_the_picture_comes_from_the_map(self):
        out = self.after(self.run_script(self.opened(margin=64) + ["echo MARK"] + self.frame(9)))
        self.assertEqual([l.split()[1] for l in self.pick(out, "window")], ["0"], "the other plane is not filled from a map here")

    def test_a_plane_that_stands_a_part_of_a_block_apart_still_shows_the_map(self):
        for dx, dy in ((0, 4), (8, 4), (12, 12), (3, 0)):
            lines = self.opened(margin=64, lines=self.play() + ram(_dfd4=(2, 600 - 16 + dx), _dfd6=(2, -16 + dy & 0xFFFF)))
            out = self.after(self.run_script(lines + ["echo MARK"] + self.frame(9)))
            self.assertEqual([l.split()[1] for l in self.pick(out, "window")], ["0"], (dx, dy))


del Side, NoSides   # the shared bases are no tests of their own


if __name__ == "__main__": unittest.main()
