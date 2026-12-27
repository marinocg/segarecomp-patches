"""Comix Zone Widescreen (patches/genesis/comix-zone/widescreen): the shared contract of menu_kit_provider.py, and what only this game has: the page and its ends, the inventory at the end of the view, the items,
the task resume it shares with the package scheduler-compat, and the sound program's switches."""
import pathlib, re, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import menu_kit_provider as S

SAT = 0xF800


@S.needs_sdk
class Provider(S.Common):
    PROJECT = S.P.ROOT / "patches/genesis/comix-zone/widescreen"
    IDENTITY = ("comix-zone-widescreen", "0.1.1", ["6b0b00905ee519bf5ad04d6ab598190a7c9c140fffbffb8ae0ed54eca2d1cdf0"])
    SOURCES = [("native-c11", "src/provider.c"), ("rom-edit-set", "edits/comix-zone.edits"), ("guest-asm", "src/page.asm")]
    FULL, STAGES, MENU_W = 0x4FF, 6, 224
    SCENES = ["page-%d" % i for i in range(1, 7)]

    @staticmethod
    def world(stage=0, cam=200, energy=FULL, lives=3, rooms=(8, 8), panel=0):
        return ["ram %x %d %x" % x for x in ((0xBF1C, 1, 1), (0xBFD7, 1, 0), (0x82EA, 4, 0x680078), (0xBF1E, 2, stage), (0xBF24, 2, panel), (0xC008, 2, cam & 0xFFFF), (0x42, 2, rooms[0]), (0x44, 2, rooms[1]), (0xBF04, 2, energy), (0xBF06, 1, lives))]

    title = staticmethod(lambda: ["ram bf1c 1 0", "ram 8066 4 22a028e", "ram 8072 4 ca60eea"])
    walled = lambda self: self.title() + ["cram 1 0"] + ["cram %d 0" % i for i in range(64)]
    pause = staticmethod(lambda on: ["ram bfd6 1 %x" % (0xFF if on else 0)])
    set_energy, set_lives = staticmethod(lambda v: ["ram bf04 2 %x" % v]), staticmethod(lambda v: ["ram bf06 1 %x" % v])
    ENERGY, LIVES = staticmethod(lambda v: "write bf04 2 %x" % v), staticmethod(lambda v: "write bf06 1 %x" % v)
    new_game = lambda self: self.press(S.START, k=50)
    GO = staticmethod(lambda s: ["write bf06 1 4", "write bf1e 2 %x" % s, "write bfd7 1 1"])
    START = staticmethod(lambda s: ["write bfd0 1 %x" % s, "write bfcf 1 0"])

    def view(self, *extra, margin=64, n=80, **kw): return self.wide(self.opened(margin=margin, **kw) + ["hscrollb %d" % S.D.L.sx(-kw.get("cam", 200))] + list(extra) + self.frames(n, 100))
    def left(self, out): return int(self.pick(out, "view_left")[0].split()[1])

    def test_the_view_stays_inside_the_page_and_the_dots_stand_past_it(self):
        for cam, left in ((200, 64), (0, 0), (30, 30), (832 - 320, 128), (832 - 320 - 10, 118)):
            rooms = (min(16, cam // 8), 16)
            out = self.view(cam=cam, rooms=rooms)
            self.assertEqual((self.left(out), self.walls(out)), (left, {}), cam)
        self.assertEqual(self.walls(self.view(cam=200, rooms=(8, 5))), {2: 24}, "where the tile cache is full")
        self.assertEqual(self.walls(self.view(cam=200, rooms=(0, 0))), {0: 64, 2: 64})

    def test_a_band_of_lines_that_waves_does_not_move_the_view(self):
        """Near an end of the page every pixel of the page's place counts for the view."""
        still = self.left(self.view(cam=30))
        for wave in (-8, 5):
            self.assertEqual(self.left(self.view("waveb 90 140 %d" % wave, cam=30)), still, wave)
            self.assertEqual(self.left(self.view("waveb 0 224 %d" % wave, cam=30)), still + wave, "the whole picture has moved")

    def test_the_walls_give_way_slowly(self):
        before = self.opened(margin=64, rooms=(8, 0)) + ["hscrollb %d" % S.D.L.sx(-200)] + self.frames(80, 100) + ["ram 44 2 8", "echo MARK"]
        w = [int(l.split()[6]) for l in self.pick(self.after(self.run_script(before + self.frames(40, 300))), "lbitmap") if l.split()[2] == "2"]
        self.assertEqual(w, list(range(62, 0, -2)))

    HUD = [(20 + i, 230 + 24 * i, 24, 5, 0x8400 + 4 * i) for i in range(3)] + [(24, 305, 24, 2, 0x8500)]
    def table(self, pieces, rest=((40, 100, 100, 5, 0x0300),)):
        out, all_ = [], list(pieces) + list(rest)
        for i, (_, x, y, size, word) in enumerate(all_):
            for o, v in ((0, y + 128), (2, size << 8 | (i + 1 if i + 1 < len(all_) else 0)), (4, word), (6, x + 128)): out.append("vram %x 2 %x" % (SAT + 8 * i + o, v))
        return out

    def test_the_inventory_goes_to_the_end_of_the_view(self):
        def got(out): return self.pick(out, "suppress"), [int(l.split()[3]) for l in out if l.startswith("vs ")]
        self.assertEqual(got(self.view(*self.table(self.HUD))), (["suppress 0 1 2 3"], [x + 64 for _, x, _, _, _ in self.HUD]))
        self.assertEqual(got(self.view(*self.table(self.HUD[:3]))), ([], []), "without its last piece it is not the inventory")
        out = self.wide(self.on("HUD", margin=64) + self.table(self.HUD), 3000)
        self.assertEqual(got(out), ([], []), "CLASSIC")

    def test_items_are_asked_of_the_games_own_routine(self):
        self.assertEqual(self.writes(["echo MARK"] + self.paused() + self.select(self.item("REFILL"), S.A)), ["write 95 1 3"])
        self.assertEqual(self.writes(["echo MARK"] + self.on("SPECIAL")), ["write 94 1 1"])

    def test_the_leap_into_the_next_panel_is_felt(self):
        self.assertEqual(self.felt(["ram bf24 2 1"]), ["rumble 1 16000 26000 60"])

    def test_a_page_chosen_on_the_title_is_taken_once(self):
        out = self.writes(self.opened(stage=2) + ["ram bfd0 1 2", "echo MARK"] + self.frame(60))
        self.assertEqual(out, ["write bfd0 1 0"], "the next game begins where the game itself does")


class Sources(S.unittest.TestCase):
    P = Provider.PROJECT
    edits = lambda self, d: {int(l.split()[2], 16): l.split()[1:] for f in (d / "edits").iterdir() for l in f.read_text().splitlines() if l.startswith("rev-a")}

    def test_the_task_resume_is_the_one_of_scheduler_compat(self):
        mine, other = self.edits(self.P), self.edits(self.P.parent / "scheduler-compat")
        self.assertTrue(other)
        for at, line in other.items(): self.assertEqual(mine.get(at), line, hex(at))

    def test_the_interrupt_of_the_lines_is_served_from_the_image(self):
        """The game's vector leads into work RAM, where a build cannot follow it: then no page rolls and the hero meter stays empty. Each of the three routines the game copies there has its counterpart."""
        asm = (self.P / "src/page.asm").read_text()
        at = int(re.search(r"^org rev-a (0x\w+)\nline:$", asm, re.M).group(1), 16)
        self.assertEqual(self.edits(self.P)[0x70][1:], ["0x00000070", "0xffff0000", "0x%08x" % at])
        body = asm[asm.index("\nline:\n"):]
        self.assertEqual(re.findall(r"cmpi\.w #(0x\w+),0xff0000", body), ["0x007c", "0x46fc", "0x50f8"])
        self.assertLess(body.index("0xff000a"), body.index("@line_split_rest"), "what comes at the next line is read where the game writes it")
        self.assertEqual(body.count("0xff0010"), 2, "the list goes on by one line")

    def test_the_sound_programs_switches_are_jumps(self):
        """The sites the program wrote over are at 03B0, 03BD, 03C8 and 047C of it. Now the second byte of a jump is written, and every place a switch can lead to is there."""
        base, size = 0x37E2, 0x1870
        new = {}
        for at, (kind, _, old, value) in self.edits(self.P).items():
            if base <= at < base + size: new.update({at - base + i: b for i, b in enumerate(bytes.fromhex(value))})
        code = lambda a, n: bytes(new.get(a + i, 0x100 if False else 0) for i in range(n)).hex()
        self.assertEqual((code(0x3B0, 3), code(0x3C4, 3), code(0x3CF, 3), code(0x47C, 2)), ("c3b603", "c3c703", "c3b603", "18b6"))
        self.assertEqual((new[0x3B6], code(0x3B7, 4), new[0x3D2], new[0x3DA]), (0xC9, "d9083627", 0x08, 0x08), "off, the pump, the half rate")
        for a in new: self.assertFalse(0x3AC <= a < 0x3B0, "what was saved there is not used any more")


if __name__ == "__main__": S.unittest.main()
