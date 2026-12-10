"""Aladdin Widescreen (patches/genesis/aladdin/widescreen): the provider's contract on FABRICATED work RAM (no ROM, no game data), through the mock ABI 2 host of test_castle_provider.py
(declared ranges enforced), extended with the ABI 2 minor 2 per-row generic scenery call; the typed ROM edits, the generated guest assembly and the manifest's scene table.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, re, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "scripts"))
import test_castle_provider as P

ROOT = P.ROOT
PROJECT = ROOT / "patches/genesis/aladdin/widescreen"
SDK, CC = P.SDK, P.CC
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Aladdin tests would be skipped")

WIDTH, PALETTE, CAMX, LEVEL = 0x7DB6, 0x7DF2, 0x7DF6, 0x7E26
PLAY_PALETTE, OTHER_PALETTE = 0x00123456, 0x00654321
ORDER = (1, 3, 0, 4, 5, 7, 8, 9, 10, 12, 11)    # the level codes in the order the game's level script plays them: stage-01 .. stage-11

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
    def world(level=1, cam=1000, width_blocks=300, palette=PLAY_PALETTE):
        return ["ram %x 2 %x" % (WIDTH, width_blocks), "ram %x 4 %x" % (PALETTE, palette), "ram %x 2 %x" % (CAMX, cam & 0xFFFF), "ram %x 1 %x" % (LEVEL, level)]

    @staticmethod
    def frame(k, hooked=True, extra=()):
        return ["frame %d" % k, "phase input", "phase post-input"] + (["hook"] if hooked else []) + list(extra) + ["phase frame-end", "phase render"]

    def frames(self, world, n=2, margin=39, hooked=True):
        lines = ["init"] + list(world) + (["margin %d" % margin] if margin else [])
        for k in range(n): lines += self.frame(k + 1, hooked)
        return lines

    @staticmethod
    def declared(out):
        return [l for l in out if l.startswith(("scene", "generic", "view_left", "window"))]

    def test_every_stage_is_declared_while_its_level_loop_runs(self):
        for stage, code in enumerate(ORDER, 1):
            out = self.run_script(self.frames(self.world(code)))
            self.assertIn("scene stage-%02d" % stage, out, code)

    def test_unplayed_or_out_of_range_level_codes_declare_nothing(self):
        for code in (2, 6, 13, 0xFF):
            self.assertFalse(self.declared(self.run_script(self.frames(self.world(code)))), code)

    def test_an_implausible_level_width_declares_nothing(self):
        for width in (0, 0x401, 0xFFFF):
            self.assertFalse(self.declared(self.run_script(self.frames(self.world(1, width_blocks=width)))), width)

    def test_nothing_is_declared_before_the_level_loop_runs(self):
        self.assertFalse(self.declared(self.run_script(self.frames(self.world(1), hooked=False))))

    def test_a_paused_level_keeps_its_view_until_the_screen_changes(self):
        lines = ["init"] + self.world(1) + ["margin 39"] + self.frame(1) + self.frame(2, hooked=False) + self.frame(3, hooked=False)
        out = self.run_script(lines)
        self.assertEqual(sum(1 for l in out if l == "scene stage-01"), 3)
        lines = ["init"] + self.world(1) + ["margin 39"] + self.frame(1) + self.frame(2, hooked=False, extra=["ram %x 4 %x" % (PALETTE, OTHER_PALETTE)]) + self.frame(3, hooked=False)
        out = self.run_script(lines)
        self.assertEqual(sum(1 for l in out if l == "scene stage-01"), 1)

    def test_every_row_of_both_planes_is_answered_by_the_planes_own_words(self):
        out = self.run_script(self.frames(self.world(1)))
        mask = " ".join(["ff"] * 28)
        self.assertIn("generic 0 224 " + mask, out)
        self.assertIn("generic 1 224 " + mask, out)

    def test_the_view_is_centred_inside_the_level_and_clamped_at_its_ends(self):
        width = 300 * 16
        for margin in (39, 64):
            view_w = 320 + 2 * margin
            for cam, want in ((1000, margin), (0, 16), (-16, 0), (width - 320 - 16, view_w - 320), (width - 336 - 10, view_w - 320 - 10 if margin > 10 else None)):
                if want is None: continue
                pic_left = cam + 16
                vl = min(max(pic_left - margin, 0), width - view_w)
                self.assertEqual(want, min(max(pic_left - vl, 0), 2 * margin))
                out = self.run_script(self.frames(self.world(1, cam=cam), margin=margin))
                self.assertIn("view_left %d %d" % (want, margin), out, (cam, margin))

    def test_a_level_narrower_than_the_view_is_centred(self):
        out = self.run_script(self.frames(self.world(12, cam=200, width_blocks=24)))
        self.assertIn("view_left 39 39", out)

    def test_no_placement_without_a_margin(self):
        out = self.run_script(self.frames(self.world(1), margin=0))
        self.assertIn("scene stage-01", out)
        self.assertFalse([l for l in out if l.startswith("view_left")])

    def test_render_without_a_frame_end_declares_nothing_and_reset_clears(self):
        out = self.run_script(["init"] + self.world(1) + ["margin 39", "frame 1", "hook", "phase render"])
        self.assertFalse(self.declared(out))
        out = self.run_script(["init"] + self.world(1) + ["margin 39"] + self.frame(1) + ["phase reset", "phase render"] + self.frame(2, hooked=False))
        self.assertEqual(sum(1 for l in out if l == "scene stage-01"), 1)

    def test_no_guest_write_and_no_input_change(self):
        out = self.run_script(self.frames(self.world(1), n=3) + ["pad 1234"] + self.frame(4))
        self.assertFalse([l for l in out if l.startswith(("write", "setpad"))])

    def test_state_is_empty_and_a_non_empty_load_is_refused(self):
        out = self.run_script(self.frames(self.world(1)) + ["save", "load", "load 00"])
        self.assertIn("state", out)
        self.assertIn("load 0", out)
        self.assertIn("load 1", out)


class Manifest(unittest.TestCase):
    @unittest.skipUnless(tomllib is not None, "Python 3.11+")
    def test_scene_table_matches_the_provider(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        ids = [s["id"] for s in m["scene"]]
        self.assertEqual(ids, ["stage-%02d" % i for i in range(1, 12)])
        for s in m["scene"]: self.assertEqual(s["components"], ["scenery", "actors"])
        src = (PROJECT / "src/provider.c").read_text()
        self.assertEqual(re.findall(r'"(stage-\d\d)"', src), ids)
        table = re.search(r"stage_of_code\[LEVEL_CODES\] = \{([^}]*)\}", src).group(1)
        stage_of_code = [int(x.strip().rstrip("U")) for x in table.split(",")]
        self.assertEqual([stage_of_code[c] for c in ORDER], list(range(1, 12)))
        self.assertEqual(sorted(c for c, s in enumerate(stage_of_code) if s == 0), [2, 6])

    @unittest.skipUnless(tomllib is not None, "Python 3.11+")
    def test_declarations(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(m["geometry"]["aspect_max"], "2:1")
        self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "raw"})
        self.assertEqual(sorted(m["capabilities"]["required"]), ["hook.function", "memory.read.m68k.work_ram", "scenery.words"])
        self.assertEqual([(x["offset"], x["length"], x["access"]) for x in m["memory"]], [(0x7DB0, 0x80, "read")])
        self.assertEqual([(h["symbol"], h["mode"]) for h in m["hook"]], [("stream_dispatch", "before")])
        self.assertEqual(m["build"]["header_repair"], "genesis-checksum")
        syms = {s["name"]: int(s["address"], 16) for s in m["symbol"]}
        self.assertEqual(syms, {"plane_fill": 0x1AA81A, "stream_bottom": 0x1AB55A, "stream_dispatch": 0x1AAA2A, "stream_left": 0x1AB34E, "stream_right": 0x1AB44C, "stream_top": 0x1AB66C})
        for s in m["symbol"]: self.assertEqual(s["provenance"], "verified")
        src = (PROJECT / "src/provider.c").read_text()
        for off in re.findall(r"#define \w+ 0x(7[0-9A-F]{3})U", src): self.assertTrue(0x7DB0 <= int(off, 16) < 0x7E30, off)


class Edits(unittest.TestCase):
    def lines(self):
        return [l.split() for l in (PROJECT / "edits/aladdin.edits").read_text().splitlines() if l.strip() and not l.startswith("#")]

    def test_seven_call_sites_become_jsr_abs_w_into_the_hooks_and_one_window_word(self):
        lines = self.lines()
        self.assertEqual(len(lines), 8)
        calls = [l for l in lines if l[1] == "bytes"]
        self.assertEqual(len(calls), 7)
        targets = {}
        for rev, kind, addr, old, new in calls:
            self.assertEqual(rev, "usa")
            a = int(addr, 16)
            self.assertTrue(0x1A0000 <= a < 0x200000 and a % 2 == 0, addr)
            self.assertTrue(old.startswith("6100") and len(old) == 8, old)      # BSR.W
            self.assertTrue(new.startswith("4eb8") and len(new) == 8, new)      # JSR (xxx).W
            disp = int(old[4:], 16); disp -= 0x10000 if disp & 0x8000 else 0
            targets[int(new[4:], 16)] = targets.get(int(new[4:], 16), set()) | {a + 2 + disp}
        # each hook calls exactly the routine its BSR called
        self.assertEqual(targets, {0x7000: {0x1AB34E}, 0x7100: {0x1AB44C}, 0x7200: {0x1AB66C}, 0x7300: {0x1AB55A}, 0x7400: {0x1AB66C}, 0x7480: {0x1AA81A}})
        self.assertEqual(lines[-1], ["usa", "u16", "0x001abad4", "0x01bf", "0x0200"])

    def test_the_generated_assembly_is_committed_and_calls_what_the_edits_replace(self):
        import gen_aladdin_streaming
        asm = (PROJECT / "src/streaming.asm").read_text()
        self.assertEqual(asm, gen_aladdin_streaming.generate(), "run scripts/gen_aladdin_streaming.py")
        self.assertIn("free usa 0x00007000 0x00001000 0xff", asm)
        orgs = dict((name, int(a, 16)) for a, name in re.findall(r"org usa 0x([0-9a-f]+)\n(\w+):", asm))
        self.assertEqual({k: orgs[k] for k in ("hook_left", "hook_right", "hook_top", "hook_bottom", "hook_start", "hook_fill")},
                         {"hook_left": 0x7000, "hook_right": 0x7100, "hook_top": 0x7200, "hook_bottom": 0x7300, "hook_start": 0x7400, "hook_fill": 0x7480})
        for hook, routine in (("hook_left", "stream_left"), ("hook_right", "stream_right"), ("hook_top", "stream_top"), ("hook_bottom", "stream_bottom"), ("hook_start", "stream_top"), ("hook_fill", "plane_fill")):
            body = asm.split(hook + ":\n", 1)[1].split("\norg ", 1)[0]
            self.assertIn("jsr @" + routine, body, hook)
        # absolute stores only to the VDP through registers: no absolute store into the ROM or into game RAM
        for line in asm.splitlines():
            if line.strip().startswith("move") and "," in line:
                dst = line.split(",")[-1].strip()
                self.assertFalse(re.match(r"^0x[0-9a-f]+$", dst), line)


if __name__ == "__main__":
    unittest.main()
