"""Castlevania Bloodlines Widescreen (patches/genesis/castlevania-bloodlines/widescreen): the provider's contract on FABRICATED work RAM and VRAM (no ROM, no game data), through the mock ABI 2 host of
test_castle_provider.py as extended by test_dynamite_headdy_widescreen.py: every room, the placement inside a room's ends, the walls, the title's stage chooser, the pause menu, the options, rumble,
the state and the manifest.
Needs SEGARECOMP_SDK_DIR and a C compiler for the provider tests; skipped otherwise, and CI (SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import pathlib, re, sys, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_lion_king_widescreen as L
import test_castle_widescreen as W
import test_dynamite_headdy_widescreen as D

PROJECT = W.ROOT / "patches/genesis/castlevania-bloodlines/widescreen"
ROM_LO = 0x69000   # the declared tables of the image, fabricated here with other numbers: "rom OFFSET BYTES VALUE"
MODE, STEP, DEMO, TIMER, PAUSE, PLAY, CAM, ENERGY, ROOM, BLOCK, LIVES = 0x9002, 0x9004, 0x9008, 0x900E, 0x9014, 0x90D0, 0x9222, 0x9C10, 0xFB2A, 0xFB2C, 0xFB2E
UP, DOWN, LEFT, RIGHT, B, C, A, START = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
TITLE, MAP, SETUP, GAME = 4, 6, 8, 9
RESUME, GO, BAR, RUMBLE, LIVES_ITEM, INVINCIBLE, REFILL = range(7)
SOURCE = (PROJECT / "src/provider.c").read_text()
num = lambda t: int(t.strip().strip("()").replace("FAR_END", "0x7000").replace("-", "-", 1), 0)
_rooms = SOURCE[SOURCE.index("k_room["):]; _rooms = _rooms[:_rooms.index("};")].replace("OPEN", re.search(r"#define OPEN (.*?)\s*(?:/\*|\n)", SOURCE)[1])
ROOMS = [(num(l), num(r), f, int(s)) for l, r, f, s in re.findall(r"\{([^,{}]+), ([^,{}]+), ([^,{}]+), (\d+)U?\}", _rooms)]
_stages = SOURCE[SOURCE.index("k_stage["):]; _stages = _stages[:_stages.index("};")]
STAGES = [(int(r, 0), n) for r, n in re.findall(r"\{(\w+?)U?, \"([^\"]+)\"\}", _stages)]

HARNESS = D.HARNESS.replace("static int mread(uint32_t space,", "static uint8_t rom[4096];\nstatic int mread(uint32_t space,").replace(
    "  if (space != SEGA_GEN_SPACE_M68K_WORK_RAM || !in_range(off, w, 0))",
    "  if (space == SEGA_GEN_SPACE_M68K_ROM && off >= 65536U && in_range(off, w, 0)) { for (i = 0; i < w; ++i) x = (x << 8) | rom[off - %#xU + i]; *v = x; return 0; }\n"
    "  if (space != SEGA_GEN_SPACE_M68K_WORK_RAM || off >= 65536U || !in_range(off, w, 0))" % ROM_LO).replace(
    "    else if (sscanf(line, \"vram %x %u %x\"", "    else if (sscanf(line, \"rom %%x %%u %%x\", &a, &b, &c) == 3) { unsigned k; for (k = 0; k < b; ++k) rom[a - %#xU + k] = (uint8_t)(c >> (8U * (b - 1U - k))); }\n" % ROM_LO +
    "    else if (sscanf(line, \"vram %x %u %x\"")
assert "rom[off - " in HARNESS and "rom[a - " in HARNESS


@unittest.skipUnless(W.SDK and tomllib is not None, "set SEGARECOMP_SDK_DIR to the product's platforms directory (and use Python 3.11+)")
class Provider(unittest.TestCase):
    PROJECT, HARNESS = PROJECT, HARNESS
    setUpClass, tearDownClass = classmethod(W.Provider.setUpClass.__func__), classmethod(W.Provider.tearDownClass.__func__)
    run_script, frames, press, select = W.Provider.run_script, W.Provider.frames, W.Provider.press, W.Provider.select
    frame, after, pick = staticmethod(W.Provider.frame), staticmethod(W.Provider.after), staticmethod(W.Provider.pick)

    @staticmethod
    def world(room=1, cam=0x100, mode=GAME, step=0, play=4, energy=0x50, lives=2):
        return ["ram %x 2 %x" % (a, v) for a, v in ((MODE, mode), (STEP, step), (PLAY, play), (CAM, -cam & 0xFFFF), (ENERGY, energy), (ROOM, room), (BLOCK, 0), (LIVES, lives))] + \
               ["reg 1 64", "reg 12 81", "cram 1 e0e0", "hscroll %d" % L.sx(-cam)]

    def opened(self, margin=39, **kw): return ["init"] + self.world(**kw) + ["margin %d" % margin] + self.frames(3)
    def paused(self, **kw): return self.opened(**kw) + ["pad 80"] + self.frame(10) + ["pad 0", "ram %x 2 1" % PAUSE] + self.frames(2, 11)
    def resumed(self, k=60): return self.press(B, k=k) + ["ram %x 2 0" % PAUSE] + self.frames(2, k + 4)

    # ---- the rooms ----
    def test_every_room_is_declared_under_its_stage(self):
        self.assertEqual(len(ROOMS), 0x4C)
        self.assertLessEqual(len(STAGES), 64)
        for room, (left, right, flags, stage) in enumerate(ROOMS):
            self.assertLess(stage, len(STAGES)); self.assertLess(left, right)
            out = self.run_script(self.opened(room=room, cam=max(left, 0)))
            self.assertIn("scene stage-" + STAGES[stage][1][0], out, hex(room))
            self.assertEqual(self.pick(out, "generic")[-1].split()[1:3], ["1", "224"])
        for room, name in STAGES: self.assertLess(room, len(ROOMS), name)

    def test_the_view_stays_inside_the_room_and_walls_cover_only_what_is_beyond_it(self):
        for room, (left, right, flags, stage) in enumerate(ROOMS):
            for margin in (39, 64):
                for cam in {left, min(left + 30, right - 320), (left + min(right, 0x2000)) // 2 - 160, min(right, 0x2000) - 320}:
                    if cam < left or cam + 320 > right: continue
                    out = self.after(self.run_script(self.opened(room=room, cam=cam, margin=margin) + ["echo MARK"] + self.frame(9)))
                    l, m = map(int, self.pick(out, "view_left")[0].split()[1:])
                    rm = 2 * m - l
                    self.assertTrue(m == margin and 0 <= l <= 78 and 0 <= rm <= 78, "never more than 78 pixels past the picture")
                    want = {0: max(left - (cam - l), 0), 2: max(cam + 320 + rm - right, 0)}
                    got = {0: 0, 2: 0}
                    for x in self.pick(out, "lbitmap"):
                        f = x.split()
                        if f[7] in ("224", "192") and f[8] == "1": got[int(f[2])] = int(f[6])
                    self.assertEqual(got, want, (hex(room), cam, margin, l))

    def test_the_fade_in_already_has_the_view_of_the_room(self):
        self.assertIn("scene stage-1", self.run_script(self.opened(play=3)))
        self.assertFalse(self.pick(self.run_script(self.opened(play=2)), "scene"))

    def test_every_other_screen_stands_between_two_walls(self):
        for width, margin in ((320, 39), (256, 71)):
            out = self.after(self.run_script(["init"] + self.world(mode=MAP) + ["width %d" % width, "margin %d" % margin] + self.frames(2) + ["echo MARK"] + self.frame(9)))
            self.assertEqual([l.split()[6:8] for l in self.pick(out, "lbitmap")], [[str(margin), "224"]] * 2)
            self.assertFalse(self.pick(out, "scene"))

    def test_nothing_is_drawn_at_the_original_aspect_and_nothing_written_by_default(self):
        self.assertFalse(self.pick(self.run_script(self.opened(margin=0) + ["pad 1b"] + self.frames(3, 30)), "lbitmap", "write", "setpad"))

    BASE_B, SAT = 0xE000, 0xF800

    def backdrop(self, room, hsb, margin=64, **kw):
        """A frame of `room` with a plane B whose every cell names its own column (row in the high bits), and the two windows the provider answers it with: [(x0, rows of words)]."""
        cells = ["vram %x 2 %x" % (self.BASE_B + row * 128 + col * 2, row << 6 | col) for row in range(64) for col in range(64)]
        out = self.run_script(["init"] + self.world(room=room, **kw) + ["reg 4 7", "reg 16 11"] + cells + ["hscrollb %d" % hsb, "margin %d" % margin] + self.frames(2) + ["echo MARK"] + self.frame(9))
        wins = [l.split() for l in self.pick(self.after(out), "window")]
        for w in wins: self.assertEqual((w[1], w[4], w[5]), ("1", "16", "64"))
        return [(int(w[2]), [[int(x, 16) for x in w[6 + r * 16:6 + r * 16 + 16]] for r in range(64)]) for w in wins], self.pick(self.after(out), "generic")

    def test_a_backdrop_narrower_than_the_plane_is_continued_by_its_mirror_image(self):
        seen = set()
        for room, (left, right, cells, stage) in enumerate(ROOMS):
            cells = int(cells.rstrip("U"))
            if cells == 0 or cells in seen: continue
            seen.add(cells)
            for hsb in {0, -8 * (cells - 40), -((cells - 40) * 8 // 2) - 3 if cells > 40 else 0}:
                wins, generic = self.backdrop(room, hsb, cam=max(left, 0))
                self.assertEqual(len(wins), 2, (hex(room), hsb))
                for x0, rows in wins:
                    for i in range(16):
                        col = x0 + i
                        real = 0 <= col < cells
                        want = col if real else -1 - col if col < 0 else 2 * cells - 1 - col
                        self.assertEqual([r[i] for r in rows], [((y << 6 | want) ^ (0 if real else 0x800)) for y in range(64)], (hex(room), hsb, col))
                self.assertTrue(wins[0][0] <= (-hsb - 80) // 8 and wins[1][0] * 8 <= -hsb + 320 and wins[1][0] * 8 + 128 >= -hsb + 400, "both windows reach as far as the view")
        self.assertEqual(seen, {40, 48, 56, 60})

    def test_a_picture_off_its_backdrop_or_a_repeating_one_is_left_to_the_vdp(self):
        for room, hsb in ((0x13, -100), (0x0C, -200), (0x01, 0)): self.assertEqual(self.backdrop(room, hsb)[0], [])

    def curtain(self, room, x=128, tile=0xE4F8):
        rows = ["vram %x 2 %x" % (self.SAT + i * 8 + o, v) for i in range(6) for o, v in ((0, 160 + 32 * i), (2, 0x0700 | (i + 1) % 6), (4, tile), (6, x))]
        return self.after(self.run_script(["init"] + self.world(room=room) + ["reg 5 7c"] + rows + ["column %d %d %d" % (p, c, 256 - 256 * p) for p in (0, 1) for c in range(20)] +
                                          ["margin 39"] + self.frames(2) + ["echo MARK"] + self.frame(9)))

    def test_the_black_curtain_of_two_stages_is_lifted_in_a_wide_view(self):
        for room in (0x14, 0x17, 0x42):
            out = self.curtain(room)
            self.assertEqual(self.pick(out, "suppress"), ["suppress 0 1 2 3 4 5"])
            self.assertEqual(self.pick(out, "columns"), ["columns 0 -1 256", "columns 1 -1 0"], "the column only partly shown scrolls like its neighbour, and no other column is named")
        self.assertFalse(self.pick(self.curtain(1), "suppress", "columns"), "no other room")
        self.assertFalse(self.pick(self.curtain(0x14, x=136), "suppress", "columns"), "only the curtain")
        self.assertFalse(self.pick(self.curtain(0x14, tile=0x04F8), "suppress", "columns"), "only the curtain")

    def lean(self, room, height, margin=64):
        out = self.after(self.run_script(["init"] + self.world(room=room) + ["column 0 %d %d" % (c, height(c)) for c in range(20)] + ["column 1 %d 7" % c for c in range(20)] +
                                         ["margin %d" % margin] + self.frames(2) + ["echo MARK"] + self.frame(9)))
        return {int(l.split()[1]): (int(l.split()[2]), [int(x) for x in l.split()[3:]]) for l in self.pick(out, "columns")}

    def test_the_leaning_tower_leans_on_beside_the_picture(self):
        for slope in (-3, -1, 1, 2):
            for start in (100, 505, 20):   # also over the plane's wrap at 512
                first, values = self.lean(0x1C, lambda c: (start + slope * c) % 512)[0]
                self.assertEqual((first, len(values)), (-10, 40))
                for i, v in enumerate(values): self.assertEqual((v - start - slope * (i - 10)) % 512, 0, (slope, start, i - 10))
        self.assertEqual(self.lean(0x1C, lambda c: 50), {0: (-10, [50] * 40), 1: (-10, [7] * 40)}, "upright, the columns are named too: its first lines may still lean")
        self.assertEqual(self.lean(1, lambda c: 50), {}, "no other room")

    # ---- the saws of 4-8 ----
    SAWS = {0x1F8: 0x69014, 0x71F: 0x6924C, 0x1F9: 0x69056}

    def saws(self, objects, sat=(), room=0x35):
        """Objects (picture, x, hidden) at y 128, each of one 8 x 8 piece at its own x + 1 with tile 5 and colour 1: the opaque pixels of the layers beside a picture with 39 columns on either side."""
        rom = [x for a in self.SAWS.values() for x in ("rom %x 2 0" % a, "rom %x 4 10000" % (a + 2), "rom %x 4 5" % (a + 6))]
        obj = [x for i, (pic, at, hidden) in enumerate(objects) for x in ("ram %x 2 1" % (0xB200 + 128 * i), "ram %x 2 %x" % (0xB218 + 128 * i, at & 0xFFFF), "ram %x 2 80" % (0xB21C + 128 * i),
                                                                         "ram %x 2 %x" % (0xB228 + 128 * i, pic), "ram %x 1 %x" % (0xB22E + 128 * i, hidden))]
        spr = [x for i, (x_, y, tile) in enumerate(sat) for x in ("vram %x 2 %x" % (self.SAT + 8 * i, y + 128), "vram %x 2 %x" % (self.SAT + 8 * i + 2, (i + 1) % len(sat)), "vram %x 2 %x" % (self.SAT + 8 * i + 4, tile),
                                                                  "vram %x 2 %x" % (self.SAT + 8 * i + 6, x_ + 128))]
        out = self.after(self.run_script(["init"] + self.world(room=room, cam=ROOMS[room][0] + 200) + ["reg 5 7c", "reg 16 11", "reg 2 30", "reg 4 7"] + rom + obj + spr + ["vram %x 4 11111111" % (t * 32 + 4 * k) for t in (5, 6) for k in range(8)] +
                                         ["margin 39"] + self.frames(2) + ["echo MARK"] + self.frame(9)))
        return [tuple(map(int, l.split()[2:3] + l.split()[5:8])) for l in self.pick(out, "lbitmap") if l.split()[7] == "8"], out

    def test_a_hidden_half_of_a_saw_is_drawn_beside_the_picture(self):
        for pic in (0x1F8, 0x71F):
            self.assertEqual(self.saws([(pic, -20, 0xFF)])[0], [(0, 128, 39, 8)], "left")
            self.assertEqual(self.saws([(pic, 330, 0xFF)])[0], [(2, 128, 39, 8)], "right")
        for objects, room in (([(0x1F8, -20, 0)], 0x35), ([(0x1F8, -20, 1)], 0x35), ([(0x1F7, -20, 0xFF)], 0x35), ([(0x1F8, 100, 0xFF)], 0x35), ([(0x1F8, -20, 0xFF)], 0x34)):
            self.assertEqual(self.saws(objects, room=room)[0], [], "shown by the game, hidden for another reason, another object, inside the picture, another room")

    def test_a_disc_alone_draws_nothing_and_a_sprite_before_the_saw_stays_before_it(self):
        opaque = lambda out: [l for l in out if l.startswith("bitmap")]
        alone, covered = self.saws([(0x1F8, -20, 0xFF)])[1], self.saws([(0x1F8, -20, 0xFF)], sat=[(-19, 128, 6)])[1]
        self.assertNotEqual(opaque(alone), opaque(covered), "the sprite's pixels are left out of the layer")
        self.assertEqual(opaque(alone), opaque(self.saws([(0x1F8, -20, 0xFF)], sat=[(100, 128, 6)])[1]))

    def test_the_half_on_the_screen_says_where_the_hidden_one_belongs(self):
        # the objects are a step (3 pixels) ahead of the sprites on the screen
        moved = self.saws([(0x71F, 50, 0), (0x1F8, -44, 0xFF)], sat=[(48, 128, 5)])[1]
        level = self.saws([(0x71F, 47, 0), (0x1F8, -47, 0xFF)], sat=[(48, 128, 5)])[1]
        self.assertEqual([l for l in moved if "bitmap" in l], [l for l in level if "bitmap" in l])

    def test_the_game_over_screen_stands_between_two_walls(self):
        out = self.after(self.run_script(self.opened(room=0x14, cam=0xC00, play=9) + ["echo MARK"] + self.frame(9)))
        self.assertEqual([l.split()[6:8] for l in self.pick(out, "lbitmap")], [["39", "224"]] * 2)
        self.assertFalse(self.pick(out, "scene", "view_left"))

    # ---- the title's chooser ----
    def test_the_title_chooser_starts_the_game_at_a_stage(self):
        title = self.opened(mode=TITLE, step=6)
        out = self.run_script(title + self.press(C, RIGHT, RIGHT) + ["echo MARK"] + self.press(A, k=40) + self.world(mode=SETUP, step=0) + ["echo SETUP"] + self.frames(3, 60))
        self.assertTrue(all(l.startswith("write %x " % TIMER) for l in self.pick(out[:out.index("SETUP")], "write")), "only the title's timer waits")
        self.assertEqual(self.pick(self.after(out, "SETUP"), "write"), ["write %x 2 %x" % (ROOM, STAGES[2][0]), "write %x 2 ffff" % BLOCK, "write %x 2 ffff" % LIVES])
        out = self.run_script(title + self.press(C, RIGHT, B) + self.world(mode=SETUP, step=0) + ["echo SETUP"] + self.frames(3, 60))
        self.assertFalse(self.pick(self.after(out, "SETUP"), "write"), "B: the game's own start")

    # ---- the pause menu ----
    def test_the_menu_opens_over_the_games_own_pause_only(self):
        self.assertTrue([l for l in self.pick(self.run_script(self.paused()), "lbitmap") if l.endswith("200 146 3")])
        out = self.run_script(self.opened() + ["pad 80"] + self.frames(12, 10) + ["pad 0"] + self.frames(2, 30))
        self.assertFalse([l for l in self.pick(out, "lbitmap") if l.endswith(" 3")] + self.pick(out, "setpad"))

    def test_the_paused_game_sees_no_button_and_resume_is_one_start_press(self):
        out = self.run_script(self.paused() + ["echo MARK"] + self.press(DOWN, UP) + ["echo KEYS"] + self.press(B, k=40) + ["ram %x 2 0" % PAUSE] + self.frames(3, 50) + ["echo END"] + self.frame(60))
        keys = self.after(out)
        self.assertEqual(set(self.pick(keys[:keys.index("KEYS")], "setpad")), {"setpad 1 0"})
        self.assertIn("setpad 1 80", self.after(out, "KEYS"))
        self.assertFalse(self.pick(self.after(out, "END"), "setpad"))

    def test_go_to_stage_writes_the_room_and_the_games_own_setup(self):
        out = self.after(self.run_script(self.paused(room=STAGES[0][0]) + ["echo MARK"] + self.select(GO, RIGHT, A) + ["ram %x 2 0" % PAUSE] + self.frames(3, 60)))
        self.assertEqual(self.pick(out, "write")[:4], ["write %x 2 %x" % (ROOM, STAGES[1][0]), "write %x 2 ffff" % BLOCK, "write %x 4 0" % STEP, "write %x 2 8" % MODE])

    def test_refill_invincible_and_infinite_lives(self):
        full = ["write %x 2 50" % ENERGY]
        self.assertEqual(self.pick(self.run_script(self.paused(energy=9) + self.select(REFILL, A)), "write"), full)
        on = self.paused() + self.select(INVINCIBLE, RIGHT) + self.resumed() + ["echo MARK"]
        self.assertEqual(self.pick(self.after(self.run_script(on + ["ram %x 2 40" % ENERGY] + self.frame(90))), "write"), full)
        self.assertFalse(self.pick(self.after(self.run_script(on + ["ram %x 2 0" % ENERGY] + self.frames(2, 90))), "write"), "never revives")
        out = self.after(self.run_script(self.paused(lives=2) + self.select(LIVES_ITEM, RIGHT) + self.resumed() + ["echo MARK", "ram %x 2 1" % LIVES] + self.frames(2, 90)))
        self.assertEqual(self.pick(out, "write"), ["write %x 2 2" % LIVES])

    def test_the_demo_is_left_alone(self):
        out = self.run_script(["init"] + self.world() + ["ram %x 2 1" % DEMO, "margin 39"] + self.frames(3) + ["pad 80"] + self.frame(10) + ["ram %x 2 1" % PAUSE] + self.frames(3, 11))
        self.assertFalse(self.pick(out, "write", "setpad", "rumble"))

    # ---- rumble and state ----
    def test_rumble_follows_the_games_events(self):
        for what, change, want in (("a hit", ["ram %x 2 40" % ENERGY], ["rumble 1 42000 60000 200"]), ("a lost life", ["ram %x 2 0" % ENERGY], ["rumble 1 65535 32000 600"]),
                                   ("a new life", ["ram %x 2 3" % LIVES], ["rumble 1 12000 40000 160"]), ("nothing", [], [])):
            self.assertEqual(self.pick(self.after(self.run_script(self.opened() + ["echo MARK"] + change + self.frames(2, 40))), "rumble"), want, what)
        out = self.after(self.run_script(self.paused() + self.select(RUMBLE, RIGHT) + self.resumed() + ["echo MARK", "ram %x 2 20" % ENERGY] + self.frames(2, 90)))
        self.assertFalse(self.pick(out, "rumble"), "RUMBLE OFF")

    def test_state_roundtrip_and_refused_loads(self):
        blob = self.pick(self.run_script(self.paused() + self.select(BAR, RIGHT) + ["save"]), "state")[-1].split()[1:]
        self.assertEqual(len(blob), 72)
        out = self.run_script(["init", "load " + " ".join(blob), "save", "load 00", "load " + " ".join(["ff"] * 72)])
        self.assertEqual(self.pick(out, "state")[-1].split()[1:], blob)
        self.assertEqual(self.pick(out, "load"), ["load 0", "load 1", "load 1"])


class Manifest(unittest.TestCase):
    @unittest.skipIf(tomllib is None, "Python 3.11+")
    def test_the_manifest(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual([r["sha256"] for r in m["target"]["revision"]], ["5bfe171f5c251600972c412d30a7a2e751c8ab4098163920e51a280298818ebd"])
        self.assertEqual([s["kind"] for s in m["source"]], ["native-c11"])
        self.assertEqual([s["id"] for s in m["scene"]], ["stage-%d" % i for i in range(1, 7)])
        self.assertEqual(m["geometry"]["aspect_max"], "2:1")
        self.assertEqual({(x["offset"], x["length"], x["access"]) for x in m["memory"] if x["space"] == "m68k.rom"}, {(0x69014, 66, "read"), (0x69056, 34, "read"), (0x6924C, 66, "read")})
        self.assertEqual({x["offset"] for x in m["memory"] if x["access"] == "read-write"}, {MODE, STEP, TIMER, ENERGY, ROOM})

    def test_only_the_package_files(self):
        self.assertEqual(sorted(str(p.relative_to(PROJECT)) for p in PROJECT.rglob("*") if p.is_file()), ["README.md", "mod.toml", "package.json", "src/provider.c"])


if __name__ == "__main__": unittest.main()
