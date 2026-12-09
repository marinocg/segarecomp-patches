"""Streets of Rage Widescreen (patches/genesis/streets-of-rage/widescreen): the provider's contract on FABRICATED work RAM (no ROM, no game data), through the mock ABI 2 host of test_castle_provider.py
(declared ranges enforced), extended here with the ABI 2 minor 2 per-row generic scenery call; and the typed ROM edits' syntax and the manifest's scene table.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, re, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P

ROOT = P.ROOT
PROJECT = ROOT / "patches/genesis/streets-of-rage/widescreen"
SDK, CC = P.SDK, P.CC
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Streets of Rage tests would be skipped")

STATE, ROUND, SECTION, CAMX = 0xFF00, 0xFF02, 0xFF04, 0xE002
PLAY, PLAY_ENTER = 22, 20

# The mock host of test_castle_provider.py plus a printer for scenery_generic_rows (the shared harness is left unchanged).
HARNESS = P.HARNESS.replace(
    "static void commit(void)",
    "static int a_generic(uint32_t plane, const uint8_t *mask, uint32_t rows, uint32_t bytes) {\n"
    "  uint32_t i; if (mask == NULL || plane > 1U || rows == 0U || rows > 448U || bytes != (rows + 7U) / 8U) { printf(\"BAD-GENERIC\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  if ((rows & 7U) != 0U && (mask[bytes - 1U] >> (rows & 7U)) != 0U) { printf(\"BAD-GENERIC\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"generic %u %u\", plane, rows); for (i = 0; i < bytes; ++i) printf(\" %02x\", mask[i]); printf(\"\\n\"); return 0; }\n"
    "static void commit(void)", 1).replace("api.scenery_window = a_window;", "api.scenery_window = a_window; api.scenery_generic_rows = a_generic;", 1)


@unittest.skipUnless(SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")
class Provider(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(HARNESS)
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk")]
        defs = ["-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=2U"]
        r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", *defs, *inc, "-c", "-o", str(cls.tmp / "provider.o"), str(PROJECT / "src/provider.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the provider does not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, lines):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        head = ["range %x %d %d" % (x["offset"], x["length"], 1 if x["access"] in ("write", "read-write") else 0) for x in m["memory"]]
        r = subprocess.run([str(self.tmp / "t")], input="\n".join(head + lines) + "\n", capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertNotIn("FAULT", r.stdout)
        self.assertNotIn("BAD-GENERIC", r.stdout)
        return r.stdout.splitlines()

    @staticmethod
    def world(state=PLAY, rnd=0, section=0, cam=768):
        return ["ram %x 2 %x" % (STATE, state), "ram %x 2 %x" % (ROUND, rnd), "ram %x 2 %x" % (SECTION, section), "ram %x 2 %x" % (CAMX, cam)]

    def frames(self, world, n=2, margin=39):
        lines = ["init"] + list(world) + (["margin %d" % margin] if margin else [])
        for k in range(n): lines += ["frame %d" % (k + 1), "phase input", "phase post-input", "phase frame-end", "phase render"]
        return lines

    def test_every_round_is_declared_while_it_is_in_play(self):
        for rnd in range(8):
            for state in (PLAY, PLAY_ENTER):
                out = self.run_script(self.frames(self.world(state, rnd)))
                self.assertIn("scene round-%d" % (rnd + 1), out, (rnd, state))

    def test_nothing_is_declared_outside_play(self):
        for state in (0, 2, 4, 6, 8, 10, 16, 18, 24, 26, 32, 34, 40, 42):
            out = self.run_script(self.frames(self.world(state, 0)))
            self.assertFalse([l for l in out if l.startswith(("scene", "generic", "view_left", "window"))], state)

    def test_an_out_of_range_round_or_section_is_not_declared(self):
        for rnd, section in ((8, 0), (0xFFFF, 0), (0, 16)):
            out = self.run_script(self.frames(self.world(PLAY, rnd, section)))
            self.assertFalse([l for l in out if l.startswith(("scene", "generic"))], (rnd, section))

    def test_the_hud_band_rows_are_the_planes_own_words_on_both_planes(self):
        expected = " ".join(["ff"] * 4 + ["00"] * 24)
        for rnd in (0, 1, 2, 3, 4, 5, 7):
            out = self.run_script(self.frames(self.world(PLAY, rnd)))
            gen = [l for l in out if l.startswith("generic")]
            self.assertEqual(gen, ["generic 0 224 " + expected, "generic 1 224 " + expected] * 2, rnd)

    def test_round_7_claims_the_sprites_only(self):
        out = self.run_script(self.frames(self.world(PLAY, 6)))
        self.assertIn("scene round-7", out)
        self.assertFalse([l for l in out if l.startswith(("generic", "window", "view_left"))])

    @staticmethod
    def ref_left(cam, margin, end=4800, den=6):
        d = min(max(end - cam, 0), den * margin)
        return min(2 * margin - (margin * d) // (den * margin), max(96, margin))

    def test_round_8_places_the_picture_right_at_its_right_end_and_ramps_to_centred(self):
        for margin in (39, 63):
            for cam in (4900, 4800, 4799, 4790, 4700, 4800 - 6 * margin + 1, 4800 - 6 * margin, 3000, 0):
                out = self.run_script(self.frames(self.world(PLAY, 7, cam=cam), margin=margin))
                lefts = [tuple(map(int, l.split()[1:])) for l in out if l.startswith("view_left")]
                self.assertEqual(lefts, [(self.ref_left(cam, margin), margin)] * 2, (margin, cam))
                left = lefts[0][0]
                self.assertTrue(margin <= left <= 2 * margin)
                self.assertLessEqual(left, 96)                                                # never past the columns the game keeps loaded
                self.assertLessEqual(2 * margin - left, max(4800 - cam, 0) + max(0, 2 * margin - 96))   # beyond the right end: none at 16:9, at most 30 px at 2:1

    def test_no_placement_outside_round_8_or_without_a_margin(self):
        for rnd in range(7):
            out = self.run_script(self.frames(self.world(PLAY, rnd, cam=4800)))
            self.assertFalse([l for l in out if l.startswith("view_left")], rnd)
        out = self.run_script(self.frames(self.world(PLAY, 7, cam=4800), margin=0))
        self.assertFalse([l for l in out if l.startswith("view_left")])

    def test_render_without_a_frame_end_declares_nothing_and_reset_clears(self):
        out = self.run_script(["init"] + self.world(PLAY, 0) + ["margin 39", "frame 1", "phase render"])
        self.assertFalse([l for l in out if l.startswith("scene")])
        out = self.run_script(["init"] + self.world(PLAY, 0) + ["margin 39", "frame 1", "phase frame-end", "phase reset", "phase render"])
        self.assertFalse([l for l in out if l.startswith("scene")])

    def test_no_guest_write_and_no_input_change(self):
        out = self.run_script(self.frames(self.world(PLAY, 5), n=4))
        self.assertFalse([l for l in out if l.startswith(("write", "setpad"))])

    def test_state_is_empty_and_a_non_empty_load_is_refused(self):
        out = self.run_script(["init", "save", "load", "load 01"])
        self.assertIn("state", out)
        self.assertIn("load 0", out)
        self.assertIn("load 1", out)


class Manifest(unittest.TestCase):
    def test_scene_table_matches_the_provider(self):
        if tomllib is None: self.skipTest("Python 3.11+ needed")
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        src = (PROJECT / "src/provider.c").read_text()
        names = re.findall(r'"(round-\d)"', src)
        self.assertEqual(names, ["round-%d" % i for i in range(1, 9)])
        self.assertEqual([s["id"] for s in m["scene"]], names)
        for s in m["scene"]: self.assertEqual(sorted(s["components"]), ["actors"] if s["id"] == "round-7" else ["actors", "scenery"])
        self.assertIn("static const uint8_t scene_scenery[ROUND_COUNT] = {1U, 1U, 1U, 1U, 1U, 1U, 0U, 1U};", src)
        self.assertEqual(m["geometry"]["aspect_max"], "16:9")
        self.assertEqual(m["abi"], {"native": 2, "minor": 2})
        self.assertEqual(m["capabilities"]["required"], ["memory.read.m68k.work_ram", "scenery.words"])
        for r in m["memory"]: self.assertEqual(r["access"], "read")

    def test_launcher_defaults_are_enhanced_widescreen_and_raw_extension(self):
        # the Patched variant opens in Enhanced Widescreen with the Raw Extension (the host then plans the full 16:9 width); no aspect is stated,
        # so a player's own aspect preference is never overwritten
        if tomllib is None: self.skipTest("Python 3.11+ needed")
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "raw"})

    def test_rom_edits_are_three_typed_word_edits_inside_the_image(self):
        lines = [l.split() for l in (PROJECT / "edits/sprites.edits").read_text().splitlines() if l.strip() and not l.startswith("#")]
        self.assertEqual(len(lines), 3)
        for space, width, addr, old, new in lines:
            self.assertEqual((space, width), ("world", "u16"))
            self.assertLess(int(addr, 16), 0x80000)
            self.assertEqual(int(addr, 16) % 2, 0)
            self.assertNotEqual(int(old, 16), int(new, 16))
        # the sprite-piece window becomes 19..486 (exclusive bound 487): every piece that can reach a 16:9 view (39 px margins, up to 78 px left
        # of Round 8's placed view, pieces up to 32 px wide), and the parked HUD-mask entry keeps a non-zero x
        self.assertEqual([int(l[4], 16) for l in lines], [19, 487, 0x0001])
        self.assertEqual(128 - 78 - (32 - 1), 19)        # a 32 px piece starting at VDP x 19 reaches screen x -78
        self.assertEqual(128 + 320 + 39 - 1, 487 - 1)    # a piece starting at VDP x 486 is on screen x 358, the last 16:9 column


if __name__ == "__main__":
    unittest.main()
