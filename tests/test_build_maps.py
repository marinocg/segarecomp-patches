"""Recompilation maps: what is accepted, what the index says, and what is refused (synthetic maps, no game data)."""
import copy, hashlib, json, pathlib, sys, tempfile, unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import build_maps

D = lambda text: hashlib.sha256(text.encode()).hexdigest()
FACTS = {"title": "A Game", "product_code": "T-0000G", "region": "Japan", "firmware_label": "any", "evidence_tier": "synthetic-only", "status": "experimental", "limitations": []}
MAP = {"format": "segarecomp-recompilation-map", "schema": 1, "platform": "saturn", "identity": {"disc": D("disc"), "firmware": D("firmware")},
       "provenance": {"tool": "test", "tool_version": "1", "human_reviewed": False, "evidence": "static-proven"},
       "sources": [{"id": "main", "kind": "iso-file", "path": "/MAIN.BIN;1", "size": "0x10", "sha256": D("main")}],
       "stages": [{"images": [], "roots": ["0x6004000"]}], "code": [{"source": "main", "roots": ["0x0"]}],
       "sound": [{"segments": [{"address": "0x0", "words": ["0x7fffc", "0x400"]}], "roots": []}]}


class Maps(unittest.TestCase):
    def repo(self, tmp, doc=MAP, text=None, name="game.map.json", game="a-game"):
        d = pathlib.Path(tmp) / "maps/saturn" / game; d.mkdir(parents=True, exist_ok=True)
        (d / name).write_text(text if text is not None else build_maps.canonical(doc), encoding="utf-8")
        (d / "game.json").write_text(json.dumps(FACTS)); (d / "README.md").write_text(f"{D('disc')} {D('firmware')}")
        return pathlib.Path(tmp)

    def refused(self, change, text):
        doc = copy.deepcopy(MAP); change(doc)
        with tempfile.TemporaryDirectory() as tmp:
            errs = build_maps.problems(self.repo(tmp, doc))
            self.assertTrue(any(text in e for e in errs), errs)

    def test_index(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = self.repo(tmp)
            self.assertEqual(build_maps.problems(root), ["maps/saturn/index.json is stale: run scripts/build_maps.py"])
            self.assertEqual(build_maps.main(["--root", str(root)]), 0); self.assertEqual(build_maps.main(["--check", "--root", str(root)]), 0)
            entry, = json.loads((root / "maps/saturn/index.json").read_text())["maps"]
            data = (root / entry["path"]).read_bytes()
            self.assertEqual((entry["disc_sha256"], entry["firmware_sha256"], entry["map_sha256"], entry["size"]), (D("disc"), D("firmware"), hashlib.sha256(data).hexdigest(), len(data)))

    def test_content_is_refused(self):
        self.refused(lambda d: d["sources"][0].update(size="6bytes"), "not a number, a name or a digest")
        self.refused(lambda d: d["code"][0].update(roots=["AAECAwQF"]), "not a number, a name or a digest")
        self.refused(lambda d: d["sound"][0]["segments"][0].update(words=["0x1"] * 65), "literal words")
        self.refused(lambda d: d.update(bytes="0x0"), "unknown members")
        self.refused(lambda d: d["identity"].update(disc="0x1"), "identity needs")
        self.refused(lambda d: d["sources"][0].pop("sha256"), "without a digest")

    def test_form_and_identity(self):
        with tempfile.TemporaryDirectory() as tmp: self.assertTrue(any("canonical" in e for e in build_maps.problems(self.repo(tmp, text=json.dumps(MAP)))))
        with tempfile.TemporaryDirectory() as tmp:
            self.repo(tmp); root = self.repo(tmp, game="b-game")
            self.assertTrue(any("same disc and firmware" in e for e in build_maps.problems(root)))

    def test_repository(self): self.assertEqual(build_maps.problems(ROOT), [])


if __name__ == "__main__": unittest.main()
