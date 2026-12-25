"""What the three Streets of Rage packages have in common (pause menu, options, title chooser, walls, state), checked on FABRICATED work RAM, VRAM and map bytes (no ROM, no game data) through the mock ABI 2 host of
test_castle_provider.py as extended by test_dynamite_headdy_widescreen.py. The three test modules derive from `Common`; this module holds no test of its own.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, re, sys, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P
import test_castle_widescreen as W
import test_dynamite_headdy_widescreen as D

if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not P.SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Streets of Rage tests would be skipped")
needs_sdk = unittest.skipUnless(P.SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")

UP, DOWN, LEFT, RIGHT, B, C, A, START = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
SAT, TABLE_A, TABLE_B, WINDOW = 0xF800, 0xC000, 0xE000, 0xB000
ROM_LO = 0x3000   # fabricated cartridge bytes: "rom OFFSET BYTES VALUE"
HARNESS = (D.HARNESS
    .replace("static int mread(uint32_t space,", "static uint8_t rom[8192];\nstatic int mread(uint32_t space,")
    .replace("  if (space != SEGA_GEN_SPACE_M68K_WORK_RAM || !in_range(off, w, 0))",
             "  if (space == SEGA_GEN_SPACE_M68K_ROM) { if (off < rom_from || off + w > rom_to) { fault = 1; return SEGA_MOD_E_RANGE; } for (i = 0; i < w; ++i) x = (x << 8) | rom[off - %#xU + i]; *v = x; return 0; }\n"
             "  if (space != SEGA_GEN_SPACE_M68K_WORK_RAM || !in_range(off, w, 0))" % ROM_LO, 1)
    .replace("static uint8_t rom[8192];", "static uint8_t rom[8192]; static unsigned rom_from, rom_to;")
    .replace("    else if (sscanf(line, \"vram %x %u %x\"",
             "    else if (sscanf(line, \"romrange %%x %%u\", &a, &b) == 2) { rom_from = a; rom_to = a + b; }\n"
             "    else if (sscanf(line, \"rom %%x %%u %%x\", &a, &b, &c) == 3) { unsigned k; for (k = 0; k < b; ++k) rom[a - %#xU + k] = (uint8_t)(c >> (8U * (b - 1U - k))); }\n" % ROM_LO +
             "    else if (sscanf(line, \"vram %x %u %x\"", 1)
    .replace("if (port != 1U || low", "if (port < 1U || port > 2U || low"))
assert "rom_to = a + b" in HARNESS and "port > 2U" in HARNESS and "off < rom_from" in HARNESS


class Common(unittest.TestCase):
    """A game's class sets PROJECT, the names below and `world`, `pause`, `HIT` and so on."""
    maxDiff = 2000
    frame, after, pick = staticmethod(W.Provider.frame), staticmethod(W.Provider.after), staticmethod(W.Provider.pick)
    frames, press, select = W.Provider.frames, W.Provider.press, W.Provider.select
    HARNESS = HARNESS
    WORD, PALETTE = "round", ["cram %d e0e0" % i for i in range(1, 16)]
    SPECIAL = CLOCK = None

    @classmethod
    def setUpClass(cls):
        if cls.PROJECT is None: raise unittest.SkipTest("the shared base")
        W.Provider.setUpClass.__func__(cls)
        cls.manifest = tomllib.loads((cls.PROJECT / "mod.toml").read_text())
        cls.items = re.findall(r"ITEM_(\w+)", re.search(r"enum \{ (ITEM_RESUME.*?), MENU_ITEMS", (cls.PROJECT / "src/provider.c").read_text())[1])

    tearDownClass = classmethod(W.Provider.tearDownClass.__func__)
    PROJECT = None

    def run_script(self, lines):
        rom = [m for m in self.manifest["memory"] if m["space"] == "m68k.rom"]
        for a, b in zip(rom, rom[1:]): self.assertEqual(a["offset"] + a["length"], b["offset"], "the harness knows one stretch of the cartridge")
        return W.Provider.run_script(self, (["romrange %x %d" % (rom[0]["offset"], sum(m["length"] for m in rom))] if rom else []) + lines)

    @staticmethod
    def scene(plane=TABLE_A, tile=1):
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
    def test_every_round_has_its_own_scene(self):
        for r in range(len(self.manifest["scene"]) if len(self.manifest["scene"]) < 8 else 8):
            self.assertIn("scene %s-%d" % (self.WORD, r + 1), self.run_script(self.opened(rnd=r)))
        self.assertEqual([s["id"] for s in self.manifest["scene"]], ["%s-%d" % (self.WORD, i + 1) for i in range(8)])

    def test_the_title_and_the_menus_stand_between_two_lit_walls(self):
        for width, margin in ((320, 39), (320, 64), (256, 71)):
            out = self.after(self.run_script(["init"] + self.registers() + self.scene() + self.world(state=self.TITLE) + ["width %d" % width, "margin %d" % margin] + self.frames(2) + ["echo MARK"] + self.frame(9)))
            self.assertEqual([l.split()[6:8] for l in self.pick(out, "lbitmap") if l.split()[7] == "224"], [[str(margin), "224"]] * 2)
            self.assertTrue(all(int(l.split()[6]) > 100000 for l in self.pick(out, "bitmap") if l.split()[4] == "224"), "lit")
            self.assertFalse(self.pick(out, "scene"))

    def test_the_walls_are_black_while_the_picture_is(self):
        out = self.after(self.run_script(["init"] + self.registers() + self.world(state=self.TITLE) + ["margin 39"] + self.frames(2) + ["echo MARK"] + self.frame(9)))
        walls = [l.split() for l in self.pick(out, "bitmap") if l.split()[4] == "224"]
        self.assertEqual([(int(w[5]), int(w[6])) for w in walls], [(39 * 224, 0)] * 2, "opaque and black")

    def test_nothing_is_drawn_at_the_original_aspect_and_nothing_written_by_default(self):
        self.assertFalse(self.pick(self.run_script(self.opened(margin=0) + ["pad 1b"] + self.frames(3, 30)), "lbitmap", "write", "setpad", "scene", "window"))
        self.assertFalse(self.pick(self.run_script(self.opened(margin=64) + ["pad 1b"] + self.frames(3, 30)), "write", "setpad"))

    # ---- the pause menu ----
    def test_the_menu_opens_over_the_games_own_pause_only(self):
        self.assertTrue([l for l in self.pick(self.run_script(self.paused()), "lbitmap") if l.split()[6] == "200" and l.endswith(" 3")])
        out = self.run_script(self.opened() + ["pad 80"] + self.frames(12, 10) + ["pad 0"] + self.frames(2, 30))
        self.assertFalse([l for l in self.pick(out, "lbitmap") if l.endswith(" 3")] + self.pick(out, "setpad"))

    def test_the_paused_game_sees_no_button_and_resume_is_one_start_press(self):
        out = self.run_script(self.paused() + ["echo MARK"] + self.press(DOWN, UP) + ["echo KEYS"] + self.press(B, k=40) + self.pause(0) + self.frames(3, 50) + ["echo END"] + self.frame(60))
        keys = self.after(out)
        self.assertEqual(set(self.pick(keys[:keys.index("KEYS")], "setpad")), {"setpad 1 0"})
        self.assertIn("setpad 1 80", self.after(out, "KEYS"))
        self.assertFalse(self.pick(self.after(out, "END"), "setpad"))

    def test_go_to_uses_the_games_own_way_into_a_round(self):
        out = self.writes(self.paused(rnd=0) + self.select(self.item("STAGE"), RIGHT, A) + ["echo MARK"] + self.pause(0) + self.frames(3, 60))
        self.assertEqual(out, self.GO(1))
        self.assertEqual(self.writes(self.paused(rnd=0) + self.select(self.item("STAGE"), LEFT, A) + ["echo MARK"] + self.pause(0) + self.frames(3, 60)), self.GO(7), "before the first comes the last")
        self.assertFalse(self.writes(self.paused(rnd=0) + self.select(self.item("STAGE"), RIGHT, B) + ["echo MARK"] + self.pause(0) + self.frames(3, 60)), "B stays")

    def test_refill_invincible_and_infinite_lives(self):
        self.assertIn(self.ENERGY(self.FULL), self.writes(["echo MARK"] + self.paused(energy=9) + self.select(self.item("REFILL"), A)))
        self.assertEqual(self.writes(self.on("INVINCIBLE") + ["echo MARK"] + self.set_energy(20) + self.frame(2000)), [self.ENERGY(self.FULL)])
        self.assertFalse(self.writes(self.on("INVINCIBLE") + ["echo MARK"] + self.set_energy(0) + self.frames(2, 2000)), "never revives")
        self.assertEqual(self.writes(self.on("LIVES", lives=4) + ["echo MARK"] + self.set_lives(3) + self.frame(2000)), [self.LIVES(4)])

    def test_the_options_wait_for_play(self):
        names = [i for i in self.items if i in ("LIVES", "INVINCIBLE", "SPECIAL", "CLOCK")]
        self.assertFalse(self.writes(self.on(*names) + self.world(state=self.TITLE, energy=9, lives=1) + self.frames(2, 1990) + ["echo MARK"] + self.frames(4, 2000)))

    # ---- the title's chooser ----
    def test_the_title_chooser_starts_the_next_game_there(self):
        title = self.opened(state=self.TITLE)
        out = self.run_script(title + self.press(C, RIGHT, RIGHT) + ["echo MARK"] + self.press(A, k=40) + self.new_game() + self.frames(2, 80))
        self.assertEqual(self.pick(self.after(out), "write"), self.START(2))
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
        self.assertEqual(self.felt(self.set_energy(self.FULL), energy=20), ["rumble 1 6000 24000 90"], "a meal")
        self.assertEqual(self.felt(self.foe(10), before=self.foe(16)), ["rumble 1 9000 20000 60"], "a blow lands")
        self.assertFalse(self.felt(self.set_energy(9), state=self.TITLE), "only in play")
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
        self.assertEqual([s["kind"] for s in m["source"]], ["native-c11", "rom-edit-set"])
        self.assertEqual((m["geometry"]["aspect_max"], m["abi"]), ("2:1", {"native": 2, "minor": 7}))
        # raw: the status bar stands on the window plane, so the viewer credits none of its rows to the package and Comfort would darken the scenery beside it
        self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "raw", "dither_blending": "checkerboard"})
        self.assertEqual(m["capabilities"]["optional"], ["output.rumble"])
        self.assertTrue(all(x["access"] == "read" for x in m["memory"] if x["space"] == "m68k.rom"))
        files = sorted(str(p.relative_to(self.PROJECT)) for p in self.PROJECT.rglob("*") if p.is_file())
        self.assertEqual([f for f in files if f != "package.json"], ["README.md", "edits/sprites.edits", "mod.toml", "src/provider.c"])

    def test_the_rom_edits_only_widen_the_sprite_window(self):
        lines = [l.split() for l in (self.PROJECT / "edits/sprites.edits").read_text().splitlines() if l.strip() and not l.startswith("#")]
        self.assertEqual({l[1] for l in lines}, {"u16"})
        self.assertEqual([(int(l[2], 16), int(l[4], 16)) for l in lines], self.EDITS)
        for l in lines: self.assertNotEqual(int(l[3], 16), int(l[4], 16)); self.assertEqual(int(l[2], 16) % 2, 0)

    # ---- helpers for the scenery of 2 and 3 ----
    def wide(self, lines, k=500): return self.after(self.run_script(lines + ["echo MARK"] + self.frame(k)))
    def windows(self, out):
        """{plane: [(x0, y0, rows of words)]}"""
        found = {}
        for l in self.pick(out, "window"):
            f = l.split(); w = int(f[4]); words = [int(x, 16) for x in f[6:]]
            found.setdefault(int(f[1]), []).append((int(f[2]), int(f[3]), [words[i:i + w] for i in range(0, len(words), w)]))
        return found
