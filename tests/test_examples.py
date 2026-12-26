"""The synthetic example mods and their validation tool (docs/examples-validation.md). Needs no product build, no network and no image;
the end-to-end chain itself is the site workflow's `examples` job (scripts/verify_examples.py)."""
import json, pathlib, sys, tempfile, tomllib, unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import release_meta, validate_catalog, verify_examples as ve

PLATFORMS = ("genesis", "master-system", "sega-cd")


def project(p): return release_meta.Patch(ROOT, ROOT / ve.EXAMPLES[p])


class Projects(unittest.TestCase):
    def test_one_eligible_native_mit_example_per_platform(self):
        self.assertEqual(sorted(ve.EXAMPLES), sorted(PLATFORMS))
        for p in PLATFORMS:
            pt = project(p); m = pt.mod
            self.assertEqual((m["target"]["platform"], m["mod"]["license"], m["abi"]["native"]), (p, "MIT", 2), p)
            self.assertEqual(release_meta.state_of(ROOT, pt.rel), "eligible", p)
            self.assertEqual([s["kind"] for s in m["source"]], ["native-c11"], f"{p}: text sources only")

    def test_recorded_facts_follow_the_manifest(self):
        for p in PLATFORMS:
            pt = project(p); pkg = pt.meta["packages"][0]
            self.assertEqual(pkg["images"], release_meta.mod_images(pt.mod), p)
            self.assertEqual(pt.meta["bios_requirement"], release_meta.mod_bios_requirement(pt.mod), p)
            self.assertEqual(pt.meta["source_identity_kind"], "disc-image-identity" if p == "sega-cd" else "cartridge-image-sha256", p)
            self.assertEqual(pkg["evidence_tier"], "synthetic-only", p)

    def test_catalog_entries_of_the_examples_would_validate_once_published(self):
        d = pathlib.Path(tempfile.mkdtemp())
        import build_catalog, shutil
        self.addCleanup(shutil.rmtree, d)
        for name in ("patches", "releases", "catalog"): shutil.copytree(ROOT / name, d / name)
        shutil.copy(ROOT / "publication.json", d / "publication.json")
        rel = d / "releases/v0.4.0.json"; doc = json.loads(rel.read_text())
        if doc["status"] == "prepared":
            doc["status"] = "published"; doc["source_revision"].update(commit="a" * 40, tag="v0.4.0"); rel.write_text(json.dumps(doc))
        catalog = json.loads(build_catalog.build(d))
        self.assertEqual(validate_catalog.validate_catalog(catalog), [])
        mine = {e["platform"]: e for e in catalog["packages"] if e["id"].startswith("synthetic-gameplay-")}
        self.assertEqual(sorted(mine), sorted(PLATFORMS))
        self.assertEqual((mine["sega-cd"]["source_identity_kind"], mine["sega-cd"]["bios_requirement"]), ("disc-image-identity", "required"))
        for e in mine.values():   # the product launcher refuses a whole catalog over an unknown field: stay inside the schema 3 entry shape and its limits
            for k in ("source_image_sha256", "patched_image_sha256", "bps_sha256", "revision", "region"): self.assertNotIn(k, e)
            self.assertTrue(all(len(x) <= 4096 and "\n" not in x for x in (e["gameplay"], e["supported_scope"], *e["limitations"])))

    def test_sega_cd_expectations_follow_the_step_one_rule(self):
        """No disc edit, so the step word is 1 and each sample's position is the running sum of the speed over the frames Right is seen."""
        for s in tomllib.loads((project("sega-cd").dir / "tests.toml").read_text())["scenario"]:
            position, previous = 0, 0
            for sample in s["expect_ram_frames"]:
                b = bytes.fromhex(sample); frames, pos, speed, pad, step = int.from_bytes(b[:2], "big"), int.from_bytes(b[2:4], "big"), b[4], b[5], int.from_bytes(b[6:8], "big")
                if frames == 0: self.assertIn(b.hex(), ("0" * 20, "00000000010000010000"), "before the first counted frame: nothing, or the initial speed and step"); continue
                self.assertEqual(frames, previous + 1, s["name"]); previous = frames
                position += speed * step if pad & 0x08 else 0
                self.assertEqual((step, pos), (1, position), f"{s['name']} frame {frames}")


class Tool(unittest.TestCase):
    def test_altered_bytes_are_refused_at_the_digest_boundary(self):
        data = bytes(range(64)); size, digest = len(data), ve.sha(data)
        ve.check_artifact(data, size, digest)
        altered = bytearray(data); altered[len(altered) // 2] ^= 1
        with self.assertRaises(ve.Failed) as refused: ve.check_artifact(bytes(altered), size, digest)
        self.assertEqual(str(refused.exception), ve.DIGEST_MISMATCH)
        ve.require_digest_refusal(bytes(altered), size, digest)
        with self.assertRaisesRegex(ve.Failed, "passed the digest check"): ve.require_digest_refusal(data, size, digest)
        with self.assertRaisesRegex(ve.Failed, "not refused on its digest"): ve.require_digest_refusal(data[:-1], size, digest)

    def test_refuses_non_https_downloads(self):
        for url in ("http://example.invalid/x", "file:///etc/hostname"):
            with self.assertRaises(ve.Failed): ve.fetch(url, 10)

    def test_catalog_file_is_validated(self):
        d = pathlib.Path(tempfile.mkdtemp()); import shutil; self.addCleanup(shutil.rmtree, d)
        (d / "c.json").write_text('{"catalog_format": 2, "packages": [{}]}')
        with self.assertRaises(ve.Failed): ve.load_catalog(str(d / "c.json"))
        self.assertTrue(ve.load_catalog(str(ROOT / "catalog/index.json"))["packages"])

    def test_log_tails_show_the_end_of_each_build_log(self):
        import shutil
        d = pathlib.Path(tempfile.mkdtemp()); self.addCleanup(shutil.rmtree, d)
        (d / "build").mkdir(); (d / "build/vanilla.log").write_text("".join(f"line {i}\n" for i in range(100))); (d / "empty.log").write_text(""); (d / "other.txt").write_text("x")
        text = ve.log_tails(d, 3)
        self.assertEqual(text, "--- build/vanilla.log (last 3 lines)\nline 97\nline 98\nline 99")

    def test_mod_lines_reads_only_the_named_tag(self):
        self.assertEqual(ve.mod_lines('MOD_LOG {"a":1}\nMOD_SUMMARY {"faulted":false}\nother\n', "MOD_SUMMARY"), [{"faulted": False}])


if __name__ == "__main__":
    unittest.main()
