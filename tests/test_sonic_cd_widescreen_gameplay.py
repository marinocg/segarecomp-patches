"""Sonic CD widescreen with margin objects (patches/sega-cd/sonic-cd/widescreen-gameplay): what the repository itself promises, with no disc, BIOS or game data. The presentation is the provider of
../widescreen byte for byte (its behaviour is tested in test_sonic_cd_widescreen.py), the manifest is the presentation package's plus disc code patches, the committed patches are only new
instruction bytes, and the generator is run on a FABRICATED disc (pseudo-random file content with fabricated routine windows whose digests replace the real ones)."""
import hashlib, pathlib, random, shutil, struct, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import gen_sonic_cd_widescreen_gameplay as gen

BASE = ROOT / "patches/sega-cd/sonic-cd/widescreen"
PROJECT = ROOT / "patches/sega-cd/sonic-cd/widescreen-gameplay"
STAGES = [f"R{z}{a}{p}__.MMD" for z in "1345678" for a, ps in (("1", "ABCD"), ("2", "ABCD"), ("3", "CD")) for p in ps]
DEMOS = ["DEMO11A.MMD", "DEMO43C.MMD", "DEMO82A.MMD"]
SECOND = ["R53C__.MMD", "R53D__.MMD"]


@unittest.skipIf(tomllib is None, "Python 3.11+ (tomllib)")
class Committed(unittest.TestCase):
    def setUp(self):
        self.base = tomllib.loads((BASE / "mod.toml").read_text()); self.mod = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.disc = [s for s in self.mod["source"] if s["kind"] == "disc-extent-edit"]

    def test_presentation_is_the_widescreen_packages(self):
        self.assertEqual((PROJECT / "src/provider.c").read_bytes(), (BASE / "src/provider.c").read_bytes())
        for k in ("target", "bios", "abi", "capabilities", "memory", "geometry", "scene"): self.assertEqual(self.mod[k], self.base[k], k)
        self.assertEqual([s for s in self.mod["source"] if s["kind"] != "disc-extent-edit"], self.base["source"])
        self.assertNotEqual(self.mod["mod"]["id"], self.base["mod"]["id"])

    def test_one_patch_per_stage_and_demo_file_and_the_second_test(self):
        self.assertEqual((len(STAGES), len(self.disc)), (70, 77))
        by = {}
        for s in self.disc: by.setdefault(s["iso_file"], []).append(s["path"].rsplit("-", 1)[1] if "onscreen" not in s["path"] else s["path"].split("-", 1)[1])
        self.assertEqual(sorted(by), sorted(f"/{n};1" for n in STAGES + DEMOS))
        for name, kinds in by.items():
            self.assertEqual(sorted(kinds), ["draw.code", "onscreen-a.code", "onscreen-b.code"] if name[1:-2] in SECOND else ["draw.code"], name)
        self.assertEqual(len({s["path"] for s in self.disc}), len(self.disc))
        for s in self.disc: self.assertEqual(int(s["load_address"], 16), 0x200000 + s["start"])

    def test_payloads_are_only_the_new_instructions(self):
        want = gen.payloads(0x60)
        self.assertEqual(want, {"draw.code": bytes([0x67, 0x60, 0x70, 53, 0xD0, 0x28]), "onscreen-a.code": bytes([0x70, 53]), "onscreen-b.code": bytes([0xD0, 0x28])})
        for s in self.disc:
            kind = "draw.code" if s["path"].endswith("draw.code") else s["path"].split("-", 1)[1]
            self.assertEqual((PROJECT / s["path"]).read_bytes(), want[kind], s["path"])
        self.assertEqual({f.relative_to(PROJECT).as_posix() for f in (PROJECT / "disc").iterdir()}, {s["path"] for s in self.disc})

    def test_margin_is_the_16_9_margin_and_fits_the_sprite_field(self):
        self.assertEqual(gen.MARGIN, (426 - 320) // 2)
        self.assertLess(320 + gen.MARGIN, 512 - 128)


class Generator(unittest.TestCase):
    """The generator on a fabricated single-BIN MODE1/2352 disc with an ISO9660 root directory."""
    def setUp(self):
        self.t = pathlib.Path(tempfile.mkdtemp()); self.addCleanup(shutil.rmtree, self.t)
        r = random.Random(148)
        self.draw = bytes([1, 2, 3, 0x42]) + r.randbytes(28); self.second = r.randbytes(34)
        saved = gen.DRAW_WINDOW, gen.SECOND_WINDOW
        self.addCleanup(lambda: (setattr(gen, "DRAW_WINDOW", saved[0]), setattr(gen, "SECOND_WINDOW", saved[1])))
        gen.DRAW_WINDOW = (32, hashlib.sha256(self.draw).hexdigest()); gen.SECOND_WINDOW = (34, hashlib.sha256(self.second).hexdigest())
        self.files = {}
        for i, n in enumerate(STAGES + DEMOS):
            d = bytearray(r.randbytes(3000)); d[100 + 2 * i:132 + 2 * i] = self.draw
            if n in SECOND: d[2500:2534] = self.second
            self.files[n] = bytes(d)

    def disc(self, files):
        sectors = {}
        def put(lba, data):
            for i in range(0, len(data), 2048): sectors[lba + i // 2048] = data[i:i + 2048].ljust(2048, b"\0")
        def record(name, lba, size, flags=0):
            n = name.encode(); length = 33 + len(n) + (1 - len(n) % 2)
            b = bytearray(length); b[0] = length; struct.pack_into("<I", b, 2, lba); struct.pack_into("<I", b, 10, size); b[25] = flags; b[32] = len(n); b[33:33 + len(n)] = n
            return bytes(b)
        directory, lba = bytearray(), 40
        for n, data in files.items():
            rec = record(n + ";1", lba, len(data))
            if len(directory) % 2048 + len(rec) > 2048: directory += bytes(2048 - len(directory) % 2048)
            directory += rec; put(lba, data); lba += 2
        directory = bytes(directory).ljust(3 * 2048, b"\0"); put(20, directory)
        pvd = bytearray(2048); pvd[:6] = b"\x01CD001"; pvd[156:190] = record("\0", 20, len(directory), 2)[:34].ljust(34, b"\0"); put(16, bytes(pvd))
        (self.t / "d.bin").write_bytes(b"".join(bytes(16) + sectors.get(i, bytes(2048)) + bytes(2352 - 2064) for i in range(lba)))
        (self.t / "d.cue").write_text('FILE "d.bin" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n')
        return self.t / "d.cue"

    def generate(self, files=None): return gen.generate(self.disc(files or self.files), header="[mod]\n" + gen.MARKER + "\nold\n")

    @unittest.skipIf(tomllib is None, "Python 3.11+ (tomllib)")
    def test_edits_carry_offsets_digests_and_only_new_bytes(self):
        out = self.generate(); toml = out.pop("mod.toml").decode()
        self.assertNotIn("old", toml)
        src = tomllib.loads(toml)["source"]
        self.assertEqual(len(src), 77); self.assertEqual(sorted(out), sorted(s["path"] for s in src))
        for s in src:
            data = self.files[s["iso_file"][1:-2]]; new = out[s["path"]]
            self.assertEqual(s["original_sha256"], hashlib.sha256(data[s["start"]:s["start"] + len(new)]).hexdigest())
            if s["path"].endswith("draw.code"): self.assertEqual((data[s["start"]:s["start"] + 4], new[1]), (self.draw[:4], 0x42))

    def refuse(self, files, text):
        with self.assertRaises(SystemExit) as e: self.generate(files)
        self.assertIn(text, str(e.exception))

    def test_missing_routine_is_refused(self):
        self.refuse(self.files | {STAGES[5]: bytes(3000)}, "found 0")

    def test_repeated_routine_is_refused(self):
        d = bytearray(self.files[STAGES[0]]); d[2000:2032] = self.draw
        self.refuse(self.files | {STAGES[0]: bytes(d)}, "found 2")

    def test_missing_second_test_is_refused(self):
        d = bytearray(self.files[SECOND[0]]); d[2500:2534] = bytes(34)
        self.refuse(self.files | {SECOND[0]: bytes(d)}, "found 0")

    def test_another_set_of_stage_files_is_refused(self):
        files = dict(self.files); del files[STAGES[3]]
        self.refuse(files, "70 stage files")


if __name__ == "__main__":
    unittest.main()
