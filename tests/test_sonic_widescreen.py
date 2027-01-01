"""The Sonic trilogy's widescreen packages (patches/genesis/sonic-1, sonic-2 REV00 and REV01, sonic-3-and-knuckles; native ABI 2): each provider's contract on a FABRICATED level in work RAM and VRAM (no ROM, no
game data), through the mock ABI 2 host of test_lion_king_widescreen.py: the scenery beside the picture word for word, the drawn margins of the two special stages, the scenes, the pause menu and every option, the stage select, rumble, the state, and the manifests.
The package with a picture for each of two players (sonic-2/native-widescreen-coop-abi2-rev00, minor 10) runs all of REV00's tests, and does the very same as REV00 while the second controller is not used.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import math, os, pathlib, random, re, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P
import test_lion_king_widescreen as L

ROOT, SDK, CC = P.ROOT, P.SDK, P.CC
G = ROOT / "patches/genesis"
S2C = G / "sonic-2/native-widescreen-coop-abi2-rev00"
S1, S2, S2B, S3K = G / "sonic-1/native-widescreen-abi2", G / "sonic-2/native-widescreen-abi2-rev00", G / "sonic-2/native-widescreen-abi2-rev01", G / "sonic-3-and-knuckles/native-widescreen-abi2"
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Sonic tests would be skipped")

UP, DOWN, LEFT, RIGHT, B, C, A, START = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
MODE, PAUSE, RESTART, ZONE, LIVES, RINGS = 0xF600, 0xF63A, 0xFE02, 0xFE10, 0xFE12, 0xFE20
PLANE_A, PLANE_B = 0xC000, 0xE000

HARNESS = L.HARNESS.replace(
    "static uint8_t *asset_data;",
    "static int a_suppress(const uint8_t *e, uint32_t n) { if (e == NULL || n == 0U || n > 80U) printf(\"BAD-SUPPRESS\\n\"); else { uint32_t i; printf(\"suppress\"); for (i = 0; i < n; ++i) printf(\" %u\", e[i]); printf(\"\\n\"); } return 0; }\n"
    "static int a_origin(uint32_t p, const int16_t *d, uint32_t rows, uint32_t bytes) { uint32_t i; if (p > 1U || d == NULL || bytes != rows * 2U) { printf(\"BAD-ORIGIN\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"origin %u\", p); for (i = 0; i < rows; ++i) printf(\" %d\", d[i]); printf(\"\\n\"); return 0; }\n"
    "static int32_t vscroll_a; static int h_vscroll3(const uint8_t vs[80], const uint16_t r[24], unsigned p, unsigned c, int32_t *out) { (void)vs; (void)r; (void)c; *out = p == 1U ? vscroll_b : vscroll_a; return 0; }\nstatic uint8_t *asset_data;", 1).replace(
    "api.overlay_bitmap = a_bitmap;", "api.overlay_bitmap = a_bitmap; api.suppress_sprites = a_suppress; api.scenery_row_origin = a_origin; vdph.read_vscroll = h_vscroll3;", 1).replace(
    "vdph.read_vscroll = h_vscroll;", "vdph.read_vscroll = h_vscroll3;", 1).replace(
    "    else if (strncmp(line, \"noasset\", 7) == 0)",
    "    else if (sscanf(line, \"hreg %u %x\", &a, &b) == 2) regs[a] = b;\n"
    "    else if (sscanf(line, \"side %u\", &a) == 1) { view.side = a; margin = a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"vscrolla %d\", (int *)&a) == 1) vscroll_a = (int32_t)(int)a;\n    else if (strncmp(line, \"noasset\", 7) == 0)", 1)
HARNESS = HARNESS.replace(   # a drawn margin, as the host shows it: the colour words of every third line, 0 where nothing is drawn
    "static int a_window(",
    "static uint16_t shown[224][832];\n"
    "static void a_drawn(const GenesisVirtualSpriteSet *s) { uint32_t i; int x, y; (void)memset(shown, 0, sizeof shown);\n"
    "  for (i = 0; i < s->count; ++i) { const GenesisVirtualSprite *c = &s->sprites[i]; const int w = c->width_cells * 8, h = c->height_cells * 8; if (c->provenance != GENESIS_VSPRITE_MOD_AUTHORED) return;\n"
    "    for (y = 0; y < h; ++y) for (x = 0; x < w; ++x) { const uint8_t *t = s->authored_vram + (c->tile_index + (unsigned)(x / 8 * c->height_cells + y / 8)) * 32U + (y & 7) * 4 + (x & 7) / 2; const unsigned p = (x & 1) != 0 ? *t & 15U : *t >> 4;\n"
    "      const uint8_t *k = s->authored_cram + (c->palette * 16U + p) * 2U; const int sx = c->x + x + 256, sy = c->y + y; if (p != 0U && sx >= 0 && sx < 832 && sy >= 0 && sy < 224) shown[sy][sx] = (uint16_t)(k[0] << 8 | k[1]); } }\n"
    "  if (s->count != 0U) for (y = 0; y < 224; y += 3) { printf(\"drawn %d\", y); for (x = 0; x < 832; ++x) printf(\" %x\", shown[y][x]); printf(\"\\n\"); } }\n"
    "static int a_window(", 1).replace("static int a_sprites(const GenesisVirtualSpriteSet *s) {", "static void a_drawn(const GenesisVirtualSpriteSet *s);\nstatic int a_sprites(const GenesisVirtualSpriteSet *s) { a_drawn(s);", 1)
HARNESS = HARNESS.replace("space != SEGA_GEN_SPACE_M68K_WORK_RAM || !in_range(off, w, 0)", "(space != SEGA_GEN_SPACE_M68K_WORK_RAM && space != SEGA_GEN_SPACE_M68K_ROM) || !in_range(off, w, 0)", 1)   # a declared cartridge range reads the same bytes
assert "SPACE_M68K_ROM) ||" in HARNESS and "a_drawn(s);" in HARNESS and "a_suppress;" in HARNESS and "vscroll_a = (int32_t)" in HARNESS


class Level:
    """A made-up level in the shape one of the games keeps it: random blocks and chunks, no game's."""
    COLS, ROWS = 24, 4

    def __init__(self, chunk, blocks_at, seed):
        rnd = random.Random(seed)
        self.chunk, self.blocks_at, self.n, self.ram = chunk, blocks_at, chunk // 16, {}
        self.idx, self.fx, self.fy = (0x7FF, 11, 12) if chunk == 256 else (0x3FF, 10, 11)
        for i in range(1, 32):
            for k in range(4): self.put(blocks_at + i * 8 + k * 2, rnd.randrange(1, 0x500) | rnd.randrange(4) << 11 | rnd.randrange(4) << 13)
        for c in range(1, 9):
            for k in range(self.n * self.n): self.put(self.chunk_at(c) + k * 2, rnd.randrange(1, 32) | rnd.randrange(4) << self.fx | (3 << 14 if rnd.random() < .5 else 0))
        self.cells = [[[rnd.randrange(1, 9) for _ in range(self.COLS)] for _ in range(self.ROWS)] for _ in range(2)]

    def chunk_at(self, c): return (c - 1) * 0x200 if self.chunk == 256 else c * 0x80
    def put(self, at, v): self.ram[at] = v >> 8 & 255; self.ram[at + 1] = v & 255
    def get(self, at): return self.ram.get(at, 0) << 8 | self.ram.get(at + 1, 0)

    def word(self, plane, cx, cy):
        x, y = cx * 8, cy * 8 % (self.ROWS * self.chunk)
        if not 0 <= x < self.COLS * self.chunk: return 0
        w = self.get(self.chunk_at(self.cells[plane][y // self.chunk][x // self.chunk]) + (y % self.chunk // 16 * self.n + x % self.chunk // 16) * 2)
        fx, fy = w >> self.fx & 1, w >> self.fy & 1
        return self.get(self.blocks_at + (w & self.idx) * 8 + ((cy & 1 ^ fy) * 2 + (cx & 1 ^ fx)) * 2) ^ (fx << 11 | fy << 12)


class Game:
    """What the three packages share. A subclass names the game's own places."""
    PROJECT = None; LAYOUT = 0x8000; CAM = (0xEE00, 0xEE04); PLAYER = 0xB000; CHUNK, BLOCKS = 128, 0x9000
    LIVES_ROW, INV_ROW, MONITOR_ROW, WARP_ROW, ROWS = 4, 5, 3, 6, 7
    ROUTINE = 0x24; MINOR = 7; HARNESS = HARNESS

    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(cls.HARNESS)
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk"), "-I", str(cls.PROJECT)]
        defs = ["-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", "-DSEGA_MOD_TARGET_ABI_MINOR=%dU" % cls.MINOR]
        r = subprocess.run([CC, "-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", *defs, *inc, "-c", "-o", str(cls.tmp / "provider.o"), str(cls.PROJECT / "src/provider.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the provider does not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", *defs[:2], *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)
        m = tomllib.loads((cls.PROJECT / "mod.toml").read_text()); seen = {}
        for x in m["memory"]: seen[(x["offset"], x["length"])] = 1 if x["access"] == "read-write" else 0
        cls.head = ["range %x %d %d" % (o, n, w) for (o, n), w in seen.items()] + ["init", "reg 1 64", "reg 2 30", "reg 4 7", "reg 5 7c", "reg 12 81", "reg 16 1"]

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, lines):
        r = subprocess.run([str(self.tmp / "t")], input="\n".join(self.head + lines) + "\n", capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertNotIn("FAULT", r.stdout); self.assertNotIn("BAD-", r.stdout)
        return r.stdout.splitlines()

    @staticmethod
    def pick(out, *prefixes): return [l for l in out if l.startswith(prefixes)]
    def frames(self, n=1):
        out = []
        for _ in range(n): self.k = getattr(self, "k", 0) + 1; out += ["frame %d" % self.k, "phase input", "phase post-input", "phase frame-end", "phase render"]
        return out
    def press(self, b): return ["pad %x" % b] + self.frames(1) + ["pad 0"] + self.frames(1)
    def paused(self): return ["pad 80"] + self.frames(1) + ["ram %x 2 1" % PAUSE] + self.frames(1) + ["pad 0"] + self.frames(1)
    def row(self, n): return sum((self.press(DOWN) for _ in range(n)), [])

    def play(self, camx=0x305, camy=0x48, side=39, mode=0x0C, level=None):
        """The game running in the first act, camera at (camx, camy); the planes' cells outside the picture hold garbage."""
        ram = {MODE: mode, LIVES: 3, self.PLAYER + self.ROUTINE: 2}; words = {self.CAM[0]: camx, self.CAM[1]: camy}
        out = []
        if level is not None:
            ram.update(level.ram); self.lay(level, ram, words)
            for p, base in ((0, PLANE_A), (1, PLANE_B)):
                for r in range(32):
                    cy = r + (camy // 8 // 32) * 32; cy += 32 if cy < camy // 8 else 0
                    for c in range(64):
                        cx = c + (camx // 8 // 64) * 64; cx += 64 if cx < camx // 8 else 0
                        out.append("vram %x 2 %x" % (base + (r * 64 + c) * 2, level.word(p, cx, cy) if cx <= (camx + 319) // 8 else 0x7FF))
            for l in range(224): words[self.HS + l * 4] = words[self.HS + l * 4 + 2] = -camx & 0xFFFF
            words[0xF616] = words[0xF618] = camy
        for a, v in words.items(): ram[a] = v >> 8 & 255; ram[a + 1] = v & 255
        return ["ram %x 1 %x" % x for x in sorted(ram.items())] + out + ["hscroll %d" % -camx, "hscrollb %d" % -camx, "vscrolla %d" % camy, "vscrollb %d" % camy, "side %d" % side] + self.frames(3)
    HS = 0xE000

    def layout_rows(self, level, ram, fg, bg, stride):
        for r in range(level.ROWS):
            for c in range(level.COLS): ram[fg + r * stride + c] = level.cells[0][r][c]; ram[bg + r * stride + c] = level.cells[1][r][c]

    # ---- the scenery ----
    def served(self, out, plane, camx, camy, side):
        """{(line, screen column): word} of what the host shows of a plane beside the picture, None for the VDP's own."""
        last = out[max(i for i, l in enumerate(out) if l.startswith("scene ")):]
        windows, origin, mask, left = [], [0] * 224, [0] * 28, side
        for l in last:
            f = l.split()
            if f[0] == "window" and int(f[1]) == plane: windows.append((*map(int, f[2:6]), [int(x, 16) for x in f[6:]]))
            if f[0] == "origin" and int(f[1]) == plane: origin = list(map(int, f[2:]))
            if f[0] == "generic" and int(f[1]) == plane: mask = [int(x, 16) for x in f[3:]]
            if f[0] == "view_left": left = int(f[1])
        got = {}
        for line in range(0, 224, 5):
            for x in list(range(-left, 0)) + list(range(320, 320 + 2 * side - left)):
                w = None
                if not mask[line >> 3] >> (line & 7) & 1:
                    c, r = (x + camx) // 8 + origin[line], (line + camy) // 8
                    for x0, y0, cols, rows, words in windows:
                        if x0 <= c < x0 + cols and y0 <= r < y0 + rows: w = words[(r - y0) * cols + c - x0]
                got[line, x] = w
        return got, left

    def test_the_level_goes_on_beside_the_picture_word_for_word(self):
        level = Level(self.CHUNK, self.BLOCKS, 7)
        for side in (39, 64, 101, 238):
            for camx in (0x305, 0x5A0):
                out = self.run_script(self.play(camx, 0x48, side, level=level))
                for plane in (0, 1):
                    got, left = self.served(out, plane, camx, 0x48, side)
                    self.assertEqual(len({x for _, x in got}), 2 * side)
                    bad = [(k, w) for k, w in got.items() if w != level.word(plane, (k[1] + camx) // 8, (k[0] + 0x48) // 8)]
                    self.assertEqual(bad[:3], [], "plane %d side %d camera %x left %d: %d of %d" % (plane, side, camx, left, len(bad), len(got)))

    def test_no_guest_write_and_no_input_change_by_default(self):
        out = self.run_script(self.play(level=Level(self.CHUNK, self.BLOCKS, 3)) + ["pad 38"] + self.frames(4) + ["pad 0"] + self.frames(4))
        self.assertFalse(self.pick(out, "write", "setpad"))

    def test_nothing_wide_at_the_original_aspect(self):
        self.assertFalse(self.pick(self.run_script(self.play(side=0)), "view_left", "window", "generic"))

    def test_every_declared_scene_is_named_and_no_other(self):
        m = tomllib.loads((self.PROJECT / "mod.toml").read_text()); names = {s["id"] for s in m["scene"]}
        seen = {l.split()[1] for mode in range(0, 0x50, 4) for l in self.pick(self.run_script(self.play(mode=mode)), "scene ")}
        self.assertLessEqual(seen, names); self.assertGreaterEqual(len(seen), 4)

    # ---- a drawn margin ----
    def picture(self, width, colour, extra=(), side=39, mode=0):
        """The game showing a finished picture of its own on the foreground plane, one tile a cell: {(line, column): colour word} of what is drawn beside it."""
        lines = ["ram %x 1 %x" % (MODE, mode), "width %d" % width, "reg 12 %x" % (0x81 if width == 320 else 0)] + ["cram %d %x" % x for x in enumerate(self.CRAM, 48)]
        for r in range(28):
            for c in range(width // 8):
                t = r * (width // 8) + c; lines.append("vram %x 2 %x" % (PLANE_A + (r * 64 + c) * 2, 0x6000 | t))
                for y in range(8): lines.append("vram %x 4 %08x" % (t * 32 + y * 4, sum(colour(c * 8 + x, r * 8 + y) << 28 - 4 * x for x in range(8))))
        out = self.run_script(lines + ["hscroll 0", "hscrollb 0", "vscrolla 0", "vscrollb 0", "side %d" % side] + list(extra) + self.frames(1))
        self.assertIn("scene special-stage", out)
        return {(int(l.split()[1]), x - 256): int(w, 16) for l in self.pick(out, "drawn") for x, w in enumerate(l.split()[2:])}
    CRAM = [0, 0x00E, 0x0E0, 0xE00, 0x0EE, 0xE0E, 0xEE0, 0xEEE, 0x888]

    def same(self, got, width, side, colour, most):
        """The drawn columns against the picture's own rule; a boundary may lie a pixel or two off."""
        near = min(side, 128); keys = [(y, x) for y in range(0, 224, 3) for x in list(range(-near, 0)) + list(range(width, width + near))]
        bad = [k for k in keys if got.get(k) not in {self.CRAM[colour(k[1], k[0] + d)] for d in (-2, -1, 0, 1, 2)}]
        self.assertLessEqual(len(bad), most * len(keys), (width, side, bad[:5]))

    # ---- the menu ----
    def test_the_menu_opens_with_the_pause_and_the_game_sees_no_button(self):
        closed = self.run_script(self.play()); out = self.run_script(self.play() + self.paused() + ["pad a"] + self.frames(1))
        self.assertLess(len(self.pick(closed, "bitmap")), len(self.pick(out, "bitmap")))
        self.assertEqual(self.pick(out, "setpad")[-1], "setpad 1 0")
        self.assertFalse(self.pick(out, "write"))

    def test_b_resumes_with_the_games_own_start(self):
        out = self.run_script(self.play() + self.paused() + ["pad 10"] + self.frames(1))
        self.assertIn("setpad 1 80", out)

    def test_no_menu_outside_the_game(self):
        self.assertFalse(self.pick(self.run_script(self.play(mode=0x08) + self.paused() + ["pad 40"] + self.frames(1)), "setpad", "write"))

    def monitor(self, name, extra=()):
        src = (self.PROJECT / "src/provider.c").read_text()
        names = re.search(r"k_monitor_names\[\w*\] = \{([^}]*)\}", src).group(1); names = re.findall(r'"([^"]*)"', names)
        return self.pick(self.run_script(self.play() + list(extra) + self.paused() + self.row(self.MONITOR_ROW) + sum((self.press(RIGHT) for _ in range(names.index(name))), []) + ["echo MARK"] + self.press(A)), "write")

    def test_monitor_rings_and_life(self):
        self.assertIn("write %x 2 39" % RINGS, self.monitor("50 RINGS", ["ram %x 2 7" % RINGS]))
        self.assertIn("write %x 2 3e7" % RINGS, self.monitor("50 RINGS", ["ram %x 2 3e0" % RINGS]))
        self.assertIn("write %x 1 4" % LIVES, self.monitor("1 UP"))
        self.assertFalse(self.monitor("1 UP", ["ram %x 1 63" % LIVES]), "99 is the most")

    def test_no_monitor_for_a_dying_player(self):
        self.assertFalse(self.monitor("50 RINGS", ["ram %x 1 6" % (self.PLAYER + self.ROUTINE)]))

    def warp(self, steps):
        return self.pick(self.run_script(self.play() + self.paused() + self.row(self.WARP_ROW) + sum((self.press(RIGHT if steps > 0 else LEFT) for _ in range(abs(steps))), []) + self.press(A)), "write")

    def test_warp(self):
        w = self.warp(1)
        self.assertIn("write %x 2 %x" % (ZONE, self.SECOND_ACT), w); self.assertIn("write %x 2 1" % RESTART, w)

    def test_every_choice_stays_in_the_declared_memory(self):
        src = (self.PROJECT / "src/provider.c").read_text()
        for row, table in ((self.MONITOR_ROW, r"k_monitor_names\[\w*\] = \{([^}]*)\}"), (self.WARP_ROW, r"k_warp_names\[\w*\] = \{([^}]*)\}")):
            n = len(re.findall(r'"([^"]*)"', re.search(table, src).group(1))); self.assertGreater(n, 5)
            for i in range(n):
                out = self.run_script(self.play() + self.paused() + self.row(row) + sum((self.press(RIGHT) for _ in range(i)), []) + self.press(A) + self.frames(2))
                self.assertFalse([l for l in out if "FAULT" in l.upper()], (row, i))

    def test_infinite_lives_and_invincible_are_off_until_chosen(self):
        lost = ["ram %x 1 2" % LIVES] + self.frames(2)
        self.assertFalse(self.pick(self.run_script(self.play() + lost), "write"))
        on = self.play() + self.paused() + self.row(self.LIVES_ROW) + self.press(RIGHT) + self.press(B) + ["ram %x 2 0" % PAUSE] + self.frames(3)
        self.assertIn("write %x 1 3" % LIVES, self.run_script(on + lost))
        inv = self.pick(self.run_script(self.play() + self.paused() + self.row(self.INV_ROW) + self.press(RIGHT)), "write")
        self.assertIn("write %x 1 %x" % self.INVINCIBLE, inv)

    def test_the_state_round_trips_and_a_bad_one_is_refused(self):
        out = self.run_script(self.play() + self.paused() + self.row(1) + self.press(RIGHT) + ["save"])
        state = self.pick(out, "state")[0][6:]
        out = self.run_script(["load " + state, "save", "load " + " ".join(["ff"] * len(state.split())), "save", "load 01 02"])
        self.assertEqual(self.pick(out, "state"), ["state " + state] * 2)
        loads = self.pick(out, "load")
        self.assertEqual(loads[0], "load 0"); self.assertNotEqual(loads[1], "load 0"); self.assertNotEqual(loads[2], "load 0")

    def test_rumble_for_a_hit_and_never_when_off(self):
        hit = ["ram %x 1 4" % (self.PLAYER + self.ROUTINE)] + self.frames(1)
        self.assertEqual(len(self.pick(self.run_script(self.play() + self.frames(4) + hit), "rumble")), 1)
        off = self.play() + self.paused() + self.row(2) + self.press(RIGHT) + self.press(B) + ["ram %x 2 0" % PAUSE] + self.frames(6) + ["echo MARK"] + hit
        out = self.run_script(off); self.assertFalse(self.pick(out[out.index("MARK"):], "rumble"))

    def test_a_on_the_title_opens_the_level_select(self):
        wait = ["ram %x 1 4" % MODE] + self.TITLE
        self.assertFalse(self.pick(self.run_script(self.play(mode=4) + self.press(A)), "write"), "not before the title is up")
        out = self.run_script(self.play(mode=4) + wait + self.press(A) + self.frames(4))
        for x in self.SELECT: self.assertIn(x, out)
        self.assertTrue([l for l in self.pick(out, "setpad") if int(l.split()[2], 16) & START])

    def test_the_manifest(self):
        m = tomllib.loads((self.PROJECT / "mod.toml").read_text())
        self.assertEqual((m["abi"]["native"], m["abi"]["minor"], m["geometry"]["aspect_max"], m["presentation"]["widescreen"], m["presentation"]["dither_blending"]), (2, 7, "32:9", "enhanced_gameplay", "lines"))
        self.assertEqual([s["path"] for s in m["source"]], ["bps/game.bps", "src/provider.c", "src/deluxe.h"] + ([] if self.PROJECT == S1 else ["src/canvas.h"]))
        self.assertEqual("memory.read.m68k.rom" in m["capabilities"]["required"], self.PROJECT in (S1, S3K))
        self.assertFalse([x for x in m["memory"] if x["space"] == "m68k.rom" and x["access"] != "read"])


NEEDS = unittest.skipUnless(SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")

@NEEDS
class Sonic1(Game, unittest.TestCase):
    PROJECT = S1; LAYOUT = 0xA400; CAM = (0xF700, 0xF704); PLAYER = 0xD000; CHUNK, BLOCKS = 256, 0xB000; HS = 0xCC00
    MONITOR_ROW, LIVES_ROW, INV_ROW, WARP_ROW = 4, 5, 6, 7
    SECOND_ACT, INVINCIBLE, TITLE, SELECT = 1, (0xFE2D, 1), ["ram f614 2 100", "ram d040 1 e"], ["write ffe0 1 1"]
    def lay(self, level, ram, words): self.layout_rows(level, ram, self.LAYOUT, self.LAYOUT + 0x40, 0x80); words.update({0xF708: words[0xF700], 0xF70C: words[0xF704], 0xF710: words[0xF700], 0xF714: words[0xF704]})
    def test_special_stage_by_warp(self): self.assertIn("write f600 1 10", self.warp(-1))
    def test_shield(self): self.assertIn("write fe2c 1 1", self.monitor("SHIELD"))
    def after(self, lines, change): out = self.run_script(lines + ["echo MARK", change] + self.frames(1)); return out[out.index("MARK"):]
    def test_the_level_fades_out_under_the_special_stages_number(self):   # a giant ring: the next mode is written first, the old picture is still there
        level = Level(self.CHUNK, self.BLOCKS, 7); a, b = (self.after(self.play(level=level, mode=m), "ram d040 1 21") for m in (0x0C, 0x10))
        self.assertTrue(self.pick(a, "window")); self.assertEqual(a, b)
    def test_the_maze_fades_out_under_the_levels_number(self): self.assertIn("scene special-stage", self.run_script(self.play() + ["ram d000 1 9"] + self.frames(1)))
    def test_nothing_is_read_from_the_old_level_beside_the_special_stages_results(self):
        out = self.after(self.play(level=Level(self.CHUNK, self.BLOCKS, 7)), "ram d5c0 1 7e"); self.assertIn("scene screen", out); self.assertFalse(self.pick(out, "view_left"))
        self.assertEqual({x for l in self.pick(out, "window") for x in l.split()[6:]}, {"0000"})

    # SPIN DASH. The mock host keeps what is written; the object the player's own code would change is moved by the script.
    DUCK = ["ram d01c 1 8", "ram d016 1 13", "ram d017 1 9", "ram d00c 2 300", "ram d008 2 200", "ram f760 2 600"]
    def spin(self, presses, gap=0, between=(), facing=0, on=True):
        """Option on, Down held, `presses` presses of B with `gap` further frames after each."""
        menu = self.paused() + self.row(3) + self.press(A) + ["pad 80"] + self.frames(1) + ["ram f63a 2 0", "pad 0"] + self.frames(12) if on else []
        out = self.play() + menu + self.DUCK + ["ram d022 1 %x" % facing, "pad 2"] + self.frames(1) + ["echo CHARGE"]
        for _ in range(presses): out += ["pad 12"] + self.frames(1) + ["pad 2"] + self.frames(1 + gap)
        return out + list(between)
    def go(self, script, after=()):
        out = self.run_script(script + ["echo GO", "pad 0"] + self.frames(1) + ["echo AFTER"] + list(after)); k, n = out.index("GO"), out.index("AFTER")
        return out[out.index("CHARGE"):k], out[k:n], out[n:]
    def speed(self, script): return [int(l.split()[3], 16) for l in self.pick(self.go(script)[1], "write d014 2 ")]
    def test_the_spin_dash_is_off_until_it_is_chosen(self): self.assertFalse(self.pick(self.go(self.spin(3, on=False))[0], "write", "setpad"))
    def test_the_spin_dash_is_as_fast_as_the_later_games(self):
        self.assertEqual(self.speed(self.spin(1)), [0x800]); self.assertEqual(self.speed(self.spin(1, facing=1)), [0xF800])
        got = [self.speed(self.spin(n))[0] for n in range(1, 8)]
        self.assertEqual(got, sorted(got)); self.assertGreaterEqual(got[4], 0xB00, "nearly full after five presses"); self.assertLessEqual(max(got), 0xC00)
    def test_a_charge_that_is_only_held_fades(self):
        self.assertLess(self.speed(self.spin(5, between=self.frames(30)))[0], self.speed(self.spin(5))[0]); self.assertEqual(self.speed(self.spin(5, between=self.frames(200))), [0x800])
    def test_the_charge_is_a_rolling_sonic_from_its_first_frame(self):
        charge, go, _ = self.go(self.spin(1))
        for x in ("write d01c 1 2", "write d016 1 e", "write d017 1 7", "write d00c 2 305", "write d03e 2 2"): self.assertIn(x, charge)
        self.assertEqual(charge.count("write d00c 2 305"), 1); self.assertIn("write d022 1 4", go); self.assertIn("write d01c 1 2", go); self.assertIn("write d03e 2 0", go)
    def test_the_dash_is_not_cut_to_the_top_speed_and_gives_it_back(self):
        _, _, after = self.go(self.spin(5), self.frames(1) + ["ram d022 1 0", "ram d014 2 900"] + self.frames(1) + ["echo SLOW", "ram d014 2 5f0"] + self.frames(3))
        k = after.index("SLOW"); fast = [int(l.split()[3], 16) for l in self.pick(after[:k], "write f760 2 ")]
        self.assertGreater(fast[0], 0xA00); self.assertEqual(fast[-1], 0x900); self.assertEqual(self.pick(after[k:], "write f760 2 "), ["write f760 2 600"])
    def test_the_dash_leaves_a_top_speed_the_game_has_changed(self):   # into the water while it rolls
        _, _, after = self.go(self.spin(5), self.frames(1) + ["ram f760 2 300"] + self.frames(1) + ["echo SLOW", "ram d022 1 0", "ram d014 2 200"] + self.frames(3))
        self.assertEqual(self.pick(after[after.index("SLOW"):], "write f760 2 "), ["write f760 2 300"])
    def test_a_hit_ends_the_charge(self):
        out = self.go(self.spin(1, between=["echo HIT", "ram d024 1 4"] + self.frames(4)))[0]; hit = out[out.index("HIT"):]
        self.assertIn("write d016 1 13", hit); self.assertIn("write d00c 2 300", hit); self.assertFalse(self.pick(hit, "write d014"))

@NEEDS
class Sonic2(Game, unittest.TestCase):
    PROJECT = S2; SECOND_ACT, INVINCIBLE, TITLE, SELECT = 1, (0xB02B, 2), ["ram b06f 1 1"], ["write ffd0 1 1"]
    def lay(self, level, ram, words): self.layout_rows(level, ram, 0x8000, 0x8080, 0x100); words[ZONE] = 0x0D00   # an act whose background uses its whole layout
    def test_special_stage_by_warp(self): self.assertIn("write f600 1 10", self.warp(-1))
    def test_shield(self): self.assertIn("write b02b 1 1", self.monitor("SHIELD"))
    def test_the_half_pipe_goes_on_in_its_own_lines(self):
        def pipe(x, y):   # sky, the rim, the wall, a stripe on it: straight lines that rise or fall outwards
            d = abs(x - 127.5); top = int(110 - d / 2); stripe = int(150 + d / 4)
            return 0 if y < top else 2 if y < top + 24 or stripe <= y < stripe + 14 else 1
        for side in (39, 64, 101, 238): self.same(self.picture(256, pipe, side=side, mode=0x10), 256, side, pipe, .01)
    def test_another_picture_in_the_half_pipe_is_not_drawn_over(self): self.assertFalse(self.picture(256, lambda x, y: 8, mode=0x10))
    def test_super_sonic(self): self.assertIn("write ffb1 1 7", self.monitor("SUPER SONIC"))

    # Sprites that come round: an object draws from its whole column, the table keeps nine bits of it.
    HOOKS = True
    def table(self, objects, tile=0x4A0):
        """objects: [(layer, the object's column in the table's own count, [the columns of its sprites from it])]; the game's table in work RAM and the same one on the screen."""
        out, n, total = [], 0, sum(len(o[2]) for o in objects)
        for layer, at, pieces in objects:
            if self.HOOKS: out += ["hreg 3 %x" % (at & 0xFFFF), "hreg 7 %x" % layer, "hreg 10 %x" % (0xFFF800 + n * 8), "hook"]
            for dx in pieces:
                e = ((200 << 16 | 0x0500 | (n + 1 if n + 1 < total else 0)), tile << 16 | ((at + dx) & 0x1FF or 1)); n += 1
                for space in ("ram", "vram"): out += ["%s %x 4 %x" % (space, 0xF800 + (n - 1) * 8 + k * 4, e[k]) for k in (0, 1)]
        return out
    def hidden(self, lines):
        out = self.run_script(lines); last = out[max(i for i, l in enumerate(out) if l.startswith("scene ")):]
        return [int(x) for l in self.pick(last, "suppress") for x in l.split()[1:]]
    def test_a_sprite_that_comes_round_is_left_out(self):
        car = [(7, 300, [0, 16]), (5, 560, [-64, -40, 0, 30]), (5, -20, [-40, 0, 32]), (2, 460, [0])]   # in the picture; leaving to the right; leaving to the left; beside the picture
        want = [3, 4, 5, 6, 7] if self.HOOKS else []   # columns 520, 560, 590, -60 and -20 of 0..511
        for n in (0, 1): self.assertEqual(self.hidden(self.play() + self.table(car) * (n + 1) + self.frames(1)), want)
        self.assertEqual(self.hidden(self.play() + self.table(car) + self.frames(1) + self.press(A)), want, "the same table stays on the screen")
    def test_the_girder_that_comes_round_on_purpose_stays(self):
        t = self.table([(7, 560, [0]), (5, -90, [0])], tile=0x6373)
        for zone, want in ((0xD00, []), (0xF00, [0, 1])): self.assertEqual(self.hidden(self.play() + ["ram %x 2 %x" % (ZONE, zone)] + t + self.frames(1)), want if self.HOOKS else [])
    def test_an_older_or_unknown_table_is_found_or_left_alone(self):
        a, b = self.table([(4, 600, [0]), (3, 200, [0])]), self.table([(4, 200, [0]), (3, 610, [0])])
        late = [l for l in b if not l.startswith("vram")]   # the game has built b, the screen still shows a
        self.assertEqual(self.hidden(self.play() + a + self.frames(1) + late + self.frames(1)), [0] if self.HOOKS else [])
        self.assertEqual(self.hidden(self.play() + a + ["vram f806 2 77"] + self.frames(1)), [], "a table nobody saw being built")

    # Death Egg's two rooms.
    def egg(self, cam, lo, hi, side=64, extra=(), level=None):
        return self.play(cam, 0xC8, side, level=level) + ["ram %x 2 e00" % ZONE, "ram f711 1 1", "ram eec8 2 %x" % lo, "ram eeca 2 %x" % hi, *extra] + self.frames(1)
    def test_the_first_rooms_doors_are_shut_while_the_camera_is_held(self):
        level = Level(self.CHUNK, self.BLOCKS, 7); cam = 0x224
        for lo, hi, shut in ((cam, cam, True), (cam, 0x1000, False)):
            out = self.run_script(self.egg(cam, lo, hi, level=level)); got, left = self.served(out, 0, cam, 0xC8, 64)
            for x0, y0 in ((0x1F0, 0x100), (0x380, 0x140)):
                cells = {((x + cam - x0) // 8, (y + 0xC8 - y0) // 8): w for (y, x), w in got.items() if 0 <= x + cam - x0 < 16 and 0 <= y + 0xC8 - y0 < 64}
                self.assertEqual(len(cells), 16)
                for (c, r), w in cells.items(): self.assertEqual(w, 0x2328 + c * 2 + r % 2 if shut else level.word(0, x0 // 8 + c, y0 // 8 + r))
    def test_the_doors_own_sprites_are_left_out_then(self):
        door = ["vram f800 4 c80500", "vram f804 4 %x" % (0x2328 << 16 | 476)]
        self.assertEqual(self.hidden(self.egg(0x224, 0x224, 0x224, extra=door)), [0]); self.assertEqual(self.hidden(self.egg(0x224, 0x224, 0x1000, extra=door)), [])
    def test_the_view_stays_inside_the_last_room(self):
        def left(cam, side):
            v = self.pick(self.run_script(self.egg(cam, 0x680, 0x740, side, level=level)), "view_left")[-1:]; return int(v[0].split()[1]) if v else side
        level = Level(self.CHUNK, self.BLOCKS, 7)
        for side in (39, 64, 96):
            for cam in range(0x680, 0x741, 16):
                x = left(cam, side); self.assertTrue(cam - x >= 0x680 and cam - x + 320 + 2 * side <= 0x880, (hex(cam), side, x))
        row = [left(c, 64) for c in range(0x4F0, 0x8E0, 8)]; self.assertEqual(row[0], 64); self.assertEqual(row[-1], 64); self.assertLessEqual(max(abs(a - b) for a, b in zip(row, row[1:])), 6, "it never jumps")

@NEEDS
class Sonic2Rev01(Sonic2):
    PROJECT = S2B; HOOKS = False   # no verified address of the sprite routine in this revision yet

PLAYERS = '''static uint32_t online_now; static uint32_t p_online(void) { return online_now; }
static int p_view(uint32_t player, uint32_t w, uint32_t h, const uint8_t *px, uint32_t flags) { uint32_t x, y;
  if (player < 1U || player > 2U || w == 0U || w > (flags == SEGA_MOD_PLAYERS_SMALL ? 320U : 1664U) || (w & 1U) != 0U || h != 224U || flags > 2U || px == NULL || host.phase != SEGA_MOD_PHASE_RENDER) { printf("BAD-VIEW\\n"); return SEGA_MOD_E_RANGE; }
  printf("%s %u %u", player == 2U ? "view" : "first", w, flags); for (y = 2U; y < h; y += 5U) for (x = 4U; x < w; x += 8U) { const uint8_t *q = px + (y * w + x) * 4U; printf(" %02x%02x%02x", q[0], q[1], q[2]); } printf("\\n"); return 0; }
static uint32_t speed_now = 100U;
static int p_processor(uint32_t percent) { if (percent < 100U || percent > 233U || host.phase == SEGA_MOD_PHASE_RENDER || host.phase == SEGA_MOD_PHASE_RESET) { printf("BAD-PROCESSOR\\n"); return SEGA_MOD_E_RANGE; }
  if (percent != speed_now) printf("processor %u\\n", speed_now = percent); return 0; }
static const SegaModPlayersApi players_api = {sizeof players_api, 0U, p_online, p_view, p_processor};
static void commit(void)'''


@unittest.skipUnless(SDK and tomllib is not None and (pathlib.Path(SDK) / "sdk/segarecomp_mod_players.h").is_file(), "needs an SDK with native ABI 2 minor 10 (segarecomp_mod_players.h)")
class Sonic2Coop(Sonic2):
    PROJECT = S2C; WARP_ROW, ROWS, SCREENS_ROW, JOIN_ROW, MINOR = 8, 9, 6, 7, 10
    HARNESS = HARNESS.replace("static void commit(void)", PLAYERS, 1).replace("features.vdp = &vdph;", "features.vdp = &vdph; features.players = &players_api;", 1).replace(
        "    else if (sscanf(line, \"side %u\", &a) == 1)", "    else if (sscanf(line, \"online %u\", &a) == 1) online_now = a;\n    else if (sscanf(line, \"side %u\", &a) == 1)", 1)
    assert "&players_api;" in HARNESS and "online %u" in HARNESS
    PARTNER = ["ram f711 1 1", "ram b040 1 2", "ram b048 2 700", "ram b04c 2 110", "ram f708 2 6", "ram eec8 2 0", "ram eeca 2 a00", "ram eecc 2 0", "ram eece 2 120"]   # far from the first player, inside the camera's bounds

    def test_the_manifest(self):
        m, w = (tomllib.loads((d / "mod.toml").read_text()) for d in (S2C, S2))
        self.assertEqual((m["abi"]["native"], m["abi"]["minor"], m["geometry"], m["presentation"], m["scene"], m["target"]), (2, 10, w["geometry"], w["presentation"], w["scene"], w["target"]))
        self.assertIn("render.players", m["capabilities"]["required"]); self.assertLessEqual(len(m["memory"]), 16)

    def test_one_player_gets_the_widescreen_package_and_nothing_else(self):
        """Byte for byte: the same scripts through both providers, with a computer partner in the act."""
        class Alone(Sonic2): pass
        Alone.setUpClass()
        try:
            for lines in (self.play(level=Level(128, 0x9000, 5)) + self.PARTNER + ["pad 28"] + self.frames(6), self.play(mode=0x10) + self.frames(2), self.play(mode=4) + self.press(A) + self.frames(4), self.play(mode=8) + self.PARTNER + self.frames(3),
                          self.play() + ["ram ffd8 2 1"] + self.PARTNER + self.frames(3)):
                self.assertEqual(self.run_script(lines), subprocess.run([str(Alone.tmp / "t")], input="\n".join(Alone.head + lines) + "\n", capture_output=True, text=True, timeout=60).stdout.splitlines())
        finally: Alone.tearDownClass()

    def test_the_processor_is_faster_only_while_two_play(self):
        self.assertFalse(self.pick(self.run_script(self.play() + self.PARTNER + self.frames(4)), "processor", "BAD-"))
        lines = self.play() + self.PARTNER + ["pad2 8"] + self.frames(3); out = self.run_script(lines + ["pad2 0"] + self.frames(3) + ["ram b040 1 0"] + self.frames(2) + ["ram b040 1 2", "pad2 8"] + self.frames(2) + ["ram f600 1 4"] + self.frames(2))
        self.assertEqual(self.pick(out, "processor", "BAD-"), ["processor 140", "processor 100", "processor 140", "processor 100"])

    def two(self, level, side=39, before=()):
        """Both in play, the second one's camera where the package put it, as the running game copies it for its sprites."""
        lines = self.play(side=side, level=level) + self.PARTNER + list(before) + ["pad2 8"] + self.frames(1) + ["pad2 0"] + self.frames(2)
        out = self.run_script(lines); cam = {a: int([l for l in out if l.startswith("write %s 2 " % a)][-1].split()[3], 16) for a in ("ee20", "ee24")}
        for t in range(1, 0x500):
            c = t % 15 + 1; lines += ["vram %x 4 %x" % (t * 32 + y * 4, c * 0x11111111) for y in range(8)]
        lines += ["cram %d %x" % (i, (i & 7) << 1 | (i >> 3) << 5) for i in range(64)] + ["ram e7f8 2 %x" % cam["ee20"], "ram e7fa 2 %x" % cam["ee24"], "echo MARK"]
        return lines, out, cam["ee20"], cam["ee24"]

    def test_the_second_button_gives_a_camera_of_ones_own(self):
        _, out, x, y = self.two(None)
        for w in ("write e7f0 2 2", "write e7f6 2 1", "write f702 2 258"): self.assertIn(w, out)
        self.assertEqual((x, y), (0x700 - 160, 0x110 - 96))
        between = [l for l in out if l.startswith("write e7f")][-2:]   # what sleeps: from right of the first view to left of the second
        self.assertEqual(between, ["write e7fc 2 %x" % (0x305 + 0x240), "write e7fe 2 %x" % (x - 0x100 - 0x305 - 0x240)])

    def test_far_sprites_are_left_out_of_the_games_own_picture_on_a_shared_screen(self):
        for side in (0, 39):
            lines = self.two(None, side)[0] + ["ram ffd8 2 0", "ram f63a 2 1"] + self.table([(7, 300, [0]), (5, 200, [0])]) + ["ram f806 2 226"]   # column 550: eleven bits
            out = self.run_script(lines + self.press(START) + self.frames(2)); last = out[max(i for i, l in enumerate(out) if l.startswith("scene ")):]
            self.assertEqual(self.pick(last, "suppress"), ["suppress 0"], side)

    def test_death_eggs_doors_are_shut_in_both_pictures(self):
        hold = ["ram %x 2 e00" % ZONE, "ram eec8 2 224", "ram eeca 2 224", "ram ee00 2 224", "ram f800 4 c80500", "ram f804 4 0"]
        def picture(x):
            lines = self.two(Level(self.CHUNK, self.BLOCKS, 11), 64)[0]; out = self.run_script(lines + hold + ["ram eeca 2 %x" % x, "ram e7f8 2 224", "ram e7fa 2 c8"] + ["vram %x 4 %x" % (0x6500 + i * 4, 0xFFFFFFFF) for i in range(32)] + self.frames(3)); return {int(l.split()[2]): l.split()[3:] for l in self.pick(out[out.index("MARK"):], "view ")}
        shut, free = picture(0x224), picture(0x1000)
        for who in (0, 1):
            if who in shut: self.assertNotEqual(shut[who], free[who], who)
        self.assertIn(0, shut)

    def test_the_second_picture_shows_the_level_where_the_second_player_is(self):
        level = Level(self.CHUNK, self.BLOCKS, 11)
        for online, side, width in ((0, 39, 398), (1, 0, 320), (1, 39, 398), (1, 64, 448), (1, 238, 796)):
            lines, _, cx, cy = self.two(level, side); out = self.run_script(lines + ["online %d" % online] + self.frames(1)); out = out[out.index("MARK"):]
            views = {int(l.split()[2]): l.split() for l in self.pick(out, "view ")}
            self.assertEqual((sorted(views), views[0][1], views[2][1]), ([0, 2], str(width), "320"), (online, side))
            seen, colours = {}, views[0][3:]
            left = min(max((width - 320) // 2, 0), cx); columns = width // 8 if width % 8 <= 4 else width // 8 + 1
            for n, colour in enumerate(colours):
                px, py = n % columns * 8 + 4, n // columns * 5 + 2
                if 40 <= px < width - 40:
                    w = level.word(0, (cx - left + px) // 8, (cy + py) // 8)
                    if w & 0x7FF: seen.setdefault((w >> 13 & 3) * 16 + (w & 0x7FF) % 15 + 1, set()).add(colour)
            self.assertGreater(len(seen), 40); self.assertEqual({len(c) for c in seen.values()}, {1}, (online, side)); self.assertEqual(len({min(c) for c in seen.values()}), len(seen))

    def seen(self, before, side=39, level=None):
        """The second picture as rows of colours, one for every fifth line, and its width."""
        out = self.run_script(self.two(level, side)[0] + before + ["online 1"] + self.frames(1)); v = self.pick(out[out.index("MARK"):], "view 448 0", "view 398 0")[-1].split()
        width = int(v[1]); n = (width - 4 + 7) // 8; return [v[3 + i:3 + i + n] for i in range(0, len(v) - 3, n)], width

    def test_sprites_beside_the_picture_are_drawn_where_they_are(self):
        at = ["vram %x 4 66666666" % (0x600 * 32 + i * 4) for i in range(8 * 16)]
        for x in (-60, 8, 380):   # from the camera: left of the game's 320 columns, in them, and right of them
            rows, width = self.seen(at + ["ram dd00 2 %x" % (128 + 104), "ram dd02 2 f00", "ram dd04 2 8600", "ram dd06 2 %x" % ((128 + x) & 0x7FF)], 64)
            one = rows[22]; inside = {i for i, c in enumerate(one) if 64 + x <= i * 8 + 4 < 64 + x + 32}   # line 112, sprite from 104 to 136
            self.assertEqual({i for i, c in enumerate(one) if c == one[min(inside)]} & set(range(min(inside) - 2, max(inside) + 3)), inside, x)

    def test_under_water_the_second_picture_has_the_colours_under_water(self):
        wet = ["ram f730 1 1", "ram f646 2 %x" % (0x110 - 96 + 100)] + ["ram %x 2 e" % (0xFB00 + i * 2) for i in range(64)] + ["ram %x 2 e00" % (0xF080 + i * 2) for i in range(64)]   # all red above, all blue below
        rows, width = self.seen(wet)
        self.assertEqual(({c[2:] for r in rows[14:20] for c in r}, {c[:4] for r in rows[20:40] for c in r[16:]}), ({"0000"}, {"0000"}))

    def test_the_partner_comes_along_where_the_game_leaves_them_out(self):
        for zone, online, pad, comes in ((6, 1, 0, True), (0xE, 1, 0, True), (0x10, 1, 0, True), (6, 0, 0, False), (6, 0, 0x10, True), (0, 1, 0, False)):
            out = self.run_script(self.play() + ["ram b000 1 1", "ram b040 1 0", "ram %x 1 %x" % (ZONE, zone), "online %d" % online, "pad2 %x" % pad, "echo MARK"] + self.frames(1))
            self.assertEqual("write b040 1 2" in out[out.index("MARK"):], comes, (zone, online, pad))

    def test_a_partner_outside_of_a_closed_arena_flies_in(self):
        arena = ["ram b064 1 2", "ram eef8 2 2000", "ram eefa 2 2000", "ram eefc 2 0", "ram eefe 2 200"]; lines = self.two(None)[0]
        for bounds, flies in ((arena, True), (arena[:1] + ["ram eef8 2 0", "ram eefa 2 a00", "ram eefe 2 200"], False)):
            out = self.run_script(lines + bounds + self.frames(1)); out = out[out.index("MARK"):]
            self.assertEqual(("write b048 2 4000" in out, "write f708 2 2" in out), (flies, flies))

    def test_in_death_egg_the_second_player_stays_near(self):
        out = self.run_script(self.two(None)[0] + ["ram b064 1 2", "ram eefa 2 a00", "ram eefe 2 120", "ram %x 1 e" % ZONE] + self.frames(1)); self.assertIn("write b048 2 %x" % (0x305 + 416), out[out.index("MARK"):])

    def near(self):
        """Both in one picture."""
        return self.play() + self.PARTNER + ["ram b048 2 3c0", "ram b00c 2 100", "ram b04c 2 a0", "pad2 8"] + self.frames(2) + ["ram e7f8 2 380", "ram e7fa 2 48"]

    def test_the_two_pictures_of_one_screen_join_only_when_that_is_chosen(self):
        join = self.paused() + self.frames(1) + self.row(self.JOIN_ROW) + self.press(RIGHT) + self.press(B) + ["ram f63a 2 0"] + self.frames(2)
        for before, online, second in (([], 0, True), (join, 0, False), (join, 1, True)):
            out = self.run_script(self.near() + before + ["online %d" % online, "echo MARK"] + self.frames(2)); out = out[out.index("MARK"):]
            self.assertEqual((bool(self.pick(out, "view ")), bool(self.pick(out, "first "))), (second, second and online == 0), (bool(before), online))

    def test_the_joined_picture_does_not_go_back_and_forth(self):
        """Whatever the width of the picture asked for, one place of the second player gives one answer: joined near the middle, kept until they leave, and two pictures until they are near again."""
        lines = self.near() + self.paused() + self.frames(1) + self.row(self.JOIN_ROW) + self.press(RIGHT) + self.press(B) + ["ram f63a 2 0"] + self.frames(2)
        for dx, two in ((0x80, False), (0x150, False), (0x180, True), (0x150, True), (0x130, True), (0x80, False)):
            lines += ["ram b048 2 %x" % (0x305 + dx), "echo AT"]
            for side in (39, 110, 39, 110): lines += ["side %d" % side] + self.frames(1) + ["echo F"]
            out = self.run_script(lines); frames = "\n".join(out[len(out) - 1 - out[::-1].index("AT"):]).split("\nF")[1:4]; self.assertEqual([("view " in f) for f in frames], [two] * 3, hex(dx))

    def test_the_first_divided_picture_keeps_the_games_own(self):
        """The window is divided from the next frame on; until then it shows the first picture at its full width."""
        out = self.run_script(self.play(side=238) + self.PARTNER + ["pad2 8"] + self.frames(1) + ["echo MARK"] + self.frames(4)); kinds = [l.split()[0] for l in out if l.startswith(("first ", "view 796"))]
        self.assertEqual(kinds[:3], ["view", "first", "view"])

    def test_the_first_players_picture_on_one_screen_is_made_like_the_second_ones(self):
        lines = self.two(Level(self.CHUNK, self.BLOCKS, 11), 39)[0]
        for side, width, black in ((39, 398, 0), (238, 796, 110)):   # objects reach 128 columns to each side: what the window shows beyond that is black, in both pictures
            out = self.run_script(lines + ["side %d" % side] + self.frames(1)); out = out[out.index("MARK"):]
            for v in (self.pick(out, "first ")[-1].split(), [l for l in self.pick(out, "view ") if l.split()[2] == "0"][-1].split()):
                n = len(range(4, width, 8)); self.assertEqual(int(v[1]), width)
                for i in range(0, len(v) - 3, n):
                    row = v[3 + i:3 + i + n]; self.assertEqual({row[k] for k in range(n) if not black <= 4 + 8 * k < width - black} - {"000000"}, set())

    def test_an_interrupt_without_a_finished_picture_changes_nothing(self):
        lines = self.two(Level(self.CHUNK, self.BLOCKS, 11))[0] + ["ram f616 2 48", "ram f618 2 10", "ram f624 2 8adf", "ram f62a 1 8", "echo WHOLE"] + self.frames(1)
        half = ["ram f62a 1 0", "ram f616 2 60", "ram e7f8 2 300", "ram e7fa 2 20", "ram ee00 2 400", "echo HALF"] + self.frames(1)
        out = self.run_script(lines + half); whole, late = out[out.index("WHOLE"):out.index("HALF")], out[out.index("HALF"):]
        for kind in ("first ", "view "): self.assertEqual(self.pick(whole, kind), self.pick(late, kind))
        self.assertTrue(self.pick(late, "view ")); self.assertFalse([l for l in late if l.startswith("write df88")]); self.assertIn("write df88 2 48", whole); self.assertIn("write df8c 2 8adf", whole)
        out = self.run_script(lines + half + ["ram f62a 1 8", "echo NEXT"] + self.frames(1)); self.assertNotEqual(self.pick(late, "view "), self.pick(out[out.index("NEXT"):], "view "))

    def test_who_has_played_has_their_picture_from_the_start_of_the_next_act(self):
        out = self.run_script(self.two(None)[0] + ["ram f711 1 0", "ram b040 1 0"] + self.frames(2) + ["ram b040 1 2"] + self.frames(1) + ["echo CARD"] + self.frames(1) + ["ram f711 1 1", "echo MARK"] + self.frames(1))
        self.assertFalse(self.pick(out[out.index("CARD"):out.index("MARK")], "view ")); self.assertTrue(self.pick(out[out.index("MARK"):], "view "))

    def test_of_two_sprites_the_one_in_front_is_seen_whatever_its_priority(self):
        def spot(front, back):
            t = []
            for c, v in ((0x600, 0x66666666), (0x610, 0x77777777)): t += ["vram %x 4 %x" % (c * 32 + i * 4, v) for i in range(8 * 16)]
            rows, _ = self.seen(t + ["ram dd00 2 e8", "ram dd02 2 f01", "ram dd04 2 %x" % front, "ram dd06 2 a8", "ram dd08 2 e8", "ram dd0a 2 f00", "ram dd0c 2 %x" % back, "ram dd0e 2 a8"], 64); return rows[22][(64 + 40 + 12) // 8]
        self.assertNotEqual(spot(0x8600, 0x8610), spot(0x8610, 0x8600)); self.assertNotEqual(spot(0x0600, 0x8610), spot(0x8610, 0x8610))

    def test_the_menu_is_for_both_and_turns_it_off(self):
        lines, _, _, _ = self.two(None); out = self.run_script(lines + self.paused() + ["echo MENU"] + self.frames(1) + self.row(self.SCREENS_ROW) + self.press(RIGHT) + ["echo OFF"] + self.press(B) + ["ram f63a 2 0", "pad2 8"] + self.frames(3))
        self.assertFalse(self.pick(out[out.index("MENU"):], "view ", "first ")); self.assertIn("write e7f0 2 0", out); self.assertFalse(self.pick(out[out.index("OFF"):], "write f702"))

    def test_not_without_a_partner_nor_in_the_split_screen(self):
        for off in ("ram b040 1 0", "ram ffd8 2 1", "ram f600 1 8", "ram ff70 2 2"):
            out = self.run_script(self.play() + self.PARTNER + [off, "pad2 8"] + self.frames(3)); self.assertFalse(self.pick(out, "view ") + [l for l in out if l.startswith("write e7f0") and l.endswith(" 1")], off)

@NEEDS
class Sonic3K(Game, unittest.TestCase):
    PROJECT = S3K; CAM = (0xEE78, 0xEE7C); ROUTINE = 5
    SECOND_ACT, INVINCIBLE, TITLE, SELECT = 1, (0xB02B, 2), ["ram b000 4 482c", "ram b094 4 4b54"], ["write ff86 1 2"]
    def lay(self, level, ram, words):
        words.update({0x8000: level.COLS, 0x8002: level.COLS, 0x8004: level.ROWS, 0x8006: level.ROWS})
        for r in range(level.ROWS): words[0x8008 + r * 4] = 0x8100 + r * 0x40; words[0x800A + r * 4] = 0x8400 + r * 0x40
        self.layout_rows(level, ram, 0x8100, 0x8400, 0x40)
    def test_shields_replace_each_other(self):
        for name, bit, routine in (("FIRE SHIELD", 0x11, 0x195A6), ("LIGHTNING", 0x21, 0x196C2), ("BUBBLE", 0x41, 0x198BE)):
            w = self.monitor(name, ["ram b02b 1 71"]); self.assertIn("write b02b 1 %x" % bit, w); self.assertIn("write cce8 4 %x" % routine, w)
        self.assertFalse(self.monitor("LIGHTNING", ["ram b02a 1 40"]), "water puts it out")
    def test_hyper(self):
        w = self.monitor("GO HYPER"); self.assertIn("write ffb0 1 7", w); self.assertIn("write ffb1 1 7", w); self.assertIn("write fe20 2 32", w)
    def test_a_stage_in_between_leads_back(self):
        w = self.warp(-1)
        for x in ("write fe2c 2 0", "write fe3c 2 305", "write fe3e 2 48", "write fe10 2 1500", "write ee4e 2 1500", "write fe02 2 1", "write fe48 1 2", "write ff97 1 1"): self.assertIn(x, w)
        w = self.warp(-4)
        for x in ("write fe48 1 1", "write fe5a 2 305", "write f600 1 34"): self.assertIn(x, w)
        self.assertFalse([x for x in w if x.startswith("write fe02")])
    @staticmethod
    def ball(turn, walked):
        """The checkered ball by plain geometry: where the ray of a pixel meets it."""
        def at(x, y):
            dx, dy = (x - 159.5) / 256, (y - 112.09) / 256; up, dist, r = .74427, .92281, .99267
            a = dx * dx + dy * dy + 1; b = dy * up + dist; q = b * b - a * (up * up + dist * dist - r * r)
            if q < 0: return 0
            s = (b - math.sqrt(q)) / a; X, Y, Z = s * dx / r, (s * dy - up) / r, (s - dist) / r
            tilt = math.atan2(.708342, .705869); Y, Z = Y * math.cos(tilt) + Z * math.sin(tilt), -Y * math.sin(tilt) + Z * math.cos(tilt)
            X, Z = X * math.cos(turn) - Z * math.sin(turn), X * math.sin(turn) + Z * math.cos(turn)
            return 1 + (math.floor(8 + math.asin(max(-1, min(1, X))) / .08723) + math.floor(6 + math.atan2(Z, -Y) / .08723 + walked) & 1)
        return at
    def test_the_ball_goes_on_to_its_horizon(self):
        for side in (39, 101, 238):
            for step, turn, walked in ((0, 0, 0), (5, 0, 5 / 8), (18, 3 * math.pi / 16, 0)):
                ball = self.ball(turn, walked); got = self.picture(320, ball, ["ram e420 2 %x" % step], side, 0x34)
                self.same(got, 320, side, ball, .02)
    def test_what_lies_on_the_ball_is_drawn_from_the_board(self):
        ball = self.ball(0, 0); rom = ["ram %x 2 40" % (0xA464 + i * 2) for i in range(16)] + ["ram a4a4 2 1", "ram a4a6 1 f8", "ram a4a7 1 5", "ram a4a8 2 0", "ram a4aa 2 fff8"]   # one 16 x 16 piece for every size
        kind = ["ram e488 4 a464", "ram e48c 2 64b0"] + ["vram %x 4 55555555" % (0x4B0 * 32 + i * 4) for i in range(32)]
        got = self.picture(320, ball, rom + kind + ["ram %x 1 1" % (0xF100 + i) for i in range(1024)], 101, 0x34)
        there = {x for (_, x), w in got.items() if w == self.CRAM[5]}
        self.assertTrue([x for x in there if x < 0]); self.assertTrue([x for x in there if x >= 320])
        self.assertTrue(there <= set(range(-128, 16)) | set(range(304, 448)), "only the margins and the picture's outermost columns")
        self.assertNotIn(self.CRAM[5], self.picture(320, ball, rom + kind, 101, 0x34).values())
    def test_another_picture_in_the_blue_spheres_is_not_drawn_over(self): self.assertFalse(self.picture(320, lambda x, y: 6 if x // 8 & 1 else 0, mode=0x34))
    def test_competition_has_no_menu(self):
        self.assertFalse(self.pick(self.run_script(self.play() + ["ram ffe8 2 ffff"] + self.paused() + ["pad 40"] + self.frames(1)), "setpad", "write"))


class Sources(unittest.TestCase):
    def test_the_shared_header_is_the_same_everywhere(self):
        want = (S1 / "src/deluxe.h").read_bytes()
        for d in (S2, S2B, S3K): self.assertEqual((d / "src/deluxe.h").read_bytes(), want, d.name)
        for d in (S2B, S3K): self.assertEqual((d / "src/canvas.h").read_bytes(), (S2 / "src/canvas.h").read_bytes(), d.name)
        for f in ("deluxe.h", "canvas.h"): self.assertEqual((S2C / "src" / f).read_bytes(), (S2 / "src" / f).read_bytes(), f)
        self.assertEqual((S2 / "src/provider.c").read_bytes(), (S2B / "src/provider.c").read_bytes())

    def test_the_image_deltas_are_the_published_ones(self):
        for d, old in ((S1, "sonic-1/native-widescreen/source/sonic1-native-widescreen.bps"), (S3K, "sonic-3-and-knuckles/native-widescreen/source/sonic3k-native-widescreen.bps")):
            if (G / old).is_file(): self.assertEqual((d / "bps/game.bps").read_bytes(), (G / old).read_bytes())


if __name__ == "__main__": unittest.main()
