"""Aladdin Widescreen (patches/genesis/aladdin/widescreen): the provider's contract on FABRICATED work RAM (no ROM, no game data), through the mock ABI 2 host of test_castle_provider.py
(declared ranges enforced), extended with the ABI 2 minor 2 per-row generic scenery call and the minor 1 exact-frame view and bitmap layers (the relocated HUD and the pause menu); the typed ROM edits,
the generated guest assembly and the manifest's scene table.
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

WIDTH, PALETTE, CAMX, LEVEL, PAUSE, HEALTH = 0x7DB6, 0x7DF2, 0x7DF6, 0x7E26, 0xF158, 0xEFFA
LIVES, APPLES, NO_DAMAGE, SCRIPT = 0x7E3C, 0xEFE0, 0x7E20, 0xF572
T_CURSOR, T_COUNT, T_SCREEN, T_SWORD_X, T_SWORD_Y = 0xF13C, 0xF13E, 0xF157, 0x7EC6, 0x7EC8
MENU_LAYER = "lbitmap 4 4 1 0 0 208 150 3"
UP, DOWN, LEFT, RIGHT, B, C, A, START = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
SAT = 0xF400   # register 5 = 0x7A
PLAY_PALETTE, OTHER_PALETTE = 0x00123456, 0x00654321
ORDER = (1, 3, 0, 4, 5, 7, 8, 9, 10, 12, 11)    # the level codes in the order the game's level script plays them: stage-01 .. stage-11

HARNESS = P.HARNESS.replace(
    "static void commit(void)",
    "static int a_generic(uint32_t plane, const uint8_t *mask, uint32_t rows, uint32_t bytes) {\n"
    "  uint32_t i; if (mask == NULL || plane > 1U || rows == 0U || rows > 448U || bytes != (rows + 7U) / 8U) { printf(\"BAD-GENERIC\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  if ((rows & 7U) != 0U && (mask[bytes - 1U] >> (rows & 7U)) != 0U) { printf(\"BAD-GENERIC\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"generic %u %u\", plane, rows); for (i = 0; i < bytes; ++i) printf(\" %02x\", mask[i]); printf(\"\\n\"); return 0; }\n"
    # the exact-frame view (frame.vdp): a VRAM copy, 224 lines with register 5 and CRAM, the host's colour helper; bitmap layers and bitmaps are printed with the count and sum of their opaque pixels
    "static uint8_t vram[65536]; static SegaGenesisFrameLine lines[224]; static SegaGenesisFrameView view; static SegaGenesisVdpHelpers vdph; static int frame_on;\n"
    "static int32_t hscroll_value; static int h_hscroll(const uint8_t v[65536], const uint16_t r[24], unsigned plane, unsigned line, int32_t *out) { (void)v; (void)r; (void)plane; (void)line; *out = hscroll_value; return 0; }\n"
    "static int h_vscroll(const uint8_t vs[80], const uint16_t r[24], unsigned plane, unsigned col, int32_t *out) { (void)vs; (void)r; (void)plane; (void)col; *out = 0; return 0; }\n"
    "static int h_cram(const uint8_t cram[128], unsigned index, uint8_t rgb[3]) { if (index >= 64U) return -1; rgb[0] = cram[index * 2U]; rgb[1] = cram[index * 2U + 1U]; rgb[2] = (uint8_t)index; return 0; }\n"
    "static int a_lbitmap(uint32_t i, uint32_t an, uint32_t rf, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {\n"
    "  if (i < 1U || i > 4U || w < 1U || h < 1U || w > 256U || h > 256U || an > 8U || rf > 1U || z > 3U) { printf(\"BAD-LAYER\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"lbitmap %u %u %u %d %d %u %u %u\\n\", i, an, rf, dx, dy, w, h, z); return 0; }\n"
    "static int a_bitmap(int32_t x, int32_t y, uint32_t w, uint32_t h, const uint8_t *px, uint32_t stride) {\n"
    "  uint32_t i, j, n = 0, sum = 0; if (px == NULL || stride < 4U * w) { printf(\"BAD-BITMAP\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  for (j = 0; j < h; ++j) for (i = 0; i < w; ++i) { const uint8_t *q = px + j * stride + i * 4U; if (q[3] != 0U) { ++n; sum += q[0] + q[1] + q[2]; } }\n"
    "  printf(\"bitmap %d %d %u %u %u %u\\n\", x, y, w, h, n, sum); return 0; }\n"
    "static void commit(void)", 1).replace(
    "api.scenery_window = a_window;", "api.scenery_window = a_window; api.scenery_generic_rows = a_generic; api.overlay_layer_bitmap = a_lbitmap; api.overlay_bitmap = a_bitmap;\n"
    "  view.size = sizeof view; view.width = 320U; view.height = 224U; view.vram = vram; view.lines = lines; view.line_count = 224U; view.work_ram = ram; vdph.size = sizeof vdph; vdph.cram_rgb = h_cram; vdph.read_hscroll = h_hscroll; vdph.read_vscroll = h_vscroll; features.vdp = &vdph;", 1).replace(
    "char line[256];", "char line[1024];", 1).replace("uint8_t blob[64];", "uint8_t blob[128];", 1).replace(
    "p->phase(state, &host);", "features.frame = host.phase == SEGA_MOD_PHASE_RENDER && frame_on ? &view : NULL; p->phase(state, &host);", 1).replace(
    "    else if (sscanf(line, \"pad2 %x\", &a) == 1) pad2 = a;",
    "    else if (sscanf(line, \"vram %x %u %x\", &a, &b, &c) == 3) { unsigned k; for (k = 0; k < b; ++k) vram[(a + k) & 0xFFFFU] = (uint8_t)(c >> (8U * (b - 1U - k))); }\n"
    "    else if (sscanf(line, \"cram %u %x\", &a, &b) == 2) { unsigned k; for (k = 0; k < 224U; ++k) { lines[k].cram[a * 2U] = (uint8_t)(b >> 8); lines[k].cram[a * 2U + 1U] = (uint8_t)b; } }\n"
    "    else if (sscanf(line, \"hscroll %u\", &a) == 1) { hscroll_value = (int32_t)(int16_t)a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"reg %u %x\", &a, &b) == 2 && a < 24U) { unsigned k; for (k = 0; k < 224U; ++k) lines[k].registers[a] = (uint16_t)b; frame_on = 1; }\n"
    "    else if (sscanf(line, \"reg5 %x\", &a) == 1) { unsigned k; for (k = 0; k < 224U; ++k) lines[k].registers[5] = (uint16_t)a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"pad2 %x\", &a) == 1) pad2 = a;", 1)
assert "a_lbitmap;" in HARNESS and "features.frame = " in HARNESS and "vram %x" in HARNESS


@unittest.skipUnless(SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")
class Provider(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(HARNESS)
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk")]
        defs = ["-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=3U"]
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

    def test_the_placement_follows_the_frames_plane_scroll(self):
        # the picture's left world column comes from the streamed plane's scroll when it is within 32 px of camera + 16 (one level scrolls its plane a few pixels beyond the camera word)
        for offset, want in ((0, 49), (11, 60), (-20, 39), (40, 49)):   # 800 px level, camera 435, margin 39: the right end clamps the view at world 402 (offset -20: not clamped, centred; 40: beyond 32 px, the camera word)
            hs = (-(435 + 16 + offset)) & 0xFFFF
            out = self.run_script(["init", "hscroll %d" % hs] + self.world(12, cam=435, width_blocks=50) + ["margin 39"] + self.frame(1) + self.frame(2))
            self.assertIn("view_left %d 39" % want, out, offset)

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

    def test_no_guest_write_and_no_input_change_without_the_menu(self):
        out = self.run_script(self.frames(self.world(1), n=3) + ["pad 1234"] + self.frame(4) + ["pad 0"] + self.frame(5))
        self.assertFalse([l for l in out if l.startswith(("write", "setpad"))])

    # ---- the HUD: pieces found in the frame's sprite table, four corner layers ----
    @staticmethod
    def sat(entries):
        """entries: (screen x, screen y, cells w, cells h, attribute word, moved by hud_hide)"""
        out = ["reg5 7a", "cram 49 a0b0"]
        for i, (x, y, w, h, attr, moved) in enumerate(entries):
            link = i + 1 if i + 1 < len(entries) else 0
            e = SAT + 8 * i
            out += ["vram %x 2 %x" % (e, y + 128 + (0x100 if moved else 0)), "vram %x 2 %x" % (e + 2, (((w - 1) << 2 | (h - 1)) << 8) | link),
                    "vram %x 2 %x" % (e + 4, attr), "vram %x 2 %x" % (e + 6, x + 128)]
            for t in range(w * h):
                for k in range(8): out.append("vram %x 4 11111111" % (((attr & 0x7FF) + t) * 32 + 4 * k))
        return out

    HUD = [(18, 20, 4, 3, 0x6680, True), (66, 12, 1, 2, 0x6690, True), (234, 26, 2, 2, 0x6700, True), (16, 184, 3, 3, 0x66EA, True), (234, 192, 2, 2, 0x66F7, True), (288, 200, 1, 1, 0x6720, True)]

    def hud_out(self, entries, extra=()):
        out = self.run_script(["init"] + self.world(1) + ["margin 64"] + self.sat(entries) + list(extra) + self.frame(1))
        return [l for l in out if l.startswith(("lbitmap", "bitmap", "target"))]

    def test_the_hud_is_drawn_at_the_four_corners_of_the_presentation(self):
        out = self.hud_out(self.HUD)
        layers = [l for l in out if l.startswith("lbitmap")]
        self.assertEqual(layers, ["lbitmap 1 0 1 8 4 144 48 0", "lbitmap 2 2 1 -8 16 112 32 0", "lbitmap 3 6 1 8 -8 56 40 0", "lbitmap 4 8 1 -8 -8 88 32 0"])
        bitmaps = [l.split() for l in out if l.startswith("bitmap")]
        self.assertEqual([int(b[5]) for b in bitmaps], [32 * 24 + 8 * 16, 16 * 16, 24 * 24, 16 * 16 + 8 * 8])   # every opaque pixel of the pieces, nothing else
        # at 4:3 a presentation-anchored layer is exactly the picture rectangle the game drew: the group rectangles hold the original positions
        for l in layers:
            _, i, an, rf, dx, dy, w, h, z = l.split()
            x = int(dx) if int(an) % 3 == 0 else 320 - int(w) + int(dx)
            y = int(dy) if int(an) // 3 == 0 else 224 - int(h) + int(dy)
            self.assertTrue(0 <= x and x + int(w) <= 320 and 0 <= y and y + int(h) <= 224, l)

    def test_only_moved_hud_pieces_are_drawn(self):
        self.assertFalse(self.hud_out([(18, 20, 4, 3, 0x6680, False), (40, 40, 2, 2, 0x2680, True), (40, 40, 2, 2, 0x6100, True)]))   # not moved, another palette line, another pattern range

    def test_classic_and_off_layouts(self):
        # open the menu, move to HUD, step right once (CLASSIC) and resume
        menu = self.open_menu() + self.press(RIGHT, 20) + self.press(DOWN, 22) + self.press(RIGHT, 24)  # (cursor already on HUD after the first DOWN)
        out = self.run_script(menu + ["ram %x 1 0" % PAUSE] + self.sat(self.HUD) + self.frame(30))
        self.assertIn("lbitmap 1 0 0 8 4 144 48 0", out)
        out = self.run_script(menu + self.press(RIGHT, 26) + ["ram %x 1 0" % PAUSE] + self.sat(self.HUD) + ["echo MARK"] + self.frame(30))
        self.assertIn("MARK", out)
        self.assertFalse([l for l in out[out.index("MARK"):] if l.startswith("lbitmap")])

    # ---- the pause menu ----
    def press(self, button, k):
        return ["pad %x" % button] + self.frame(k, hooked=False) + ["pad 0"] + self.frame(k + 1, hooked=False)

    def open_menu(self):
        return ["init", "reg5 7a"] + self.world(1) + ["margin 64", "ram %x 1 5" % HEALTH] + self.frame(1) + ["pad 80"] + self.frame(2) + ["ram %x 1 ff" % PAUSE, "pad 0"] + self.frame(3, hooked=False)

    def test_start_in_a_level_opens_the_menu_once_the_game_pauses(self):
        out = self.run_script(self.open_menu())
        self.assertFalse([l for l in out if l.startswith("setpad")], "the game receives its own Start")
        self.assertIn(MENU_LAYER, out)
        out = self.run_script(["init", "reg5 7a"] + self.world(1) + ["margin 64"] + self.frame(1) + ["pad 80"] + self.frame(2) + ["pad 0"] + self.frame(3) + self.frame(4, hooked=False))
        self.assertNotIn(MENU_LAYER, out, "no pause flag: no menu")
        out = self.run_script(["init", "reg5 7a"] + self.world(1) + ["margin 64"] + self.frame(1, hooked=False) + ["pad 80"] + self.frame(2, hooked=False) + ["ram %x 1 ff" % PAUSE, "pad 0"] + self.frame(3, hooked=False))
        self.assertNotIn(MENU_LAYER, out, "outside a level: no menu")

    def test_the_menu_takes_the_pad_and_resumes_with_the_games_own_start(self):
        out = self.run_script(self.open_menu() + ["pad %x" % (DOWN | A)] + self.frame(4, hooked=False) + ["pad %x" % (A | B)] + self.frame(5, hooked=False) + ["pad %x" % A] + self.frame(6, hooked=False))
        pads = [l for l in out if l.startswith("setpad")]
        self.assertEqual(pads, ["setpad 1 0", "setpad 1 80", "setpad 1 0"], "menu input is hidden, B resumes with one Start, A held at the resume stays hidden")

    def test_refill_health_writes_only_the_health_and_never_revives(self):
        refill = self.down(6, 4) + self.press(A, 40)
        out = self.run_script(self.open_menu() + refill)
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 1 8" % HEALTH])
        for hp in (0, 8):
            out = self.run_script(self.open_menu() + ["ram %x 1 %x" % (HEALTH, hp)] + refill)
            self.assertFalse([l for l in out if l.startswith("write")], hp)

    def down(self, n, k):
        out = []
        for i in range(n): out += self.press(DOWN, k + 2 * i)
        return out

    def toggle(self, item, k=4):
        """open the menu, move to `item`, choose it with A and resume (the game unpauses)"""
        return self.open_menu() + self.down(item, k) + self.press(A, 40) + self.press(START, 42) + ["ram %x 1 0" % PAUSE]

    def test_apple_turbo_delivers_a_new_press_every_16_frames(self):
        out = self.run_script(self.toggle(2) + ["echo MARK", "pad %x" % A] + sum((self.frame(50 + k) for k in range(32)), []))
        pads = [l for l in out[out.index("MARK"):] if l.startswith("setpad")]
        self.assertEqual(len(pads), 16, "A is hidden for the second half of each 16-frame period")
        self.assertEqual(set(pads), {"setpad 1 0"})
        frames = [l for l in out[out.index("MARK"):] if l.startswith("setpad") or l == "scene stage-01"]
        self.assertEqual(frames[:16], ["scene stage-01"] * 8 + ["setpad 1 0", "scene stage-01"] * 4)

    def test_invincible_sets_and_clears_the_games_no_damage_flag(self):
        out = self.run_script(self.toggle(5) + self.frame(50) + self.frame(51))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 1 ff" % NO_DAMAGE])
        out = self.run_script(self.toggle(5) + self.frame(50) + self.open_menu()[1:2] + ["pad 80"] + self.frame(60) + ["ram %x 1 ff" % PAUSE, "pad 0"] + self.frame(61, hooked=False)
                              + self.down(5, 62) + self.press(A, 80) + self.frame(82))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 1 ff" % NO_DAMAGE, "write %x 1 0" % NO_DAMAGE])

    def test_infinite_lives_and_apples_write_back_a_loss(self):
        start = ["ram %x 1 33" % LIVES, "ram %x 2 3130" % APPLES]
        out = self.run_script(start + self.toggle(3) + self.frame(50) + ["ram %x 1 32" % LIVES] + self.frame(51) + self.frame(52, hooked=False, extra=["ram %x 4 %x" % (PALETTE, OTHER_PALETTE)])
                              + ["ram %x 1 31" % LIVES] + self.frame(53, hooked=False))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 1 33" % LIVES, "write %x 1 33" % LIVES], "a loss in the level and one after it (death and restart) are written back")
        out = self.run_script(start + self.toggle(4) + self.frame(50) + ["ram %x 2 3039" % APPLES] + self.frame(51) + ["ram %x 2 3132" % APPLES] + self.frame(52) + ["ram %x 2 3131" % APPLES] + self.frame(53))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 2 3130" % APPLES, "write %x 2 3132" % APPLES], "the highest count is kept")
        out = self.run_script(start + self.frames(self.world(1), n=2) + ["ram %x 1 30" % LIVES, "ram %x 2 3030" % APPLES] + self.frame(5))
        self.assertFalse([l for l in out if l.startswith("write")], "off by default")

    def test_the_menu_also_opens_in_the_rug_ride(self):
        out = self.run_script(["init", "reg5 7a"] + self.world(8, width_blocks=15000) + ["margin 64"] + self.frame(1) + ["pad 80"] + self.frame(2) + ["ram %x 1 ff" % PAUSE, "pad 0"] + self.frame(3, hooked=False))
        self.assertIn(MENU_LAYER, out)
        self.assertFalse(self.declared(out), "the rug ride is not presented wide")

    def test_the_hud_stays_while_the_menu_is_open(self):
        out = self.run_script(self.open_menu() + self.sat(self.HUD) + self.frame(4, hooked=False))
        layers = [l for l in out if l.startswith("lbitmap")][-4:]
        self.assertEqual(layers, ["lbitmap 1 0 1 8 4 144 48 0", "lbitmap 3 6 1 8 -8 56 40 0", "lbitmap 2 5 1 -8 0 112 224 0", MENU_LAYER])
        self.assertLessEqual(144 * 48 + 56 * 40 + 112 * 224 + 208 * 150, 65536, "the layers' shared pixel budget")

    # ---- the title menu's LEVEL SELECT ----
    @staticmethod
    def title_frame(k, count, cursor=None, extra=()):
        ram = ["ram %x 2 %x" % (T_COUNT, count)] + (["ram %x 2 %x" % (T_CURSOR, cursor), "ram %x 2 %x" % (T_SWORD_Y, 0x184 + 16 * cursor)] if cursor is not None else [])
        return ram + list(extra) + ["frame %d" % k, "phase input", "phase post-input", "phase frame-end", "phase render"]

    def title(self, cursor=1):
        return ["init", "ram %x 1 0" % T_SCREEN, "ram %x 2 d4" % T_SWORD_X, "ram %x 4 %x" % (PALETTE, OTHER_PALETTE), "ram %x 1 1" % LEVEL] + self.title_frame(1, 0x5D0, cursor) + self.title_frame(2, 0x5CF)

    def test_level_select_is_the_title_menus_third_row(self):
        out = self.run_script(self.title(1) + ["pad %x" % DOWN] + self.title_frame(3, 0x5CE) + ["pad 0"] + self.title_frame(4, 0x5DB))
        self.assertIn("setpad 1 0", out, "the game does not see Down: it would wrap to PRESS START")
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 2 2" % T_CURSOR, "write %x 2 1a4" % T_SWORD_Y, "write %x 2 5dc" % T_COUNT])
        out = self.run_script(self.title(0) + ["ram %x 2 da" % T_SWORD_X, "pad %x" % UP] + self.title_frame(3, 0x5CE))   # the game sways the sword
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 2 2" % T_CURSOR, "write %x 2 1a4" % T_SWORD_Y, "write %x 2 5dc" % T_COUNT], "Up on PRESS START wraps to it")

    def test_level_select_starts_the_chosen_level_through_the_level_script(self):
        steps = self.title(2) + ["pad %x" % RIGHT] + self.title_frame(3, 0x5CE) + ["pad 0"] + self.title_frame(4, 0x5DB) + ["pad %x" % RIGHT] + self.title_frame(5, 0x5DA) + ["pad 0"] + self.title_frame(6, 0x5DB)
        out = self.run_script(steps + ["echo MARK", "pad %x" % START] + self.title_frame(7, 0x5DA))
        tail = out[out.index("MARK"):]
        self.assertEqual([l for l in tail if l.startswith("write")], ["write %x 4 408e" % SCRIPT, "write %x 1 0" % LEVEL, "write %x 2 0" % T_CURSOR, "write %x 2 184" % T_SWORD_Y])
        self.assertNotIn("setpad 1 0", tail, "the game sees its own Start and starts the game")
        out = self.run_script(self.title(2) + ["pad %x" % LEFT] + self.title_frame(3, 0x5CE) + ["pad 0"] + self.title_frame(4, 0x5DB) + ["pad %x" % A] + self.title_frame(5, 0x5DA))
        self.assertIn("write %x 4 40b6" % SCRIPT, out, "Left from the first level wraps to the last")
        self.assertIn("write %x 1 b" % LEVEL, out)

    def test_nothing_happens_outside_the_title_menu(self):
        for extra in (["ram %x 1 1" % T_SCREEN], ["ram %x 2 b4" % T_SWORD_X]):   # the options screen
            out = self.run_script(self.title(1)[:5] + extra + self.title_frame(1, 0x5D0, 1) + self.title_frame(2, 0x5CF) + ["pad %x" % DOWN] + self.title_frame(3, 0x5CE, extra=extra) + ["pad 0"] + self.title_frame(4, 0x5CD, extra=extra) + ["pad %x" % DOWN] + self.title_frame(5, 0x5CC, extra=extra))
            self.assertFalse([l for l in out if l.startswith("write")], extra)
        out = self.run_script(self.title(1) + self.title_frame(3, 0x5CF) + ["pad %x" % DOWN] + self.title_frame(4, 0x5CF))   # the countdown stopped: not the title loop
        self.assertFalse([l for l in out if l.startswith("write")])

    def test_level_select_is_drawn_with_the_games_font_below_options(self):
        font = []
        for k, ch in enumerate("OPTIONS"):
            font.append("vram %x 2 %x" % (0xC000 + 2 * (18 * 64 + 14 + k), 0x2000 | (0x7C0 + ord(ch) - 0x20)))
        for ch in "LEVELSCTAGRBHMK<>":
            for r in range(8): font.append("vram %x 4 10000001" % ((0x7C0 + ord(ch) - 0x20) * 32 + 4 * r))
        frames = ["reg 2 30", "reg 16 1", "cram 17 c0d0"] + font
        out = self.run_script(self.title(1)[:5] + frames + self.title_frame(1, 0x5D0, 1) + self.title_frame(2, 0x5CF))
        self.assertIn("lbitmap 1 0 0 32 160 256 24 1", out)
        bm = [l.split() for l in out if l.startswith("bitmap 0 0 256 24")]
        self.assertTrue(bm and int(bm[-1][5]) == 2 * 8 * (11 + 15), bm)   # two pixels per row of each drawn glyph: LEVEL SELECT (11 glyphs) and < AGRABAH MARKET > (15 glyphs)
        out = self.run_script(self.title(1)[:5] + ["reg 2 30", "reg 16 1"] + self.title_frame(1, 0x5D0, 1) + self.title_frame(2, 0x5CF))
        self.assertFalse([l for l in out if l.startswith("lbitmap")], "no OPTIONS text in the game's font: nothing drawn")

    def test_the_menu_closes_when_the_game_unpauses(self):
        out = self.run_script(self.open_menu() + ["ram %x 1 0" % PAUSE] + self.frame(4) + self.frame(5))
        self.assertEqual(sum(1 for l in out if l == MENU_LAYER), 1)

    def test_state_roundtrip_and_refused_loads(self):
        out = self.run_script(self.open_menu() + self.press(DOWN, 4) + self.press(RIGHT, 6) + ["save"])
        blob = [l for l in out if l.startswith("state")][-1].split()[1:]
        self.assertEqual(len(blob), 84)
        out = self.run_script(["init", "load " + " ".join(blob), "save", "load 00", "load " + " ".join(["ff"] * 84)])
        self.assertEqual([l for l in out if l.startswith("state")][-1].split()[1:], blob)
        self.assertEqual([l for l in out if l.startswith("load")], ["load 0", "load 1", "load 1"])


class Manifest(unittest.TestCase):
    @unittest.skipUnless(tomllib is not None, "Python 3.11+")
    def test_scene_table_matches_the_provider(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        ids = [s["id"] for s in m["scene"]]
        self.assertEqual(ids, ["stage-%02d" % i for i in range(1, 12)])
        for s in m["scene"]: self.assertEqual(s["components"], ["scenery", "hud", "actors"])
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
        self.assertEqual(sorted(m["capabilities"]["required"]), ["frame.vdp", "frame.work_ram", "hook.function", "input.intercept", "input.read", "memory.read.m68k.work_ram", "memory.write.m68k.work_ram",
                                                           "overlay.rgba", "scenery.words", "state.mod"])
        self.assertEqual(m["abi"], {"native": 2, "minor": 3})
        self.assertEqual([(x["offset"], x["length"], x["access"]) for x in m["memory"]],
                         [(0x7DB0, 0x70, "read"), (NO_DAMAGE, 1, "read-write"), (LEVEL, 1, "read-write"), (LIVES, 1, "read-write"), (T_SWORD_X, 2, "read"), (T_SWORD_Y, 2, "read-write"),
                          (APPLES, 2, "read-write"), (HEALTH, 1, "read-write"), (HEALTH + 1, 1, "read"), (T_CURSOR, 2, "read-write"), (T_COUNT, 2, "read-write"), (T_SCREEN, 1, "read"),
                          (PAUSE, 1, "read"), (SCRIPT, 4, "read-write")])
        self.assertEqual([(h["symbol"], h["mode"]) for h in m["hook"]], [("stream_dispatch", "before")])
        self.assertEqual(m["build"]["header_repair"], "genesis-checksum")
        syms = {s["name"]: int(s["address"], 16) for s in m["symbol"]}
        self.assertEqual(syms, {"plane_fill": 0x1AA81A, "stream_bottom": 0x1AB55A, "stream_dispatch": 0x1AAA2A, "stream_left": 0x1AB34E, "stream_right": 0x1AB44C, "stream_top": 0x1AB66C})
        for s in m["symbol"]: self.assertEqual(s["provenance"], "verified")
        src = (PROJECT / "src/provider.c").read_text()
        spans = [(x["offset"], x["offset"] + x["length"]) for x in m["memory"]]
        for off in re.findall(r"#define \w+ 0x([7-9A-F][0-9A-F]{3})U", src): self.assertTrue(any(a <= int(off, 16) < b for a, b in spans), off)
        self.assertIn("#define PAUSE_FLAG 0xF158U", src)
        self.assertIn("#define HEALTH 0xEFFAU", src)


class Edits(unittest.TestCase):
    def lines(self):
        return [l.split() for l in (PROJECT / "edits/aladdin.edits").read_text().splitlines() if l.strip() and not l.startswith("#")]

    def test_seven_call_sites_become_jsr_abs_w_into_the_hooks_and_one_window_word(self):
        lines = self.lines()
        self.assertEqual(len(lines), 9)
        self.assertEqual(lines[-1], ["usa", "bytes", "0x001aba0a", "45f900ff7e40", "4eb87a004e71"])   # LEA $FF7E40,A2 -> JSR hud_hide.w + NOP
        lines = lines[:-1]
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
        self.assertEqual(orgs["hud_hide"], 0x7A00)
        hud = asm.split("hud_hide:\n", 1)[1].split("\nhh_done:", 1)[0]
        self.assertIn("lea 0xff729a,a0", hud)
        self.assertIn("addi.w #0x100,(a0)", hud)
        self.assertTrue(asm.split("hh_done:\n", 1)[1].startswith("  move.l (sp)+,a0\n  move.l (sp)+,d0\n  lea 0xff7e40,a2\n  rts\n"), "the replaced LEA, registers restored")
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
