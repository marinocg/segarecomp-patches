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
LEVEL_H, CAMY, STREAM_COL, STREAM_B, MAP_ROWS, MAP = 0x7DBC, 0x7DF8, 0x7E06, 0xF165, 0x9884, 0x2000
NT_A, NT_B = 0xC000, 0xA000
VDP = ["reg 1 64", "reg 2 30", "reg 4 5", "reg 5 7a", "reg 11 0", "reg 12 81", "reg 13 3c", "reg 16 1", "reg 17 0", "reg 18 9c"]   # H40, 64 x 32 planes at 0xC000 / 0xA000, no window
UNSUPPORTED, BAD_STATE, BAD_SCROLL, MISMATCH = 2, 3, 4, 6
STRIPES = ["vram %x 4 10000000" % (4 * i) for i in range(8)]   # tile 0 (every cell of the test planes) is not one plain colour: a declined frame is not a plain screen
STREAM_ROW, START_PALETTE = 0x7E08, 0x128ED2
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
    "static int32_t hscroll_value, hscroll_b, hscroll_b_set, vscroll_value, line_hs[224], line_hs_set, line_hsb[224], line_hsb_set; static int h_hscroll(const uint8_t v[65536], const uint16_t r[24], unsigned plane, unsigned line, int32_t *out) { (void)v; (void)r; *out = plane == 1U && hscroll_b_set ? hscroll_b : hscroll_value; if (line_hs_set && line < 224U && plane == 0U) *out = line_hs[line]; if (line_hsb_set && line < 224U && plane == 1U) *out = line_hsb[line]; return 0; }\n"
    "static int h_vscroll(const uint8_t vs[80], const uint16_t r[24], unsigned plane, unsigned col, int32_t *out) { (void)vs; (void)r; (void)plane; (void)col; *out = vscroll_value; return 0; }\n"
    "static int a_decline(uint32_t c, uint32_t r) { printf(\"decline %u %u\\n\", c, r); return 0; }\n"
    "static int h_cram(const uint8_t cram[128], unsigned index, uint8_t rgb[3]) { if (index >= 64U) return -1; rgb[0] = cram[index * 2U]; rgb[1] = cram[index * 2U + 1U]; rgb[2] = (uint8_t)index; return 0; }\n"
    "static int a_lbitmap(uint32_t i, uint32_t an, uint32_t rf, int32_t dx, int32_t dy, uint32_t w, uint32_t h, uint32_t z) {\n"
    "  if (i < 1U || i > 4U || w < 1U || h < 1U || w > 256U || h > 256U || an > 8U || rf > 1U || z > 3U) { printf(\"BAD-LAYER\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"lbitmap %u %u %u %d %d %u %u %u\\n\", i, an, rf, dx, dy, w, h, z); return 0; }\n"
    "static int a_bitmap(int32_t x, int32_t y, uint32_t w, uint32_t h, const uint8_t *px, uint32_t stride) {\n"
    "  uint32_t i, j, n = 0, sum = 0; if (px == NULL || stride < 4U * w) { printf(\"BAD-BITMAP\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  for (j = 0; j < h; ++j) for (i = 0; i < w; ++i) { const uint8_t *q = px + j * stride + i * 4U; if (q[3] != 0U) { ++n; sum += q[0] + q[1] + q[2]; } }\n"
    "  printf(\"bitmap %d %d %u %u %u %u\\n\", x, y, w, h, n, sum); return 0; }\n"
    "static uint8_t *asset_data; static uint32_t asset_size;\n"
    "static int a_asset(const char *path, const uint8_t **d, uint32_t *n) { printf(\"asset-request %s\\n\", path != NULL ? path : \"(null)\"); if (path == NULL || d == NULL || n == NULL) return SEGA_MOD_E_RANGE;\n"
    "  if (strcmp(path, \"assets/panels.aldart\") != 0) return SEGA_MOD_E_ASSET_UNDECLARED; if (asset_data == NULL) return SEGA_MOD_E_ASSET_MISSING; *d = asset_data; *n = asset_size; return SEGA_MOD_OK; }\n"
    "static int a_rumble(uint32_t port, uint32_t low, uint32_t high, uint32_t ms) { if (port != 1U || low > 65535U || high > 65535U || ms > 2000U) { printf(\"BAD-RUMBLE\\n\"); return SEGA_MOD_E_RANGE; } printf(\"rumble %u %u %u %u\\n\", port, low, high, ms); return SEGA_MOD_OK; }\n"
    "static void commit(void)", 1).replace(
    "api.scenery_window = a_window;", "api.scenery_window = a_window; api.scenery_generic_rows = a_generic; api.overlay_layer_bitmap = a_lbitmap; api.overlay_bitmap = a_bitmap; api.decline = a_decline;\n"
    "  view.size = sizeof view; view.width = 320U; view.height = 224U; view.vram = vram; view.lines = lines; view.line_count = 224U; view.work_ram = ram; vdph.size = sizeof vdph; vdph.cram_rgb = h_cram; vdph.read_hscroll = h_hscroll; vdph.read_vscroll = h_vscroll; features.vdp = &vdph; features.asset = a_asset; features.rumble = a_rumble;", 1).replace(
    "char line[256];", "char line[1024];", 1).replace("uint8_t blob[64];", "uint8_t blob[128];", 1).replace(
    "p->phase(state, &host);", "features.frame = host.phase == SEGA_MOD_PHASE_RENDER && frame_on ? &view : NULL; view.side = margin; view.requested = 7U; p->phase(state, &host);", 1).replace(
    "    else if (sscanf(line, \"pad2 %x\", &a) == 1) pad2 = a;",
    "    else if (sscanf(line, \"vram %x %u %x\", &a, &b, &c) == 3) { unsigned k; for (k = 0; k < b; ++k) vram[(a + k) & 0xFFFFU] = (uint8_t)(c >> (8U * (b - 1U - k))); }\n"
    "    else if (sscanf(line, \"cram %u %x\", &a, &b) == 2) { unsigned k; for (k = 0; k < 224U; ++k) { lines[k].cram[a * 2U] = (uint8_t)(b >> 8); lines[k].cram[a * 2U + 1U] = (uint8_t)b; } }\n"
    "    else if (sscanf(line, \"hscrollb %u\", &a) == 1) { hscroll_b = (int32_t)(int16_t)a; hscroll_b_set = 1; }\n"
    "    else if (sscanf(line, \"linehsb %u %u\", &a, &b) == 2 && a < 224U) { if (!line_hsb_set) { unsigned k; for (k = 0; k < 224U; ++k) line_hsb[k] = hscroll_b; } line_hsb[a] = (int32_t)(int16_t)b; line_hsb_set = 1; }\n"
    "    else if (sscanf(line, \"linehs %u %u\", &a, &b) == 2 && a < 224U) { line_hs[a] = (int32_t)(int16_t)b; line_hs_set = 1; }\n"
    "    else if (sscanf(line, \"vscroll %u\", &a) == 1) vscroll_value = (int32_t)(int16_t)a;\n"
    "    else if (sscanf(line, \"hscroll %u\", &a) == 1) { hscroll_value = (int32_t)(int16_t)a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"reg %u %x\", &a, &b) == 2 && a < 24U) { unsigned k; for (k = 0; k < 224U; ++k) lines[k].registers[a] = (uint16_t)b; frame_on = 1; }\n"
    "    else if (sscanf(line, \"reg5 %x\", &a) == 1) { unsigned k; for (k = 0; k < 224U; ++k) lines[k].registers[5] = (uint16_t)a; frame_on = 1; }\n"
    "    else if (strncmp(line, \"asset \", 6) == 0) { FILE *f; line[strcspn(line, \"\\n\")] = 0; f = fopen(line + 6, \"rb\"); free(asset_data); asset_data = NULL; asset_size = 0U;\n"
    "      if (f != NULL) { asset_data = (uint8_t *)malloc(1u << 20); if (asset_data != NULL) asset_size = (uint32_t)fread(asset_data, 1, 1u << 20, f); fclose(f); } }\n"
    "    else if (strncmp(line, \"noasset\", 7) == 0) { free(asset_data); asset_data = NULL; asset_size = 0U; }\n"
    "    else if (strncmp(line, \"norumble\", 8) == 0) features.rumble = NULL;\n"
    "    else if (sscanf(line, \"sfx %u\", &a) == 1) { regs[0] = a; host.frame = frame; host.phase = SEGA_MOD_PHASE_HOOK_ENTRY; fault = 0; printf(\"sfx %d\\n\", p->hook(state, &host, 0)); if (fault) printf(\"FAULT\\n\"); }\n"
    "    else if (sscanf(line, \"pad2 %x\", &a) == 1) pad2 = a;", 1).replace(
    "printf(\"hook %d\\n\", p->hook(state, &host, 0));", "printf(\"hook %d\\n\", p->hook(state, &host, 1U));", 1)
