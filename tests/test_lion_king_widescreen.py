"""The Lion King Widescreen (patches/genesis/the-lion-king/widescreen): the provider's contract on FABRICATED work RAM and VRAM (no ROM, no game data), through the mock ABI 2 host of
test_castle_provider.py (declared ranges enforced), extended with the ABI 2 minor 2 per-row generic scenery call and the minor 1 exact-frame view, VDP helpers and bitmap layers (the relocated HUD,
the pause menu, the title row); the typed ROM edits, the generated guest assembly and the manifest.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, re, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "scripts"))
import test_castle_provider as P

ROOT = P.ROOT
PROJECT = ROOT / "patches/genesis/the-lion-king/widescreen"
SDK, CC = P.SDK, P.CC
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Lion King tests would be skipped")

PAUSE, CAM_OBJ, LEVEL, LOOP, STRIDE = 0x000C, 0xCD36, 0xCCCE, 0xCCFE, 0xCD1E
LIVES, HEALTH, HEALTH_MAX = 0xCCEE, 0xCCF6, 0xCCF8
T_CURSOR, T_ANIM, T_COUNT, T_LEVEL = 0xFE12, 0xFE16, 0xFE9C, 0xF289
OBJ = 0x944E                       # a fabricated camera object address inside the object pool
CAM_HANDLER = 0x0008B7EE
MENU = "4 1 0 0 208 136 3"   # the menu layer: anchor, reference, offset, size, z (its index follows the declaration order)
UP, DOWN, LEFT, RIGHT, B, C, A, START = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
SAT = 0xF800                       # register 5 = 0x7C


def layers(out):
    """the declared bitmap layers without their index"""
    return [" ".join(l.split()[2:]) for l in out if l.startswith("lbitmap")]


def sx(v):
    """a 10-bit VDP scroll value, sign-extended as the host's helper reads it"""
    v &= 0x3FF
    return v - 1024 if v >= 512 else v
PLANE_B = 0xC000                   # register 4 = 6

HARNESS = P.HARNESS.replace(
    "static void commit(void)",
    "static int a_generic(uint32_t plane, const uint8_t *mask, uint32_t rows, uint32_t bytes) {\n"
    "  uint32_t i; if (mask == NULL || plane > 1U || rows == 0U || rows > 448U || bytes != (rows + 7U) / 8U) { printf(\"BAD-GENERIC\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  if ((rows & 7U) != 0U && (mask[bytes - 1U] >> (rows & 7U)) != 0U) { printf(\"BAD-GENERIC\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"generic %u %u\", plane, rows); for (i = 0; i < bytes; ++i) printf(\" %02x\", mask[i]); printf(\"\\n\"); return 0; }\n"
    "static uint8_t vram[65536]; static SegaGenesisFrameLine lines[224]; static SegaGenesisFrameView view; static SegaGenesisVdpHelpers vdph; static int frame_on;\n"
    "static int32_t hscroll_a, hscroll_b, vscroll_b, still_b = 224;\n"
    "static int h_hscroll(const uint8_t v[65536], const uint16_t r[24], unsigned plane, unsigned line, int32_t *out) { (void)v; (void)r; *out = plane == 0U ? hscroll_a : (int32_t)line < still_b ? hscroll_b : 0; return 0; }\n"
    "static int h_vscroll(const uint8_t vs[80], const uint16_t r[24], unsigned plane, unsigned col, int32_t *out) { (void)vs; (void)r; (void)col; *out = plane == 1U ? vscroll_b : 0; return 0; }\n"
    "static int h_percol(const uint16_t r[24]) { (void)r; return 0; }\n"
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
    "  if (strcmp(path, \"assets/art.lkart\") != 0) return SEGA_MOD_E_ASSET_UNDECLARED; if (asset_data == NULL) return SEGA_MOD_E_ASSET_MISSING; *d = asset_data; *n = asset_size; return SEGA_MOD_OK; }\n"
    "static int a_rumble(uint32_t port, uint32_t low, uint32_t high, uint32_t ms) { if (port != 1U || low > 65535U || high > 65535U || ms > 2000U) { printf(\"BAD-RUMBLE\\n\"); return SEGA_MOD_E_RANGE; } printf(\"rumble %u %u %u %u\\n\", port, low, high, ms); return SEGA_MOD_OK; }\n"
    "static void commit(void)", 1).replace(
    "api.scenery_window = a_window;", "api.scenery_window = a_window; api.scenery_generic_rows = a_generic; api.overlay_layer_bitmap = a_lbitmap; api.overlay_bitmap = a_bitmap;\n"
    "  view.size = sizeof view; view.width = 320U; view.height = 224U; view.vram = vram; view.lines = lines; view.line_count = 224U; view.work_ram = ram; vdph.size = sizeof vdph; vdph.cram_rgb = h_cram; vdph.read_hscroll = h_hscroll; vdph.read_vscroll = h_vscroll; vdph.vscroll_is_per_column = h_percol; features.vdp = &vdph; features.asset = a_asset; features.rumble = a_rumble;\n  { unsigned k; for (k = 0; k < 224U; ++k) lines[k].registers[1] = 0x64U; }", 1).replace(
    "char line[256];", "char line[1024];", 1).replace("uint8_t blob[64];", "uint8_t blob[128];", 1).replace(
    "p->phase(state, &host);", "features.frame = host.phase == SEGA_MOD_PHASE_RENDER && frame_on ? &view : NULL; p->phase(state, &host);", 1).replace(
    "    else if (sscanf(line, \"pad2 %x\", &a) == 1) pad2 = a;",
    "    else if (sscanf(line, \"vram %x %u %x\", &a, &b, &c) == 3) { unsigned k; for (k = 0; k < b; ++k) vram[(a + k) & 0xFFFFU] = (uint8_t)(c >> (8U * (b - 1U - k))); }\n"
    "    else if (sscanf(line, \"cram %u %x\", &a, &b) == 2) { unsigned k; for (k = 0; k < 224U; ++k) { lines[k].cram[a * 2U] = (uint8_t)(b >> 8); lines[k].cram[a * 2U + 1U] = (uint8_t)b; } }\n"
    "    else if (sscanf(line, \"stillb %d\", (int *)&still_b) == 1) { frame_on = 1; }\n"
    "    else if (sscanf(line, \"hscrollb %d\", (int *)&a) == 1) { hscroll_b = (int32_t)(int)a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"vscrollb %d\", (int *)&a) == 1) { vscroll_b = (int32_t)(int)a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"hscroll %d\", (int *)&a) == 1) { hscroll_a = (int32_t)(int)a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"width %u\", &a) == 1) { view.width = a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"reg %u %x\", &a, &b) == 2 && a < 24U) { unsigned k; for (k = 0; k < 224U; ++k) lines[k].registers[a] = (uint16_t)b; frame_on = 1; }\n"
    "    else if (sscanf(line, \"pad2 %x\", &a) == 1) pad2 = a;", 1).replace(
    "    else if (sscanf(line, \"pad2 %x\", &a) == 1) pad2 = a;",
    "    else if (strncmp(line, \"asset \", 6) == 0) { FILE *f; line[strcspn(line, \"\\n\")] = 0; f = fopen(line + 6, \"rb\"); free(asset_data); asset_data = NULL; asset_size = 0U;\n"
    "      if (f != NULL) { asset_data = (uint8_t *)malloc(1u << 20); if (asset_data != NULL) asset_size = (uint32_t)fread(asset_data, 1, 1u << 20, f); fclose(f); } }\n"
    "    else if (strncmp(line, \"noasset\", 7) == 0) { free(asset_data); asset_data = NULL; asset_size = 0U; }\n"
    "    else if (strncmp(line, \"grantlog\", 8) == 0) host.granted[0] |= 1ULL << SEGA_MOD_CAP_HOST_LOG;\n"
    "    else if (sscanf(line, \"pad2 %x\", &a) == 1) pad2 = a;", 1)
