"""Recompilation maps of every console: what is accepted, what the index says, and what is refused (synthetic maps, no game data)."""
import copy, hashlib, json, pathlib, sys, tempfile, unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import check_repo, recomp_maps

D = lambda text: hashlib.sha256(text.encode()).hexdigest()
FACTS = {"title": "A Game", "product_code": "T-0000", "region": "USA", "evidence_tier": "synthetic-only", "status": "experimental", "limitations": []}
BASE = {"format": "segarecomp-recompilation-map", "schema": 1, "provenance": {"tool": "test", "tool_version": "1", "human_reviewed": False, "evidence": "static-proven"}}
GENESIS = {**BASE, "platform": "genesis", "identity": {"cartridge": D("rom")}, "sources": [{"id": "rom", "kind": "cartridge", "size": "0x80000", "sha256": D("rom")}],
           "code": [{"source": "rom", "roots": ["0x200", "0x400"]}]}
SATURN = {**BASE, "platform": "saturn", "identity": {"disc": D("disc"), "firmware": D("firmware")}, "sources": [{"id": "main", "kind": "iso-file", "path": "/MAIN.BIN;1", "size": "0x10", "sha256": D("main")}],
          "stages": [{"images": [], "roots": ["0x6004000"]}], "code": [{"source": "main", "roots": ["0x0"]}],
          "sound": [{"segments": [{"address": "0x0", "words": ["0x7fffc", "0x400"]}], "roots": []}]}

S32X = {**BASE, "platform": "32x", "identity": {"cartridge": D("32x")}, "sources": [{"id": "rom", "kind": "cartridge", "size": "0x200000", "sha256": D("32x")}],
        "main": [{"address": "0x880000", "offset": "0x0", "length": "0x80000", "roots": ["0x880500"]}], "jumps": [], "sub": [{"offset": "0x1000", "length": "0x100", "ranges": ["0x0", "0x80"]}],
        "sound": [{"parts": [{"address": "0x0", "length": "0x100", "value": "0x0"}]}]}

DREAMCAST = {**BASE, "platform": "dreamcast", "identity": {"disc": D("gd")}, "sources": [{"id": "program", "kind": "iso-file", "path": "/MAIN.BIN;1", "size": "0x1000", "sha256": D("program")}],
             "main": [{"source": "program", "address": "0x8c010000", "roots": ["0x8c010010"], "copies": [{"address": "0x8c00f400", "offset": "0x100", "length": "0x20"}]}], "sound": []}


