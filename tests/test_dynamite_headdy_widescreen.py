"""Dynamite Headdy Widescreen (patches/genesis/dynamite-headdy/widescreen): the provider's contract on FABRICATED work RAM and VRAM (no ROM, no game data), through the mock ABI 2 host of
test_castle_provider.py with test_lion_king_widescreen.py's frame view and bitmap layers, extended with suppress_sprites and a curtain probe: the stages, the placement inside a stage's ends, the
curtain, the relocated spotlights, the pause menu, the head box, the stage select, rumble, the state, and the manifest.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, re, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P
import test_lion_king_widescreen as L

ROOT = P.ROOT
PROJECT = ROOT / "patches/genesis/dynamite-headdy/widescreen"
SDK, CC = P.SDK, P.CC
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Dynamite Headdy tests would be skipped")

OBJ, HEALTH, OBJ_X, OBJ_Y, CONTENTS = 0xD000, 0xD200, 0xD400, 0xD500, 0xE0FE
MODE, STEP, PAUSE, CAM, ROOM, LIVES, SEQ, HEAD = 0xE802, 0xE804, 0xE806, 0xE814, 0xE8AA, 0xE8EC, 0xE8FE, 0xEE0A
UP, DOWN, LEFT, RIGHT, B, C, A, START = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
PLAY, CHANGE, TITLE, DEMO = 0x20, 0x1C, 0x0C, 0x28
MENU = "4 1 0 0 208 160 3"
SAT = 0xF800

# every bitmap also reports line 100's opaque columns (the curtain's width: no spotlight reaches that line)
HARNESS = L.HARNESS.replace(
    "static uint8_t *asset_data;",
    "static int a_suppress(const uint8_t *e, uint32_t n) { uint32_t i; if (e == NULL || n == 0U || n > 80U) { printf(\"BAD-SUPPRESS\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"suppress\"); for (i = 0; i < n; ++i) printf(\" %u\", e[i]); printf(\"\\n\"); return 0; }\n"
    "static int columns_on; static int32_t column[2][20];\n"
    "static int a_columns(uint32_t p, int32_t first, const int16_t *v, uint32_t n) { uint32_t i; if (p > 1U || v == NULL || first < -10 || first + (int32_t)n > 30) { printf(\"BAD-COLUMNS\\n\"); return SEGA_MOD_E_RANGE; }\n"
    "  printf(\"columns %u %d\", p, first); for (i = 0; i < n; ++i) printf(\" %d\", v[i]); printf(\"\\n\"); return 0; }\n"
    "static int h_columns(const uint16_t r[24]) { (void)r; return columns_on; }\n"
    "static int h_vscroll2(const uint8_t v[80], const uint16_t r[24], unsigned p, unsigned c, int32_t *out) { (void)v; (void)r; *out = column[p & 1U][c / 2U % 20U]; return 0; }\nstatic uint8_t *asset_data;", 1).replace(
    "api.overlay_bitmap = a_bitmap;", "api.overlay_bitmap = a_bitmap; api.suppress_sprites = a_suppress; api.scenery_column_scroll = a_columns;", 1).replace(
    "  printf(\"bitmap %d %d %u %u %u %u\\n\", x, y, w, h, n, sum); return 0; }",
    "  printf(\"bitmap %d %d %u %u %u %u\\n\", x, y, w, h, n, sum);\n"
    "  if (h == 224U) { uint32_t first = w, last = 0U, count = 0U; for (i = 0; i < w; ++i) if (px[100U * stride + i * 4U + 3U] != 0U) { if (first == w) first = i; last = i; ++count; } printf(\"line100 %u %u %u\\n\", count, first, last); }\n"
    "  return 0; }", 1).replace(
    "    else if (strncmp(line, \"noasset\", 7) == 0)",
    "    else if (sscanf(line, \"side %u\", &a) == 1) { view.side = a; frame_on = 1; }\n"
    "    else if (sscanf(line, \"column %u %u %d\", &a, &b, (int *)&c) == 3) { column[a & 1U][b % 20U] = (int32_t)(int)c; columns_on = 1; vdph.read_vscroll = h_vscroll2; vdph.vscroll_is_per_column = h_columns; }\n"
    "    else if (strncmp(line, \"nocolumns\", 9) == 0) api.scenery_column_scroll = NULL;\n"
    "    else if (strncmp(line, \"nosuppress\", 10) == 0) api.suppress_sprites = NULL;\n    else if (strncmp(line, \"noasset\", 7) == 0)", 1)
assert "a_suppress;" in HARNESS and "line100" in HARNESS and "nosuppress" in HARNESS

SOURCE = (PROJECT / "src/provider.c").read_text()
STAGES = {int(r, 16): (scene, left, right) for r, scene, left, right in re.findall(r'\{(0x[0-9A-F]{2})U, [01]U, "([a-z0-9-]+)", ([^,]+), ([^}]+)\}', SOURCE)}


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
        r = subprocess.run([CC, "-std=c11", *defs[:2], *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, lines):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        head = ["range %x %d %d" % (x["offset"], x["length"], 1 if x["access"] == "read-write" else 0) for x in m["memory"]]
        r = subprocess.run([str(self.tmp / "t")], input="\n".join(head + [x for l in lines for x in ([l, l.replace("margin", "side")] if l.startswith("margin") else [l])]) + "\n", capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertNotIn("FAULT", r.stdout)
        self.assertNotIn("BAD-", r.stdout)
        return r.stdout.splitlines()

    @staticmethod
    def frame(k): return ["frame %d" % k, "phase input", "phase post-input", "phase frame-end", "phase render"]

    def frames(self, n, k=1): return [x for i in range(n) for x in self.frame(k + i)]

    @staticmethod
    def world(room=0x0C, cam=0x300, mode=PLAY, step=0):
        return ["ram %x 2 %x" % (a, v) for a, v in ((MODE, mode), (STEP, step), (ROOM, room), (CAM, cam & 0xFFFF), (HEALTH, 32), (LIVES, 3), (OBJ, 0x8080), (OBJ_X, 0x100), (OBJ_Y, 0x100))] + \
               ["hscroll %d" % L.sx(-cam), "reg 5 7c", "reg 1 64"]

    def opened(self, room=0x0C, cam=0x300, margin=39, n=30):
        return ["init"] + self.world(room, cam) + ["margin %d" % margin] + self.frames(n)

    @staticmethod
    def after(out, mark="MARK"): return out[out.index(mark):]

    @staticmethod
    def pick(out, *prefixes): return [l for l in out if l.startswith(prefixes)]

    # ---- the stages ----
    def test_every_scrolling_stage_is_declared_and_every_other_room_is_not(self):
        self.assertEqual(len(STAGES), 27)
        for room in range(0, 0x5C, 2):
            out = self.after(self.run_script(self.opened(room) + ["echo MARK"] + self.frame(40)))
            if room in STAGES:
                self.assertIn("scene " + STAGES[room][0], out, hex(room))
                self.assertEqual(self.pick(out, "generic"), ["generic %d 224 " % p + " ".join(["ff"] * 28) for p in (0, 1)])
            else:
                self.assertFalse(self.pick(out, "scene", "generic", "view_left"), hex(room))
                self.assertEqual(self.pick(out, "line100"), ["line100 39 0 38", "line100 39 25 63"], "a one-screen room: both margins are curtain")

    def test_no_guest_write_and_no_input_change_by_default(self):
        out = self.run_script(self.opened() + ["pad 1b"] + self.frames(4, 40) + ["pad 0", "ram %x 2 1" % HEALTH, "ram %x 2 1" % LIVES] + self.frames(4, 50))
        self.assertFalse(self.pick(out, "write", "setpad"))

    def test_nothing_wide_at_the_original_aspect(self):
        out = self.run_script(self.opened(margin=0) + self.sat(self.HUD) + self.frames(2, 60))
        self.assertIn("scene stage-2-1", out)
        self.assertFalse(self.pick(out, "view_left", "lbitmap", "suppress"))

    # ---- the placement and the curtain at a stage's ends ----
    def test_the_view_stays_inside_the_stage_and_the_curtain_covers_only_what_is_beyond_it(self):
        for room in STAGES:
            left, right = (int(v.replace("NO_END", "0x3FFFFFFF"), 0) if not v.startswith("-") else -0x3FFFFFFF for v in STAGES[room][1:])
            ends = [c for c in (max(left, 0), max(left, 0) + 20, max(left, 0) + 90, min(right, 0x3000) - 320 - 20, min(right, 0x3000) - 320) if c >= 0]
            for margin in (39, 64, 53):
                for cam in ends:
                    out = self.after(self.run_script(self.opened(room, cam, margin) + ["echo MARK"] + self.frame(40)))
                    l, m = map(int, self.pick(out, "view_left")[0].split()[1:])
                    rm = 2 * m - l
                    self.assertEqual(m, margin)
                    self.assertTrue(0 <= l <= 64 and 0 <= rm <= 64, "never more than 64 pixels past the picture")
                    want = [max(left - (cam - l), 0), max(cam + 320 + rm - right, 0)]
                    got = [0, 0]
                    for i, line in zip([int(x.split()[2]) // 2 for x in self.pick(out, "lbitmap")], self.pick(out, "line100")): got[i] = int(line.split()[1])
                    self.assertEqual(got, want, (hex(room), hex(cam), margin, l))

    def test_the_placement_follows_the_frames_own_scroll(self):
        for shown, want in ((0x104, 0x104), (0x100, 0x100), (0x180, 0x100)):   # a scroll far from the camera word is not the picture's place
            out = self.after(self.run_script(["init"] + self.world(0x0C, 0x100) + ["hscroll %d" % L.sx(-shown), "margin 39"] + self.frames(30) + ["echo MARK"] + self.frame(40)))
            self.assertEqual(self.pick(out, "view_left"), ["view_left %d 39" % max(want - 0x100, 14)])

    def test_the_margins_move_no_faster_than_the_camera(self):
        lines, cams = self.opened(0x0C, 0x100) + ["echo MARK"], list(range(0x100, 0x180, 3)) + list(range(0x180, 0x100, -5)) + list(range(0x700 - 320 - 90, 0x700 - 320, 4))
        for i, cam in enumerate(cams): lines += ["ram %x 2 %x" % (CAM, cam), "hscroll %d" % L.sx(-cam)] + self.frame(50 + i)
        lefts = [int(l.split()[1]) for l in self.pick(self.after(self.run_script(lines)), "view_left")]
        self.assertEqual(len(lefts), len(cams))
        for (c0, l0), (c1, l1) in zip(zip(cams, lefts), zip(cams[1:], lefts[1:])):
            if abs(c1 - c0) <= 8: self.assertLessEqual(abs(l1 - l0), abs(c1 - c0))

    # ---- the curtain's way ----
    def covers(self, out):
        """per rendered frame (split at the view_left / lbitmap declarations) the left and right curtain widths"""
        res = []
        for l in out:
            if l.startswith("echo-frame"): res.append([0, 0])
            elif l.startswith("lbitmap"): side = int(l.split()[2]) // 2
            elif l.startswith("line100"): res[-1][side] = int(l.split()[1])
        return res

    def walk(self, segments, margin=39):
        lines, k = ["init", "margin %d" % margin], 1
        for world, n in segments:
            lines += world
            for _ in range(n): lines += ["frame %d" % k, "phase input", "phase post-input", "phase frame-end", "echo echo-frame", "phase render"]; k += 1
        return self.covers(self.run_script(lines))

    def test_the_curtain_opens_with_the_new_stage_and_closes_before_the_next_is_loaded(self):
        new = self.walk([(self.world(0x0C, 0x300, CHANGE, 8), 3), (self.world(0x0C, 0x300, CHANGE, 0xC), 28), (self.world(0x0C, 0x300), 10)])
        self.assertEqual(new[:3], [[39, 39]] * 3, "the card: shut")
        self.assertEqual(new[-10:], [[0, 0]] * 10, "open for good")
        for side in (0, 1): self.assertEqual([c[side] for c in new[3:]], sorted((c[side] for c in new[3:]), reverse=True), "opens in one move")
        # the game leaves: the room word already names the next stage while the old picture is still shown
        old = self.walk([(self.world(0x0C, 0x300), 30), (self.world(0x10, 0x300, CHANGE, 0), 5), (self.world(0x10, 0x300, CHANGE, 8), 5), (self.world(0x10, 0x300, CHANGE, 0xC), 30)])
        self.assertEqual(old[29], [0, 0])
        closing = old[30:35]
        for side in (0, 1): self.assertEqual([c[side] for c in closing], sorted(c[side] for c in closing), "closes in one move")
        self.assertEqual(closing[-1], [39, 39], "shut before the game loads")
        self.assertEqual(old[35:40], [[39, 39]] * 5)
        self.assertEqual(old[-1], [0, 0])

    def test_logos_title_cards_and_wrong_widths_are_curtain(self):
        for mode in (0, 4, 8, TITLE, 0x18, 0x24, 0x2C):
            out = self.after(self.run_script(["init"] + self.world(0x0C, 0x300, mode) + ["margin 39"] + self.frames(3) + ["echo MARK"] + self.frame(9)))
            self.assertEqual(self.pick(out, "line100"), ["line100 39 0 38", "line100 39 25 63"], mode)
        out = self.after(self.run_script(["init"] + self.world(0x0C, 0x300, DEMO) + ["margin 39"] + self.frames(30) + ["echo MARK"] + self.frame(40)))
        self.assertIn("scene stage-2-1", out, "the attract demo shows its stage")
        out = self.after(self.run_script(["init"] + self.world(0x0C) + ["margin 96", "width 256"] + self.frames(3) + ["echo MARK"] + self.frame(9)))
        self.assertEqual(self.pick(out, "line100"), ["line100 96 0 95", "line100 96 0 95"], "a 256-pixel picture at 2:1")

    # ---- the spotlights ----
    @staticmethod
    def sat(entries):
        """entries: (screen x, screen y, cells w, cells h, attribute word)"""
        out = ["cram 1 a0b0"]
        for i, (x, y, w, h, attr) in enumerate(entries):
            e = SAT + 8 * i
            out += ["vram %x 2 %x" % (e, y + 128), "vram %x 2 %x" % (e + 2, (((w - 1) << 2 | (h - 1)) << 8) | (i + 1 if i + 1 < len(entries) else 0)), "vram %x 2 %x" % (e + 4, attr), "vram %x 2 %x" % (e + 6, x + 128)]
            for t in range(w * h):
                for k in range(8): out.append("vram %x 4 11111111" % (((attr & 0x7FF) + t) * 32 + 4 * k))
        return out

    HUD = [(24, -8, 4, 4, 0x8590), (24, 24, 4, 2, 0x8580), (264, -8, 4, 4, 0x8590), (264, 24, 4, 2, 0x8588)]
    OTHERS = [(150, 24, 4, 4, 0x8590), (24, 100, 4, 4, 0x8590), (24, 24, 4, 2, 0x8588), (24, 24, 2, 2, 0x8590)]

    def test_the_spotlights_move_to_the_views_corners_and_their_originals_are_left_out(self):
        out = self.after(self.run_script(self.opened() + self.sat(self.OTHERS + self.HUD) + ["echo MARK"] + self.frame(40)))
        self.assertEqual(self.pick(out, "suppress"), ["suppress 4 5 6 7"], "only the four spotlight pieces")
        self.assertEqual(L.layers(out), ["0 1 0 0 64 224 1", "2 1 0 0 64 224 1"])
        self.assertEqual([l.split()[5] for l in self.pick(out, "bitmap")], [str(32 * 24 + 32 * 16)] * 2, "the visible lines of the lamp and the light, and nothing else")

    def test_classic_and_off(self):
        base = self.opened() + self.sat(self.HUD)
        menu = base + self.menu_open(40)
        classic = menu + self.press(DOWN, 60, 2) + self.press(RIGHT, 70) + self.leave(80)
        out = self.after(self.run_script(classic + ["echo MARK"] + self.frame(100)))
        self.assertFalse(self.pick(out, "suppress", "lbitmap"), "CLASSIC: the game's own spotlights")
        out = self.after(self.run_script(menu + self.press(DOWN, 60, 2) + self.press(LEFT, 70) + self.leave(80) + ["echo MARK"] + self.frame(100)))
        self.assertTrue(self.pick(out, "suppress"))
        self.assertTrue(all(l.split()[5] == "0" for l in self.pick(out, "bitmap")), "OFF: left out, nothing drawn")
        out = self.after(self.run_script(["nosuppress"] + base + ["echo MARK"] + self.frame(40)))
        self.assertFalse(self.pick(out, "suppress", "lbitmap"), "a host without suppress_sprites keeps the original spotlights, never two")

    # ---- the towers of stage 4-1 ----
    TOWER_Y = 0xD530

    @staticmethod
    def height(tower, step=0): return 0x180 + 8 * ((tower * 5) % 9) - step * (tower % 3)

    def tower_ram(self, step=0): return ["ram %x 2 %x" % (self.TOWER_Y + 4 * t, self.height(t, step)) for t in range(16)]

    def wanted(self, cam, n, step=0):
        """The scroll of column n of the picture, from the stage: 32-pixel towers that repeat every 512 pixels, flat ground from 0x3A0 on."""
        if cam + 16 * (n + 1) > 0x3A0: return 0
        world = -(-cam // 16) * 16 + 16 * n
        return 0x1E0 - self.height(world % 512 // 32, step)

    def tower_frame(self, cam, shown=0, ram=0):
        return self.world(0x04, cam) + self.tower_ram(ram) + ["column 0 %d %d" % (n, self.wanted(cam, n, shown)) for n in range(20)] + ["column 1 %d 256" % n for n in range(20)]

    STRIP = [(0, 32 * i, 2, 4, 0xC490) for i in range(7)]

    def test_the_towers_beside_the_picture_stand_at_their_own_height_and_the_strip_is_gone(self):
        for cam in (0x100, 0x102, 0x10F, 0x1F7, 0x260, 0x333):
            script = ["init"] + self.tower_frame(cam) + self.sat([self.HERO] + self.STRIP) + ["margin 64"] + self.frames(30) + ["echo MARK"] + self.frame(40)
            out = self.after(self.run_script(script))
            self.assertEqual(self.pick(out, "columns"), ["columns 0 -10 " + " ".join(str(self.wanted(cam, n)) for n in range(-10, 30)), "columns 1 -10 " + " ".join(["256"] * 40)], hex(cam))
            self.assertEqual(self.pick(out, "suppress"), ["suppress 1 2 3 4 5 6 7"], "all seven sprites of the strip, and nothing else")
            self.assertTrue(self.pick(out, "lbitmap"), "the host leaves sprites out only with a drawn layer")
            self.assertFalse(self.pick(self.after(self.run_script(["nocolumns"] + script)), "suppress", "columns"), "a host that cannot be told the columns keeps the strip")

    def test_moving_towers_use_the_heights_the_picture_was_drawn_with(self):
        script = ["init"] + self.tower_frame(0x200) + ["margin 39"] + self.frames(30)
        out = self.run_script(script + self.tower_frame(0x200, shown=0, ram=1) + ["echo MARK"] + self.frame(40) + self.tower_frame(0x200, shown=1, ram=2) + self.frame(41) + self.tower_frame(0x200, shown=3, ram=3) + self.frame(42))
        got = [l for l in self.pick(self.after(out), "columns 0")]
        self.assertEqual(got, ["columns 0 -10 " + " ".join(str(self.wanted(0x200, n, step)) for n in range(-10, 30)) for step in (0, 1, 3)])

    def test_the_strip_stays_at_the_original_aspect_and_other_stages_have_none(self):
        out = self.run_script(["init"] + self.tower_frame(0x200) + self.sat([self.HERO] + self.STRIP) + ["margin 0"] + self.frames(30))
        self.assertFalse(self.pick(out, "suppress", "columns"))
        out = self.run_script(self.opened() + self.sat([self.HERO] + self.STRIP) + ["echo MARK"] + self.frame(40))
        self.assertFalse(self.pick(self.after(out), "suppress", "columns"))

    # ---- one-frame ghosts ----
    def ghosts(self, shows, before=(), k0=40, step=1):
        """Draws one frame per entry of `shows` (the sprites of that frame) and gives, per frame, the entries left out."""
        script = self.opened() + list(before)
        for i, sprites in enumerate(shows): script += self.sat(sprites) + ["echo F%d" % i] + self.frame(k0 + step * i)
        out = self.run_script(script) + ["F%d" % len(shows)]
        return [[int(n) for l in self.pick(out[out.index("F%d" % i):out.index("F%d" % (i + 1))], "suppress") for n in l.split()[1:]] for i in range(len(shows))]

    HERO = (150, 100, 4, 4, 0x8300)

    def test_a_sprite_shown_for_one_frame_beside_the_picture_is_left_out(self):
        for x in (-20, -40, 320, 350):
            still, ghost = [self.HERO], [self.HERO, (x, 90, 2, 2, 0x8310)]
            self.assertEqual(self.ghosts([still] * 4 + [ghost] + [still] * 3), [[]] * 4 + [[1]] + [[]] * 3, x)

    def test_a_real_arrival_starts_one_frame_later_and_stays(self):
        still = [self.HERO]
        self.assertEqual(self.ghosts([still] * 4 + [[self.HERO, (350 - 6 * i, 90, 2, 2, 0x8310)] for i in range(8)]), [[]] * 4 + [[1]] + [[]] * 7)
        self.assertEqual(self.ghosts([still] * 4 + [[self.HERO, (300 + 10 * i, 90, 2, 2, 0x8310)] for i in range(8)]), [[]] * 12, "walking out of the picture into the margin")

    def test_a_blinking_sprite_keeps_blinking(self):
        still, on = [self.HERO], [self.HERO, (340, 90, 2, 2, 0x8310)]
        for off in (1, 2):
            shows = [still] * 4 + ([on] + [still] * off) * 3
            self.assertEqual(self.ghosts(shows), [[]] * 4 + [[1]] + [[]] * (len(shows) - 5), off)

    def test_nothing_in_the_picture_or_beyond_the_view_is_ever_left_out(self):
        still = [self.HERO]
        for x in (0, 40, 312, 304, -10, 384, -128): self.assertEqual(self.ghosts([still] * 4 + [[self.HERO, (x, 90, 2, 2, 0x8310)]]), [[]] * 5, x)

    def test_the_history_starts_afresh_after_a_jump_and_survives_a_skipped_frame(self):
        still, ghost = [self.HERO], [self.HERO, (350, 90, 2, 2, 0x8310)]
        self.assertEqual(self.ghosts([still] * 4 + [ghost], step=2), [[]] * 4 + [[1]])
        self.assertEqual(self.ghosts([still] * 2 + [ghost], k0=400), [[]] * 3)
        self.assertEqual(self.ghosts([still] * 2 + [ghost], k0=5), [[]] * 3, "back in time")

    def test_a_ghost_goes_in_every_layout_and_with_the_spotlights(self):
        ghost = self.HUD + [(350, 90, 2, 2, 0x8310)]
        self.assertEqual(self.ghosts([self.HUD] * 4 + [ghost]), [[0, 1, 2, 3]] * 4 + [[0, 1, 2, 3, 4]])
        out = self.after(self.run_script(self.opened() + self.sat([self.HERO]) + self.frames(4, 40) + self.sat([self.HERO, (350, 90, 2, 2, 0x8310)]) + ["echo MARK"] + self.frame(44)))
        self.assertTrue(self.pick(out, "lbitmap"), "the host leaves sprites out only when something is drawn")

    # ---- the pause menu ----
    def press(self, button, k, times=1):
        out = []
        for i in range(times): out += ["pad %x" % button] + self.frame(k + 2 * i) + ["pad 0"] + self.frame(k + 2 * i + 1)
        return out

    def menu_open(self, k): return ["pad %x" % START] + self.frame(k) + ["ram %x 2 1" % PAUSE, "pad 0"] + self.frame(k + 1)

    def leave(self, k): return ["pad %x" % B] + self.frame(k) + ["ram %x 2 0" % PAUSE, "pad 0"] + self.frame(k + 1) + self.frame(k + 2)

    def test_start_opens_the_menu_only_over_the_games_own_pause(self):
        out = self.run_script(self.opened() + self.menu_open(40))
        self.assertFalse(self.pick(out, "setpad"), "the game receives its own Start")
        self.assertIn(MENU, L.layers(out))
        self.assertNotIn(MENU, L.layers(self.run_script(self.opened() + ["pad 80"] + self.frame(40) + ["pad 0"] + self.frames(12, 41))), "no pause flag: no menu")
        self.assertNotIn(MENU, L.layers(self.run_script(["init"] + self.world(mode=CHANGE, step=0xC) + ["margin 39"] + self.frames(3) + self.menu_open(9))), "not in play: no menu")
        self.assertLessEqual(2 * 64 * 224 + 208 * 160, 65536, "the layers' shared pixel budget")

    def test_the_menu_takes_the_pad_and_resumes_with_the_games_own_start(self):
        out = self.after(self.run_script(self.opened() + self.menu_open(40) + ["echo MARK", "pad %x" % (DOWN | LEFT)] + self.frame(42) + ["pad %x" % (LEFT | B)] + self.frame(43) + ["pad %x" % LEFT] + self.frame(44)))
        self.assertEqual(self.pick(out, "setpad"), ["setpad 1 0", "setpad 1 80", "setpad 1 0"])

    def option(self, row, *buttons):
        out = self.opened() + self.menu_open(40) + self.press(DOWN, 42, row)
        for i, b in enumerate(buttons): out += self.press(b, 70 + 2 * i)
        return out

    def test_refill_and_invincible_never_revive(self):
        out = self.run_script(self.option(6) + ["ram %x 2 5" % HEALTH] + self.press(A, 80))
        self.assertEqual(self.pick(out, "write"), ["write %x 2 20" % HEALTH])
        self.assertFalse(self.pick(self.run_script(self.option(6) + ["ram %x 2 0" % HEALTH] + self.press(A, 80)), "write"))
        out = self.after(self.run_script(self.option(5, A) + self.leave(80) + ["echo MARK", "ram %x 2 1f" % HEALTH] + self.frame(90) + ["ram %x 2 0" % HEALTH] + self.frame(91)))
        self.assertEqual(self.pick(out, "write"), ["write %x 2 20" % HEALTH])

    def test_infinite_lives_writes_back_a_loss_and_forgets_at_the_title(self):
        out = self.after(self.run_script(self.option(4, RIGHT) + self.leave(80) + ["echo MARK", "ram %x 2 2" % LIVES] + self.frame(90) + self.world(mode=TITLE) + self.frame(91) + self.world() + ["ram %x 2 2" % LIVES] + self.frame(92)))
        self.assertEqual(self.pick(out, "write"), ["write %x 2 3" % LIVES])

    def test_auto_attack_repeats_a_held_button_only(self):
        out = self.after(self.run_script(self.option(7, A) + self.leave(80) + ["echo MARK", "pad %x" % (B | RIGHT)] + self.frames(26, 90)))
        self.assertEqual(self.pick(out, "setpad"), ["setpad 1 8"] * 6, "two gaps of three frames in 26, and the direction stays")

    # ---- the head box ----
    def give(self, setup=(), n=1): return self.option(1) + list(setup) + ["pad %x" % A] + self.frame(80) + ["ram %x 2 0" % PAUSE, "pad 0", "echo MARK"] + self.frames(n, 81)

    def writes(self, out): return {int(l.split()[1], 16): int(l.split()[3], 16) for l in self.pick(out, "write")}

    def test_a_head_box_is_written_whole_into_a_free_slot_beside_headdy(self):
        out = self.after(self.run_script(self.give(["ram %x 2 8000" % (OBJ + 80), "ram %x 2 8000" % (OBJ + 84)], 6)))
        w, lines = self.writes(out), self.pick(out, "write")
        s = 4 * 22   # slots 20 and 21 are in use
        self.assertEqual(len(lines), 2 * 23 + 1, "one box, once")
        self.assertEqual((w[OBJ_X + s], w[OBJ_Y + s], w[CONTENTS + s]), (0x100 + 28, 0x100, 0x20))
        self.assertEqual(lines[-1], "write %x 2 8085" % (OBJ + s), "the flags word last: a box never exists half made")
        self.assertTrue(all(OBJ <= a < 0xE700 and (a & 0xFF) // 4 == 22 for a in w if a != CONTENTS + s), "one slot only")
        w = self.writes(self.after(self.run_script(self.give(["ram %x 2 800" % (OBJ + 2)], 3))))
        self.assertEqual(w[OBJ_X + 80], 0x100 - 28, "facing left")

    def test_the_chosen_head_and_its_limits(self):
        ids = []
        for n in range(13):
            out = self.after(self.run_script(self.option(1, *[RIGHT] * n) + self.press(A, 110) + ["ram %x 2 0" % PAUSE, "echo MARK"] + self.frames(3, 120)))
            ids.append(self.writes(out)[CONTENTS + 80])
        self.assertEqual(ids, [0x20, 0x40, 0x60, 0x80, 0xA0, 0xE0, 0x100, 0x120, 0x140, 0x160, 0x1E0, 0x200, 0x20])
        full = ["ram %x 2 8000" % (OBJ + 4 * i) for i in range(20, 40)]
        self.assertFalse(self.writes(self.after(self.run_script(self.give(full, 100)))), "no free slot: nothing is overwritten")
        self.assertFalse(self.writes(self.after(self.run_script(self.give(full, 100) + ["ram %x 2 0" % (OBJ + 80)] + self.frames(3, 300)))), "and the wish expires")
        out = self.run_script(self.opened() + ["ram %x 2 220" % HEAD] + self.menu_open(40) + self.press(DOWN, 42) + self.press(A, 44))
        self.assertFalse(self.pick(out, "write"), "a flying suit is not a head")
        self.assertNotIn("setpad 1 80", out)

    # ---- the stage select ----
    def test_a_on_the_title_menu_plays_the_games_own_sequence(self):
        lines = ["init"] + self.world(mode=TITLE, step=0x58) + ["margin 39"] + self.frames(2) + ["pad %x" % A] + self.frame(3) + ["pad 0", "echo MARK"]
        for i in range(5): lines += self.frames(4, 10 + 4 * i) + ["ram %x 2 %x" % (SEQ, i + 1)]
        out = self.after(self.run_script(lines + self.frames(4, 40) + ["ram %x 2 5c" % STEP] + self.frame(50) + ["echo END"] + self.frames(4, 51)))
        self.assertEqual([l for l in self.pick(out, "setpad") if l != "setpad 1 0"], ["setpad 1 %x" % b for b in (C, A, LEFT, RIGHT, B, START)])
        self.assertFalse(self.pick(out, "write"), "no memory is written")
        self.assertFalse(self.pick(self.after(out, "END"), "setpad"), "the pad is the player's again")

    def test_the_title_hint_and_the_players_own_sequence(self):
        out = self.run_script(["init"] + self.world(mode=TITLE, step=0x58) + self.frames(2))
        self.assertIn("0 0 108 177 104 15 2", L.layers(out), "the hint is anchored to the picture, at 4:3 too")
        self.assertFalse(L.layers(self.run_script(["init"] + self.world(mode=TITLE, step=0x48) + self.frames(2))))
        out = self.run_script(["init"] + self.world(mode=TITLE, step=0x58) + ["ram %x 2 1" % SEQ, "pad %x" % A] + self.frames(6))
        self.assertFalse(self.pick(out, "setpad"), "the player is typing the sequence: A is theirs")

    # ---- rumble and state ----
    def test_rumble_follows_the_games_events(self):
        for what, change, want in (("a hit", ["ram %x 2 18" % HEALTH], "rumble 1 42000 60000 200"), ("a lost life", ["ram %x 2 2" % LIVES], "rumble 1 65535 32000 600"),
                                   ("a new life", ["ram %x 2 4" % LIVES], "rumble 1 12000 40000 160"), ("a new head", ["ram %x 2 40" % HEAD], "rumble 1 9000 34000 110"), ("nothing", [], None)):
            out = self.after(self.run_script(self.opened() + ["echo MARK"] + change + self.frames(2, 40)))
            self.assertEqual(self.pick(out, "rumble"), [want] if want else [], what)
        out = self.after(self.run_script(self.option(3, A) + self.leave(80) + ["echo MARK", "ram %x 2 8" % HEALTH] + self.frames(2, 90)))
        self.assertFalse(self.pick(out, "rumble"), "RUMBLE OFF")
        out = self.after(self.run_script(self.opened() + ["echo MARK"] + self.world(0x10) + ["ram %x 2 8" % HEALTH] + self.frames(2, 90)))
        self.assertFalse(self.pick(out, "rumble"), "another room: not a hit")

    def test_state_roundtrip_and_refused_loads(self):
        out = self.run_script(self.option(2, RIGHT) + ["save"])
        blob = self.pick(out, "state")[-1].split()[1:]
        self.assertEqual(len(blob), 84)
        out = self.run_script(["init", "load " + " ".join(blob), "save", "load 00", "load " + " ".join(["ff"] * 84)])
        self.assertEqual(self.pick(out, "state")[-1].split()[1:], blob)
        self.assertEqual(self.pick(out, "load"), ["load 0", "load 1", "load 1"])


class Manifest(unittest.TestCase):
    @unittest.skipIf(tomllib is None, "Python 3.11+")
    def test_the_manifest_declares_exactly_what_the_provider_uses(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual([r["sha256"] for r in m["target"]["revision"]], ["697af64f489935f9d2ca5f1b89b2467c042a0113edfbe913e354f4765ce221e0"])
        self.assertEqual(sorted(s["id"] for s in m["scene"]), sorted(v[0] for v in STAGES.values()))
        self.assertEqual([s["kind"] for s in m["source"]], ["native-c11"])
        self.assertEqual({(x["offset"], x["length"]): x["access"] for x in m["memory"]},
                         {(0xD000, 0x1700): "read-write", (0xE802, 6): "read", (0xE8AA, 2): "read", (0xE8EC, 2): "read-write", (0xE8FE, 2): "read", (0xEE0A, 2): "read"})
        self.assertEqual(m["geometry"]["aspect_max"], "2:1")

    def test_no_game_data_and_only_the_package_files(self):
        self.assertEqual(sorted(str(p.relative_to(PROJECT)) for p in PROJECT.rglob("*") if p.is_file()), ["README.md", "mod.toml", "package.json", "src/provider.c"])


if __name__ == "__main__": unittest.main()