assert "a_asset" in HARNESS and "asset " in HARNESS
assert "a_lbitmap;" in HARNESS and "features.frame = " in HARNESS and "hscrollb" in HARNESS


@unittest.skipUnless(SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")
class Provider(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(HARNESS)
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk"), "-I", str(PROJECT)]
        defs = ["-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=7U"]
        r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", *defs, *inc, "-c", "-o", str(cls.tmp / "provider.o"), str(PROJECT / "src/provider.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the provider does not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, lines):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        head = ["range %x %d %d" % (x["offset"], x["length"], 1 if x["access"] in ("write", "read-write") else 0) for x in m["memory"]] + ["asset " + str(PROJECT / "assets/art.lkart")]
        r = subprocess.run([str(self.tmp / "t")], input="\n".join(head + lines) + "\n", capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertNotIn("FAULT", r.stdout)
        self.assertNotIn("BAD-", r.stdout)
        return r.stdout.splitlines()

    @staticmethod
    def world(level=1, cam=600, stride=200, loop=0, handler=CAM_HANDLER, obj=OBJ):
        return ["ram %x 2 %x" % (CAM_OBJ, obj), "ram %x 4 %x" % (obj + 4, handler), "ram %x 2 %x" % (obj + 8, cam & 0xFFFF), "ram %x 2 %x" % (LEVEL, level),
                "ram %x 2 %x" % (LOOP, loop), "ram %x 2 %x" % (STRIDE, stride)]

    @staticmethod
    def frame(k, extra=()):
        return ["frame %d" % k, "phase input", "phase post-input"] + list(extra) + ["phase frame-end", "phase render"]

    def frames(self, world, n=2, margin=39):
        lines = ["init"] + list(world) + (["margin %d" % margin] if margin else [])
        for k in range(n): lines += self.frame(k + 1)
        return lines

    @staticmethod
    def declared(out):
        return [l for l in out if l.startswith(("scene", "generic", "view_left", "window"))]

    # ---- the levels ----
    def test_every_wide_level_is_declared_while_its_camera_runs(self):
        for level in (1, 2, 3, 5, 6, 7, 8, 9, 10):
            out = self.run_script(self.frames(self.world(level)))
            self.assertIn("scene stage-%02d" % level, out, level)

    def test_a_looping_section_keeps_the_view_centred(self):
        # the injected column step fills the margins of a looping section too: the provider treats it like any other part of the level
        out = self.run_script(self.frames(self.world(2, cam=1900, stride=800, loop=1888)))
        self.assertIn("scene stage-02", out)
        self.assertIn("view_left 39 39", out)

    def test_the_stampede_the_bonus_games_and_other_screens_declare_nothing(self):
        for level in (0, 4, 11, 12, 13, 14, 15):
            self.assertFalse(self.declared(self.run_script(self.frames(self.world(level)))), level)
        self.assertFalse(self.declared(self.run_script(self.frames(self.world(1, handler=0x0008B7F2)))), "another handler: not the camera")
        self.assertFalse(self.declared(self.run_script(self.frames(self.world(1, obj=0x0100)))), "a pointer outside the object pool")
        self.assertFalse(self.declared(self.run_script(self.frames(self.world(1, stride=39)))), "a map narrower than the picture")

    def test_plane_a_is_answered_by_its_own_words_and_plane_b_too_where_the_backdrop_tiles(self):
        mask = " ".join(["ff"] * 28)
        out = self.run_script(self.frames(self.world(2)))
        self.assertIn("generic 0 224 " + mask, out)
        self.assertIn("generic 1 224 " + mask, out)
        self.assertFalse([l for l in out if l.startswith("window")])

    def test_the_view_is_centred_inside_the_level_and_clamped_at_its_ends(self):
        width = 200 * 8
        for margin in (39, 64):
            view_w = 320 + 2 * margin
            for cam in (600, 0, 20, width - 320, width - 330):
                vl = min(max(cam - margin, 0), width - view_w)
                want = min(max(cam - vl, 0), 2 * margin)
                out = self.run_script(self.frames(self.world(2, cam=cam), margin=margin))
                self.assertIn("view_left %d %d" % (want, margin), out, (cam, margin))

    def test_the_placement_follows_the_frames_plane_a_scroll(self):
        # 1600 px level, camera word 1160, margin 39 (view 398): the frame's own scroll (a 10-bit value) is the picture actually shown when within 32 px of the camera word
        for offset, pic in ((0, 1160), (6, 1166), (-20, 1140), (40, 1160)):
            vl = min(max(pic - 39, 0), 1600 - 398)
            out = self.run_script(["init", "hscroll %d" % sx(-(1160 + offset))] + self.world(2, cam=1160) + ["margin 39"] + self.frame(1) + self.frame(2))
            self.assertIn("view_left %d 39" % (pic - vl), out, offset)

    def test_nothing_is_declared_or_drawn_while_the_display_is_off(self):
        out = self.run_script(["init", "reg 1 24"] + self.world(2) + ["margin 39"] + self.sat(self.HUD) + self.frame(1) + self.frame(2))
        self.assertFalse(self.declared(out) + [l for l in out if l.startswith("lbitmap")])
        out = self.run_script(["init", "reg 1 64"] + self.world(2) + ["margin 39"] + self.sat(self.HUD) + self.frame(1) + self.frame(2))
        self.assertTrue(self.declared(out) and [l for l in out if l.startswith("lbitmap")])

    def test_no_placement_without_a_margin_and_reset_clears(self):
        out = self.run_script(self.frames(self.world(2), margin=0))
        self.assertIn("scene stage-02", out)
        self.assertFalse([l for l in out if l.startswith("view_left")])
        out = self.run_script(["init"] + self.world(2) + ["margin 39"] + self.frame(1) + ["phase reset", "phase render"])
        self.assertEqual(sum(1 for l in out if l == "scene stage-02"), 1)

    def test_no_guest_write_and_no_input_change_by_default(self):
        out = self.run_script(self.frames(self.world(1), n=3) + ["pad 1234"] + self.frame(4) + ["pad 0", "ram %x 2 1" % LIVES, "ram %x 2 1" % HEALTH] + self.frame(5))
        self.assertFalse([l for l in out if l.startswith(("write", "setpad"))])

    # ---- the backdrop beyond its panorama ----
    @staticmethod
    def backdrop():
        """plane B 64 x 32 at 0xC000 (register 4 = 6, register 16 = 1): word = 0x1000 | (row << 6) | column, so every cell is distinct"""
        out = ["reg 4 6", "reg 16 1"]
        for r in range(32):
            for c in range(64): out.append("vram %x 2 %x" % (PLANE_B + 2 * (r * 64 + c), 0x1000 | (r << 6) | c))
        return out

    def windows(self, level, cam, hsb, margin=39, vsb=0):
        out = self.run_script(["init"] + self.backdrop() + ["hscroll %d" % sx(-cam), "hscrollb %d" % hsb, "vscrollb %d" % vsb] + self.world(level, cam=cam) + ["margin %d" % margin] + self.frame(1) + ["echo MARK"] + self.frame(2))
        out = out[out.index("MARK"):]
        wins = [l.split() for l in out if l.startswith("window 1")]
        return out, [(int(w[2]), int(w[3]), int(w[4]), int(w[5]), [int(x, 16) for x in w[6:]]) for w in wins]

    def test_level_1_mirrors_its_panorama_beyond_the_planes_ends(self):
        out, wins = self.windows(1, 0, 0)   # the panorama's left end: the left margin is beyond it
        self.assertNotIn("generic 1 224 " + " ".join(["ff"] * 28), out)
        self.assertEqual(len(wins), 1, "the camera at the level's left end: the picture is at the view's left edge, only a right window")
        out, wins = self.windows(1, 600, 0)
        self.assertEqual(len(wins), 2)
        (x0, y0, cols, rows, words), right = wins
        self.assertEqual((x0, y0, rows), (-5, 0, 28))
        for c in range(cols):
            for r in range(rows):
                cell, word = x0 + c, words[r * cols + c]
                src = -1 - cell if cell < 0 else cell
                self.assertEqual(word, (0x1000 | (r << 6) | src) ^ (0x0800 if cell < 0 else 0), (cell, r))
        x0, y0, cols, rows, words = right
        self.assertEqual((x0, cols), (40, 5))
        self.assertEqual(words[0], 0x1000 | 40)
        out, wins = self.windows(1, 600, -460)   # the panorama's right end: plane x 460 + 320 + 39 is beyond 512
        x0, y0, cols, rows, words = wins[1]
        self.assertEqual(x0, 97)
        for c in range(cols):
            cell = x0 + c
            self.assertEqual(words[c], (0x1000 | (127 - cell) | 0x0800) if cell >= 64 else (0x1000 | cell), cell)

    def test_level_5_mirrors_only_its_sunset_rows(self):
        out, wins = self.windows(5, 600, 0)
        (x0, y0, cols, rows, words), right = wins
        self.assertEqual(right[0], 40)
        for r in range(rows):
            word = right[4][r * right[2] + 0]   # plane cell 40: beyond the 320-pixel sunset
            want = (0x1000 | (r << 6) | 39 | 0x0800) if r * 8 < 152 else (0x1000 | (r << 6) | 40)
            self.assertEqual(word, want, r)

    def test_a_window_beyond_the_limits_falls_back_to_the_planes_own_words(self):
        out = self.run_script(["init"] + self.backdrop() + ["hscroll -600", "hscrollb 0", "vscrollb 0", "width 256"] + self.world(1, cam=600) + ["margin 39"] + self.frame(1) + self.frame(2))
        self.assertIn("generic 1 224 " + " ".join(["ff"] * 28), out, "not a 320-pixel picture: the plane's own words")

    # ---- the HUD: pieces found in the frame's sprite table, corner layers ----
    @staticmethod
    def sat(entries):
        """entries: (screen x, screen y, cells w, cells h, attribute word, moved by hook_piece)"""
        out = ["reg 5 7c", "cram 1 a0b0"]
        for i, (x, y, w, h, attr, moved) in enumerate(entries):
            link = i + 1 if i + 1 < len(entries) else 0
            e = SAT + 8 * i
            out += ["vram %x 2 %x" % (e, y + 128 + (0x100 if moved else 0)), "vram %x 2 %x" % (e + 2, (((w - 1) << 2 | (h - 1)) << 8) | link),
                    "vram %x 2 %x" % (e + 4, attr), "vram %x 2 %x" % (e + 6, x + 128)]
            for t in range(w * h):
                for k in range(8): out.append("vram %x 4 11111111" % (((attr & 0x7FF) + t) * 32 + 4 * k))
        return out

    HUD = [(21, 16, 1, 2, 0x86B6, True), (24, 16, 4, 2, 0x86B8, True), (22, 194, 3, 3, 0x86A2, True), (48, 200, 2, 2, 0x86B2, True), (277, 16, 1, 2, 0x868A, True), (280, 16, 4, 2, 0x868C, True)]

    def hud_out(self, entries, extra=(), level=2):
        out = self.run_script(["init"] + self.world(level) + ["margin 64"] + self.sat(entries) + list(extra) + self.frame(1))
        return [l for l in out if l.startswith(("lbitmap", "bitmap", "target"))]

    def test_the_hud_is_drawn_at_the_corners_of_the_presentation(self):
        out = self.hud_out(self.HUD)
        layers = [l for l in out if l.startswith("lbitmap")]
        self.assertEqual(layers, ["lbitmap 1 0 1 0 0 128 64 1", "lbitmap 2 2 1 0 0 128 64 1", "lbitmap 3 6 1 0 0 128 64 1"])
        bitmaps = [l.split() for l in out if l.startswith("bitmap")]
        # every opaque pixel of the pieces, nothing else: a 1x2 piece and a 4x2 piece overlapping by 5 columns at the top (8x16 + 32x16 - 5x16), a 3x3 and a 2x2 piece at the bottom
        self.assertEqual([int(b[5]) for b in bitmaps], [560, 560, 24 * 24 + 16 * 16])

    def test_only_moved_hud_pieces_of_the_hud_patterns_are_drawn(self):
        self.assertFalse(self.hud_out([(21, 16, 1, 2, 0x86B6, False), (40, 40, 2, 2, 0xA6B6, True), (40, 40, 2, 2, 0x8600, True), (40, 40, 1, 1, 0x86D0, True)]))

    def test_a_256_pixel_picture_keeps_the_right_hand_hud_inset_from_its_own_edge(self):
        out = self.hud_out([(219, 16, 4, 2, 0x868C, True)], extra=["width 256"], level=4)
        self.assertEqual(layers(out)[0], "2 1 0 0 128 64 1")
        bitmaps = [l.split() for l in out if l.startswith("bitmap")]
        self.assertEqual(int(bitmaps[0][5]), 32 * 16, "the whole piece fits the rectangle ending at the 256-pixel edge")

    def test_classic_and_off_layouts(self):
        menu = self.open_menu() + self.press(DOWN, 20) + self.press(RIGHT, 22)   # HUD: WIDE -> CLASSIC
        out = self.run_script(menu + ["ram %x 1 0" % PAUSE] + self.sat(self.HUD) + self.frame(30))
        self.assertIn("lbitmap 1 0 0 0 0 128 64 1", out)
        out = self.run_script(menu + self.press(RIGHT, 24) + ["ram %x 1 0" % PAUSE] + self.sat(self.HUD) + ["echo MARK"] + self.frame(30))
        self.assertFalse([l for l in out[out.index("MARK"):] if l.startswith("lbitmap")], "OFF")

    # ---- the pause menu ----
    def press(self, button, k):
        return ["pad %x" % button] + self.frame(k) + ["pad 0"] + self.frame(k + 1)

    def open_menu(self, level=2):
        return ["init", "reg 5 7c"] + self.world(level) + ["margin 64", "ram %x 2 2" % HEALTH, "ram %x 2 4" % HEALTH_MAX, "ram %x 2 3" % LIVES] + self.frame(1) + ["pad 80"] + self.frame(2) + ["ram %x 1 ff" % PAUSE, "pad 0"] + self.frame(3)

    def test_start_in_a_level_opens_the_menu_once_the_game_pauses(self):
        out = self.run_script(self.open_menu())
        self.assertFalse([l for l in out if l.startswith("setpad")], "the game receives its own Start")
        self.assertIn(MENU, layers(out))
        out = self.run_script(["init", "reg 5 7c"] + self.world(2) + ["margin 64"] + self.frame(1) + ["pad 80"] + self.frame(2) + ["pad 0"] + self.frame(3) + self.frame(4))
        self.assertNotIn(MENU, layers(out), "no pause flag: no menu")
        out = self.run_script(["init", "reg 5 7c"] + self.world(0) + ["margin 64"] + self.frame(1) + ["pad 80"] + self.frame(2) + ["ram %x 1 ff" % PAUSE, "pad 0"] + self.frame(3))
        self.assertNotIn(MENU, layers(out), "outside a level: no menu")

    def test_the_menu_works_in_the_stampede_and_the_bonus_games(self):
        for level in (4, 11):
            self.assertIn(MENU, layers(self.run_script(self.open_menu(level))), level)

    def test_the_menu_takes_the_pad_and_resumes_with_the_games_own_start(self):
        out = self.run_script(self.open_menu() + ["pad %x" % (DOWN | A)] + self.frame(4) + ["pad %x" % (A | B)] + self.frame(5) + ["pad %x" % A] + self.frame(6))
        pads = [l for l in out if l.startswith("setpad")]
        self.assertEqual(pads, ["setpad 1 0", "setpad 1 80", "setpad 1 0"], "menu input is hidden, B resumes with one Start, A held at the resume stays hidden")

    def test_the_menu_closes_when_the_game_unpauses(self):
        out = self.run_script(self.open_menu() + ["ram %x 1 0" % PAUSE] + self.frame(4) + self.frame(5))
        self.assertEqual(sum(1 for l in layers(out) if l == MENU), 1)

    def down(self, n, k):
        out = []
        for i in range(n): out += self.press(DOWN, k + 2 * i)
        return out

    def toggle(self, item, k=4):
        """open the menu, move to `item`, choose it with A and resume (the game unpauses)"""
        return self.open_menu() + self.down(item, k) + self.press(A, 40) + self.press(START, 42) + ["ram %x 1 0" % PAUSE]

    def test_refill_health_writes_only_the_health_and_never_revives(self):
        refill = self.down(5, 4) + self.press(A, 40)
        out = self.run_script(self.open_menu() + refill)
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 2 4" % HEALTH])
        for hp in (0, 4):
            out = self.run_script(self.open_menu() + ["ram %x 2 %x" % (HEALTH, hp)] + refill)
            self.assertFalse([l for l in out if l.startswith("write")], hp)

    def test_invincible_holds_the_health_at_its_maximum(self):
        out = self.run_script(self.toggle(4) + ["echo MARK"] + self.frame(50) + ["ram %x 2 3" % HEALTH] + self.frame(51) + ["ram %x 2 0" % HEALTH] + self.frame(52))
        self.assertEqual([l for l in out[out.index("MARK"):] if l.startswith("write")], ["write %x 2 4" % HEALTH], "a hit is written back; an empty health is never revived")

    def test_infinite_lives_writes_back_a_loss(self):
        out = self.run_script(self.toggle(3) + ["echo MARK"] + self.frame(50) + ["ram %x 2 2" % LIVES] + self.frame(51) + self.world(0) + ["ram %x 2 1" % LIVES] + self.frame(52))
        self.assertEqual([l for l in out[out.index("MARK"):] if l.startswith("write")], ["write %x 2 3" % LIVES, "write %x 2 3" % LIVES], "a loss in the level and one after it (death screen) are written back")
        out = self.run_script(self.frames(self.world(2), n=2) + ["ram %x 2 0" % LIVES] + self.frame(5))
        self.assertFalse([l for l in out if l.startswith("write")], "off by default")

    def test_the_hud_stays_while_the_menu_is_open(self):
        out = self.run_script(self.open_menu() + self.sat(self.HUD) + self.frame(4))
        layers = [l for l in out if l.startswith("lbitmap")][-4:]
        self.assertEqual(layers, ["lbitmap 1 0 1 0 0 128 64 1", "lbitmap 2 2 1 0 0 128 64 1", "lbitmap 3 6 1 0 0 128 64 1", "lbitmap 4 " + MENU])
        self.assertLessEqual(3 * 128 * 64 + 208 * 136, 65536, "the layers' shared pixel budget")

    def test_state_roundtrip_and_refused_loads(self):
        out = self.run_script(self.open_menu() + self.press(DOWN, 4) + self.press(RIGHT, 6) + ["save"])
        blob = [l for l in out if l.startswith("state")][-1].split()[1:]
        self.assertEqual(len(blob), 72)
        self.assertEqual(blob[68:], ["00", "00", "00", "01"], "RUMBLE is on by default (the last word)")
        out = self.run_script(["init", "load " + " ".join(blob), "save", "load 00", "load " + " ".join(["ff"] * 72)])
        self.assertEqual([l for l in out if l.startswith("state")][-1].split()[1:], blob)
        self.assertEqual([l for l in out if l.startswith("load")], ["load 0", "load 1", "load 1"])

    # ---- rumble (output.rumble, presentation only) ----
    @staticmethod
    def rumbles(out, mark="MARK"):
        return [l for l in out[out.index(mark):] if l.startswith("rumble")]

    def level_play(self, level=2):
        return ["init", "reg 5 7c"] + self.world(level) + ["margin 64", "ram %x 2 3" % HEALTH, "ram %x 2 4" % HEALTH_MAX, "ram %x 2 3" % LIVES] + self.frame(1) + self.frame(2)

    def test_rumble_follows_the_games_events(self):
        cases = (("a hit", ["ram %x 2 2" % HEALTH], "rumble 1 42000 60000 220"), ("a lost life (the health empties)", ["ram %x 2 0" % HEALTH], "rumble 1 65535 32000 700"),
                 ("a 1-up", ["ram %x 2 4" % LIVES], "rumble 1 12000 40000 160"), ("a health pickup", ["ram %x 2 4" % HEALTH], "rumble 1 0 26000 70"))
        for what, change, want in cases:
            out = self.run_script(self.level_play() + ["echo MARK"] + change + self.frame(3) + self.frame(4))
            self.assertEqual(self.rumbles(out), [want], what)
        out = self.run_script(self.level_play() + ["echo MARK"] + self.frame(3) + self.frame(4))
        self.assertEqual(self.rumbles(out), [], "nothing happens: nothing rumbles")
        # one death, one rumble: the lives' own later decrement is the same death
        out = self.run_script(self.level_play() + ["echo MARK", "ram %x 2 0" % HEALTH] + self.frame(3) + ["ram %x 2 2" % LIVES] + self.frame(20) + ["ram %x 2 4" % HEALTH] + self.frame(21))
        self.assertEqual(self.rumbles(out), ["rumble 1 65535 32000 700"])
        # another level (a level start refills the health): not a pickup
        out = self.run_script(self.level_play() + ["echo MARK"] + self.world(3) + ["ram %x 2 4" % HEALTH] + self.frame(3) + self.frame(4))
        self.assertEqual(self.rumbles(out), [])

    def test_rumble_off_in_the_menu_silences_everything(self):
        out = self.run_script(self.toggle(2) + ["echo MARK"] + self.frame(50) + ["ram %x 2 1" % HEALTH] + self.frame(51) + self.frame(52))
        self.assertEqual(self.rumbles(out), [], "RUMBLE OFF: a hit does not rumble")
        out = self.run_script(self.toggle(2) + self.toggle(2)[1:] + ["echo MARK", "ram %x 2 1" % HEALTH] + self.frame(60) + self.frame(61))
        self.assertIn("rumble 1 42000 60000 220", self.rumbles(out), "switched on again: it rumbles")
        out = self.run_script(self.open_menu() + self.down(2, 4) + ["echo MARK"] + self.press(LEFT, 40) + self.press(RIGHT, 42))
        self.assertEqual(self.rumbles(out), ["rumble 1 22000 30000 90"], "switching it on buzzes once to confirm (off: nothing)")

    def test_a_paused_game_does_not_rumble(self):
        out = self.run_script(self.level_play() + ["ram %x 2 2" % HEALTH] + self.frame(3) + ["echo MARK", "ram %x 1 ff" % PAUSE, "ram %x 2 1" % HEALTH] + self.frame(4) + self.frame(5))
        self.assertEqual(self.rumbles(out), ["rumble 1 0 0 0"], "the running hit is stopped and the paused change is not replayed")

    def test_the_stampede_herd_rumbles_with_the_canyon_loop(self):
        base = ["init", "reg 5 7c"] + self.world(4) + ["ram %x 2 3" % HEALTH, "ram %x 2 4" % HEALTH_MAX, "ram %x 2 3" % LIVES, "width 256", "reg 12 0"]
        out = self.run_script(base + ["hscroll -512"] + self.frame(1) + ["echo MARK", "hscroll -256"] + self.frame(2) + ["hscroll -256"] + self.frame(3) + ["hscroll -512"] + self.frame(4))
        self.assertEqual(self.rumbles(out), ["rumble 1 30000 9000 120", "rumble 1 9000 2500 80", "rumble 1 9000 2500 80"], "a beat when the loop restarts (image 0), the herd otherwise")
        out = self.run_script(base + ["hscroll -256"] + self.frame(1) + ["echo MARK", "ram %x 1 ff" % PAUSE] + self.frame(2) + self.frame(3))
        self.assertEqual(self.rumbles(out), ["rumble 1 0 0 0"], "the game's pause stops the herd")

    def test_the_side_art_comes_from_the_data_asset(self):
        sig = self.still_sigs()[0][5]
        self.assertEqual(len(layers(self.run_script(self.still_frame(sig)))), 2, "with the asset: the title's painted sides")
        without = self.run_script(["noasset"] + self.still_frame(sig))
        self.assertIn("init 0", without, "a missing asset is not an init failure")
        self.assertEqual(layers(without), [], "without the asset no side art is drawn (everything else still works)")
        blob = (PROJECT / "assets/art.lkart").read_bytes()
        n = int.from_bytes(blob[4:8], "big")
        self.assertEqual(blob[:4], b"LKA1")
        self.assertEqual(n, 20, "six still screens (the title in two palettes), three Stampede images and level 1's panorama: two strips each")
        spans = sorted((int.from_bytes(blob[8 + 8 * i:12 + 8 * i], "big"), int.from_bytes(blob[12 + 8 * i:16 + 8 * i], "big")) for i in range(n))
        self.assertEqual(spans[0][0], 8 + 8 * n)
        self.assertTrue(all(a[0] + a[1] == b[0] for a, b in zip(spans, spans[1:])) and spans[-1][0] + spans[-1][1] == len(blob), "the chunks tile the file to its end")
        damaged = PROJECT / "assets/art.lkart"
        tmp = self.tmp / "damaged.bin"
        tmp.write_bytes(blob[:-1])
        out = self.run_script(["asset " + str(tmp)] + self.still_frame(sig))
        self.assertEqual(len(layers(out)), 2, "a cut in the last chunk (level 1's panorama) leaves the title's chunks intact: decoding is per screen")
        tmp.write_bytes(blob[:8 + 8 * n + 10])
        out = self.run_script(["asset " + str(tmp)] + self.still_frame(sig))
        self.assertEqual(layers(out), [], "a chunk that does not fit the asset is refused whole (bounds-checked), never half drawn")
        self.assertTrue(damaged.is_file())

    def test_the_art_is_loaded_and_decoded_only_when_a_screen_needs_it(self):
        sig = self.still_sigs()[0][5]
        out = self.run_script(self.frames(self.world(2), n=3))
        self.assertFalse([l for l in out if l.startswith("asset-request")], "init and a level without painted art never request the asset")
        out = self.run_script(self.still_frame(sig, extra=()) + self.frame(2) + self.frame(3))
        self.assertEqual([l for l in out if l.startswith("asset-request")], ["asset-request assets/art.lkart"], "the title requests the asset once, on its first frame")
        frame = self.still_frame(sig)
        original = [l if not l.startswith("margin") else "margin 0" for l in frame]
        out = self.run_script(original + self.frame(2))
        self.assertFalse([l for l in out if l.startswith("asset-request")] + layers(out), "at the original aspect nothing is loaded or drawn")

    def test_a_missing_asset_is_reported_once_and_left_out(self):
        sig = self.still_sigs()[0][5]
        out = self.run_script(["noasset", "grantlog"] + self.still_frame(sig) + self.frame(2) + self.frame(3))
        self.assertEqual(layers(out), [])
        self.assertEqual([l for l in out if l.startswith("log ")], ["log lion-king: side art unavailable (the art asset could not be loaded)"], "one diagnostic, never retried per frame")
        self.assertEqual(len([l for l in out if l.startswith("asset-request")]), 1)

    def test_the_stampede_unknown_scroll_and_missing_art_keep_the_herd(self):
        base = ["init", "reg 5 7c"] + self.world(4) + ["ram %x 2 3" % HEALTH, "ram %x 2 4" % HEALTH_MAX, "ram %x 2 3" % LIVES, "width 256", "reg 16 1", "margin 96"]
        out = self.run_script(base + ["hscroll -100"] + self.frame(1) + self.frame(2))
        self.assertEqual(layers(out), [], "an unknown canyon scroll draws no panel (explicit fallback)")
        self.assertTrue([l for l in out if l.startswith("rumble")], "the herd still rumbles")
        out = self.run_script(["noasset"] + base + ["hscroll -256"] + self.frame(1) + self.frame(2))
        self.assertEqual(layers(out), [])
        self.assertTrue([l for l in out if l.startswith("rumble")], "rumble does not depend on the art")

    STAMP_OBJ, STAMP_HANDLER = 0x93CE, 0x001B51B6

    def stampede_state(self, handler=None):
        """the guest state of the Stampede's canyon run: level 4, and the word at 0xFFCD36 pointing at an object running the Stampede's handler (it has no camera object)"""
        return ["ram %x 2 %x" % (CAM_OBJ, self.STAMP_OBJ), "ram %x 4 %x" % (self.STAMP_OBJ + 4, self.STAMP_HANDLER if handler is None else handler), "ram %x 2 4" % LEVEL,
                "ram %x 2 3" % HEALTH, "ram %x 2 4" % HEALTH_MAX, "ram %x 2 3" % LIVES]

    def stampede_live(self, picture=True):
        return (["init", "reg 5 7c", "reg 16 1", "margin 96"] + (["width 256", "hscroll -256"] if picture else []) + self.stampede_state() + self.frame(1) + self.frame(2))

    def pause(self, k):
        return ["pad 80"] + self.frame(k) + ["ram %x 1 ff" % PAUSE, "pad 0"] + self.frame(k + 1)

    def test_the_menu_opens_in_the_real_stampede_without_a_camera_object(self):
        out = self.run_script(self.stampede_live() + self.pause(3) + self.frame(5))
        self.assertIn(MENU, layers(out), "the Stampede's guest state makes it a level in play: Start opens the menu once the game pauses")
        self.assertIn("0 1 0 24 96 160 0", layers(out), "with the menu at 2:1 the panels keep their canyon band (rows 24..183)")
        self.assertIn("0 1 0 0 96 224 0", layers(self.run_script(self.stampede_live())), "without the menu the panels are full height")
        out = self.run_script(self.stampede_live() + self.sat(self.HUD) + self.pause(3) + self.frame(5))
        self.assertEqual(sorted(layers(out)[-3:]), sorted([MENU, "0 1 0 24 96 160 0", "2 1 0 24 96 160 0"]), "the HUD steps aside under the menu on a painted screen; the menu and both panels fit")
        out = self.run_script(self.stampede_live() + self.sat(self.HUD) + self.frame(3))
        self.assertTrue([l for l in layers(out) if l.endswith(" 1") and "128 64" in l], "without the menu the Stampede keeps its HUD")

    def test_the_stampede_is_classified_from_guest_state_only(self):
        # entering and leaving: its title card (level 4, another handler) and the life-lost screen are not in play; the run is
        card = ["init", "reg 5 7c", "margin 96"] + self.stampede_state(handler=0x0008EA90) + self.frame(1) + self.pause(2) + self.frame(4)
        self.assertNotIn(MENU, layers(self.run_script(card)), "level 4 with another handler (its title card, the life-lost screen) is not in play")
        enter = card + ["ram %x 1 0" % PAUSE] + self.frame(5) + ["ram %x 4 %x" % (self.STAMP_OBJ + 4, self.STAMP_HANDLER)] + self.frame(6) + self.pause(7)
        self.assertIn(MENU, layers(self.run_script(enter)), "entering the run: Start opens the menu")
        leave = self.stampede_live() + ["ram %x 4 %x" % (self.STAMP_OBJ + 4, 0x0008EA90)] + self.frame(3) + self.pause(4)
        self.assertNotIn(MENU, layers(self.run_script(leave)), "leaving the run: no menu")
        # rendering history plays no part: no render callback at all (only the gameplay phases), or a canyon picture without the guest state
        no_render = ["init", "reg 5 7c"] + self.stampede_state() + ["frame 1", "phase input", "phase post-input", "phase frame-end", "pad 80", "frame 2", "phase input", "phase post-input",
                     "phase frame-end", "ram %x 1 ff" % PAUSE, "pad 0", "frame 3", "phase input", "phase post-input", "phase frame-end"] + self.frame(4)
        self.assertIn(MENU, layers(self.run_script(no_render)), "the gameplay phases alone classify the run (no render callback before the pause)")
        picture_only = ["init", "reg 5 7c", "reg 16 1", "width 256", "hscroll -256", "margin 96", "ram %x 2 0" % CAM_OBJ, "ram %x 2 4" % LEVEL] + self.frame(1) + self.frame(2) + self.pause(3) + self.frame(5)
        self.assertNotIn(MENU, layers(self.run_script(picture_only)), "a canyon picture without the guest state is not in play")

    def test_the_stampede_menu_and_options_survive_save_load_and_replay(self):
        script = self.stampede_live() + self.pause(3) + self.press(DOWN, 5) + self.press(DOWN, 7) + self.press(DOWN, 9) + self.press(A, 11) + ["save"]   # INFINITE LIVES on, menu open
        out = self.run_script(script)
        blob = [l for l in out if l.startswith("state")][-1].split()[1:]
        self.assertEqual(int("".join(blob[36:40]), 16), 1, "INFINITE LIVES is on in the saved state")
        self.assertEqual(int("".join(blob[4:8]), 16), 1, "the menu is open in the saved state")
        # load into a fresh session (no rendering history): the next gameplay frames keep the menu and the option, and resume works
        after = ["init", "reg 5 7c"] + self.stampede_state() + ["ram %x 1 ff" % PAUSE, "load " + " ".join(blob)] + ["frame 20", "phase input", "phase post-input", "phase frame-end"] + self.frame(21)
        out = self.run_script(after)
        self.assertIn(MENU, layers(out), "after a load the menu is shown again (mod state), with no rendering history")
        out = self.run_script(after + ["pad %x" % B] + self.frame(22) + ["pad 0", "ram %x 1 0" % PAUSE] + self.frame(23) + ["ram %x 2 2" % LIVES] + self.frame(24))
        self.assertIn("setpad 1 80", out, "B resumes with the game's own Start")
        self.assertIn("write %x 2 3" % LIVES, out, "INFINITE LIVES works in the Stampede after the load (a loss is written back)")
        # replay: the same inputs give the same outputs, and a load in the middle (rewind) continues exactly like the uninterrupted run
        tail = self.press(UP, 13) + self.press(A, 15) + self.frame(17)
        a = self.run_script(script + tail)
        self.assertEqual(a, self.run_script(script + tail), "deterministic")
        rewound = self.run_script(["init", "reg 5 7c", "reg 16 1", "width 256", "hscroll -256", "margin 96"] + self.stampede_state() + ["ram %x 1 ff" % PAUSE, "load " + " ".join(blob)] + tail)
        mark = lambda o: [l for l in o[o.index("state " + " ".join(blob)) + 1:]] if ("state " + " ".join(blob)) in o else o
        cont = [l for l in mark(a) if not l.startswith(("asset-request",))]
        self.assertGreater(len([l for l in cont if l.startswith(("lbitmap", "bitmap", "setpad"))]), 6, "the compared continuation draws and drives input")
        self.assertEqual(cont, [l for l in rewound if not l.startswith(("asset-request", "load", "init"))],
                         "a run restored from the state continues exactly like the uninterrupted one")

    def test_level_select_start_rumbles(self):
        out = self.run_script(self.title(0xA0) + ["echo MARK", "pad %x" % START] + self.title_frame(3, 0x24E) + ["pad 0"] + self.title_frame(4, 0x24D))
        self.assertEqual(self.rumbles(out), ["rumble 1 36000 18000 260"])

    # ---- the title menu's LEVEL SELECT ----
    @staticmethod
    def title_frame(k, count, cursor=None, extra=()):
        ram = ["ram %x 2 %x" % (T_COUNT, count)] + (["ram %x 2 %x" % (T_CURSOR, cursor)] if cursor is not None else [])
        return ram + list(extra) + ["frame %d" % k, "phase input", "phase post-input", "phase frame-end", "phase render"]

    def title(self, cursor=0x90):
        return ["init", "ram %x 2 0" % CAM_OBJ, "ram %x 2 0" % T_ANIM] + self.title_frame(1, 0x250, cursor) + self.title_frame(2, 0x24F)

    def test_level_select_is_the_title_menus_third_row(self):
        out = self.run_script(self.title(0x90) + ["pad %x" % DOWN] + self.title_frame(3, 0x24E) + ["pad 0"] + self.title_frame(4, 0x257))
        self.assertIn("setpad 1 0", out, "the game does not see Down: it would move back to START")
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 2 a0" % T_CURSOR, "write %x 2 258" % T_COUNT])
        out = self.run_script(self.title(0x80) + ["pad %x" % UP] + self.title_frame(3, 0x24E))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 2 a0" % T_CURSOR, "write %x 2 258" % T_COUNT], "Up on START wraps to it")
        out = self.run_script(self.title(0xA0) + ["pad %x" % DOWN] + self.title_frame(3, 0x24E))
        self.assertEqual([l for l in out if l.startswith("write")], ["write %x 2 80" % T_CURSOR, "write %x 2 258" % T_COUNT], "Down on it wraps to START")
        out = self.run_script(self.title(0xA0) + ["pad %x" % UP] + self.title_frame(3, 0x24E))
        self.assertFalse([l for l in out if l.startswith(("write", "setpad"))], "Up on it is the game's own move to OPTIONS")

    def test_level_select_starts_the_chosen_level_through_the_games_level_byte(self):
        steps = self.title(0xA0) + ["pad %x" % RIGHT] + self.title_frame(3, 0x24E) + ["pad 0"] + self.title_frame(4, 0x257) + ["pad %x" % RIGHT] + self.title_frame(5, 0x256) + ["pad 0"] + self.title_frame(6, 0x257)
        out = self.run_script(steps + ["echo MARK", "pad %x" % START] + self.title_frame(7, 0x256))
        tail = out[out.index("MARK"):]
        self.assertEqual([l for l in tail if l.startswith("write")], ["write %x 1 2" % T_LEVEL, "write %x 2 80" % T_CURSOR])
        self.assertNotIn("setpad 1 0", tail, "the game sees its own Start and starts the game")
        out = self.run_script(self.title(0xA0) + ["pad %x" % LEFT] + self.title_frame(3, 0x24E) + ["pad 0"] + self.title_frame(4, 0x257) + ["pad %x" % A] + self.title_frame(5, 0x256))
        self.assertIn("write %x 1 9" % T_LEVEL, out, "Left from the first level wraps to the last")

    def test_nothing_happens_outside_the_title_menu(self):
        out = self.run_script(["init", "ram %x 2 0" % CAM_OBJ] + self.title_frame(1, 0x250, 0x60) + self.title_frame(2, 0x24F) + ["pad %x" % DOWN] + self.title_frame(3, 0x24E))
        self.assertFalse([l for l in out if l.startswith(("write", "setpad"))], "the options screen's rows")
        out = self.run_script(self.title(0x90) + self.title_frame(3, 0x24F) + ["pad %x" % DOWN] + self.title_frame(4, 0x24F))
        self.assertFalse([l for l in out if l.startswith("write")], "the countdown stopped: not the title loop")
        out = self.run_script(self.title(0x90)[:3] + ["ram %x 2 fff8" % T_ANIM] + self.title_frame(1, 0x250, 0x90) + self.title_frame(2, 0x24F) + ["pad %x" % DOWN] + self.title_frame(3, 0x24E))
        self.assertFalse([l for l in out if l.startswith("write")], "the cursor is moving")

    def test_the_title_row_is_drawn_below_options(self):
        out = self.run_script(self.title(0x90) + ["reg 5 7c"] + self.title_frame(3, 0x24E))
        self.assertIn("lbitmap 1 0 0 128 156 192 16 1", out)
        drawn = [int(l.split()[5]) for l in out if l.startswith("bitmap 0 0 192 16")]
        out2 = self.run_script(self.title(0xA0) + ["reg 5 7c"] + self.title_frame(3, 0x24E))
        drawn2 = [int(l.split()[5]) for l in out2 if l.startswith("bitmap 0 0 192 16")]
        self.assertTrue(drawn and drawn2 and drawn[-1] != drawn2[-1], "LEVEL SELECT, then the chosen level in its place")

    # ---- painted side art ----
    @staticmethod
    def still_sigs():
        """the recognition words of each still screen, from the generated table (fabricated into the mock VRAM below: numbers only)"""
        text = (PROJECT / "src/art.h").read_text()
        rows = re.findall(r"^  \{(\d+)U, (\d+)U, (\d+)U, 224U, (-?\d+), (-?\d+), \{(.*?)\}, \d+U, \d+U, \{(.*)\}\},", text, re.M)
        out = []
        for level, width, side, hs, vs, sig, _pal in rows:
            cells = [tuple(int(v.rstrip("U"), 0) for v in c.split(", ")) for c in re.findall(r"\{([^{}]*)\}", sig)]
            out.append((int(level), int(width), int(side), int(hs), int(vs), cells))
        return out

    def still_frame(self, sig, keep=16, level=0, extra=()):
        lines = ["init", "reg 2 38", "reg 4 6", "reg 16 1", "hscroll 0", "ram %x 2 %x" % (LEVEL, level), "ram %x 2 0" % CAM_OBJ]
        for k, (plane, col, row, word) in enumerate(sig):
            base = 0xE000 if plane == 0 else 0xC000
            lines.append("vram %x 2 %x" % (base + 2 * (row * 64 + col), word if k < keep else word ^ 1))
        return lines + list(extra) + ["margin 64"] + self.frame(1)

    def test_the_title_backdrop_gets_its_painted_sides(self):
        level, width, side, hs, vs, sig = self.still_sigs()[0]
        self.assertEqual((level, width, side, len(sig)), (0, 320, 64, 16))
        out = self.run_script(self.still_frame(sig))
        self.assertEqual(layers(out), ["0 1 0 0 64 224 0", "2 1 0 0 64 224 0"])
        self.assertEqual([int(l.split()[5]) for l in out if l.startswith("bitmap")], [64 * 224, 64 * 224], "opaque side strips")
        self.assertEqual(layers(self.run_script(self.still_frame(sig, keep=14))), ["0 1 0 0 64 224 0", "2 1 0 0 64 224 0"], "two words may differ (animated tiles)")
        self.assertEqual(layers(self.run_script(self.still_frame(sig, keep=13))), [], "not the title")

    def test_a_bonus_screen_needs_its_level(self):
        level, width, side, hs, vs, sig = self.still_sigs()[1]
        self.assertEqual(level, 11)
        self.assertEqual(len(layers(self.run_script(self.still_frame(sig, level=11)))), 2)
        self.assertEqual(layers(self.run_script(self.still_frame(sig, level=3))), [])

    def test_the_stampede_gets_its_painted_sides(self):
        out = self.run_script(["init", "width 256", "reg 16 1", "ram %x 2 4" % LEVEL, "ram %x 2 0" % CAM_OBJ, "margin 96"] + self.frame(1))
        self.assertEqual(layers(out), ["0 1 0 0 96 224 0", "2 1 0 0 96 224 0"])
        out = self.run_script(["init", "width 320", "reg 16 1", "ram %x 2 4" % LEVEL, "ram %x 2 0" % CAM_OBJ, "margin 64"] + self.frame(1))
        self.assertEqual(layers(out), [], "a 320-pixel screen of level 4 is not the Stampede's 3D run")

    def test_the_stampedes_panels_follow_the_canyon_image_shown(self):
        palette = ["cram %d %x" % (i, (i * 0x0E2) & 0xEEE) for i in range(64)]   # every colour distinct
        def sums(hs):
            out = self.run_script(["init", "width 256", "reg 16 3", "hscroll %d" % hs, "ram %x 2 4" % LEVEL, "ram %x 2 0" % CAM_OBJ] + palette + ["margin 96"] + self.frame(1))
            return tuple(int(l.split()[6]) for l in out if l.startswith("bitmap"))
        phases = [sums(hs) for hs in (-256, -512, 0)]
        self.assertEqual(len(set(phases)), 3, "three different pairs of panels")
        self.assertEqual(sums(128), (), "an unknown scroll shows no panel (explicit safe fallback)")

    def test_level_1_paints_its_backdrop_beyond_the_panorama_where_plane_a_is_transparent(self):
        base = ["init", "reg 2 38", "reg 4 6", "reg 16 1", "hscroll %d" % sx(-600), "hscrollb 0", "vscrollb 0"] + self.world(1, cam=600)
        out = self.run_script(base + ["margin 64"] + self.frame(1))
        self.assertEqual(layers(out), ["0 1 0 0 96 224 0", "2 1 0 0 96 224 0"], "the layers carry the WIDE HUD's width too")
        self.assertEqual([int(l.split()[5]) for l in out if l.startswith("bitmap")], [64 * 224, 0], "left: plane B x -64..-1 is beyond the panorama; right: inside it")
        # an opaque plane-A tile over the whole left margin hides the painting there
        tiles = ["vram %x 2 1" % (0xE000 + 2 * (r * 64 + c)) for r in range(32) for c in range(64)] + ["vram %x 4 11111111" % (32 + 4 * k) for k in range(8)]
        out = self.run_script(base + tiles + ["margin 64"] + self.frame(1))
        self.assertEqual([int(l.split()[5]) for l in out if l.startswith("bitmap")], [0, 0])
        # CLASSIC HUD and an open menu keep the mirrored backdrop and the HUD's own layers
        menu = self.open_menu(level=1) + self.press(DOWN, 20) + self.press(RIGHT, 22) + ["ram %x 1 0" % PAUSE] + ["echo MARK"] + self.frame(30)
        out = self.run_script(menu)
        self.assertFalse([l for l in layers(out[out.index("MARK"):]) if l.endswith("224 0")])


class Manifest(unittest.TestCase):
    @unittest.skipUnless(tomllib is not None, "Python 3.11+")
    def test_scene_table_matches_the_provider(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        ids = [s["id"] for s in m["scene"]]
        self.assertEqual(ids, ["stage-%02d" % i for i in (1, 2, 3, 5, 6, 7, 8, 9, 10)])
        for s in m["scene"]: self.assertEqual(s["components"], ["scenery", "hud", "actors"])
        self.assertEqual([x["path"] for x in m["source"] if x["kind"] == "native-c11"], ["src/provider.c", "src/art.h"])
        self.assertEqual([(x["path"], x["asset_class"], x["format"]) for x in m["source"] if x["kind"] == "asset"], [("assets/art.lkart", "data", "lion-king-art-v1")])
        for x in m["source"]:
            if x["kind"] == "native-c11": self.assertLessEqual((PROJECT / x["path"]).stat().st_size, 256 * 1024, x["path"])
        src = (PROJECT / "src/provider.c").read_text()
        self.assertEqual(re.findall(r'"(stage-\d\d)"', src), ["stage-%02d" % i for i in range(1, 11)])
        wide = re.search(r"k_wide\[LEVELS \+ 1U\] = \{([^}]*)\}", src).group(1)
        self.assertEqual([int(x.strip().rstrip("U")) for x in wide.split(",")], [0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1])

    @unittest.skipUnless(tomllib is not None, "Python 3.11+")
    def test_declarations(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(m["mod"]["id"], "lion-king-widescreen")
        self.assertEqual(m["target"]["revision"], [{"label": "uej", "sha256": "e112d181189304b2d2900bdc0d6d615211d547a544121921878c199e412170f5"}])
        self.assertEqual(m["geometry"]["aspect_max"], "2:1")
        self.assertEqual(m["presentation"], {"widescreen": "enhanced_gameplay", "side_style": "comfort", "dither_blending": "lines"})
        self.assertEqual(sorted(m["capabilities"]["required"]), ["frame.vdp", "frame.work_ram", "input.intercept", "input.read", "memory.read.m68k.work_ram", "memory.write.m68k.work_ram",
                                                           "overlay.rgba", "scenery.words", "state.mod"])
        self.assertEqual(sorted(m["capabilities"]["optional"]), ["host.log", "output.rumble"], "rumble and the art diagnostics are optional extras")
        self.assertNotIn("hook", m)
        self.assertEqual(m["abi"], {"native": 2, "minor": 7}, "minor 7: SegaGenesisFeatures::asset (the side art) and ::rumble")
        self.assertEqual(m["state"]["schema"], 2, "the mod state gained the RUMBLE option")
        self.assertEqual([(x["offset"], x["length"], x["access"]) for x in m["memory"]],
                         [(PAUSE, 1, "read"), (0x8000, 0x4000, "read"), (LEVEL, 2, "read"), (LIVES, 2, "read-write"), (HEALTH, 2, "read-write"), (HEALTH_MAX, 2, "read"),
                          (STRIDE, 26, "read"), (T_LEVEL, 1, "read-write"), (T_CURSOR, 2, "read-write"), (T_ANIM, 2, "read"), (T_COUNT, 2, "read-write")])
        self.assertEqual(m["build"]["header_repair"], "genesis-checksum")
        syms = {s["name"]: int(s["address"], 16) for s in m["symbol"]}
        self.assertEqual(syms, {"stream_bottom": 0x173E, "stream_left": 0x16CE, "stream_right": 0x165A, "stream_top": 0x17D2})
        for s in m["symbol"]: self.assertEqual(s["provenance"], "verified")
        src = (PROJECT / "src/provider.c").read_text()
        spans = [(x["offset"], x["offset"] + x["length"]) for x in m["memory"]]
        for off in re.findall(r"#define \w+ 0x([0-9A-F]{4})U", src):
            if int(off, 16) in (0x0258, 0x0080, 0x0090, 0x00A0): continue   # values, not addresses
            self.assertTrue(any(a <= int(off, 16) < b for a, b in spans), off)


class Edits(unittest.TestCase):
    def lines(self):
        return [l.split() for l in (PROJECT / "edits/lion-king.edits").read_text().splitlines() if l.strip() and not l.startswith("#")]

    def test_the_edits(self):
        self.assertEqual(self.lines(), [
            ["uej", "bytes", "0x0000188a", "3028000c3168", "4ef9002b6000"],   # the dispatcher's entry -> JMP hook_dispatch
            ["uej", "bytes", "0x0000147a", "7e15", "7e1f"],                   # the initial fill: 22 -> 32 blocks per row (two passes)
            ["uej", "bytes", "0x000014c6", "7e15", "7e1f"],
            ["uej", "u16", "0x00000eb2", "0x01bf", "0x01ff"],                 # the sprite builder's object window
            ["uej", "u16", "0x00000ec4", "0x0080", "0x0040"],
            ["uej", "bytes", "0x00000fac", "374000045247", "4eb9002b6400"],   # MOVE.W D0,4(A3) + ADDQ.W #1,D7 -> JSR hook_piece
        ])

    def test_the_generated_assembly_is_committed_and_matches_the_edits(self):
        import gen_lion_king_widescreen as gen
        asm = (PROJECT / "src/widescreen.asm").read_text()
        self.assertEqual(asm, gen.generate(), "run scripts/gen_lion_king_widescreen.py")
        self.assertIn("free uej 0x002b6000 0x00002000 0x00", asm)
        orgs = dict((name, int(a, 16)) for a, name in re.findall(r"org uej 0x([0-9a-f]+)\n(\w+):", asm))
        self.assertEqual(orgs, {"hook_dispatch": 0x2B6000, "hook_piece": 0x2B6400})
        body = asm.split("hook_dispatch:\n", 1)[1].split("\nextra_step:", 1)[0]
        for routine in ("stream_left", "stream_right", "stream_bottom", "stream_top"): self.assertIn("jsr @" + routine, body)
        piece = asm.split("hook_piece:\n", 1)[1]
        self.assertTrue(piece.startswith("  move.w d0,4(a3)\n  addq.w #1,d7\n"), "the replaced instructions first")
        self.assertIn("addi.w #0x100,(a3)", piece)
        for line in asm.splitlines():   # no absolute store: the hooks write only through the game's own routines and the sprite buffer register
            if line.strip().startswith(("move", "clr", "addi")) and "," in line:
                self.assertFalse(re.match(r"^0x[0-9a-f]+$", line.split(",")[-1].strip()), line)


if __name__ == "__main__":
    unittest.main()
