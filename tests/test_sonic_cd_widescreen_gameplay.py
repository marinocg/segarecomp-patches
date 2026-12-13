"""Sonic CD widescreen with margin objects (patches/sega-cd/sonic-cd/widescreen-gameplay): what the repository itself promises, with no disc, BIOS or game data. The provider is the one of
../widescreen with the single variant line generated (its behaviour, the variant's included, is tested in test_sonic_cd_widescreen.py), the manifest is the presentation package's plus disc code patches, the committed BPS deltas carry only the new
instruction bytes, and the generator is run on a FABRICATED disc (pseudo-random file content with fabricated routine windows whose digests replace the real ones)."""
import hashlib, pathlib, random, shutil, struct, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import gen_sonic_cd_widescreen_gameplay as gen
import lint_layout

BASE = ROOT / "patches/sega-cd/sonic-cd/widescreen"
PROJECT = ROOT / "patches/sega-cd/sonic-cd/widescreen-gameplay"
STAGES = [f"R{z}{a}{p}__.MMD" for z in "1345678" for a, ps in (("1", "ABCD"), ("2", "ABCD"), ("3", "CD")) for p in ps]
DEMOS = ["DEMO11A.MMD", "DEMO43C.MMD", "DEMO82A.MMD"]
SECOND = ["R53C__.MMD", "R53D__.MMD"]
BRANCH = 0x42   # the fabricated branch displacement


def literals(payload, length):
    out = lint_layout.bps_disc_literals(payload, length)
    if isinstance(out, str): raise AssertionError(out)
    return out


