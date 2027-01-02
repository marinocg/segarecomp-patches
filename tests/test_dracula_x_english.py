"""The generator and the texts of patches/saturn/akumajou-dracula-x/english, on invented data: no disc and nothing of the game."""
import pathlib, random, re, struct, sys, tomllib, unittest, zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import gen_dracula_x_english as gen

PROJECT = ROOT / "patches/saturn/akumajou-dracula-x/english"


def compress(data):
    """Plainly: literals, and a match wherever the last bytes repeat."""
    out, i = bytearray(), 0
    while i < len(data):
        flags, group = 0, bytearray()
        for k in range(8):
            if i >= len(data): break
            m = 0
            while i >= 16 and m < 34 and i + m < len(data) and data[i + m] == data[i + m - 16]: m += 1
            if m >= 3: q = i - 16 + gen.RING_START & 1023; group += bytes((q & 255, q >> 3 & 0x60 | m - 3)); i += m
            else: flags |= 1 << k; group.append(data[i]); i += 1
        out += bytes((flags,)) + group
    return bytes(out)


def apply(delta, old):
    """A reader of BPS of its own."""
    at = 4
    def number():
        nonlocal at
        n, shift = 0, 1
        while True:
            x = delta[at]; at += 1; n += (x & 127) * shift
            if x & 128: return n
            shift <<= 7; n += shift
    sizes = [number() for _ in range(3)]
    out = bytearray()
    while at < len(delta) - 12:
        n = number(); length = (n >> 2) + 1
        if n & 3 == 0: out += old[len(out):len(out) + length]
        else: out += delta[at:at + length]; at += length
    return bytes(out), sizes


class Pictures(unittest.TestCase):
    def test_repack_keeps_the_size_and_gives_the_new_bytes(self):
        rng = random.Random(1)
        old = bytes(rng.choice((0, 0, 0, 17, 34, 255)) for _ in range(1500)) + bytes(rng.randrange(256) for _ in range(300))
        stream = compress(old)
        self.assertEqual(gen.unpack(stream)[0], old)
        for at in (40, 700, 1100):
            new = bytearray(old); new[at:at + 60] = b"\x11" * 60
            packed = gen.repack(stream, bytes(new))
            self.assertEqual(len(packed), len(stream))
            self.assertEqual(gen.unpack(packed)[0], bytes(new))
            self.assertEqual(packed[:10], stream[:10])   # what comes before stays
        self.assertEqual(gen.repack(stream, old), stream)

    def test_what_does_not_fit_is_refused(self):
        stream = compress(bytes(800))
        with self.assertRaises(gen.Error): gen.repack(stream, random.Random(2).randbytes(800))
        with self.assertRaises(gen.Error): gen.repack(stream, bytes(799))

    def test_delta(self):
        old = bytes(range(256)) * 3
        new = bytearray(old); new[5:9] = b"text"; new[700] = 0
        delta = gen.bps(old, bytes(new))
        self.assertEqual(apply(delta, old), (bytes(new), [768, 768, 0]))
        self.assertEqual(struct.unpack("<I", delta[-4:])[0], zlib.crc32(delta[:-4]))
        self.assertLess(len(delta), 40)   # unchanged bytes are references


class Texts(unittest.TestCase):
    @classmethod
    def setUpClass(cls): gen.load_font(PROJECT / "text/font.txt")

    def test_dialogue_fits_its_lines(self):
        for scene, cells, rest in gen.read_lines(PROJECT / "text/dialogue.txt"):
            self.assertIn(scene, gen.SCENES)
            layout, lines = [int(x) for x in cells.split("+")], rest[2:].split(" / ")
            self.assertEqual(len(layout), len(lines), lines)
            for count, line in zip(layout, lines): self.assertLessEqual(gen.width(line), count * 16, line)

    def test_texts_are_plain_english(self):
        for path in (PROJECT / "text").glob("*.txt"): self.assertTrue(path.read_text(encoding="utf-8").isascii(), path.name)
        for file in ("game.txt", "enemies.txt", "title.txt", "stages.txt"):
            for _, place, text in gen.read_lines(PROJECT / "text" / file):
                self.assertRegex(place, r"\A[0-9a-f]{3,16}\Z")
                gen.width(text.replace("\\", ""))   # every letter is in the font
                for line in text.split("\\"):
                    for part in line.split(" / ")[:-1]: self.assertLessEqual(gen.width(part), 256, part)
        for _, _, name in gen.read_lines(PROJECT / "text/names.txt"): self.assertRegex(name, r"\A[ -z]+\Z")

    def test_the_manifest_has_every_edit(self):
        manifest = tomllib.loads((PROJECT / "mod.toml").read_text(encoding="utf-8"))
        self.assertEqual({s["path"] for s in manifest["source"]}, {p.relative_to(PROJECT).as_posix() for p in (PROJECT / "disc").iterdir()})
        for s in manifest["source"]:
            self.assertEqual((s["kind"], s["start"], s["replacement"]), ("disc-extent-edit", 0, "bps"))
            self.assertTrue(re.fullmatch(r"/[A-Z0-9_]+\.[A-Z0-9]+;1", s["iso_file"]))


if __name__ == "__main__":
    unittest.main()