assert "a_lbitmap;" in HARNESS and "a_rumble;" in HARNESS and "p->hook(state, &host, 1U)" in HARNESS and "features.frame = " in HARNESS and "vram %x" in HARNESS and "api.decline = a_decline" in HARNESS and "vscroll %u" in HARNESS


@unittest.skipUnless(SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")
class Provider(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(HARNESS)
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk"), "-I", str(PROJECT)]   # PROJECT: "src/panels.h"
        defs = ["-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=7U"]
        r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", *defs, *inc, "-c", "-o", str(cls.tmp / "provider.o"), str(PROJECT / "src/provider.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the provider does not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", *defs, *inc, "-c", "-o", str(cls.tmp / "panels.o"), str(PROJECT / "src/panels.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the side panels do not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o"), str(cls.tmp / "panels.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, lines):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        head = ["range %x %d %d" % (x["offset"], x["length"], 1 if x["access"] in ("write", "read-write") else 0) for x in m["memory"]] + ["asset " + str(PROJECT / "assets/panels.aldart")]
        r = subprocess.run([str(self.tmp / "t")], input="\n".join(head + lines) + "\n", capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertNotIn("FAULT", r.stdout)
        self.assertNotIn("BAD-GENERIC", r.stdout)
        return r.stdout.splitlines()

    @staticmethod
    def world(level=1, cam=1000, width_blocks=300, palette=PLAY_PALETTE, b=None, offset=0, stream_b=0):
        """A level frame the provider can serve: the streamed plane scrolled to the picture's world x (camera + 16 + offset), camera y -16 (world y 0 at line 0), the game's streamed column b
        (default: the camera's block), a level map whose blocks all hold map word 0 and blank planes (so every cell agrees with the picture)."""
        b = (cam >> 4) if b is None else b
        out = ["ram %x 2 %x" % (WIDTH, width_blocks), "ram %x 4 %x" % (PALETTE, palette), "ram %x 2 %x" % (CAMX, cam & 0xFFFF), "ram %x 1 %x" % (LEVEL, level),
               "ram %x 2 %x" % (CAMY, 0xFFF0), "ram %x 2 100" % LEVEL_H, "ram %x 2 %x" % (STREAM_COL, (b << 4) & 0xFFFF), "ram %x 1 %x" % (STREAM_B, stream_b)] + VDP
        out += ["ram %x 4 %x" % (MAP_ROWS + 64 * by, 0xFF0000 + MAP) for by in range(16)]
        hs = (-(cam + 16 + offset) + 512) % 1024 - 512   # the VDP's signed 10-bit scroll
        out += ["hscroll %d" % (hs & 0xFFFF)] + STRIPES
        return out

    @staticmethod
    def frame(k, hooked=True, extra=()):
        return ["frame %d" % k, "phase input", "phase post-input"] + (["hook"] if hooked else []) + list(extra) + ["phase frame-end", "phase render"]

    def frames(self, world, n=2, margin=39, hooked=True):
        lines = ["init"] + list(world) + (["margin %d" % margin] if margin else [])
        for k in range(n): lines += self.frame(k + 1, hooked)
        return lines

    @staticmethod
    def declared(out):
        return [l for l in out if l.startswith(("scene", "generic", "view_left", "window")) and l != "scene screen"]   # "screen": a frame without provider scenery

    def test_every_stage_is_declared_while_its_level_loop_runs(self):
        for stage, code in enumerate(ORDER, 1):
            out = self.run_script(self.frames(self.world(code)))
            if code == 8:   # the rug ride: served only on its own texture (test_the_rug_ride_serves_only_its_exact_texture)
                self.assertEqual(self.served(out)[-1], "decline 2 %d" % MISMATCH)
                continue
            self.assertIn("scene stage-%02d" % stage, out, code)

    @staticmethod
    def ride_texture(wave=False):
        """Synthetic ride planes; with wave, plane B (one scroll band here) holds only a finite formation in columns 9-23 (the chasing lava wave's shape: a cut back at column 9)."""
        a = {(r, c): 0x100 + (r * 64 + c) % 37 for r in range(28) for c in range(64)}
        b = {(r, c): 0 if wave and not 9 <= c <= 23 else 0x2200 + (r * 7 + c) % 23 for r in range(28) for c in range(64)}
        def fnv(t):
            h = 0x811C9DC5
            for r in range(28):
                for c in range(64): h = ((h ^ t[(r, c)]) * 16777619) & 0xFFFFFFFF
            return h
        cmds = ["vram %x 2 %x" % (NT_A + 2 * (r * 64 + c), w) for (r, c), w in a.items()] + ["vram %x 2 %x" % (NT_B + 2 * (r * 64 + c), w) for (r, c), w in b.items()]
        return cmds, fnv(a), fnv(b)

    def ride_build(self, pa, pb):
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk"), "-I", str(PROJECT)]   # PROJECT: "src/panels.h"
        defs = ["-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=7U", "-DRIDE_PRINT_A=0x%XUL" % pa, "-DRIDE_PRINT_B=0x%XUL" % pb]
        r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", *defs, *inc, "-c", "-o", str(self.tmp / "ride.o"), str(PROJECT / "src/provider.c")], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr)
        r = subprocess.run([CC, "-std=c11", *defs[:2], *inc, "-o", str(self.tmp / "t_ride"), str(self.tmp / "harness.c"), str(self.tmp / "ride.o"), str(PROJECT / "src/panels.c")], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr)

    def test_the_rug_ride_serves_only_its_exact_texture(self):
        cmds, pa, pb = self.ride_texture()
        self.ride_build(pa, pb)
        saved = self.tmp / "t"
        try:
            os.rename(saved, self.tmp / "t_main"); os.rename(self.tmp / "t_ride", saved)
            base = ["init"] + self.world(8, cam=5000, width_blocks=15000) + cmds + ["vram %x 4 10000000" % (0x2000 + 4 * i) for i in range(37 * 8)]   # not a plain screen
            for margin in (39, 64):
                out = self.run_script(base + ["margin %d" % margin] + self.frame(1))
                self.assertIn("scene stage-07", out)
                self.assertIn("view_left %d %d" % (margin, margin), out, "centred: the texture repeats")
                self.assertIn("generic 0 224 " + " ".join(["ff"] * 28), out)
                self.assertIn("generic 1 224 " + " ".join(["ff"] * 28), out)
                self.assertFalse([l for l in out if l.startswith("window")])
            # one cell of either plane different (a half-drawn plane, another screen): declined
            for nt in (NT_A, NT_B):
                out = self.run_script(base + ["vram %x 2 7" % (nt + 2 * (5 * 64 + 40)), "margin 39"] + self.frame(1))
                self.assertEqual(self.served(out)[-1], "decline 2 %d" % MISMATCH)
        finally:
            os.rename(saved, self.tmp / "t_ride"); os.rename(self.tmp / "t_main", saved)

    def test_the_rug_ride_never_shows_the_lava_waves_cut_back(self):
        # The wave is a finite formation in plane B rows 3-19: served while its cut left side (column 9's left side, screen x 72 + hs mod 512) is in neither margin nor on the picture's
        # left edge (x 0: the empty column beside it would show); inside the picture the original shows it too.
        cmds, pa, pb = self.ride_texture(wave=True)
        self.ride_build(pa, pb)
        saved = self.tmp / "t"
        try:
            os.rename(saved, self.tmp / "t_main"); os.rename(self.tmp / "t_ride", saved)
            base = ["init"] + self.world(8, cam=5000, width_blocks=15000) + cmds
            for hs, margin, served in ((329, 39, True), (329, 64, True), (400, 39, True), (400, 64, False), (420, 39, False), (430, 64, False), (440, 64, False), (450, 39, True),
                                      (300, 64, False), (300, 39, True), (250, 64, False), (280, 39, False), (240, 39, True)):
                out = self.run_script(base + ["hscrollb %d" % hs, "margin %d" % margin] + self.frame(1))
                if served: self.assertIn("view_left %d %d" % (margin, margin), out, (hs, margin))
                else: self.assertEqual(self.served(out)[-1], "decline 2 %d" % MISMATCH, (hs, margin))
            # only the wave's rows decide: the other rows (shown in full by the original) may scroll anywhere, even together with the wave's
            def rows_hs(wave_hs, other_hs):
                return ["hscrollb %d" % other_hs] + ["linehsb %d %d" % (y, wave_hs if 24 <= y < 160 else other_hs) for y in range(224)]
            for wave_hs, other_hs, served in ((329, 420, True), (420, 329, False), (420, 420, False), (329, 329, True)):
                out = self.run_script(base + rows_hs(wave_hs, other_hs) + ["margin 39"] + self.frame(1))
                if served: self.assertIn("view_left 39 39", out, (wave_hs, other_hs))
                else: self.assertEqual(self.served(out)[-1], "decline 2 %d" % MISMATCH, (wave_hs, other_hs))
            # a per-line scroll that differs inside the wave's rows (only its first line in the safe place): declined
            out = self.run_script(base + rows_hs(420, 329) + ["linehsb 24 329", "margin 39"] + self.frame(1))
            self.assertEqual(self.served(out)[-1], "decline 2 %d" % MISMATCH)
        finally:
            os.rename(saved, self.tmp / "t_ride"); os.rename(self.tmp / "t_main", saved)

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
        out = self.run_script(self.frames(self.world(4)))
        mask = " ".join(["ff"] * 28)
        self.assertIn("generic 0 224 " + mask, out)
        self.assertIn("generic 1 224 " + mask, out)

    def served(self, out):
        return [l for l in out if l.startswith(("view_left", "decline"))]

    def test_placement_centred_moved_or_declined_end_to_end(self):
        width = 300
        for margin in (39, 64):
            for cam, want in ((1000, "view_left %d %d" % (margin, margin)), (width * 16 - 400, "view_left %d %d" % (margin, margin))):
                self.assertIn(want, self.run_script(self.frames(self.world(1, cam=cam, width_blocks=width), margin=margin)), (cam, margin))
        # the left end: picture at world 16 + d. At 16:9 the picture moves left of centre (left margin = what the level holds); at 2:1 only the centred placement keeps both sprite limits.
        for cam, want in ((10, "view_left 26 39"), (0, "view_left 16 39"), (-2, "view_left 14 39"), (-3, "decline 2 %d" % MISMATCH), (-16, "decline 2 %d" % MISMATCH)):   # right margin 78 - left <= 64
            out = self.run_script(self.frames(self.world(1, cam=cam, b=0), margin=39))
            self.assertEqual(self.served(out)[-1], want, cam)
        for cam in (40, 10, -16):
            out = self.run_script(self.frames(self.world(1, cam=cam, b=0), margin=64))
            self.assertEqual(self.served(out)[-1], "view_left 64 64" if cam + 16 >= 64 else "decline 2 %d" % MISMATCH, cam)
        # the right end: at 16:9 the right margin may shrink to 0 (left 78 <= 96)
        out = self.run_script(self.frames(self.world(1, cam=width * 16 - 336, b=width - 23), margin=39))
        self.assertEqual(self.served(out)[-1], "view_left 78 39")

    def test_a_level_narrower_than_the_view_is_declined(self):
        for blocks in (20, 24, 26):   # 320, 384, 416 px: narrower than 398 (16:9) or 448 (2:1)
            out = self.run_script(self.frames(self.world(12, cam=-16, width_blocks=blocks, b=0), margin=39 if blocks * 16 < 398 else 64))
            self.assertEqual(self.served(out)[-1], "decline 2 %d" % MISMATCH, blocks)
            self.assertFalse([l for l in out if l.startswith(("scene stage", "scene plain", "generic", "window"))], blocks)

    def test_the_placement_follows_the_streamed_planes_scroll_within_32_pixels(self):
        # 800 px level, camera 435, 16:9: the picture's world x is camera + 16 + offset; the right end (800) bounds the right margin
        for offset, want in ((0, "view_left 49 39"), (11, "view_left 60 39"), (-20, "view_left 39 39"), (25, "view_left 74 39"), (32, "decline 2 %d" % MISMATCH), (33, "decline 2 %d" % BAD_SCROLL), (-40, "decline 2 %d" % BAD_SCROLL)):
            out = self.run_script(["init"] + self.world(12, cam=435, width_blocks=50, b=27, offset=offset) + ["margin 39"] + self.frame(1) + self.frame(2))
            self.assertEqual(self.served(out)[-1], want, offset)

    def test_a_position_the_game_has_not_streamed_is_declined(self):
        # the game streams one column and one row per step: in play the camera is within 32 px of both; a restart moves them at once
        def world(cam, col, row=0xFFF0): return self.world(1, cam=cam) + ["ram %x 2 %x" % (STREAM_COL, col & 0xFFFF), "ram %x 2 %x" % (STREAM_ROW, row & 0xFFFF)]
        for d, ok in ((0, 1), (32, 1), (-32, 1), (40, 1), (41, 0), (-41, 0)):
            for w in (world(1000, 1000 - d), world(1000, 1000, 0xFFF0 - d)):
                out = self.served(self.run_script(["init"] + w + ["margin 39"] + self.frame(1)))
                self.assertEqual(out[-1], "view_left 39 39" if ok else "decline 2 %d" % BAD_SCROLL, d)
        # a fast move inside the streamed area is served in the same frame: no settling pause
        out = self.served(self.run_script(["init"] + self.world(1, cam=1000) + ["margin 39"] + self.frame(1) + self.world(1, cam=1200) + self.frame(2) + self.frame(3)))
        self.assertEqual(out, ["view_left 39 39"] * 3)

    def test_the_fade_in_of_a_level_keeps_the_view(self):
        # the start-up scrolls the level in on the black palette set, then fades the level's own set in while its loop does not run
        black, own = self.world(1, palette=START_PALETTE), ["ram %x 4 %x" % (PALETTE, PLAY_PALETTE)]
        out = self.run_script(["init"] + black + ["margin 39"] + self.frame(1) + own + self.frame(2, hooked=False) + self.frame(3, hooked=False))
        self.assertEqual(self.served(out), ["view_left 39 39"] * 3)
        # after play and a restart only the level's own set continues it: another set is another screen
        base = ["init"] + self.world(1) + ["margin 39"] + self.frame(1) + ["ram %x 4 %x" % (PALETTE, START_PALETTE)] + self.frame(2)
        for palette, n in ((PLAY_PALETTE, 3), (OTHER_PALETTE, 2)):
            out = self.run_script(base + ["ram %x 4 %x" % (PALETTE, palette)] + self.frame(3, hooked=False))
            self.assertEqual(len([l for l in out if l.startswith("view_left")]), n)

    def test_a_plain_screen_is_shown_whole(self):
        # no level: planes of one colour on every line at the picture's edges and beside it are served as they are, so the sprites walk on into the margins
        for blank, extra, want in ((1, [], True), (0, [], False), (1, ["vram 20 4 11111111", "vram %x 2 1" % (NT_A + 2 * (5 * 64 + 41))], False), (1, ["vram 20 4 11111111", "vram %x 2 1" % (NT_A + 2 * (5 * 64 + 20))], True)):
            out = self.run_script(["init"] + VDP + ([] if blank else STRIPES) + ["hscroll 0", "margin 39"] + extra + self.frame(1))
            self.assertEqual("scene plain-screen" in out, want, (blank, extra))
            self.assertEqual("view_left 39 39" in out, want)
            self.assertEqual(len([l for l in out if l == "generic 0 224 " + " ".join(["ff"] * 28) or l == "generic 1 224 " + " ".join(["ff"] * 28)]), 2 if want else 0)
            self.assertEqual("scene screen" in out, not want)

    def test_a_filler_first_column_is_left_out(self):
        # map column 0 one repeated block beside real columns: the view starts at world x 16
        base = ["init"] + self.world(1, cam=20, b=1) + ["margin 39"]
        self.assertEqual(self.served(self.run_script(base + self.frame(1)))[-1], "view_left 36 39")
        out = self.run_script(base + ["ram %x 2 8" % (MAP + 2)] + self.frame(1))   # the rows share one map row here, so column 1 repeats too: not filler
        self.assertEqual(self.served(out)[-1], "view_left 36 39")
        rows = ["ram %x 4 %x" % (MAP_ROWS + 64 * by, 0xFF0000 + MAP + 0x800 * (by & 1)) for by in range(16)] + ["ram %x 2 8" % (MAP + 0x802)]
        self.assertEqual(self.served(self.run_script(base + rows + self.frame(1)))[-1], "view_left 20 39")

    def test_the_streamed_window_bounds_the_view(self):
        # the plane holds the 32 block columns from b - 4: a game column far behind the picture leaves the right margin unstreamed
        out = self.run_script(self.frames(self.world(1, cam=1000, b=(1000 >> 4) - 14), margin=39))
        self.assertEqual(self.served(out)[-1], "decline 2 %d" % BAD_SCROLL)
        out = self.run_script(self.frames(self.world(1, cam=1000, b=(1000 >> 4) + 6), margin=39))   # far ahead: the left margin is not resident
        self.assertEqual(self.served(out)[-1], "decline 2 %d" % BAD_SCROLL)

    def test_no_placement_and_no_scene_without_a_margin(self):
        out = self.run_script(self.frames(self.world(1), margin=0))
        self.assertFalse(self.declared(out))
        self.assertFalse([l for l in out if l.startswith("decline")])

    def test_raster_and_scroll_conditions_decline(self):
        for extra, reason in ((["reg 1 24"], BAD_SCROLL), (["reg 16 11"], BAD_SCROLL), (["reg 11 4"], BAD_SCROLL), (["reg 17 85"], BAD_SCROLL), (["reg 18 5"], BAD_SCROLL), (["reg 12 0"], BAD_SCROLL),
                              (["linehs 100 5"], BAD_SCROLL), (["vscroll 100"], BAD_SCROLL), (["ram %x 2 0" % WIDTH], UNSUPPORTED), (["ram %x 2 0" % LEVEL_H], BAD_STATE)):
            out = self.run_script(["init"] + self.world(1) + ["margin 39"] + self.frame(1) + list(extra) + self.frame(2))
            self.assertEqual(self.served(out)[-1], "decline 2 %d" % reason, extra)
            self.assertEqual(len([l for l in out if l.startswith("generic 0")]), 1, extra)   # frame 1 only

    def test_a_margin_cell_that_contradicts_the_picture_shows_the_pictures_word(self):
        # every map block holds word 0 and the picture shows name word 0 for it: one margin cell holding another word contradicts it (the newest row of a fast fall). Its lines come from a window with the picture's word
        base = ["init"] + self.world(1, cam=1000) + ["margin 39"]
        col = ((-39 + 4 - (-(1000 + 16))) % 512) >> 3   # the plane column of the left margin's first sampled cell
        out = self.run_script(base + ["vram %x 2 1234" % (NT_A + 2 * (5 * 64 + col))] + self.frame(1) + self.frame(2))
        self.assertEqual(self.served(out)[-1], "view_left 39 39")
        self.assertIn("generic 0 224 " + " ".join(["ff"] * 5 + ["00"] + ["ff"] * 22), out)
        win = [l.split() for l in out if l.startswith("window 0")]
        self.assertTrue(win)
        self.assertNotIn("1234", win[-1])
        out = self.run_script(base + ["vram %x 2 1234" % (NT_A + 2 * (5 * 64 + ((40 - (-(1000 + 16))) % 512 >> 3)))] + self.frame(1) + self.frame(2))   # a changed cell inside the picture: a conflict, not a contradiction
        self.assertEqual(self.served(out)[-1], "view_left 39 39")
        out = self.run_script(["init"] + self.world(1, cam=1000) + ["ram %x 4 0" % (MAP_ROWS + 64 * 3), "margin 39"] + self.frame(1) + self.frame(2))   # a map row missing: the view leaves the map
        self.assertEqual(self.served(out)[-1], "decline 2 %d" % MISMATCH)

    def test_the_other_planes_never_scrolled_rows(self):
        # level code 1: plane B rows 3 and 7..11 never scroll in the original. A row the picture shows as one word whose hidden columns hold another is served from an authored window of that word.
        base = ["init"] + self.world(1, cam=1000) + ["margin 39"]
        hidden = ((-20 - (-(1000 + 16))) % 512) >> 3   # a plane column of the left margin (plane B has the same scroll here)
        out = self.run_script(base + ["vram %x 2 55" % (NT_B + 2 * (3 * 64 + hidden))] + self.frame(1))
        self.assertIn("view_left 39 39", out)
        self.assertIn("generic 1 224 " + " ".join(["ff", "ff", "ff", "00", "ff", "ff", "ff"] + ["ff"] * 21), out, "plane B: lines 24..31 (row 3) are not the VDP's words")
        win = [l for l in out if l.startswith("window 1")]
        self.assertTrue(win, out)
        # a never-scrolled row whose picture part is not one word: declined
        out = self.run_script(base + ["vram %x 2 55" % (NT_B + 2 * (3 * 64 + ((100 + 1016) % 512 >> 3)))] + self.frame(1))
        self.assertEqual(self.served(out)[-1], "decline 2 %d" % UNSUPPORTED)
        # the same cells in a level whose rows all scroll (code 4: every row proven): served, VDP words only
        out = self.run_script(["init"] + self.world(4, cam=1000) + ["margin 39", "vram %x 2 55" % (NT_B + 2 * (3 * 64 + hidden))] + self.frame(1))
        self.assertIn("generic 1 224 " + " ".join(["ff"] * 28), out)
        self.assertFalse([l for l in out if l.startswith("window")])

    def test_the_palaces_ceiling_texture_strip(self):
        # level code 10 (stage 9): plane B rows 0..2 never scroll; the level fills all 64 columns with one texture. Served when every margin cell repeats a word (flips aside) the picture shows in the strip.
        tex = []
        for r in range(3):
            for c in range(64):
                tex.append("vram %x 2 %x" % (NT_B + 2 * (r * 64 + c), 0x3D0 if (c + r) % 3 else 0xBD2 if c % 2 else 0x3D2))
        base = ["init"] + self.world(10, cam=1000) + ["margin 39"] + tex
        out = self.run_script(base + self.frame(1))
        self.assertIn("scene stage-09", out)
        self.assertIn("generic 1 224 " + " ".join(["ff"] * 28), out, "plane B rows 0..2 are answered by the VDP's own words")
        hidden = ((-20 - (-(1000 + 16))) % 512) >> 3   # a plane column of the left margin
        # a margin cell outside the texture (another screen's leftover): not a texture, not a band: declined
        out = self.run_script(base + ["vram %x 2 3d1" % (NT_B + 2 * (1 * 64 + hidden))] + self.frame(1))
        self.assertEqual(self.served(out)[-1], "decline 2 %d" % UNSUPPORTED)
        # an empty word in the strip's picture: no texture; the rows are not one word: declined
        shown = ((100 + 1016) % 512) >> 3
        out = self.run_script(base + ["vram %x 2 0" % (NT_B + 2 * (0 * 64 + shown))] + self.frame(1))
        self.assertEqual(self.served(out)[-1], "decline 2 %d" % UNSUPPORTED)
        # tile 0 with flip, priority or palette bits is empty too: in the picture it is no texture, and an empty margin cell never matches it
        for word in (0x800, 0x1800, 0x8000, 0x6000):
            out = self.run_script(base + ["vram %x 2 %x" % (NT_B + 2 * (0 * 64 + shown), word), "vram %x 2 0" % (NT_B + 2 * (1 * 64 + hidden))] + self.frame(1))
            self.assertEqual(self.served(out)[-1], "decline 2 %d" % UNSUPPORTED, hex(word))
        # the same strip in a level without texture rows (code 1, rows 0..2 proven): unchanged
        out = self.run_script(["init"] + self.world(1, cam=1000) + ["margin 39"] + tex + self.frame(1))
        self.assertIn("scene stage-01", out)

    def test_plane_b_streams_in_the_dungeon(self):
        out = self.run_script(["init"] + self.world(4, cam=1000, stream_b=1) + ["margin 39"] + self.frame(1))
        self.assertIn("generic 1 224 " + " ".join(["ff"] * 28), out)
        self.assertIn("generic 0 224 " + " ".join(["ff"] * 28), out)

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
        refill = self.down(7, 4) + self.press(A, 40)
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
        out = self.run_script(self.toggle(3) + ["echo MARK", "pad %x" % A] + sum((self.frame(50 + k) for k in range(32)), []))
        pads = [l for l in out[out.index("MARK"):] if l.startswith("setpad")]
        self.assertEqual(len(pads), 16, "A is hidden for the second half of each 16-frame period")
        self.assertEqual(set(pads), {"setpad 1 0"})
        frames = [l for l in out[out.index("MARK"):] if l.startswith("setpad") or l == "scene stage-01"]
        self.assertEqual(frames[:16], ["scene stage-01"] * 8 + ["setpad 1 0", "scene stage-01"] * 4)

    def test_invincible_sets_and_clears_the_games_no_damage_flag(self):
        out = self.run_script(self.toggle(6) + self.frame(50) + self.frame(51))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 1 ff" % NO_DAMAGE])
        out = self.run_script(self.toggle(6) + self.frame(50) + self.open_menu()[1:2] + ["pad 80"] + self.frame(60) + ["ram %x 1 ff" % PAUSE, "pad 0"] + self.frame(61, hooked=False)
                              + self.down(6, 62) + self.press(A, 80) + self.frame(82))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 1 ff" % NO_DAMAGE, "write %x 1 0" % NO_DAMAGE])

    def test_infinite_lives_and_apples_write_back_a_loss(self):
        start = ["ram %x 1 33" % LIVES, "ram %x 2 3130" % APPLES]
        out = self.run_script(start + self.toggle(4) + self.frame(50) + ["ram %x 1 32" % LIVES] + self.frame(51) + self.frame(52, hooked=False, extra=["ram %x 4 %x" % (PALETTE, OTHER_PALETTE)])
                              + ["ram %x 1 31" % LIVES] + self.frame(53, hooked=False))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 1 33" % LIVES, "write %x 1 33" % LIVES], "a loss in the level and one after it (death and restart) are written back")
        out = self.run_script(start + self.toggle(5) + self.frame(50) + ["ram %x 2 3039" % APPLES] + self.frame(51) + ["ram %x 2 3132" % APPLES] + self.frame(52) + ["ram %x 2 3131" % APPLES] + self.frame(53))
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
        self.assertEqual(len(blob), 108)
        self.assertEqual(blob[100:104], ["00", "00", "00", "01"], "RUMBLE is on by default")
        out = self.run_script(["init", "load " + " ".join(blob), "save", "load 00", "load " + " ".join(["ff"] * 108)])
        self.assertEqual([l for l in out if l.startswith("state")][-1].split()[1:], blob)
        self.assertEqual([l for l in out if l.startswith("load")], ["load 0", "load 1", "load 1"])
        words = [blob[4 * i:4 * i + 4] for i in range(27)]
        self.assertEqual(words[18], ["00"] * 4, "saved in a level: not on the title")
        words[20] = ["00", "00", "00", "02"]   # a pending LEVEL SELECT start
        out = self.run_script(["init", "load " + " ".join(sum(words, []))])
        self.assertEqual([l for l in out if l.startswith("load")], ["load 1"], "a title operation outside the title menu is refused: the level script is written only from the title menu")
        words[20] = ["00"] * 4; words[18] = ["00", "00", "00", "01"]   # the title flag while a level is in play (never produced by a run)
        out = self.run_script(["init", "load " + " ".join(sum(words, []))])
        self.assertEqual([l for l in out if l.startswith("load")], ["load 1"], "the title menu and a level in play at once are refused")


    # ---------------------------------------------------------------------------------------------------------------- rumble (output.rumble, presentation only)
    @staticmethod
    def rumbles(out, mark="MARK"):
        return [l for l in out[out.index(mark):] if l.startswith("rumble")]

    def level_play(self, level=1):
        return ["init"] + self.world(level) + ["margin 64", "ram %x 1 5" % HEALTH, "ram %x 1 33" % LIVES] + self.frame(1) + self.frame(2)

    def test_rumble_follows_the_games_events(self):
        cases = (("a hit", ["ram %x 1 4" % HEALTH], "rumble 1 42000 60000 220"), ("a lost life (the health empties)", ["ram %x 1 0" % HEALTH], "rumble 1 65535 32000 700"),
                 ("a 1-up", ["ram %x 1 34" % LIVES], "rumble 1 12000 40000 160"), ("a health pickup", ["ram %x 1 6" % HEALTH], "rumble 1 0 26000 90"))
        for what, change, want in cases:
            out = self.run_script(self.level_play() + ["echo MARK"] + change + self.frame(3) + self.frame(4))
            self.assertEqual(self.rumbles(out), [want], what)
        out = self.run_script(self.level_play() + ["echo MARK"] + self.frame(3) + self.frame(4))
        self.assertEqual(self.rumbles(out), [], "nothing happens: nothing rumbles")
        out = self.run_script(self.level_play() + ["echo MARK", "ram %x 1 0" % HEALTH] + self.frame(3) + ["ram %x 1 32" % LIVES] + self.frame(20) + ["ram %x 1 5" % HEALTH] + self.frame(21))
        self.assertEqual(self.rumbles(out), ["rumble 1 65535 32000 700"], "one death, one rumble: the lives' own later decrement is the same death")
        out = self.run_script(self.level_play() + ["echo MARK", "ram %x 1 32" % LIVES] + self.frame(3) + self.frame(4))
        self.assertEqual(self.rumbles(out), ["rumble 1 65535 32000 700"], "a life lost without the health emptying (a fall) is a death too")
        out = self.run_script(self.level_play() + ["echo MARK"] + self.world(3) + ["ram %x 1 8" % HEALTH] + self.frame(3) + self.frame(4))
        self.assertEqual(self.rumbles(out), [], "another level (its start refills the health): not a pickup")

    def test_the_games_impact_sounds_rumble_and_its_other_sounds_do_not(self):
        table = {9: "10000 22000 90", 13: "0 12000 60", 16: "40000 14000 420", 29: "34000 16000 350", 60: "8000 16000 110", 67: "20000 12000 240", 75: "6000 20000 80",
                 76: "18000 9000 160", 77: "32000 12000 320", 83: "30000 10000 300", 101: "58000 30000 480"}
        for sound, motors in table.items():
            out = self.run_script(self.level_play() + ["echo MARK"] + self.frame(3, extra=["sfx %d" % sound]) + self.frame(4))
            self.assertEqual(self.rumbles(out), ["rumble 1 " + motors], sound)
        for sound in (0, 2, 3, 11, 12, 49, 110, 127, 128, 255):   # swings, throws, apple pickups, Aladdin's hurt sound (the hit is read from the health), voices; out of range
            out = self.run_script(self.level_play() + ["echo MARK"] + self.frame(3, extra=["sfx %d" % sound]) + self.frame(4))
            self.assertEqual(self.rumbles(out), [], sound)
        out = self.run_script(self.level_play() + ["echo MARK", "ram %x 1 4" % HEALTH] + self.frame(3, extra=["sfx 49", "sfx 9"]) + self.frame(4))
        self.assertEqual(self.rumbles(out), ["rumble 1 42000 60000 220"], "a hit and an enemy's puff in one frame: one rumble, the stronger")
        out = self.run_script(self.level_play() + ["echo MARK", "ram %x 1 4" % HEALTH] + self.frame(3) + self.frame(4, extra=["sfx 13"]) + self.frame(5, extra=["sfx 101"]))
        self.assertEqual(self.rumbles(out), ["rumble 1 42000 60000 220", "rumble 1 58000 30000 480"], "a weaker rumble never cuts a running stronger one; a stronger one does")
        out = self.run_script(self.level_play() + ["echo MARK"] + self.frame(3, extra=["sfx 9"]) + self.frame(30) + self.frame(31))
        self.assertEqual(self.rumbles(out), ["rumble 1 10000 22000 90"], "a sound rumbles once, at the frame end that follows it")

    def test_rumble_off_in_the_menu_silences_everything(self):
        out = self.run_script(self.toggle(2) + ["ram %x 1 5" % HEALTH] + self.frame(48) + ["echo MARK"] + self.frame(50, extra=["sfx 101"]) + ["ram %x 1 1" % HEALTH] + self.frame(51) + self.frame(52))
        self.assertEqual(self.rumbles(out), [], "RUMBLE OFF: neither a hit nor an impact sound rumbles")
        out = self.run_script(self.open_menu() + self.down(2, 4) + ["echo MARK"] + self.press(LEFT, 40) + self.press(RIGHT, 42))
        self.assertEqual(self.rumbles(out), ["rumble 1 22000 30000 90"], "switching it on buzzes once to confirm (off: nothing)")
        out = self.run_script(self.open_menu() + ["echo MARK"] + self.frame(10, hooked=False, extra=["sfx 101"]) + self.frame(11, hooked=False))
        self.assertEqual(self.rumbles(out), [], "the menu is open: nothing rumbles")

    def test_a_paused_game_does_not_rumble(self):
        out = self.run_script(self.level_play() + ["ram %x 1 4" % HEALTH] + self.frame(3) + ["echo MARK", "ram %x 1 ff" % PAUSE, "ram %x 1 1" % HEALTH] + self.frame(4) + self.frame(5))
        self.assertEqual(self.rumbles(out), ["rumble 1 0 0 0"], "the running hit is stopped and the paused change is not replayed")

    def test_the_rug_ride_beats_softly(self):
        out = self.run_script(["init"] + self.world(8, cam=5000, width_blocks=15000) + ["ram %x 1 5" % HEALTH, "ram %x 1 33" % LIVES, "echo MARK"] + sum((["echo F%d" % k] + self.frame(k) for k in range(1, 80)), []))
        at = []
        for i, l in enumerate(out):
            if l.startswith("F"): f = int(l[1:])
            elif l.startswith("rumble"): at.append((f, l))
        self.assertEqual([l for _, l in at], ["rumble 1 14000 3000 200"] * len(at))
        self.assertGreaterEqual(len(at), 3, at)
        self.assertEqual({b[0] - a[0] for a, b in zip(at, at[1:])}, {24}, "one soft beat every 24 frames")
        out = self.run_script(["init"] + self.world(1) + ["ram %x 1 5" % HEALTH, "ram %x 1 33" % LIVES, "echo MARK"] + sum((self.frame(k) for k in range(1, 50)), []))
        self.assertEqual(self.rumbles(out), [], "no beat outside the ride")

    def test_level_select_start_rumbles_on_the_levels_first_frame(self):
        steps = self.title(2) + ["echo MARK", "pad %x" % START] + self.title_frame(7, 0x5DA) + ["pad 0"]
        out = self.run_script(steps + self.world(1) + ["ram %x 1 5" % HEALTH, "ram %x 1 33" % LIVES] + self.frame(8) + self.frame(9))
        self.assertEqual(self.rumbles(out), ["rumble 1 36000 18000 260"])

    def test_no_rumble_capability_is_a_quiet_no(self):
        out = self.run_script(["norumble"] + self.level_play() + ["echo MARK", "ram %x 1 0" % HEALTH] + self.frame(3, extra=["sfx 101"]) + self.frame(4))
        self.assertEqual(self.rumbles(out), [])
        self.assertNotIn("FAULT", out)


@unittest.skipUnless(SDK, "set SEGARECOMP_SDK_DIR to the product's platforms directory")
class Placement(unittest.TestCase):
    """Every legal placement at 16:9 (39 px a side), an intermediate width (48) and 2:1 (64): every picture position of narrow and wide levels (both ends included), every streamed column the game
    can hold for it (b from (picture - 64) / 16 to picture / 16 + 3), against a brute-force reference written from the rules alone: the view inside the level and the extended window, the left margin
    at most 96 px, the right one at most 64, the legal offset nearest the centre, otherwise declined."""
    DRIVER = r"""
#include "provider.c"
#include <stdio.h>
int main(void) {
  static const int32_t margins[] = {39, 48, 64}, widths[] = {20, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 40, 64, 300};
  uint32_t i, j;
  for (i = 0U; i < sizeof margins / sizeof margins[0]; ++i)
    for (j = 0U; j < sizeof widths / sizeof widths[0]; ++j) {
      const int32_t m = margins[i], w = widths[j];
      int32_t pic, b, lo, hi, left;
      for (pic = -48; pic <= 16 * w + 48; ++pic) {
        if (w > 100 && pic > 700 && pic < 16 * w - 700 && pic % 13 != 0) continue;
        for (b = (pic - 64) / 16; b <= pic / 16 + 3; ++b) {
          stream_window(b, w, &lo, &hi);
          left = -1;
          if (place(m, pic, lo, hi, &left) != 0) left = -1;
          printf("%d %d %d %d %d\n", m, w, pic, b, left);
        }
      }
    }
  return 0;
}
"""

    def test_every_placement_against_the_reference(self):
        tmp = pathlib.Path(tempfile.mkdtemp())
        try:
            (tmp / "d.c").write_text(self.DRIVER)
            inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk"), "-I", str(PROJECT / "src"), "-I", str(PROJECT)]
            r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=7U", *inc,
                                "-o", str(tmp / "d"), str(tmp / "d.c"), str(PROJECT / "src/panels.c")], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)
            out = subprocess.run([str(tmp / "d")], capture_output=True, text=True, timeout=120).stdout.split("\n")
        finally:
            import shutil; shutil.rmtree(tmp, ignore_errors=True)
        rows = [tuple(map(int, l.split())) for l in out if l]
        self.assertGreater(len(rows), 100000)
        counts = {}
        for m, w, pic, b, left in rows:
            s = min(max(b - 4, 0), max(w - 32, 0)) if w >= 32 else 0
            lo, hi = max(16 * s, 0), min(16 * s + 512, 16 * w)
            legal = [x for x in range(0, 2 * m + 1) if x <= 96 and 2 * m - x <= 64 and pic - x >= lo and pic - x + 320 + 2 * m <= hi]
            want = min(legal, key=lambda x: (abs(x - m), x)) if legal else -1
            self.assertEqual(left, want, (m, w, pic, b))
            if left >= 0:
                self.assertTrue(0 <= pic - left and pic - left + 320 + 2 * m <= 16 * w, "inside the level")
                self.assertLessEqual(2 * m - left, 64, "right sprite limit")
                self.assertLessEqual(left, 96, "left sprite limit")
            if m == 64 and left >= 0: self.assertTrue(64 <= left <= 96, "2:1: centred or the picture right of centre (the right margin never above 64)")
            if 16 * w < 320 + 2 * m: self.assertEqual(left, -1, "narrower than the view")
            key = (m, "centred" if left == m else "moved" if left >= 0 else "declined")
            counts[key] = counts.get(key, 0) + 1
        self.assertTrue(counts.get((39, "moved")) and counts.get((39, "declined")) and counts.get((64, "declined")) and counts.get((64, "centred")), counts)


