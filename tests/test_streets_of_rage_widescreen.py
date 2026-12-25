"""Streets of Rage Widescreen (patches/genesis/streets-of-rage/widescreen): the shared contract of streets_of_rage_provider.py, and what only this game has: the framed status bar, the ends of the rounds, the lift."""
import pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import streets_of_rage_provider as S

FIRST, DEMO, COUNTS = 0xB800, 0xFF2A, 0xFF20


@S.needs_sdk
class Provider(S.Common):
    PROJECT = S.P.ROOT / "patches/genesis/streets-of-rage/widescreen"
    IDENTITY = ("streets-of-rage-widescreen", "0.2.0", ["dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0"])
    TITLE, PLAY, FULL = 0x0A, 0x16, 0x50
    EDITS = [(0xB100, 0x13), (0xB106, 0x200), (0xAF3C, 1)]

    @staticmethod
    def world(state=PLAY, rnd=0, cam=1000, energy=FULL, lives=3, specials=2, demo=0):
        return ["ram %x %d %x" % x for x in ((0xFF00, 2, state), (0xFF02, 2, rnd), (0xFF04, 2, 0), (0xE002, 2, cam), (0xFF18, 1, 1), (DEMO, 1, demo), (FIRST, 1, 1), (FIRST + 0x32, 2, energy), (COUNTS, 1, lives), (COUNTS + 1, 1, specials))]

    pause = staticmethod(lambda on: ["ram fa46 1 %x" % on])
    set_energy = staticmethod(lambda v: ["ram b832 2 %x" % v])
    set_lives = staticmethod(lambda v: ["ram ff20 1 %x" % v])
    foe = staticmethod(lambda v: ["ram b900 1 7", "ram b932 2 %x" % v])
    new_game = lambda self: ["ram ff00 2 10"] + self.frames(2, 60) + ["ram ff00 2 28"]
    ENERGY, LIVES = staticmethod(lambda v: "write b832 2 %x" % v), staticmethod(lambda v: "write ff20 1 %x" % v)
    GO, START = staticmethod(lambda r: ["write ff02 4 %x" % (r << 16), "write ff00 2 28"]), staticmethod(lambda r: ["write ff02 2 %x" % r])

    def test_the_view_stays_inside_the_street_and_walls_cover_only_what_is_beyond_it(self):
        for rnd in (0, 5, 7):
            end = 5120 if rnd == 7 else 5376
            for margin in (39, 64):
                for cam in (0, 30, 1000, end - 340, end - 320):
                    out = self.wide(self.opened(rnd=rnd, cam=cam, margin=margin))
                    left, m = map(int, self.pick(out, "view_left")[0].split()[1:])
                    right = 2 * m - left
                    self.assertTrue(m == margin and 0 <= left <= 78 and 0 <= right <= 78)
                    walls = {int(l.split()[2]): int(l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "224"}
                    self.assertEqual(walls, {k: v for k, v in ((0, max(left - cam, 0)), (2, max(cam + 320 + right - end, 0))) if v}, (rnd, margin, cam))
                    if margin == 39: self.assertFalse(walls, "a 16:9 view of a street never needs one")

    def test_the_lift_stands_in_the_middle_between_two_walls(self):
        out = self.wide(self.opened(rnd=6, cam=0x300, margin=64))
        self.assertEqual(self.pick(out, "view_left"), ["view_left 64 64"])
        self.assertEqual([l.split()[6] for l in self.pick(out, "lbitmap") if l.split()[7] == "224"], ["64", "64"])

    def test_the_planes_own_words_are_the_scenery(self):
        self.assertEqual(self.pick(self.wide(self.opened()), "generic"), ["generic %d 224 " % p + " ".join(["ff"] * 28) for p in (0, 1)])

    def bar(self, margin, *options):
        """The window: a frame (tile 3) at its two ends, tile 4 with nothing on it, and one cell of its own (tile 5, eight pixels) at each of player 1, the time and player 2."""
        cells = {(r, c): 3 if c in (0, 39) or (r, c) in () else 4 for r in range(4) for c in range(40)}
        for c in (5, 19, 30): cells[2, c] = 5
        lines = ["reg 18 4"] + ["vram %x 4 %x" % (t * 32 + 4 * k, v) for t, v in ((3, 0x22222222), (4, 0x33333333), (5, 0x44444444)) for k in range(8)] + ["vram %x 2 %x" % (S.WINDOW + r * 128 + c * 2, w) for (r, c), w in cells.items()]
        out = self.wide((self.on(*options) if options else self.opened()) + lines + ["margin %d" % margin], 3000)
        return [l.split() for l in self.pick(out, "lbitmap") if l.split()[7] == "32"]

    def test_the_status_bar_covers_the_whole_view_unless_classic(self):
        for margin in (39, 64): self.assertEqual([(b[2], b[6], b[8]) for b in self.bar(margin)], [("0", str(160 + margin), "2"), ("2", str(160 + margin), "2")])
        self.assertFalse(self.bar(39, "HUD"))

    def test_a_boss_makes_the_bar_one_row_higher(self):
        cells = {(r, c): 3 if c in (0, 39) else 4 for r in range(5) for c in range(40)}
        lines = ["reg 18 5"] + ["vram %x 4 %x" % (t * 32 + 4 * k, v) for t, v in ((3, 0x22222222), (4, 0x33333333)) for k in range(8)] + ["vram %x 2 %x" % (S.WINDOW + r * 128 + c * 2, w) for (r, c), w in cells.items()]
        out = self.wide(self.opened(margin=64) + lines, 3000)
        self.assertEqual([(l.split()[2], l.split()[6]) for l in self.pick(out, "lbitmap") if l.split()[7] == "40"], [("0", "224"), ("2", "224")])

    def test_what_waits_beside_the_black_round_screen_is_left_out(self):
        """ROUND 1 START on black: things of the street that wait outside the picture go, the flying letters and all that touches the picture stay. Sprites are left out only of a frame with an overlay, so CLASSIC draws one clear pixel."""
        sprites = [(100, 330, 0x8000), (150, 330, 0), (150, -40, 0x8000), (150, 310, 0), (100, 340, 0)]   # line, x, priority: a letter, a thing right, a thing left, one at the edge, a thing on the letters' lines
        sat = ["vram %x 4 %x" % (S.SAT + i * 8, (y + 128) << 16 | 0x0500 | (i + 1) % len(sprites)) for i, (y, _, _) in enumerate(sprites)] + ["vram %x 4 %x" % (S.SAT + i * 8 + 4, (p | 1) << 16 | (x + 128)) for i, (_, x, p) in enumerate(sprites)]
        for lines in (self.opened(margin=64), self.on("HUD") + ["margin 64"]):
            self.assertEqual(self.pick(self.wide(lines + sat + ["ram ff00 2 2a"], 3000), "suppress"), ["suppress 1 2 4"])
            self.assertFalse(self.pick(self.wide(lines + sat, 3000), "suppress"), "in play nothing is left out")
        self.assertTrue(self.pick(self.wide(self.on("HUD") + ["margin 64"] + sat + ["ram ff00 2 2a"], 3000), "lbitmap"))

    @staticmethod
    def shower(drops, word=0x010D, size=6):
        """Drops of rain (x, line) in the sprite table, each cell of them one full colour."""
        sat = ["vram %x 4 %x" % (S.SAT + i * 8, (y + 128) << 16 | size << 8 | (i + 1) % len(drops)) for i, (_, y) in enumerate(drops)] + ["vram %x 4 %x" % (S.SAT + i * 8 + 4, word << 16 | (x + 128)) for i, (x, _) in enumerate(drops)]
        return sat + ["vram %x 4 11111111" % (0x10D * 32 + 4 * k) for k in range(6 * 8)]

    def rain(self, lines): return [l.split() for l in self.pick(self.wide(lines, 3000), "lbitmap") if l.split()[7] not in ("32", "40", "224") and l.split()[8] == "1"]

    def test_the_rain_of_round_3_reaches_the_left_end_of_the_view(self):
        """The game's drops hardly get there: those of the frame are shown again 256 columns further left, only beside the picture and only in a wide view of Round 3."""
        drops = self.shower([(200, 60), (240, 100), (300, 180), (20, 40)])   # the last two have no place beside the picture
        for margin in (39, 64):
            shown = self.rain(self.opened(rnd=2, margin=margin) + drops)
            wanted = [y for x, y in ((200, 60), (240, 100)) if x - 256 + 16 > -margin]
            self.assertEqual([(l[2], int(l[5]), int(l[6]), int(l[7])) for l in shown], [("0", min(wanted), margin + 16, max(wanted) + 24 - min(wanted))])
        for other in (self.opened(rnd=1, margin=64) + drops, self.opened(rnd=2, margin=0) + drops, self.opened(rnd=2, margin=64) + self.shower([(200, 60)], word=0x0113), self.opened(rnd=2, margin=64) + self.shower([(200, 60)], size=5),
                      self.opened(rnd=2, margin=64)): self.assertFalse(self.rain(other))

    def test_the_rain_never_takes_more_than_the_frames_layers_hold(self):
        out = self.pick(self.wide(self.paused(rnd=2, margin=64) + self.shower([(200, 32), (230, 190)]), 3000), "lbitmap")
        self.assertLessEqual(sum(int(l.split()[6]) * int(l.split()[7]) for l in out), 65536)
        self.assertLessEqual(len(out), 4)

    def test_the_demo_is_shown_wide_and_left_alone(self):
        out = self.run_script(self.opened(demo=1) + ["pad 80"] + self.frame(10) + self.pause(1) + self.set_energy(9) + self.frames(3, 11))
        self.assertIn("scene round-1", out)
        self.assertFalse(self.pick(out, "write", "setpad", "rumble"))

    def test_the_special_and_the_clock(self):
        self.assertEqual(self.writes(self.on("SPECIAL") + ["echo MARK", "ram ff21 1 0"] + self.frame(2000)), ["write ff21 1 1"])
        self.assertEqual(self.writes(self.on("CLOCK") + ["echo MARK"] + self.frame(2000)), ["write fb58 2 5a"])
        self.assertEqual(self.felt(["ram ff21 1 1"]), ["rumble 1 60000 45000 700"])

    def test_player_two_has_a_gamepad_of_their_own(self):
        both = ["ram ff18 1 3", "ram b8b2 2 50", "ram ff23 1 3", "ram ff24 1 2"]
        self.assertTrue(self.felt(["ram b8b2 2 20"], before=both, who=2))
        self.assertFalse(self.felt(["ram b8b2 2 20"], before=both, who=1))
        self.assertFalse(self.felt(self.foe(10), before=both + self.foe(16)), "with two players a blow has no name on it")


if __name__ == "__main__": S.unittest.main()