class Maps(unittest.TestCase):
    def repo(self, tmp, doc=GENESIS, text=None, game="a-game"):
        platform = doc["platform"]
        d = pathlib.Path(tmp) / "maps" / platform / game; d.mkdir(parents=True, exist_ok=True)
        (d / "game.map.json").write_text(text if text is not None else recomp_maps.canonical(doc), encoding="utf-8")
        (d / "game.json").write_text(json.dumps({**FACTS, **({"firmware_label": "any"} if platform == "saturn" else {})})); (d / "README.md").write_text(" ".join(doc["identity"].values()))
        return pathlib.Path(tmp)

    def refused(self, base, change, text):
        doc = copy.deepcopy(base); change(doc)
        with tempfile.TemporaryDirectory() as tmp:
            errs = recomp_maps.problems(self.repo(tmp, doc))
            self.assertTrue(any(text in e for e in errs), errs)

    def test_index_of_the_consoles(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.repo(tmp); self.repo(tmp, SATURN); self.repo(tmp, S32X); self.repo(tmp, DREAMCAST)
            self.assertEqual(recomp_maps.problems(root), [f"maps/{p}/index.json is stale: run scripts/recomp_maps.py" for p in ("32x", "dreamcast", "genesis", "saturn")])
            self.assertEqual(recomp_maps.main(["--root", str(root)]), 0); self.assertEqual(recomp_maps.main(["--check", "--root", str(root)]), 0)
            for doc in (GENESIS, SATURN, S32X, DREAMCAST):
                index = json.loads((root / "maps" / doc["platform"] / "index.json").read_text()); entry, = index["maps"]; data = (root / entry["path"]).read_bytes()
                self.assertEqual((index["format"], index["platform"], entry["map_sha256"], entry["size"]), (1, doc["platform"], hashlib.sha256(data).hexdigest(), len(data)))
                self.assertEqual({k: entry[k + "_sha256"] for k in doc["identity"]}, doc["identity"])

    def test_content_is_refused(self):
        self.refused(GENESIS, lambda d: d["code"][0].update(roots=["AAECAwQF"]), "not a number, a name or a digest")
        self.refused(GENESIS, lambda d: d["code"][0].update(words=["0x4e75"]), "literal words (at most 0)")
        self.refused(GENESIS, lambda d: d.update(stages=[]), "unknown members")   # a member of another console
        self.refused(GENESIS, lambda d: d.update(bytes="0x0"), "unknown members")
        self.refused(GENESIS, lambda d: d["sources"][0].pop("sha256"), "without a digest")
        self.refused(GENESIS, lambda d: d["identity"].update(cartridge="0x1"), "identity needs")
        self.refused(GENESIS, lambda d: d["identity"].update(firmware=D("x")), "identity needs")
        self.refused(SATURN, lambda d: d["sound"][0]["segments"][0].update(words=["0x1"] * 65), "literal words (at most 64)")
        self.refused(S32X, lambda d: d["sound"][0].update(parts=[{"address": "0x0", "length": "0x1", "value": "0x1"}] * 65), "literal words (at most 64)")
        self.refused(DREAMCAST, lambda d: d["main"][0].update(words=["0x1"]), "literal words (at most 0)")
        self.refused(DREAMCAST, lambda d: d.update(sub=[]), "unknown members")

    def test_edges_of_the_screen(self):
        def edge(**more): return lambda d: d["code"][0].update(wide=[{"offset": "0x10", "register": "r4", "scale": "-65536", **more}])
        good = copy.deepcopy(SATURN); edge(per="32")(good)
        with tempfile.TemporaryDirectory() as tmp:
            self.assertFalse(any("not a number" in e for e in recomp_maps.problems(self.repo(tmp, good))))
        for bad in ({"per": "0"}, {"per": "0x20"}, {"scale": "65536"}, {"scale": "+10000000"}, {"register": "r16"}):
            self.refused(SATURN, edge(**bad), "not a number, a name or a digest")

    def test_a_room(self):
        def room(layer): return lambda d: d.update(machine={"room": {"layer": layer, "position": "0x6000000", "left": "0x6000002", "right": "0x6000004"}})
        good = copy.deepcopy(SATURN); room("3")(good)
        with tempfile.TemporaryDirectory() as tmp:
            self.assertFalse(any("not a number" in e for e in recomp_maps.problems(self.repo(tmp, good))))
        for bad in ("4", "0x1", "1\n"): self.refused(SATURN, room(bad), "not a number, a name or a digest")

    def test_form_and_identity(self):
        with tempfile.TemporaryDirectory() as tmp: self.assertTrue(any("canonical" in e for e in recomp_maps.problems(self.repo(tmp, text=json.dumps(GENESIS)))))
        with tempfile.TemporaryDirectory() as tmp:
            self.repo(tmp); root = self.repo(tmp, game="b-game")
            self.assertTrue(any("same cartridge as" in e for e in recomp_maps.problems(root)))
        with tempfile.TemporaryDirectory() as tmp:
            root = self.repo(tmp); (root / "maps/other").mkdir()
            self.assertIn("maps/other: unknown platform", recomp_maps.problems(root))

    def test_a_game_on_several_discs(self):
        def further(*discs): return lambda d: d["identity"].update(discs=[{"sha256": x} for x in discs])
        good = copy.deepcopy(SATURN); further(D("disc 2"), D("disc 3"))(good)
        with tempfile.TemporaryDirectory() as tmp:
            root = self.repo(tmp, {**good, "identity": SATURN["identity"]}); d = root / "maps/saturn/a-game"; (d / "game.map.json").write_text(recomp_maps.canonical(good))
            self.assertIn(f"maps/saturn/a-game/README.md: does not state {D('disc 2')}", recomp_maps.problems(root))
            (d / "README.md").write_text(" ".join([*SATURN["identity"].values(), D("disc 2"), D("disc 3")]))
            self.assertEqual(recomp_maps.main(["--root", str(root)]), 0)
            entry, = json.loads((root / "maps/saturn/index.json").read_text())["maps"]; self.assertEqual(entry["disc_sha256"], D("disc"))   # found by its first disc
        for discs in ((), (D("disc"),), (D("disc 2"), D("disc 2")), ("0x1",), tuple(D(str(i)) for i in range(8))):
            with tempfile.TemporaryDirectory() as tmp:
                doc = copy.deepcopy(SATURN); further(*discs)(doc)
                root = self.repo(tmp, {**doc, "identity": SATURN["identity"]}); (root / "maps/saturn/a-game/game.map.json").write_text(recomp_maps.canonical(doc))
                self.assertTrue(any("identity.discs" in e for e in recomp_maps.problems(root)), discs)
        self.refused(GENESIS, lambda d: d["identity"].update(discs="x"), "identity needs")

    def test_repository(self): self.assertEqual(recomp_maps.problems(ROOT), [])

    def test_the_repository_check_includes_maps(self):
        with tempfile.TemporaryDirectory() as tmp:
            errs = []; check_repo.check_recompilation_maps(self.repo(tmp), errs)
            self.assertEqual(errs, ["maps/genesis/index.json is stale: run scripts/recomp_maps.py"])


if __name__ == "__main__": unittest.main()