class PanelAsset(unittest.TestCase):
    """The authored side panels are a declared data asset (ABI minor 7), requested once and checked whole before any panel is drawn."""
    DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "src/panels.h"
#include "src/panels_data.h"
static uint8_t *blob; static uint32_t blob_n; static int requests;
static int serve(const char *path, const uint8_t **d, uint32_t *n) { ++requests; if (strcmp(path, "assets/panels.aldart") != 0) return SEGA_MOD_E_ASSET_UNDECLARED; if (blob == NULL) return SEGA_MOD_E_ASSET_MISSING; *d = blob; *n = blob_n; return SEGA_MOD_OK; }
static void mlog(const char *s, uint32_t n) { printf("log %.*s\n", (int)n, s); }
static int cram(const uint8_t c[128], unsigned i, uint8_t rgb[3]) { (void)c; rgb[0] = (uint8_t)i; rgb[1] = (uint8_t)(i * 2U); rgb[2] = (uint8_t)(i * 3U); return 0; }
static SegaGenesisFrameLine lines[224]; static uint8_t vram[65536]; static uint8_t buf[96 * 224 * 4];
static int hs(const uint8_t m[65536], const uint16_t r[24], unsigned p, unsigned l, int32_t *o) { (void)m; (void)r; (void)p; (void)l; *o = 0; return 0; }
static int vsc(const uint8_t m[80], const uint16_t r[24], unsigned p, unsigned l, int32_t *o) { (void)m; (void)r; (void)p; (void)l; *o = 0; return 0; }
int main(int argc, char **argv) {
  SegaGenesisFeatures f; SegaModHost h; SegaGenesisVdpHelpers vdp; SegaGenesisFrameView v; int32_t s; uint32_t ok = 1U, k;
  memset(&f, 0, sizeof f); memset(&h, 0, sizeof h); memset(&vdp, 0, sizeof vdp); memset(&v, 0, sizeof v);
  f.size = sizeof f; f.asset = serve; h.size = sizeof h; h.platform_features = &f; h.log = mlog; h.granted[0] = 1ULL << SEGA_MOD_CAP_HOST_LOG;
  vdp.size = sizeof vdp; vdp.cram_rgb = cram; v.size = sizeof v; v.width = 320U; v.height = 224U; v.side = 39U; v.vram = vram; v.lines = lines; v.line_count = 224U;
  if (argc > 1) { FILE *fp = fopen(argv[1], "rb"); if (fp != NULL) { blob = (uint8_t *)malloc(1u << 20); blob_n = (uint32_t)fread(blob, 1, 1u << 20, fp); fclose(fp); } }
  printf("before %u\n", aladdin_panels_left(&v, &vdp, 0, buf, 96U));
  for (k = 0U; k < 3U; ++k) printf("load %u\n", aladdin_panels_load(&h));
  for (s = 0; s < (int32_t)PANEL_SCENES; ++s) ok &= aladdin_panels_left(&v, &vdp, s, buf, 96U);
  printf("left %u requests %d\n", ok, requests);
  if (ok != 0U) {   /* a plain screen of the panel's own top-left colour: exactly that colour is left out, on every line of the panel */
    const uint8_t c = blob[((uint32_t)blob[12] << 24) + ((uint32_t)blob[13] << 16) + ((uint32_t)blob[14] << 8) + blob[15] + 1U]; uint32_t n[3], same = 0U;
    memset(vram, 0, sizeof vram); for (k = 0U; k < 224U; ++k) lines[k].registers[7] = c;
    vdp.read_hscroll = hs; vdp.read_vscroll = vsc;
    for (k = 0U; k < 3U; ++k) { uint32_t i; memset(buf, 0, sizeof buf); aladdin_panels_plain(&v, &vdp, k == 1U ? 1U : 0U); (void)aladdin_panels_left(&v, &vdp, 0, buf, 96U);
      for (n[k] = 0U, i = 0U; i < 96U * 224U; ++i) { n[k] += buf[4U * i + 3U] != 0U ? 1U : 0U; if (k == 0U) same += buf[4U * i + 3U] != 0U && buf[4U * i] == c ? 1U : 0U; } }
    printf("plain %d %d %d\n", n[0] == 39U * 224U, same > 0U && n[1] == n[0] - same, n[2] == n[0]);
  }
  printf("out-of-range %u %u\n", aladdin_panels_left(&v, &vdp, -1, buf, 96U), aladdin_panels_left(&v, &vdp, (int32_t)PANEL_SCENES, buf, 96U));
  return 0;
}
"""

    @classmethod
    def setUpClass(cls):
        if not SDK: raise unittest.SkipTest("SEGARECOMP_SDK_DIR not set")
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "d.c").write_text(cls.DRIVER)
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk"), "-I", str(PROJECT)]
        r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-Werror", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=7U", *inc,
                            "-o", str(cls.tmp / "d"), str(cls.tmp / "d.c"), str(PROJECT / "src/panels.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError(r.stderr)

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_with(self, data):
        args = [str(self.tmp / "d")]
        if data is not None:
            (self.tmp / "a.bin").write_bytes(data); args.append(str(self.tmp / "a.bin"))
        return subprocess.run(args, capture_output=True, text=True, timeout=60).stdout.split("\n")

    def test_the_asset_is_alp1_with_two_chunks_per_scene_tiling_the_file(self):
        blob = (PROJECT / "assets/panels.aldart").read_bytes()
        self.assertEqual(blob[:4], b"ALP1")
        self.assertEqual((int.from_bytes(blob[4:6], "big"), int.from_bytes(blob[6:8], "big"), int.from_bytes(blob[8:12], "big")), (64, 224, 10))
        spans = [(int.from_bytes(blob[12 + 8 * i:16 + 8 * i], "big"), int.from_bytes(blob[16 + 8 * i:20 + 8 * i], "big")) for i in range(20)]
        self.assertEqual(spans[0][0], 12 + 8 * 20)
        self.assertTrue(all(a[0] + a[1] == b[0] for a, b in zip(spans, spans[1:])) and spans[-1][0] + spans[-1][1] == len(blob), "the chunks tile the file to its end")
        for off, n in spans:
            self.assertEqual(n % 2, 0)
            self.assertEqual(sum(blob[off:off + n:2]), 64 * 224, "each chunk expands to exactly one 64 x 224 panel")
        self.assertIn("#define PANEL_ASSET_SIZE %dU" % len(blob), (PROJECT / "src/panels_data.h").read_text())

    def test_the_panels_come_from_the_asset_requested_once(self):
        out = self.run_with((PROJECT / "assets/panels.aldart").read_bytes())
        self.assertEqual(out[:4], ["before 0", "load 1", "load 1", "load 1"], "nothing is drawn before the asset is loaded")
        self.assertIn("left 1 requests 1", out)
        self.assertIn("out-of-range 0 0", out)
        self.assertIn("plain 1 1 1", out, "on a plain screen the line's colour is left to the frame, whose sprites walk there")
        self.assertFalse([l for l in out if l.startswith("log")])

    def test_a_missing_or_damaged_asset_draws_no_panel_and_is_reported_once(self):
        blob = (PROJECT / "assets/panels.aldart").read_bytes()
        bad_chunk = bytearray(blob); bad_chunk[12 + 8 * 13 + 4:12 + 8 * 13 + 8] = (len(blob)).to_bytes(4, "big")
        before_head = bytearray(blob); before_head[12:16] = (8).to_bytes(4, "big")
        for what, data, reason in (("missing", None, "the panel asset could not be loaded"), ("cut", blob[:-1], "the panel asset is not ALP1 with the expected header"),
                                   ("not ALP1", b"XLP1" + blob[4:], "the panel asset is not ALP1 with the expected header"), ("a chunk past the end", bytes(bad_chunk), "a chunk lies outside the panel asset"),
                                   ("a chunk inside the header", bytes(before_head), "a chunk lies outside the panel asset")):
            out = self.run_with(data)
            self.assertEqual([l for l in out if l.startswith("load")], ["load 0"] * 3, what)
            self.assertIn("left 0 requests 1", out, what)
            self.assertEqual([l for l in out if l.startswith("log")], ["log aladdin: side panels unavailable (%s)" % reason], what)


class Manifest(unittest.TestCase):
    @unittest.skipUnless(tomllib is not None, "Python 3.11+")
    def test_scene_table_matches_the_provider(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        ids = [s["id"] for s in m["scene"]]
        self.assertEqual(ids, ["stage-%02d" % i for i in range(1, 12)] + ["plain-screen", "screen"])
        for s in m["scene"]: self.assertEqual(s["components"], ["hud"] if s["id"] == "screen" else ["scenery", "hud", "actors"])
        src = (PROJECT / "src/provider.c").read_text()
        self.assertEqual(re.findall(r'"(stage-\d\d)"', src), ids[:11])
        table = re.search(r"stage_of_code\[LEVEL_CODES\] = \{([^}]*)\}", src).group(1)
        stage_of_code = [int(x.strip().rstrip("U")) for x in table.split(",")]
        self.assertEqual([stage_of_code[c] for c in ORDER], list(range(1, 12)))
        self.assertEqual(sorted(c for c, s in enumerate(stage_of_code) if s == 0), [2, 6])

    @unittest.skipUnless(tomllib is not None, "Python 3.11+")
    def test_declarations(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(m["geometry"]["aspect_max"], "2:1")
        self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "comfort", "dither_blending": "lines"})
        self.assertEqual(sorted(m["capabilities"]["required"]), ["frame.vdp", "frame.work_ram", "hook.function", "input.intercept", "input.read", "memory.read.m68k.work_ram", "memory.write.m68k.work_ram",
                                                           "overlay.rgba", "scenery.words", "state.mod"])
        self.assertEqual(sorted(m["capabilities"]["optional"]), ["host.log", "output.rumble"], "rumble and the panel diagnostics are optional")
        self.assertEqual(m["abi"], {"native": 2, "minor": 7})
        self.assertEqual(m["state"]["schema"], 3)
        self.assertEqual([(s["kind"], s["path"]) for s in m["source"] if s["kind"] == "asset"], [("asset", "assets/panels.aldart")])
        self.assertEqual([(x["offset"], x["length"], x["access"]) for x in m["memory"]],
                         [(0x7DB0, 0x70, "read"), (NO_DAMAGE, 1, "read-write"), (LEVEL, 1, "read-write"), (LIVES, 1, "read-write"), (T_SWORD_X, 2, "read"), (T_SWORD_Y, 2, "read-write"),
                          (APPLES, 2, "read-write"), (HEALTH, 1, "read-write"), (HEALTH + 1, 1, "read"), (T_CURSOR, 2, "read-write"), (T_COUNT, 2, "read-write"), (T_SCREEN, 1, "read"),
                          (PAUSE, 1, "read"), (SCRIPT, 4, "read-write")])
        self.assertEqual([(h["id"], h["symbol"], h["mode"], h.get("reads", [])) for h in m["hook"]], [("sfx-note", "sfx_note", "before", ["d0"]), ("stream-dispatch", "stream_dispatch", "before", [])],
                         "hook ids in id order: 0 sfx-note, 1 stream-dispatch (the provider's hook_id)")
        self.assertEqual(m["build"]["header_repair"], "genesis-checksum")
        syms = {s["name"]: int(s["address"], 16) for s in m["symbol"]}
        self.assertEqual(syms, {"plane_fill": 0x1AA81A, "stream_bottom": 0x1AB55A, "stream_dispatch": 0x1AAA2A, "stream_left": 0x1AB34E, "stream_right": 0x1AB44C, "stream_top": 0x1AB66C,
                                "activate_left": 0x1AE3FC, "activate_right": 0x1AE406, "activate_top": 0x1AE47E, "activate_bottom": 0x1AE488,
                                "gems_open": 0x1E57AC, "gems_start": 0x1E589A, "gems_start_body": 0x1E58A2, "sfx_note": 0x7F80})
        for s in m["symbol"]: self.assertEqual(s["provenance"], "verified")
        src = (PROJECT / "src/provider.c").read_text()
        spans = [(x["offset"], x["offset"] + x["length"]) for x in m["memory"]]
        for name, off in re.findall(r"#define (\w+) 0x([7-9A-F][0-9A-F]{3})U", src):   # COPY_*: read only from the frame's work-RAM copy (frame.work_ram), never through host->read
            if not name.startswith("COPY_"): self.assertTrue(any(a <= int(off, 16) < b for a, b in spans), off)
        self.assertEqual(sorted(re.findall(r"#define (COPY_\w+)", src)), ["COPY_MAP_ROWS", "COPY_STREAM_B"])
        for name in ("COPY_MAP_ROWS", "COPY_STREAM_B"):   # used with the copy only
            for use in re.findall(r"[^\n]*\b%s\b[^\n]*" % name, src.split("#include", 1)[1]):
                if not use.startswith("#define"): self.assertNotIn("rd(h", use, use)
        self.assertIn("#define PAUSE_FLAG 0xF158U", src)
        self.assertIn("#define HEALTH 0xEFFAU", src)


ORG_NAMES = {"hook_left", "hook_right", "hook_top", "hook_bottom", "hook_start", "hook_fill", "extras_cols", "extras_row", "draw_col", "draw_span", "extras_step", "hud_hide",
             "act_left", "act_right", "act_top", "act_bottom", "act_col", "act_row", "sfx_start", "sfx_note"}


class Edits(unittest.TestCase):
    def lines(self):
        return [l.split() for l in (PROJECT / "edits/aladdin.edits").read_text().splitlines() if l.strip() and not l.startswith("#")]

    def test_seven_call_sites_become_jsr_abs_w_into_the_hooks_and_one_window_word(self):
        lines = self.lines()
        self.assertEqual(len(lines), 16)
        self.assertEqual(lines[-1], ["usa", "bytes", "0x001e589a", "4eb9001e57ac", "4ef87f004e71"])   # the sound start's JSR.L gems_open -> JMP sfx_start.w + NOP
        self.assertEqual(lines[-2], ["usa", "bytes", "0x001aba0a", "45f900ff7e40", "4eb87a004e71"])   # LEA $FF7E40,A2 -> JSR hud_hide.w + NOP
        lines = lines[:-2]
        # the object update's removal bounds (ADDI.W #imm immediates): camera x - 0x50 .. + 0x190 become - 0x90 .. + 0x1D0
        self.assertEqual(lines[-3:-1], [["usa", "u16", "0x001adebc", "0x0050", "0x0090"], ["usa", "u16", "0x001adece", "0x0190", "0x01d0"]])
        calls = [l for l in lines if l[1] == "bytes"]
        self.assertEqual(len(calls), 11)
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
        self.assertEqual(targets, {0x7000: {0x1AB34E}, 0x7100: {0x1AB44C}, 0x7200: {0x1AB66C}, 0x7300: {0x1AB55A}, 0x7400: {0x1AB66C}, 0x7480: {0x1AA81A},
                                   0x7B00: {0x1AE3FC}, 0x7B80: {0x1AE406}, 0x7C00: {0x1AE47E}, 0x7C80: {0x1AE488}})   # the stream routines' activation calls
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
        # the activation routines replace the game's four activation calls and fall back to them where the game has no block map (the rug ride)
        self.assertEqual({k: orgs[k] for k in ("act_left", "act_right", "act_top", "act_bottom")}, {"act_left": 0x7B00, "act_right": 0x7B80, "act_top": 0x7C00, "act_bottom": 0x7C80})
        for act, routine in (("act_left", "activate_left"), ("act_right", "activate_right"), ("act_top", "activate_top"), ("act_bottom", "activate_bottom")):
            body = asm.split(act + ":\n", 1)[1].split("\norg ", 1)[0]
            self.assertTrue(body.startswith("  cmpi.w #1024,0xff7db6\n"), act)
            self.assertIn("jmp @" + routine, body, act)
        # the sound start: sfx_note (one RTS, the hook's site) gets the effect's number in d0, then the replaced call and the routine's own next steps run unchanged
        self.assertEqual((orgs["sfx_start"], orgs["sfx_note"]), (0x7F00, 0x7F80))
        self.assertEqual(asm.split("sfx_start:\n", 1)[1].split("\norg ", 1)[0], "  move.l 4(sp),d0\n  jsr sfx_note\n  jsr @gems_open\n  moveq #16,d0\n  jmp @gems_start_body")
        self.assertEqual(asm.split("sfx_note:\n", 1)[1], "  rts\n")
        self.assertIn("  moveq #-4,d7\n", asm.split("act_left:", 1)[1].split("\norg ", 1)[0])
        self.assertIn("  moveq #26,d7\n", asm.split("act_right:", 1)[1].split("\norg ", 1)[0])
        # absolute stores: none into the ROM; into game RAM only the four position words the game's own activation writes, and only by the activation routines
        act_words = {"0xff7db0", "0xff7db2", "0xfff150", "0xfff152"}
        block = None
        for line in asm.splitlines():
            m = re.match(r"^(\w+):$", line)
            if m and m.group(1) in ORG_NAMES: block = m.group(1)
            if line.strip().startswith("move") and "," in line:
                dst = line.split(",")[-1].strip()
                if re.match(r"^0x[0-9a-f]+$", dst):
                    self.assertIn(dst, act_words, line)
                    self.assertTrue(block and block.startswith("act_"), line)


if __name__ == "__main__":
    unittest.main()
