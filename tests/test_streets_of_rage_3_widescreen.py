"""Streets of Rage 3 Widescreen (patches/genesis/streets-of-rage-3/widescreen): the shared contract of streets_of_rage_provider.py, and what only this game has: the maps in work RAM, the last round's two courses,
the special attack's gauge, the status bar in a scrolling plane."""
import pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import streets_of_rage_provider as S

FIRST, GAUGE, MAP_A, MAP_B = 0xDF00, 0xF616, 0x8C00, 0x8A00
BLOCKS = (0x1000, 0x2800, 0x3000, 0x0800, 0x5000)


@S.needs_sdk
class Provider(S.Common):
    PROJECT = S.P.ROOT / "patches/genesis/streets-of-rage-3/widescreen"
    IDENTITY = ("streets-of-rage-3-widescreen", "0.1.0", ["c29f54a1f4aa65e5d2494b9e0b7da66a298fdc35e09e604acac315b5e9aaed7b"])
    TITLE, PLAY, FULL = 0x0A, 0x0E, 0x34
    EDITS = [(0x1B70, 0x13), (0x1B76, 0x1FF), (0x1BF6, 0x13), (0x1BFC, 0x200)]

    @staticmethod
    def world(state=PLAY, rnd=0, cam=256, energy=FULL, lives=3, gauge=0x70, blocks=BLOCKS):
        ram = [(0xFB00, 2, state), (0xFB02, 2, 0), (0xFB04, 2, rnd), (0xF710, 2, cam), (0x8890, 2, cam), (0x8894, 2, 0), (0x8880, 2, 0), (0x8884, 2, 0), (0x8818, 2, 0), (FIRST, 2, 2), (FIRST + 0x6C, 1, energy), (FIRST + 0x8A, 2, lives),
               (GAUGE, 2, gauge), (0xE000, 2, 0x58)] + [(MAP_A + 2 * i, 2, b) for i, b in enumerate(blocks)]
        return ["ram %x %d %x" % x for x in ram]

    pause = staticmethod(lambda on: ["ram f504 2 %x" % on])
    set_energy = staticmethod(lambda v: ["ram df6c 1 %x" % v])
    set_lives = staticmethod(lambda v: ["ram df8a 2 %x" % v])
    foe = staticmethod(lambda v: ["ram e100 2 7", "ram e16c 1 %x" % v])
    new_game = lambda self: ["ram fb00 2 24"] + self.frames(2, 60) + ["ram fb00 2 28"]
    ENERGY, LIVES = staticmethod(lambda v: "write df6c 1 %x" % v), staticmethod(lambda v: "write df8a 2 %x" % v)
    GO = staticmethod(lambda r: ["write fb04 2 %x" % r, "write fb02 2 %x" % (r >= 6), "write fb00 2 28"])
    START = staticmethod(lambda r: ["write fb04 2 %x" % r, "write fb02 2 %x" % (r >= 6)])

    # ---- the map ----
    @staticmethod
    def word(c, r): return 1 + ((BLOCKS[c // 32] // 8 + (c % 32) * 5 + r * 11) % 1500)

    def street(self, cam):
        ram = ["ram %x 2 %x" % (b + r * 64 + c * 2, self.word(i * 32 + c, r)) for i, b in enumerate(BLOCKS) for r in range(32) for c in range(32)]
        cells = [(c, r) for r in range(32) for c in range(max(cam // 8 - 17, 0), cam // 8 + 47) if c < 5 * 32]   # as the game keeps it, but for five columns right beside the picture, which are wrong here
        return ram + ["vram %x 4 1" % (t * 32) for t in range(1, 1502)] + ["vram %x 2 %x" % (S.TABLE_A + r * 128 + (c & 63) * 2, 0 if 41 <= c - cam // 8 < 46 else self.word(c, r)) for c, r in cells]

    def test_the_scenery_beside_the_picture_comes_from_the_map(self):
        for cam in (256, 700, 5 * 256 - 320):
            out = self.wide(self.opened(cam=cam, margin=64) + self.street(cam) + ["hscroll %d" % S.D.L.sx(-cam)])
            left = int(self.pick(out, "view_left")[0].split()[1])
            (x0, y0, rows), = self.windows(out)[0]
            shift = (cam + S.D.L.sx(-cam)) // 8
            for at in range((cam - left) // 8, min((cam + 320 + 128 - left + 7) // 8, 5 * 32)):
                c = at - shift - x0
                self.assertTrue(0 <= c < 64, "the window holds the whole view")
                for r in range(28): self.assertEqual(rows[r - y0][c], self.word(at, r), (cam, at, r))

    def test_the_view_stays_inside_the_street(self):
        for margin in (39, 64):
            for cam in (0, 20, 700, 5 * 256 - 330, 5 * 256 - 320):
                out = self.wide(self.opened(cam=cam, margin=margin) + self.street(cam) + ["hscroll %d" % S.D.L.sx(-cam)])
                left = int(self.pick(out, "view_left")[0].split()[1])
                right = 2 * margin - left
                walls = {int(l.split()[2]): int(l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "224"}
                self.assertEqual(walls, {k: v for k, v in ((0, max(left - cam, 0)), (2, max(cam + 320 + right - 5 * 256, 0))) if v}, (margin, cam))

    def test_a_wide_gap_in_the_map_ends_the_street(self):
        """Round 7's City Hall: the map holds other things behind the gap. A narrow gap is part of the street."""
        cam = 3 * 256 - 320
        for gap, wall in ((32, True), (16, False)):
            hole = ["ram %x 2 0" % (BLOCKS[3] + r * 64 + c * 2) for r in range(32) for c in range(gap)]
            out = self.wide(self.opened(cam=cam, margin=64) + self.street(cam) + hole + ["hscroll %d" % S.D.L.sx(-cam)])
            left = int(self.pick(out, "view_left")[0].split()[1])
            self.assertEqual([int(l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "224"], [128 - left] if wall else [])

    def test_the_harbours_water_goes_on_beside_the_picture_and_its_boat_is_there_once(self):
        water = [0x4118 + c % 5 if c < 40 else 0x4001 for c in range(64)]
        lines = ["ram fb02 2 1", "hscroll 0", "hscrollb 0"] + ["vram %x 2 %x" % (S.TABLE_B + r * 128 + c * 2, w) for r in (16, 17, 18) for c, w in enumerate(water)] + ["vram %x 2 %x" % (S.TABLE_A + r * 128 + c * 2, 0x100 + c if c >= 40 else 0) for r in range(16, 21) for c in range(64)]
        out = self.wide(self.opened(margin=64) + lines)
        found = {plane: rows for plane in (0, 1) for x0, y0, rows in [self.windows(out)[plane][-1]] for rows in [[[row[c - x0] for c in range(-8, 48)] for row in rows]] if y0 == 16}
        self.assertEqual(found[1], [[0x4118 + c % 5 for c in range(-8, 48)]] * 3)
        self.assertEqual(found[0], [[0x100 + c + 64 if c < 0 else 0 for c in range(-8, 48)]] * 5, "the boat waits left of the picture only")

    def test_the_harbours_hall_stays_behind(self):
        """The plane in front stands still at 831 while the street moves on. The hall in its columns 16 to 38 comes round again 512 pixels further."""
        hall = ["vram %x 2 164" % (S.TABLE_A + r * 128 + c * 2) for r in range(12) for c in range(16, 39)]
        lines = ["ram fb02 2 1", "ram 8890 2 640", "hscroll %d" % S.D.L.sx(-831)] + ["ram %x 2 %x" % (BLOCKS[i] + r * 64 + c * 2, 0x164 if r < 12 and 80 <= i * 32 + c < 103 else 0) for i in (2, 3, 4) for r in range(32) for c in range(32)] + hall
        for margin in (39, 64):
            out = self.wide(self.opened(cam=1600, margin=margin) + lines)
            x0, y0, rows = self.windows(out)[0][-1]
            self.assertTrue(rows and y0 <= 0, "the plane is served from its map")
            self.assertFalse([w for row in rows[:12 - y0] for w in row if w == 0x164], "no hall beside the picture")

    # ---- the status bar ----
    def bar(self, margin, *options, scroll=0):
        lines = ["hscrollb %d" % scroll] + ["vram %x 4 44444444" % (5 * 32 + 4 * k) for k in range(8)] + ["vram %x 2 8005" % (S.TABLE_B + 128 + c * 2) for c in (2, 30)]
        return self.wide((self.on(*options) if options else self.opened()) + lines + ["margin %d" % margin], 3000)

    def test_the_status_bar_goes_to_the_ends_of_the_view_unless_classic(self):
        for margin in (39, 64):
            out = self.bar(margin)
            self.assertEqual([(l.split()[2], l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "56"], [("0", str(160 + margin)), ("2", str(160 + margin))])
            self.assertTrue(2 * 64 < sum(int(l.split()[5]) for l in self.pick(out, "bitmap") if l.split()[4] == "56") <= 4 * 64)
        self.assertTrue([l for l in self.pick(self.bar(39, scroll=5), "lbitmap") if l.split()[7] == "56"], "the bar shakes with the screen")
        for out in (self.bar(39, "HUD"), self.bar(39, scroll=40)): self.assertFalse([l for l in self.pick(out, "lbitmap") if l.split()[7] == "56"], "CLASSIC, and a plane that moves is no bar")

    def test_a_talk_in_a_box_stands_between_two_walls(self):
        """The game frames the room with cells of its own, at the room's scroll; one cell less and it is an ordinary round."""
        def box(cols): return self.wide(self.opened(margin=64) + self.scene() + ["hscrollb -96"] + ["vram %x 2 825d" % (S.TABLE_B + r * 128 + c * 2) for r in (0, 1) for c in range(12, 12 + cols)])
        self.assertFalse(self.pick(box(40), "scene"))
        self.assertEqual([l.split()[6] for l in self.pick(box(40), "lbitmap") if l.split()[7] == "224"], ["64", "64"])
        self.assertTrue(self.pick(box(39), "scene"))

    def test_the_demo_is_shown_wide_and_left_alone(self):
        out = self.run_script(self.opened(state=0x4A) + ["pad 80"] + self.frame(10) + self.pause(1) + self.set_energy(9) + self.frames(3, 11))
        self.assertIn("scene round-1", out)
        self.assertFalse(self.pick(out, "write", "setpad", "rumble"))

    def test_the_special_is_always_ready_and_felt(self):
        self.assertEqual(self.writes(self.on("SPECIAL") + ["echo MARK", "ram f616 2 5"] + self.frame(2000)), ["write f616 2 70"])
        self.assertEqual(self.felt(["ram f616 2 0"]), ["rumble 1 60000 45000 700"])

    def test_player_two_has_a_gamepad_of_their_own(self):
        both = ["ram e000 2 2", "ram e06c 1 34", "ram e08a 2 3"]
        self.assertTrue(self.felt(["ram e06c 1 10"], before=both, who=2))
        self.assertFalse(self.felt(["ram e06c 1 10"], before=both, who=1))


if __name__ == "__main__": S.unittest.main()
