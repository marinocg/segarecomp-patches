"""End to end, with the repository's real scripts and the real product CLI, in a temporary repository (tests/data_mod_support.py): a data-only schema 3 package, beside a
native one, from `pin` to the two catalogs, the website and a generated program of the synthetic image. Nothing is published; no game data.

Runs in CI job `exec` (product CLI at scripts/PRODUCT_REF, SEGARECOMP_REQUIRE_EXEC=1: a skip fails the job). The website test also needs Node and `npm ci` in site/.
Locally: SEGARECOMP_CLI=<cli> SEGARECOMP_SDK_DIR=<product>/platforms python3 -m unittest -v tests.test_data_only_lifecycle"""
import hashlib, json, os, pathlib, shutil, subprocess, sys, unittest

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE)); sys.path.insert(0, str(HERE.parent / "scripts"))
import check_source_review, data_mod_support as support
from data_mod_support import DATA, NATIVE, UNPUBLISHED, GAME
from synth_repo import ROOT, S, run

CLI, SDK, CC = os.environ.get("SEGARECOMP_CLI"), os.environ.get("SEGARECOMP_SDK_DIR"), os.environ.get("SEGARECOMP_CC", "cc")
SITE = ROOT / "site"
MINIMUM = "0.11.0"


@unittest.skipUnless(CLI and SDK, "set SEGARECOMP_CLI and SEGARECOMP_SDK_DIR to run against the product's mod tools")
class DataOnlyLifecycle(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        life = cls.life = support.Lifecycle(cls.addClassCleanup, CLI, SDK, CC, MINIMUM)
        s = life.repo
        life.approve("native"); s.begin("v1.0.0", f"{NATIVE}@0.1.0"); s.catalog(); s.commit("prepare v1.0.0")
        cls.native_rc = life.rebuild("v1.0.0", s.tmp / "work"); s.publish("v1.0.0")
        # the data-only patch: not selectable before approval, not listed while only prepared
        cls.refused = s.begin("v1.1.0", f"{DATA}@0.1.0", check=False)
        s.state(f"genesis/{GAME}/data", "eligible"); cls.unreviewed = []; check_source_review.check(s.d, cls.unreviewed)
        life.approve("data"); s.begin("v1.1.0", f"{DATA}@0.1.0"); s.catalog(); s.commit("prepare v1.1.0")
        cls.prepared_docs = {n: life.document(n).read_text() for n in ("index.json", "index-3.json")}
        cls.first = life.rebuild("v1.1.0", s.tmp / "work"); cls.second = life.rebuild("v1.1.0", s.tmp / "again")
        s.publish("v1.1.0"); life.supersede()
        cls.asset = s.tmp / "work/v1.1.0" / f"{DATA}.segapatch"

    def test_pin_records_data_only_facts_and_invents_nothing(self):
        p = json.loads((self.life.data / "package.json").read_text())["packages"][0]
        self.assertEqual((p["schema_version"], p["trust"], p["executable_code"], p["capabilities"], p["minimum_product_version"]), (3, "data-only", False, [], MINIMUM))
        self.assertNotIn("native_abi", p)
        self.assertEqual(p["images"], [{"label": "fixture", "sha256": hashlib.sha256(self.life.image).hexdigest()}])
        self.assertEqual(p["build"], {"writer": "segarecomp mod pack", "writer_ref": self.life.ref, "deterministic": True})
        data = self.asset.read_bytes()
        self.assertEqual((p["package_sha256"], p["package_size"]), (hashlib.sha256(data).hexdigest(), len(data)))
        native = json.loads((self.life.native / "package.json").read_text())["packages"][0]
        self.assertEqual((native["trust"], native["executable_code"], native["native_abi"], native["capabilities"]), ("trusted-native-source", True, 2, ["host.log"]))

    def test_publication_eligibility_and_source_review_apply(self):
        self.assertNotEqual(self.refused.returncode, 0); self.assertIn("not eligible", self.refused.stderr)
        for rel in ("data/mod.toml", "data/edits/main.edits"):
            self.assertTrue(any(f"{rel}: no review record" in e for e in self.unreviewed), (rel, self.unreviewed))
        records = {r["path"] for r in json.loads((self.life.repo.d / "docs/source-review.json").read_text())["files"]}
        self.assertEqual({r for r in records if f"/{GAME}/data/" in r}, {f"patches/genesis/{GAME}/data/mod.toml", f"patches/genesis/{GAME}/data/edits/main.edits"})
        self.assertFalse(any("unpublished" in r for r in records))

    def test_release_rebuild_and_verification_are_deterministic(self):
        for r in (self.native_rc, self.first, self.second): self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(self.asset.read_bytes(), (self.life.repo.tmp / "again/v1.1.0" / f"{DATA}.segapatch").read_bytes())
        assets = self.life.repo.tmp / "work/v1.1.0"
        r = run(S / "check_repo.py", "--root", self.life.repo.d, "--assets", assets, "--release", "v1.1.0", "--segarecomp", CLI, "--cc", CC, "--sdk-dir", SDK)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_catalogs(self):
        for text in self.prepared_docs.values():
            self.assertNotIn(DATA, text, "a prepared release is not published")
        two, three = self.life.entries("index.json"), self.life.entries("index-3.json")
        self.assertEqual((set(two), set(three)), ({NATIVE}, {NATIVE, DATA}))
        e = three[DATA]
        self.assertEqual((e["trust"], e["executable_code"], e["capabilities"], e["minimum_product_version"]), ("data-only", False, [], MINIMUM))
        self.assertNotIn("native_abi", e)
        self.assertEqual(e["asset"]["url"], f"https://github.com/marinocg/segarecomp-patches/releases/download/v1.1.0/{DATA}.segapatch")
        self.assertEqual(three[NATIVE]["superseded_by"], f"{DATA}@0.1.0"); self.assertNotIn("superseded_by", two[NATIVE])
        self.assertEqual(two[NATIVE], {k: v for k, v in three[NATIVE].items() if k != "superseded_by"})
        for r in self.life.repo.checks(): self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertNotIn(UNPUBLISHED, self.life.document("index-3.json").read_text())

    def test_website_lists_it_with_its_page_and_requirement(self):
        if not (shutil.which("npx") and (SITE / "node_modules").is_dir()): self.skipTest("Node and `npm ci` in site/ are needed for the website build")
        out = self.life.repo.tmp / "site"
        env = dict(os.environ, CATALOG_PATH=str(self.life.document("index.json")), CATALOG3_PATH=str(self.life.document("index-3.json")), CATALOG4_PATH=str(self.life.document("index-4.json")))
        r = subprocess.run(["npx", "astro", "build", "--outDir", str(out)], cwd=SITE, env=env, capture_output=True, text=True, timeout=900)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        for check in ("check_site_links.py", "check_site_a11y.py", "check_site_seo.py"):
            c = run(S / check, out); self.assertEqual(c.returncode, 0, c.stdout + c.stderr)
        self.assertEqual({p.parent.parent.name for p in (out / "catalog").glob("*/*/index.html")}, {NATIVE, DATA})
        index = (out / "catalog/index.html").read_text(); current, history = index.split("Superseded packages", 1)
        url = self.life.entries("index-3.json")[DATA]["asset"]["url"]
        self.assertIn(f"/catalog/{DATA}/0.1.0/", current); self.assertIn(f'href="{url}"', current); self.assertIn(f"Requires Segarecomp {MINIMUM} or newer.", current)
        self.assertNotIn(f"/catalog/{NATIVE}/0.1.0/", current); self.assertIn(f"/catalog/{NATIVE}/0.1.0/", history)
        page = (out / "catalog" / DATA / "0.1.0/index.html").read_text()
        self.assertIn(f'href="{url}"', page); self.assertIn(f"Requires Segarecomp {MINIMUM} or newer.", page); self.assertIn("data-only schema 3 mod package", page)
        for n in ("index.json", "index-3.json"): self.assertEqual((out / "catalog" / n).read_bytes(), self.life.document(n).read_bytes())

    def test_the_package_builds_a_program_of_the_synthetic_image(self):
        """`segarecomp build --data-package` with the rebuilt release asset: the program differs from the original game's where the edit says; wrong image and identity are refused."""
        tmp = self.life.repo.tmp; rom = tmp / "fixture.rom"; rom.write_bytes(self.life.image)
        identity = self.life.entries("index-3.json")[DATA]["package_identity"]

        def build(name, image, *extra):
            r = subprocess.run([CLI, "build", "--rom", str(image), "--output", str(tmp / name), "--cc", CC, "--runtime-dir", str(pathlib.Path(SDK) / "genesis"), *extra], capture_output=True, text=True, timeout=900)
            return r, tmp / name / "game"

        def frames(name, game):
            capture = tmp / f"capture-{name}"; capture.mkdir()
            env = dict(os.environ, SEGARECOMP_CAPTURE_DIR=str(capture), SEGARECOMP_CAPTURE_FIRST="2", SEGARECOMP_CAPTURE_COUNT="2")
            subprocess.run([str(game), "--instruction-budget", "4000000"], env=env, capture_output=True, timeout=120)   # exits 1 when the capture window is complete
            return [f.read_bytes() for f in sorted(capture.glob("*.ppm"))]

        package = ["--data-package", str(self.asset), "--data-identity", identity]
        r, vanilla = build("vanilla", rom); self.assertTrue(vanilla.is_file(), r.stdout + r.stderr)
        before = vanilla.read_bytes()
        r, modded = build("modded", rom, *package); self.assertTrue(modded.is_file(), r.stdout + r.stderr)
        original, changed = frames("vanilla", vanilla), frames("modded", modded)
        self.assertEqual((len(original), len(changed)), (2, 2)); self.assertNotEqual(original, changed)
        self.assertEqual(vanilla.read_bytes(), before)
        other = tmp / "other.rom"; other.write_bytes(self.life.image + b"\x60\xfe")
        r, game = build("wrong-image", other, *package); self.assertFalse(game.exists()); self.assertIn("not the one the package declares", r.stdout + r.stderr)
        r, game = build("wrong-identity", rom, "--data-package", str(self.asset), "--data-identity", "0" * 64); self.assertFalse(game.exists()); self.assertIn("changed after it was selected", r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