@unittest.skipIf(tomllib is None, "Python 3.11+ (tomllib)")
class Committed(unittest.TestCase):
    def setUp(self):
        self.base = tomllib.loads((BASE / "mod.toml").read_text()); self.mod = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.disc = [s for s in self.mod["source"] if s["kind"] == "disc-extent-edit"]

    def test_provider_is_the_widescreen_packages_with_the_one_generated_line(self):
        base, mine = (BASE / "src/provider.c").read_text().splitlines(), (PROJECT / "src/provider.c").read_text().splitlines()
        self.assertEqual(len(base), len(mine))
        self.assertEqual([(a, b) for a, b in zip(base, mine) if a != b], [("#define SCD_OBJECT_COLUMNS 0", f"#define SCD_OBJECT_COLUMNS {gen.MARGIN}")])
        self.assertEqual((PROJECT / "src/provider.c").read_bytes(), gen.provider_variant((BASE / "src/provider.c").read_bytes()))
        self.assertEqual(gen.main(["--provider", "--check"]), 0)

    def test_the_variant_line_must_be_single(self):
        for text in (b"int x;\n", gen.VARIANT_LINE.encode() * 2):
            with self.assertRaises(SystemExit): gen.provider_variant(text)

    def test_the_manifest_is_the_widescreen_packages(self):
        for k in ("target", "bios", "abi", "capabilities", "memory", "geometry", "scene"): self.assertEqual(self.mod[k], self.base[k], k)
        self.assertEqual([s for s in self.mod["source"] if s["kind"] != "disc-extent-edit"], self.base["source"])
        self.assertNotEqual(self.mod["mod"]["id"], self.base["mod"]["id"])

    def test_one_edit_per_stage_file_the_second_test_and_no_demo(self):
        self.assertEqual((len(STAGES), len(self.disc)), (70, 72))
        by = {}
        for s in self.disc: by.setdefault(s["iso_file"], []).append(s["path"].endswith("-onscreen.bps"))
        self.assertEqual(sorted(by), sorted(f"/{n};1" for n in STAGES))
        for name, kinds in by.items(): self.assertEqual(sorted(kinds), [False, True] if name[1:-2] in SECOND else [False], name)
        self.assertEqual(len({s["path"] for s in self.disc}), len(self.disc))
        for s in self.disc:
            self.assertEqual((s["replacement"], s["code_cpu"], int(s["load_address"], 16)), ("bps", "main", 0x200000 + s["start"]))
        self.assertEqual({f.relative_to(PROJECT).as_posix() for f in (PROJECT / "disc").iterdir()}, {s["path"] for s in self.disc})

    def test_deltas_carry_only_the_new_instructions(self):
        for s in self.disc:
            data, new = (PROJECT / s["path"]).read_bytes(), literals((PROJECT / s["path"]).read_bytes(), s["length"])
            if s["path"].endswith("-onscreen.bps"):
                self.assertEqual(new, b"".join(b for _, b in gen.second_runs()), s["path"])
                continue
            sites = new[len(b"".join(b for _, b in gen.draw_runs(0))) + len(gen.CAVE):]
            self.assertEqual(new[:8], b"".join(b for _, b in gen.draw_runs(new[1])), s["path"])
            self.assertEqual(new[8:8 + len(gen.CAVE)], gen.CAVE, s["path"])
            self.assertEqual((len(sites), sites[0::6], sites[1::6], sites[4::6], sites[5::6]), (24, b"\x61" * 4, b"\x00" * 4, b"\x60" * 4, b"\x04" * 4), s["path"])
            self.assertEqual(len(new), 56, s["path"])

    def test_margin_is_the_16_9_margin_and_the_widened_limits_fit_word_arithmetic(self):
        self.assertEqual(gen.MARGIN, (426 - 320) // 2)
        self.assertEqual(struct.unpack(">H", gen.draw_runs(2)[2][1])[0], 320 + gen.MARGIN)
        self.assertLess(320 + gen.MARGIN, 512 - 128)


class Cave(unittest.TestCase):
    """The sprite routine, executed by a tiny model of the eight instructions it consists of (the byte values are checked against the encodings below). The generated-native check of the same bytes
    against the original instructions is recorded in the pull request."""
    def run_cave(self, x, words):
        """words: the SAT entry so far [y, size/link, tile]; returns the entry after `move.w d0,(a2)+`."""
        entry, d0, pc, z, c = list(words), x & 0xFFFF, 0, False, False
        while True:
            op = gen.CAVE[pc:pc + 2].hex(); pc += 2
            if op == "0c40": imm = int.from_bytes(gen.CAVE[pc:pc + 2], "big"); pc += 2; z, c = d0 == imm, d0 < imm
            elif op == "6408": pc += 8 if not c else 0
            elif op == "4a40": z, c = d0 == 0, False
            elif op == "670a": pc += 10 if z else 0
            elif op == "34c0": entry.append(d0)
            elif op == "4e75": return entry
            elif op == "426a": self.assertEqual(gen.CAVE[pc:pc + 2].hex(), "fffa"); pc += 2; entry[0] = 0
            elif op == "60f6": pc -= 10
            elif op == "5240": d0 = (d0 + 1) & 0xFFFF
            elif op == "60f2": pc -= 14
            else: self.fail(op)

    def test_every_word(self):
        words = [0x1234, 0x0F05, 0x2000]
        for x in range(0x10000):
            original = (x & 0x1FF) or 1
            got = self.run_cave(x, words)
            if x == 0: self.assertEqual(got, words + [1])
            elif x < 0x200: self.assertEqual(got, words + [original])
            else: self.assertEqual(got, [0] + words[1:] + [x])   # hidden above the picture; the exact coordinate stays in the x word (the VDP reads its low 9 bits)


class Generator(unittest.TestCase):
    """The generator on a fabricated single-BIN MODE1/2352 disc with an ISO9660 root directory."""
    def setUp(self):
        self.t = pathlib.Path(tempfile.mkdtemp()); self.addCleanup(shutil.rmtree, self.t)
        r = random.Random(148)
        self.draw = bytes([0x67, 0, 0, BRANCH]) + r.randbytes(28); self.sprite = r.randbytes(410); self.second = r.randbytes(34)
        saved = gen.DRAW_WINDOW, gen.SPRITE_WINDOW, gen.SECOND_WINDOW
        self.addCleanup(lambda: (setattr(gen, "DRAW_WINDOW", saved[0]), setattr(gen, "SPRITE_WINDOW", saved[1]), setattr(gen, "SECOND_WINDOW", saved[2])))
        gen.DRAW_WINDOW = (32, hashlib.sha256(self.draw).hexdigest()); gen.SPRITE_WINDOW = (410, hashlib.sha256(self.sprite).hexdigest()); gen.SECOND_WINDOW = (34, hashlib.sha256(self.second).hexdigest())
        self.files = {}
        for i, n in enumerate(STAGES + DEMOS):
            d = bytearray(r.randbytes(3000)); d[100 + 2 * i:132 + 2 * i] = self.draw; d[600 + 2 * i:1010 + 2 * i] = self.sprite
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
    def test_edits_keep_the_disc_and_add_only_new_bytes(self):
        out = self.generate(); toml = out.pop("mod.toml").decode()
        self.assertEqual(out.pop("src/provider.c"), gen.provider_variant((BASE / "src/provider.c").read_bytes()))
        self.assertNotIn("old", toml)
        src = tomllib.loads(toml)["source"]
        self.assertEqual(len(src), 72); self.assertEqual(sorted(out), sorted(s["path"] for s in src))
        self.assertFalse([s for s in src if "DEMO" in s["iso_file"]])
        for s in src:
            data = self.files[s["iso_file"][1:-2]]; original = data[s["start"]:s["start"] + s["length"]]
            self.assertEqual(s["original_sha256"], hashlib.sha256(original).hexdigest())
            onscreen = s["path"].endswith("-onscreen.bps")
            if onscreen: runs = gen.second_runs()
            else:
                at = data.index(self.sprite) - s["start"]
                runs = gen.draw_runs(BRANCH) + gen.sprite_runs(at + gen.SPRITE_CAVE, [at + x for x in gen.SPRITE_SITES])
                _, new = gen.make_bps(original, runs)
                for site in gen.SPRITE_SITES:   # every bsr.w lands on the cave
                    off = at + site
                    self.assertEqual(off + 2 + struct.unpack_from(">h", new, off + 2)[0], at + gen.SPRITE_CAVE)
            delta, new = gen.make_bps(original, runs)
            self.assertEqual(delta, out[s["path"]])
            self.assertEqual(literals(delta, s["length"]), b"".join(b for _, b in runs))
            kept = bytearray(original)
            for off, b in runs: kept[off:off + len(b)] = b
            self.assertEqual(new, bytes(kept))

    def refuse(self, files, text):
        with self.assertRaises(SystemExit) as e: self.generate(files)
        self.assertIn(text, str(e.exception))

    def test_missing_routine_is_refused(self):
        self.refuse(self.files | {STAGES[5]: bytes(3000)}, "found 0")

    def test_repeated_routine_is_refused(self):
        d = bytearray(self.files[STAGES[0]]); d[2000:2032] = self.draw
        self.refuse(self.files | {STAGES[0]: bytes(d)}, "found 2")

    def test_missing_sprite_builder_is_refused(self):
        d = bytearray(self.files[STAGES[2]]); d[700] ^= 0xFF
        self.refuse(self.files | {STAGES[2]: bytes(d)}, "found 0")

    def test_missing_second_test_is_refused(self):
        d = bytearray(self.files[SECOND[0]]); d[2500:2534] = bytes(34)
        self.refuse(self.files | {SECOND[0]: bytes(d)}, "found 0")

    def test_another_set_of_stage_files_is_refused(self):
        files = dict(self.files); del files[STAGES[3]]
        self.refuse(files, "70 stage files")


if __name__ == "__main__":
    unittest.main()
