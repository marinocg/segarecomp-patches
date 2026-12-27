"""What the widescreen packages of Comix Zone, Earthworm Jim 2 and The Wily Wars have in common (pause menu, options, title chooser, walls, rumble, state), checked on FABRICATED work RAM and VRAM (no ROM, no game data) through
the mock ABI 2 host of test_castle_provider.py as extended by test_dynamite_headdy_widescreen.py. The three test modules derive from `Common`; this module holds no test of its own.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, re, sys, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P
import test_castle_widescreen as W
import test_dynamite_headdy_widescreen as D

if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not P.SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the provider tests would be skipped")
needs_sdk = unittest.skipUnless(P.SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")

UP, DOWN, LEFT, RIGHT, B, C, A, START = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
SAT, TABLE_A, TABLE_B = 0xF800, 0xC000, 0xE000
HARNESS = (D.HARNESS
    .replace("static int a_suppress(", "static int a_bound(uint32_t c) { (void)c; return 0; }\nstatic int a_suppress(", 1)
    .replace("api.suppress_sprites = a_suppress;", "api.suppress_sprites = a_suppress; api.view_bound = a_bound;", 1)
    # "waveb FROM TO BY": plane B of those lines stands BY pixels further to the left than the rest
    .replace("static int h_hscroll(", "static int32_t wave_from, wave_to, wave_by;\nstatic int h_hscroll(", 1)
    .replace("(int32_t)line < still_b ? hscroll_b : 0;", "(int32_t)line < still_b ? hscroll_b - ((int32_t)line >= wave_from && (int32_t)line < wave_to ? wave_by : 0) : 0;", 1)
    .replace("    else if (sscanf(line, \"hscrollb %d\"", "    else if (sscanf(line, \"waveb %d %d %d\", (int *)&wave_from, (int *)&wave_to, (int *)&wave_by) == 3) { }\n    else if (sscanf(line, \"hscrollb %d\"", 1))
assert "a_bound;" in HARNESS and "? wave_by :" in HARNESS and "waveb %d" in HARNESS


class Common(unittest.TestCase):
    """A game's class sets PROJECT, the names below and `world`, `pause`, `HIT` and so on."""
    maxDiff = 2000
    frame, after, pick = staticmethod(W.Provider.frame), staticmethod(W.Provider.after), staticmethod(W.Provider.pick)
    frames, press, select = W.Provider.frames, W.Provider.press, W.Provider.select
    HARNESS = HARNESS
    PALETTE = ["cram %d e0e0" % i for i in range(1, 16)]

    @classmethod
    def setUpClass(cls):
        if cls.PROJECT is None: raise unittest.SkipTest("the shared base")
        W.Provider.setUpClass.__func__(cls)
        cls.manifest = tomllib.loads((cls.PROJECT / "mod.toml").read_text())
        cls.items = re.findall(r"ITEM_(\w+)", re.search(r"enum \{ (ITEM_RESUME.*?), MENU_ITEMS", (cls.PROJECT / "src/provider.c").read_text())[1])

    tearDownClass = classmethod(W.Provider.tearDownClass.__func__)
    PROJECT = None

    def run_script(self, lines): return W.Provider.run_script(self, lines)

    @staticmethod
    def picture(plane=TABLE_A, tile=1):
        """A picture that is not black: one plane full of a tile of colour 1."""
        return ["vram %x 4 11111111" % (tile * 32 + 4 * k) for k in range(8)] + ["vram %x 4 %x" % (plane + a, tile * 0x10001) for a in range(0, 0x1000, 4)]

    def registers(self): return ["reg 1 64", "reg 2 30", "reg 3 2c", "reg 4 7", "reg 5 7c", "reg 12 81", "reg 16 11"] + self.PALETTE

    def opened(self, margin=39, n=3, **kw): return ["init"] + self.registers() + self.world(**kw) + ["hscroll 0", "margin %d" % margin] + self.frames(n)
    def paused(self, **kw): return self.opened(**kw) + ["pad 80"] + self.frame(10) + ["pad 0"] + self.pause(1) + self.frames(2, 11)
    def resumed(self, k=60): return self.press(B, k=k) + self.pause(0) + self.frames(2, k + 4)
    def item(self, name): return self.items.index(name)
    def on(self, *names, **kw):
        """The menu's options `names` changed once, and the game running again."""
        out, at = self.paused(**kw), 0
        for n in names: out += self.press(*([DOWN] * (self.item(n) - at)), RIGHT, k=20 + 60 * at); at = self.item(n)
        return out + self.resumed(1000)
    def writes(self, lines, mark="MARK"): return self.pick(self.after(self.run_script(lines), mark), "write")

    # ---- the frame ----
    def test_every_stage_has_its_own_scene(self):
        for i, s in enumerate(self.SCENES): self.assertIn("scene " + s, self.run_script(self.opened(stage=i)))
        self.assertEqual(sorted(s["id"] for s in self.manifest["scene"]), sorted(set(self.SCENES)))

    def walls(self, out): return {int(l.split()[2]): int(l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "224"}

    def test_the_walls_are_black_while_the_picture_is(self):
        out = self.after(self.run_script(["init"] + self.registers() + self.walled() + ["margin 39"] + self.frames(2) + ["echo MARK"] + self.frame(9)))
        self.assertEqual([(int(w.split()[5]), int(w.split()[6])) for w in self.pick(out, "bitmap") if w.split()[4] == "224"], [(39 * 224, 0)] * 2, "opaque and black")

    def test_nothing_is_drawn_at_the_original_aspect_and_nothing_written_by_default(self):
        self.assertFalse(self.pick(self.run_script(self.opened(margin=0) + ["pad 1b"] + self.frames(3, 30)), "lbitmap", "write", "setpad", "scene", "window"))
        self.assertFalse(self.pick(self.run_script(self.opened(margin=64) + ["pad 1b"] + self.frames(3, 30)), "write", "setpad"))

    # ---- the pause menu ----
    def test_the_menu_opens_over_the_games_own_pause_only(self):
        self.assertTrue([l for l in self.pick(self.run_script(self.paused()), "lbitmap") if l.split()[6] == str(self.MENU_W) and l.endswith(" 3")])
        out = self.run_script(self.opened() + ["pad 80"] + self.frames(12, 10) + ["pad 0"] + self.frames(2, 30))
        self.assertFalse([l for l in self.pick(out, "lbitmap") if l.endswith(" 3")] + self.pick(out, "setpad"))

    def test_the_paused_game_sees_no_button_and_resume_is_one_start_press(self):
        out = self.run_script(self.paused() + ["echo MARK"] + self.press(DOWN, UP) + ["echo KEYS"] + self.press(B, k=40) + self.pause(0) + self.frames(3, 50) + ["echo END"] + self.frame(60))
        keys = self.after(out)
        self.assertEqual(set(self.pick(keys[:keys.index("KEYS")], "setpad")), {"setpad 1 0"})
        self.assertIn("setpad 1 80", self.after(out, "KEYS"))
        self.assertFalse(self.pick(self.after(out, "END"), "setpad"))

    def test_go_to_uses_the_games_own_way_into_a_stage(self):
        def go(*keys): return self.writes(self.paused(stage=0) + self.select(self.item("STAGE"), *keys) + ["echo MARK"] + self.pause(0) + self.frames(3, 60))
        self.assertEqual(go(RIGHT, A), self.GO(1))
        self.assertEqual(go(LEFT, A), self.GO(self.STAGES - 1), "before the first comes the last")
        self.assertFalse(go(RIGHT, B), "B stays")

    def test_refill_invincible_and_infinite_lives(self):
        self.assertIn(self.ENERGY(self.FULL), self.writes(["echo MARK"] + self.paused(energy=9) + self.select(self.item("REFILL"), A)))
        self.assertEqual(self.writes(self.on("INVINCIBLE") + ["echo MARK"] + self.set_energy(20) + self.frame(2000)), [self.ENERGY(self.FULL)])
        self.assertFalse(self.writes(self.on("INVINCIBLE") + ["echo MARK"] + self.set_energy(0) + self.frames(2, 2000)), "never revives")
        self.assertEqual(self.writes(self.on("LIVES", lives=4) + ["echo MARK"] + self.set_lives(3) + self.frame(2000)), [self.LIVES(4)])

    def test_the_options_wait_for_play(self):
        self.assertFalse(self.writes(self.on("LIVES", "INVINCIBLE", "SPECIAL") + self.title() + self.set_energy(9) + self.set_lives(1) + self.frames(2, 1990) + ["echo MARK"] + self.frames(4, 2000)))

    # ---- the title's chooser ----
    def test_the_title_chooser_starts_the_next_game_there(self):
        title = ["init"] + self.registers() + self.picture() + self.title() + ["hscroll 0", "margin 39"] + self.frames(3)
        out = self.run_script(title + self.press(C, RIGHT, RIGHT) + ["echo MARK"] + self.press(A, k=40) + self.new_game() + self.frames(2, 80))
        self.assertEqual(sorted(set(self.pick(self.after(out), "write"))), sorted(self.START(2)))
        self.assertEqual(self.pick(self.after(out)[:3], "setpad"), ["setpad 1 0"], "the title does not see the button")
        out = self.run_script(title + self.press(C, RIGHT, B) + self.new_game() + self.frames(2, 80))
        self.assertFalse(self.pick(out, "write"), "B: the game's own start")

    # ---- rumble and state ----
    def felt(self, change, before=(), who=1, **kw):
        return self.pick(self.after(self.run_script(self.opened(**kw) + list(before) + self.frames(2, 20) + ["echo MARK"] + change + self.frames(2, 40))), "rumble %d" % who)

    def test_rumble_follows_the_games_events(self):
        self.assertFalse(self.felt([]))
        light, hard = self.felt(self.set_energy(self.FULL - 2)), self.felt(self.set_energy(self.FULL // 2))
        self.assertEqual((len(light), len(hard)), (1, 1))
        for i in (2, 3, 4): self.assertLess(int(light[0].split()[i]), int(hard[0].split()[i]), "a harder hit is felt more")
        self.assertEqual(self.felt(self.set_energy(0)), ["rumble 1 65535 32000 600"], "knocked out")
        self.assertEqual(self.felt(self.set_lives(4), lives=3), ["rumble 1 12000 40000 160"], "a new life")
        self.assertEqual(self.felt(self.set_energy(self.FULL), energy=20), ["rumble 1 6000 24000 90"], "energy found")
        self.assertFalse(self.felt(self.title() + self.set_energy(9)), "only in play")
        self.assertFalse(self.pick(self.after(self.run_script(self.on("RUMBLE") + ["echo MARK"] + self.set_energy(9) + self.frames(2, 2000))), "rumble"), "RUMBLE OFF")

    def test_state_roundtrip_and_refused_loads(self):
        blob = self.pick(self.run_script(self.on("HUD", "LIVES") + ["save"]), "state")[-1].split()[1:]
        self.assertEqual(len(blob) % 4, 0)
        out = self.run_script(["init", "load " + " ".join(blob), "save", "load 00", "load " + " ".join(["ff"] * len(blob))])
        self.assertEqual(self.pick(out, "state")[-1].split()[1:], blob)
        self.assertEqual(self.pick(out, "load"), ["load 0", "load 1", "load 1"])
        out = self.run_script(["init", "load " + " ".join(blob), "phase reset", "save", "init", "save"])
        self.assertEqual(*self.pick(out, "state"), "a reset restores the defaults")

    # ---- the manifest ----
    def test_the_manifest(self):
        m = self.manifest
        self.assertEqual((m["mod"]["id"], m["mod"]["version"], [r["sha256"] for r in m["target"]["revision"]]), self.IDENTITY)
        self.assertEqual([(s["kind"], s["path"]) for s in m["source"]], self.SOURCES)
        self.assertEqual((m["geometry"]["aspect_max"], m["abi"]), ("2:1", {"native": 2, "minor": 7}))
        self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "raw", "dither_blending": "checkerboard"})
        self.assertEqual(m["capabilities"]["optional"], ["output.rumble"])
        self.assertTrue(all(x["access"] == "read" for x in m["memory"] if x["space"] == "m68k.rom"))
        files = sorted(str(p.relative_to(self.PROJECT)) for p in self.PROJECT.rglob("*") if p.is_file())
        self.assertEqual([f for f in files if f != "package.json"], sorted(["README.md", "mod.toml"] + [p for _, p in self.SOURCES]))

    def test_the_rom_edits_are_typed_and_change_something(self):
        lines = [l.split() for p in (self.PROJECT / "edits").iterdir() for l in p.read_text().splitlines() if l.strip() and not l.startswith("#")]
        self.assertEqual({l[0] for l in lines}, {self.manifest["target"]["revision"][0]["label"]})
        for l in lines:
            self.assertIn(l[1], ("u16", "u32", "bytes"))
            self.assertNotEqual(l[3], l[4])
            self.assertEqual((int(l[2], 16) % 2, len(l[3])), (0, len(l[4])))

    # ---- helpers for the scenery ----
    def wide(self, lines, k=500): return self.after(self.run_script(lines + ["echo MARK"] + self.frame(k)))
    def windows(self, out):
        """{plane: [(x0, y0, rows of words)]}"""
        found = {}
        for l in self.pick(out, "window"):
            f = l.split(); w = int(f[4]); words = [int(x, 16) for x in f[6:]]
            found.setdefault(int(f[1]), []).append((int(f[2]), int(f[3]), [words[i:i + w] for i in range(0, len(words), w)]))
        return found
