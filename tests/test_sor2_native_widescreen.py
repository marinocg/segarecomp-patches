"""Streets of Rage 2 Native Widescreen (patches/genesis/streets-of-rage-2/native-widescreen): the shared contract of streets_of_rage_provider.py, and what only this game has: the maps in the cartridge, the empty block,
one-screen areas, the open status bar. The maps here are fabricated."""
import pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import streets_of_rage_provider as S

STAGE, AREA, FIRST = 0xFC42, 0xFC44, 0xEF00
MAPS_1, MAPS_2, LIMITS, EMPTY = 0x3DF6, 0x3DE4, 0x3996, 0x0780
BLOCKS = (5, 9, 14, 3, 20, 7)   # the fabricated map of every area; 20 is the empty block


@S.needs_sdk
class Provider(S.Common):
    PROJECT = S.P.ROOT / "patches/genesis/streets-of-rage-2/native-widescreen"
    IDENTITY = ("streets-of-rage-2-native-widescreen", "0.2.0", ["4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1"])
    TITLE, PLAY, FULL, WORD = 4, 0x14, 0x68, "stage"
    EDITS = [(0x20DB2, 0x13), (0x20DB8, 0x200), (0x21E2E, 0x13), (0x21E34, 0x200), (0x21F2A, 0x13), (0x21F30, 0x200)]

    @staticmethod
    def world(state=PLAY, rnd=0, cam=256, energy=FULL, lives=3, limit=6 * 256 - 320):
        ram = [(0xFC00, 2, state), (0xFC02, 2, 0x8000 | state), (STAGE, 2, rnd * 2), (AREA, 2, 0), (0xFC1A, 2, -cam & 0xFFFF), (0xFC1E, 2, 0), (0xFC22, 2, -cam & 0xFFFF), (0xFC26, 2, 0), (0xFC2C, 2, 0),
               (0xFC78, 4, 0x40000003), (0xFC7C, 4, 0x60000003), (FIRST, 2, 1), (FIRST + 0x80, 2, energy), (FIRST + 0x82, 2, lives), (0xFC3C, 2, 0x9930)]
        rom = []
        for s in range(8):   # every stage: its table right behind its word, every area the same map and limit
            for table, at in ((MAPS_1, 0x3E20), (MAPS_2, 0x3E20)): rom += [(table + 2 * s, 2, at - (table + 2 * s))]
            rom += [(LIMITS + 2 * s, 2, 0x39C0 - (LIMITS + 2 * s))]
        rom += [(0x3E20 + 2 * a, 2, 0x40) for a in range(16)] + [(0x3E60 + i, 1, b) for i, b in enumerate(BLOCKS)] + [(0x39C0 + 8 * a, 2, -limit & 0xFFFF) for a in range(16)]
        return ["ram %x %d %x" % x for x in ram] + ["rom %x %d %x" % x for x in rom]

    pause = staticmethod(lambda on: ["ram fc3f 1 %x" % on])
    set_energy = staticmethod(lambda v: ["ram ef80 2 %x" % v])
    set_lives = staticmethod(lambda v: ["ram ef82 2 %x" % v])
    foe = staticmethod(lambda v: ["ram f100 2 7", "ram f180 2 %x" % v])
    new_game = lambda self: ["ram fc02 2 8018"]
    ENERGY, LIVES = staticmethod(lambda v: "write ef80 2 %x" % v), staticmethod(lambda v: "write ef82 2 %x" % v)
    GO, START = staticmethod(lambda r: ["write fd0e 2 %x" % r, "write fc00 2 14"]), staticmethod(lambda r: ["write fd0e 2 %x" % r])

    # ---- the map ----
    @staticmethod
    def word(c, r): return 1 + ((BLOCKS[c // 32] * 37 + (c % 32) * 5 + r * 11) % 1500) if BLOCKS[c // 32] != 20 else EMPTY   # the cell of the fabricated street

    def street(self, cam, plane=S.TABLE_A):
        """The blocks in work RAM and a plane that holds the 40 columns of the picture and nothing else that is right."""
        ram = ["ram %x 2 %x" % (b * 0x800 + r * 64 + c * 2, self.word(i * 32 + c, r)) for i, b in enumerate(BLOCKS) if b != 20 for r in range(32) for c in range(32)]
        return ram + ["vram %x 2 %x" % (plane + r * 128 + (c & 63) * 2, self.word(c, r)) for r in range(32) for c in range(cam // 8, cam // 8 + 41) if c < 6 * 32]

    def test_the_scenery_beside_the_picture_comes_from_the_map(self):
        for cam in (256, 700, 6 * 256 - 320):
            out = self.wide(self.opened(cam=cam, margin=64) + self.street(cam) + ["hscroll %d" % S.D.L.sx(-cam)])
            left = int(self.pick(out, "view_left")[0].split()[1])
            (x0, y0, rows), = self.windows(out)[0]
            shift = (cam + S.D.L.sx(-cam)) // 8
            for at in range((cam - left) // 8, (cam + 320 + 128 - left + 7) // 8):
                if at >= 6 * 32: continue
                c = at - shift - x0
                self.assertTrue(0 <= c < 64, "the window holds the whole view")
                for r in range(28): self.assertEqual(rows[r - y0][c], self.word(at, r), (cam, at, r))
            self.assertEqual(self.pick(out, "generic")[0].split()[3:], ["00"] * 28)

    def test_a_plane_that_shows_something_else_keeps_its_own_words(self):
        out = self.wide(self.opened(margin=64) + self.street(256) + ["hscroll -256"] + ["vram %x 4 12341234" % (S.TABLE_A + a) for a in range(0, 0x1000, 4)])
        self.assertFalse(self.windows(out))
        self.assertEqual([l.split()[3:] for l in self.pick(out, "generic")], [["ff"] * 28] * 2)

    def test_the_view_stays_inside_the_street(self):
        for margin in (39, 64):
            for cam in (0, 20, 700, 6 * 256 - 330, 6 * 256 - 320):
                out = self.wide(self.opened(cam=cam, margin=margin))
                left = int(self.pick(out, "view_left")[0].split()[1])
                right = 2 * margin - left
                walls = {int(l.split()[2]): int(l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "224"}
                self.assertEqual(walls, {k: v for k, v in ((0, max(left - cam, 0)), (2, max(cam + 320 + right - 6 * 256, 0))) if v}, (margin, cam))

    def test_an_area_of_one_screen_stands_in_the_middle_between_two_walls(self):
        out = self.wide(self.opened(cam=0, limit=0, margin=64))
        self.assertEqual(self.pick(out, "view_left"), ["view_left 64 64"])
        self.assertEqual([l.split()[6] for l in self.pick(out, "lbitmap") if l.split()[7] == "224"], ["64", "64"])

    def test_a_lift_that_loops_the_map_stands_in_the_middle_too(self):
        out = self.wide(self.opened(cam=0, limit=0, margin=64) + ["ram fc2c 2 3"])
        self.assertEqual(self.pick(out, "view_left"), ["view_left 64 64"])
        self.assertEqual([l.split()[6] for l in self.pick(out, "lbitmap") if l.split()[7] == "224"], ["64", "64"])

    def test_the_street_ends_before_columns_the_map_leaves_blank(self):
        """Behind the camera's last place the map holds eight columns without a single cell: there the wall begins."""
        cam = 4 * 256 - 32
        blank = ["ram %x 2 0" % (BLOCKS[5] * 0x800 + r * 64 + c * 2) for r in range(32) for c in range(8, 32)]
        for lines, wall in ((blank, True), ([], False)):
            out = self.wide(self.opened(cam=cam, limit=cam, margin=64) + self.street(cam) + ["hscroll %d" % S.D.L.sx(-cam)] + lines)
            left = int(self.pick(out, "view_left")[0].split()[1])
            walls = [int(l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "224"]
            self.assertEqual(walls, [cam + 320 + 128 - left - (5 * 256 + 64)] if wall else [], (left, wall))

    def test_the_last_map_is_never_read_past_its_end(self):
        tall = ["ram fc2c 2 c"] + ["rom %x 2 %x" % (0x3E20 + 2 * a, 0x4090 - 0x3E20) for a in range(16)]   # a map of 12 blocks a row that starts two bytes before the end of the declared table
        self.assertIn("scene stage-1", self.wide(["init"] + self.registers() + self.world() + tall + ["margin 39"] + self.frames(2)))   # run_script fails on a read outside

    def test_the_far_view_at_the_end_of_stage_6_goes_on_as_its_own_mirror_image(self):
        out = self.wide(self.opened(rnd=5, margin=64) + ["ram fc44 2 a", "hscroll 0"] + ["vram %x 2 %x" % (S.TABLE_A + r * 128 + c * 2, 0x6000 + r * 40 + c) for r in range(28) for c in range(40)])
        (x0, y0, rows), = self.windows(out)[0]
        left = int(self.pick(out, "view_left")[0].split()[1])
        for r in range(28):
            for at in range(-(left // 8), 40 + (128 - left) // 8):
                self.assertEqual(rows[r - y0][at - x0], 0x6000 + r * 40 + at if 0 <= at < 40 else (0x6000 + r * 40 + (-1 - at if at < 0 else 79 - at)) ^ 0x800, (r, at))

    def test_the_credits_stand_on_black(self):
        out = self.wide(self.opened(state=0x1C) + self.scene())
        self.assertEqual([(int(l.split()[5]), int(l.split()[6])) for l in self.pick(out, "bitmap") if l.split()[4] == "224"], [(39 * 224, 0)] * 2, "opaque and black")
        self.assertFalse(self.pick(out, "scene"))

    # ---- the status bar ----
    def bar(self, margin, *options):
        lines = ["reg 18 5"] + ["vram %x 4 44444444" % (5 * 32 + 4 * k) for k in range(8)] + ["vram %x 2 5" % (S.WINDOW + 128 + c * 2) for c in (2, 19, 30)]
        return self.wide((self.on(*options) if options else self.opened()) + lines + ["margin %d" % margin], 3000)

    def test_the_status_bar_goes_to_the_ends_of_the_view_unless_classic(self):
        for margin in (39, 64):
            out = self.bar(margin)
            self.assertEqual([(l.split()[2], l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "40"], [("0", str(160 + margin)), ("2", str(160 + margin))])
            drawn = sum(int(l.split()[5]) for l in self.pick(out, "bitmap") if l.split()[4] == "40")
            self.assertTrue(4 * 64 <= drawn <= 6 * 64, "three cells drawn at their new places, three taken out of the picture, and nothing else: %d" % drawn)
        self.assertFalse([l for l in self.pick(self.bar(39, "HUD"), "lbitmap") if l.split()[7] == "40"])

    def test_the_clock_stands_still(self):
        self.assertEqual(self.writes(self.on("CLOCK") + ["echo MARK", "ram fc3c 2 4512"] + self.frame(2000)), ["write fc3c 2 4530"])

    def test_player_two_has_a_gamepad_of_their_own(self):
        both = ["ram f000 2 1", "ram f080 2 68", "ram f082 2 3"]
        self.assertTrue(self.felt(["ram f080 2 20"], before=both, who=2))
        self.assertFalse(self.felt(["ram f080 2 20"], before=both, who=1))


if __name__ == "__main__": S.unittest.main()
