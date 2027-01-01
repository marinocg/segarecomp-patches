"""Accept/reject fixtures for scripts/validate_catalog.py and the catalog schemas (no commercial data)."""
import copy, json, pathlib, shutil, subprocess, sys, tempfile, tomllib, unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import validate_catalog as vc

EXAMPLE = json.loads((ROOT / "catalog/examples/valid-catalog.json").read_text())
EXAMPLE_1 = json.loads((ROOT / "catalog/examples/valid-catalog-1.json").read_text())   # catalog_format 1 stays valid for the documents published under it
EXAMPLE_3 = json.loads((ROOT / "catalog/examples/valid-catalog-3.json").read_text())   # catalog_format 3: the format 2 example plus a minimum_product_version and a data-only entry
REAL = json.loads((ROOT / "catalog/index.json").read_text())
REAL_3 = json.loads((ROOT / "catalog/index-3.json").read_text())
SHARED = next(i for i, p in enumerate(REAL_3["packages"]) if p in REAL["packages"])   # an entry both documents list (the first ones may need format 3)
MOD = 2   # index of the schema 3 entry in the example
LATE = next(i for i, p in enumerate(EXAMPLE_3["packages"]) if p.get("minimum_product_version") and p["trust"] != "data-only")
DATA = next(i for i, p in enumerate(EXAMPLE_3["packages"]) if p["schema_version"] == 3 and p["trust"] == "data-only")
BAD_MINIMUMS = ("v0.11.0", "0.11", "0.11.0-rc.1", "0.11.0+build", "01.0.0", "0.011.0", ">=0.11.0", "0.11.x", "1234567890.0.0", "", " 0.11.0", "0.11.0\n")


def mutated(fn, doc=EXAMPLE):
    d = copy.deepcopy(doc); fn(d); return d


class Accepts(unittest.TestCase):
    def test_example(self): self.assertEqual(vc.validate_catalog(EXAMPLE), [])
    def test_format_1_example_still_validates(self): self.assertEqual(vc.validate_catalog(EXAMPLE_1), [])
    def test_format_2_keeps_every_format_1_entry_unchanged(self):
        self.assertEqual(EXAMPLE["packages"][:2], EXAMPLE_1["packages"], "catalog_format 2 only ADDS the schema 3 entry shape")
    def test_a_valid_schema_3_entry_has_no_bps_or_patched_image_fields(self):
        m = EXAMPLE["packages"][MOD]; self.assertEqual(m["schema_version"], 3)
        self.assertFalse({"bps_sha256", "patched_image_sha256", "source_image_sha256", "native_source_sha256", "bps", "revision", "region"} & set(m))
    def test_published_catalog(self): self.assertEqual(vc.validate_catalog(REAL), [])
    def test_repository(self):
        e = []; vc.validate_repository(ROOT, e); self.assertEqual(e, [])
    def test_schema_uses_only_implemented_keywords(self):
        for n, versions in (("catalog", (1, 2, 3)), ("release", (1, 2)), ("package", (1,))):
            for v in versions:
                def walk(s):
                    self.assertFalse(set(s) - vc.SUPPORTED, set(s) - vc.SUPPORTED)
                    for x in s.get("properties", {}).values(): walk(x)
                    for x in s.get("oneOf", []): walk(x)
                    if "items" in s: walk(s["items"])
                walk(vc.load_schema(n, version=v))
    def test_every_served_schema_is_valid_json_with_its_own_id(self):
        for f in sorted((ROOT / "catalog/schema").glob("*.schema.json")):
            s = json.loads(f.read_text()); self.assertTrue(s["$id"].endswith(f"/schema/{f.name}"), f.name)


class Rejects(unittest.TestCase):
    def bad(self, fn, needle, doc=EXAMPLE):
        e = vc.validate_catalog(mutated(fn, doc)); self.assertTrue(any(needle in x for x in e), (needle, e))

    def test_missing_digest(self): self.bad(lambda d: d["packages"][0].pop("package_sha256"), "missing required 'package_sha256'")
    def test_short_digest(self): self.bad(lambda d: d["packages"][0].update(package_sha256="0" * 10), "package_sha256")
    def test_unknown_trust(self): self.bad(lambda d: d["packages"][0].update(trust="trusted-by-vibes"), "not one of")
    def test_non_https(self): self.bad(lambda d: d["packages"][0]["asset"].update(url="http://github.com/x/y/releases/download/v1.0.0/synthetic-demo.segapatch"), "asset")
    def test_latest_url(self):
        self.bad(lambda d: d["packages"][0]["asset"].update(url="https://github.com/marinocg/segarecomp-patches/releases/latest/download/synthetic-demo.segapatch"), "version-pinned")
    def test_unknown_field(self): self.bad(lambda d: d["packages"][0].update(sneaky=1), "unknown field")
    def test_unknown_tier(self): self.bad(lambda d: d["packages"][0].update(evidence_tier="trust-me"), "not one of")
    def test_duplicate_version(self): self.bad(lambda d: d["packages"].append(copy.deepcopy(d["packages"][0])), "duplicate")
    def test_missing_provenance(self): self.bad(lambda d: d["packages"][0].pop("source_revision"), "source_revision")
    def test_short_commit(self): self.bad(lambda d: d["packages"][0]["source_revision"].update(commit="abc1234"), "commit")
    def test_catalog_format(self): self.bad(lambda d: d.update(catalog_format=5), "catalog_format")
    def test_format_1_reader_contract_refuses_a_schema_3_entry(self):
        doc = copy.deepcopy(EXAMPLE); doc["catalog_format"] = 1
        e = vc.validate_catalog(doc); self.assertTrue(e, "a schema 3 entry must not validate as catalog_format 1")

    # schema 3 / ABI 2 mod entries
    def test_mod_wrong_abi(self): self.bad(lambda d: d["packages"][MOD].update(native_abi=1), "native_abi")
    def test_mod_missing_capabilities(self): self.bad(lambda d: d["packages"][MOD].pop("capabilities"), "capabilities")
    def test_mod_empty_capabilities(self): self.bad(lambda d: d["packages"][MOD].update(capabilities=[]), "fewer than 1")
    def test_mod_with_a_fabricated_bps_or_rom_field_is_rejected(self):
        for k, v in (("bps_sha256", "0" * 64), ("patched_image_sha256", "0" * 64), ("source_image_sha256", "0" * 64), ("native_source_sha256", "0" * 64)):
            self.bad(lambda d, k=k, v=v: d["packages"][MOD].update({k: v}), "unknown field")
    def test_mod_needs_its_images(self): self.bad(lambda d: d["packages"][MOD].pop("images"), "images")
    def test_mod_image_digest_must_be_a_sha256(self): self.bad(lambda d: d["packages"][MOD]["images"][0].update(sha256="0" * 10), "sha256")
    def test_mod_missing_digest(self): self.bad(lambda d: d["packages"][MOD].pop("package_sha256"), "package_sha256")
    def test_mod_wrong_digest_shape(self): self.bad(lambda d: d["packages"][MOD].update(package_identity="xyz"), "package_identity")
    def test_mod_must_be_executable_trusted_native(self):
        self.bad(lambda d: d["packages"][MOD].update(executable_code=False), "not one of")
        self.bad(lambda d: d["packages"][MOD].update(trust="data-only"), "not one of")
    def test_mod_needs_the_exact_asset_url_of_its_release(self):
        self.bad(lambda d: d["packages"][MOD]["asset"].update(url="https://github.com/marinocg/segarecomp-patches/releases/download/v9.9.9/synthetic-mod.segapatch"), "version-pinned")
    def test_mod_needs_its_source_path(self): self.bad(lambda d: d["packages"][MOD].pop("source_path"), "source_path")
    def test_unknown_schema_version(self): self.bad(lambda d: d["packages"][MOD].update(schema_version=4), "alternatives")
    def test_native_inconsistent(self): self.bad(lambda d: d["packages"][0].update(trust="trusted-native-source"), "disagree")
    def test_supersession_dangling(self): self.bad(lambda d: d["packages"][0].update(superseded_by="nothing@9.9.9"), "not in this catalog")
    def test_supersession_cycle(self):
        def f(d): d["packages"][1]["superseded_by"] = "synthetic-demo@1.0.0"
        self.bad(f, "cycle")
    def test_unimplemented_keyword_is_an_error(self):
        e = vc.schema_errors("x", {"type": "string", "format": "uri"}); self.assertTrue(any("not implemented" in x for x in e))


class FormatThree(unittest.TestCase):
    """catalog/index-3.json (catalog_format 3, product ADR 0351): format 2 plus `minimum_product_version` and data-only schema 3 entries."""
    def bad(self, fn, needle, doc=EXAMPLE_3):
        e = vc.validate_catalog(mutated(fn, doc)); self.assertTrue(any(needle in x for x in e), (needle, e))

    def test_example_validates(self): self.assertEqual(vc.validate_catalog(EXAMPLE_3), [])
    def test_example_keeps_every_format_2_entry_unchanged(self): self.assertEqual(EXAMPLE_3["packages"][:3], EXAMPLE["packages"])
    def test_published_document_validates(self): self.assertEqual(vc.validate_catalog(REAL_3), [])
    def test_published_documents_agree(self): self.assertEqual(vc.cross_format_errors(REAL, REAL_3), [])
    def test_today_index_3_is_index_plus_the_format_3_only_entries(self):
        # Since patches v0.7.0 some published entries need format 3 (data-only or minimum_product_version): index-3.json lists every index.json entry in order, plus exactly those.
        # Since v0.9.0 a shared entry may differ in superseded_by alone: index.json never names a successor that only format 3 can list.
        ids = {(p["id"], p["version"]) for p in REAL["packages"]}; bare = lambda p: {k: v for k, v in p.items() if k != "superseded_by"}
        shared = [p for p in REAL_3["packages"] if (p["id"], p["version"]) in ids]
        self.assertEqual([bare(p) for p in shared], [bare(p) for p in REAL["packages"]], "every format-2 entry is in index-3.json, unchanged and in the same order")
        only_3 = sorted(f"{p['id']}@{p['version']}" for p in REAL_3["packages"] if (p["id"], p["version"]) not in ids)
        for new, old in zip(shared, REAL["packages"]):
            if new != old: self.assertNotIn("superseded_by", old); self.assertIn(new["superseded_by"], only_3)
        self.assertEqual(only_3, ["aladdin-widescreen@0.1.0", "beyond-oasis-enhanced@0.2.0", "castle-of-illusion-widescreen@0.1.0", "castlevania-bloodlines-widescreen@0.1.0", "comix-zone-scheduler-compat@0.1.0", "comix-zone-widescreen@0.1.1", "dynamite-headdy-widescreen@0.1.0", "earthworm-jim-2-widescreen@0.1.0", "earthworm-jim-2-widescreen@0.1.1", "earthworm-jim-se-widescreen@0.1.0", "ecco-the-dolphin-widescreen@0.1.0", "ecco-the-tides-of-time-widescreen@0.1.0", "golden-axe-2-widescreen@0.1.0", "golden-axe-3-widescreen@0.1.0", "golden-axe-widescreen@0.1.0", "gunstar-heroes-widescreen@0.1.0", "gunstar-heroes-widescreen@0.1.1", "kid-chameleon-widescreen@0.1.0", "lion-king-widescreen@0.1.0", "mega-man-the-wily-wars-widescreen@0.1.1", "mickey-mania-widescreen@0.1.0", "ristar-widescreen@0.1.0", "rocket-knight-adventures-widescreen@0.1.0", "sonic-3d-blast-directors-cut-widescreen@0.1.0", "sonic-cd-widescreen-gameplay@0.1.0", "sonic-cd-widescreen-gameplay@0.1.1", "sonic-spinball-widescreen@0.1.0", "sonic1-native-widescreen-abi2@0.3.0", "sonic2-native-widescreen-abi2-rev00@0.2.0", "sonic2-native-widescreen-abi2-rev00@0.2.1", "sonic2-native-widescreen-abi2-rev01@0.2.0", "sonic2-native-widescreen-abi2-rev01@0.2.1", "sonic3k-native-widescreen-abi2@0.3.0", "sparkster-widescreen@0.1.0", "streets-of-rage-2-native-widescreen@0.2.0", "streets-of-rage-3-widescreen@0.1.0", "streets-of-rage-widescreen@0.1.0", "streets-of-rage-widescreen@0.2.0", "thunder-force-ii-widescreen@0.1.0", "thunder-force-iii-widescreen@0.1.0", "thunder-force-iv-widescreen@0.1.0", "toy-story-widescreen@0.1.0"], "the format-3-only entries are exactly the published ones that need format 3")

    def test_valid_minimums(self):
        for v in ("0.0.0", "0.11.0", "1.2.3", "999999999.999999999.999999999"):
            self.assertEqual(vc.validate_catalog(mutated(lambda d, v=v: d["packages"][LATE].update(minimum_product_version=v), EXAMPLE_3)), [], v)
    def test_malformed_minimum_is_rejected(self):
        for v in BAD_MINIMUMS: self.bad(lambda d, v=v: d["packages"][LATE].update(minimum_product_version=v), "minimum_product_version")
        self.bad(lambda d: d["packages"][LATE].update(minimum_product_version=11), "minimum_product_version")
    def test_minimum_is_refused_in_format_2(self):
        e = vc.validate_catalog(mutated(lambda d: d["packages"][0].update(minimum_product_version="0.11.0"))); self.assertTrue(any("unknown field" in x for x in e), e)
    def test_data_only_mod_is_refused_in_format_2(self):
        e = vc.validate_catalog(mutated(lambda d: d["packages"].append(copy.deepcopy(EXAMPLE_3["packages"][DATA])))); self.assertTrue(e)
    def test_data_only_mod_variants(self):
        self.assertEqual(vc.validate_catalog(mutated(lambda d: d["packages"][DATA].update(native_abi=None, capabilities=[]), EXAMPLE_3)), [])
        self.assertEqual(vc.validate_catalog(mutated(lambda d: d["packages"][DATA].update(capabilities=["frame.vdp"]), EXAMPLE_3)), [])
        self.bad(lambda d: d["packages"][DATA].update(native_abi=2), "native_abi")
        self.bad(lambda d: d["packages"][DATA].update(executable_code=True), "executable")
        self.bad(lambda d: d["packages"][DATA].update(license="not applicable (data-only BPS)"), "not one of")
        self.bad(lambda d: d["packages"][DATA].update(bps_sha256="0" * 64), "unknown field")
        self.bad(lambda d: d["packages"][DATA].pop("images"), "images")
    def test_native_mod_rules_are_unchanged_in_format_3(self):
        self.bad(lambda d: d["packages"][MOD].update(capabilities=[]), "fewer than 1")
        self.bad(lambda d: d["packages"][MOD].update(executable_code=False), "alternatives")
    def test_unknown_format_is_rejected(self): self.bad(lambda d: d.update(catalog_format=5), "catalog_format")

    def test_cross_format_rules(self):
        legacy = {"catalog_format": 2, "packages": [p for p in EXAMPLE_3["packages"] if vc.format_2_representable(p)]}
        self.assertEqual(legacy["packages"], EXAMPLE["packages"]); self.assertEqual(vc.cross_format_errors(legacy, EXAMPLE_3), [])
        self.assertTrue(vc.cross_format_errors(mutated(lambda d: d["packages"].pop()), EXAMPLE_3), "an entry missing from index.json")
        self.assertTrue(vc.cross_format_errors(mutated(lambda d: d["packages"][0].update(name="other")), EXAMPLE_3), "an entry that differs between the documents")
        self.assertTrue(vc.cross_format_errors(mutated(lambda d: d["packages"].append(EXAMPLE_3["packages"][LATE]), legacy), EXAMPLE_3), "a format 3 entry in index.json")

    def test_package_facts_accept_the_new_facts(self):
        meta = {"package_format": 1, "platform": "genesis", "source_identity_kind": "cartridge-image-sha256", "bios_requirement": "none", "game": "Synthetic", "packages": []}
        keep = ("id", "version", "name", "schema_version", "native_abi", "capabilities", "trust", "executable_code", "package_sha256", "package_size", "package_identity",
                "images", "license", "evidence_tier", "gameplay", "supported_scope", "limitations", "build", "superseded_by", "minimum_product_version")
        native, data = ({k: v for k, v in EXAMPLE_3["packages"][i].items() if k in keep} for i in (LATE, DATA))
        self.assertEqual(vc.validate_package(dict(meta, packages=[native, data])), [])
        for v in BAD_MINIMUMS:
            self.assertTrue(vc.validate_package(dict(meta, packages=[dict(native, minimum_product_version=v)])), v)
        self.assertTrue(vc.validate_package(dict(meta, packages=[dict(data, native_abi=2)])))
        self.assertTrue(vc.validate_package(dict(meta, packages=[dict(data, executable_code=True)])))


class FormatFour(unittest.TestCase):
    """catalog/index-4.json alone lists Luau packages and Saturn packages (product ADR 0415): readers of the older formats refuse a whole document that holds one."""
    def entry(self, **over):
        e = {k: v for k, v in copy.deepcopy(EXAMPLE_3["packages"][LATE]).items() if k not in ("native_abi", "superseded_by")}
        e.update(id="synthetic-luau", platform="saturn", source_identity_kind="disc-image-identity", bios_requirement="required", trust="trusted-luau-source", capabilities=["drawing.read"],
                 package_sha256="a1" * 32, package_identity="a2" * 32, asset={"name": "synthetic-luau.segapatch", "url": e["asset"]["url"].rsplit("/", 1)[0] + "/synthetic-luau.segapatch"})
        return {**e, **over}
    def errors(self, fmt=4, **over): return vc.validate_catalog({"catalog_format": fmt, "packages": EXAMPLE_3["packages"] + [self.entry(**over)]})

    def test_a_luau_package_is_listed_only_in_format_4(self):
        self.assertEqual(self.errors(), []); self.assertEqual(self.errors(native_abi=None), []); self.assertTrue(self.errors(3)); self.assertTrue(self.errors(2))
    def test_it_says_what_it_is(self):
        for over, needle in (({"native_abi": 2}, "native_abi"), ({"executable_code": False}, "executable"), ({"capabilities": []}, "fewer than 1"), ({"trust": "from-the-future"}, "not one of"), ({"bps_sha256": "0" * 64}, "unknown field")):
            self.assertTrue(any(needle in x for x in self.errors(**over)), (over, self.errors(**over)))
    def test_a_saturn_entry_needs_format_4_whatever_its_trust(self):
        native = self.entry(trust="trusted-native-source", native_abi=2)
        self.assertEqual(vc.validate_catalog({"catalog_format": 4, "packages": [native]}), []); self.assertTrue(vc.validate_catalog({"catalog_format": 3, "packages": [native]}))
    def test_the_older_documents_leave_it_out(self):
        import build_catalog
        old = {**copy.deepcopy(EXAMPLE_3["packages"][LATE]), "superseded_by": f"synthetic-luau@{self.entry()['version']}"}
        self.assertEqual(build_catalog.format_3_view([old, self.entry()]), [{k: v for k, v in old.items() if k != "superseded_by"}])
        self.assertEqual(build_catalog.format_2_view([self.entry()]), [])
        doc4 = {"packages": EXAMPLE_3["packages"] + [self.entry()]}
        self.assertEqual(vc.presentation_errors(EXAMPLE_3, doc4), [])
        self.assertTrue(vc.presentation_errors({"packages": doc4["packages"]}, doc4), "a Luau entry in index-3.json")
    def test_a_published_one_never_changes(self):
        base = {"catalog/index-3.json": {"packages": []}, "catalog/index-4.json": {"packages": [{**self.entry(), "presentation": {"title": "Old"}}]}}
        self.assertEqual(vc._baseline_errors(base, "catalog/index-4.json", {"packages": [{**self.entry(), "presentation": {"title": "New"}}]}), [])
        self.assertTrue(vc._baseline_errors(base, "catalog/index-4.json", {"packages": []}))


class Immutability(unittest.TestCase):
    def test_additive_supersession_is_allowed(self):
        old = mutated(lambda d: d["packages"][0].pop("superseded_by"))
        self.assertEqual(vc.immutability_errors(old, EXAMPLE), [])

    def test_new_entry_is_allowed(self): self.assertEqual(vc.immutability_errors(mutated(lambda d: d["packages"].pop()), EXAMPLE), [])

    def test_digest_change_is_rejected(self):
        new = mutated(lambda d: d["packages"][0].update(package_sha256="9" * 64))
        self.assertTrue(any("package_sha256" in x for x in vc.immutability_errors(EXAMPLE, new)))

    def test_new_optional_field_is_allowed(self):
        old = mutated(lambda d: d["packages"][0].pop("region")); self.assertEqual(vc.immutability_errors(old, EXAMPLE), [])

    def test_field_removal_is_rejected(self):
        new = mutated(lambda d: d["packages"][0].pop("region")); self.assertTrue(any("'region' was removed" in x for x in vc.immutability_errors(EXAMPLE, new)))

    def test_removal_is_rejected(self):
        self.assertTrue(any("removed" in x for x in vc.immutability_errors(EXAMPLE, mutated(lambda d: d["packages"].pop(0)))))

    def test_supersession_cannot_be_rewritten(self):
        new = mutated(lambda d: d["packages"][0].update(superseded_by="synthetic-demo-2@1.0.1", name="renamed"))
        self.assertTrue(any("'name' changed" in x for x in vc.immutability_errors(EXAMPLE, new)))

    def test_published_entry_fields_are_pinned(self):
        for k in ("asset", "source_revision", "evidence_tier", "package_identity"):
            new = copy.deepcopy(REAL); new["packages"][0][k] = "tampered"
            self.assertTrue(any(repr(k) in x for x in vc.immutability_errors(REAL, new)), k)

    def test_minimum_product_version_is_never_backfilled(self):
        new = mutated(lambda d: d["packages"][0].update(minimum_product_version="0.11.0"), REAL)
        self.assertTrue(any("cannot be added to a published entry" in x for x in vc.immutability_errors(REAL, new)))
        new = mutated(lambda d: d["packages"][LATE].update(minimum_product_version="0.12.0"), EXAMPLE_3)
        self.assertTrue(any("'minimum_product_version' changed" in x for x in vc.immutability_errors(EXAMPLE_3, new)))
        new = mutated(lambda d: d["packages"][LATE].pop("minimum_product_version"), EXAMPLE_3)
        self.assertTrue(any("'minimum_product_version' was removed" in x for x in vc.immutability_errors(EXAMPLE_3, new)))

    def test_a_format_2_baseline_also_pins_the_format_3_document(self):
        """A published index.json entry stays unchanged in index-3.json too, even before index-3.json existed at the base."""
        new3 = mutated(lambda d: d["packages"][SHARED].update(name="renamed"), REAL_3)
        self.assertTrue(any("'name' changed" in x for x in vc._baseline_errors({"catalog/index.json": REAL}, "catalog/index-3.json", new3)))
        self.assertEqual(vc._baseline_errors({"catalog/index.json": REAL}, "catalog/index-3.json", REAL_3), [])

    def test_git_baseline_round_trip(self):
        d = pathlib.Path(tempfile.mkdtemp()); self.addCleanup(shutil.rmtree, d)
        run = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=d, check=True, capture_output=True)
        run("init", "-q"); (d / "catalog").mkdir(); (d / "catalog/index.json").write_text(json.dumps(EXAMPLE)); run("add", "."); run("commit", "-qm", "x")
        self.assertEqual(vc.baseline_from_ref(d, "HEAD"), EXAMPLE); self.assertIsNone(vc.baseline_from_ref(d, "no-such-ref"))


class Repository(unittest.TestCase):
    def copy(self):
        d = pathlib.Path(tempfile.mkdtemp()); self.addCleanup(shutil.rmtree, d)
        for p in ("catalog", "patches", "releases"): shutil.copytree(ROOT / p, d / p)
        shutil.copy(ROOT / "publication.json", d / "publication.json")
        return d

    def test_published_release_without_provenance_fails(self):
        d = self.copy(); f = d / "releases/v0.1.0.json"; j = json.loads(f.read_text()); del j["source_revision"]["commit"]; f.write_text(json.dumps(j))
        e = []; vc.validate_repository(d, e); self.assertTrue(any("commit" in x for x in e), e)

    def test_a_release_cannot_list_a_package_nobody_defines(self):
        d = self.copy(); f = d / "releases/v0.1.0.json"; j = json.loads(f.read_text()); j["packages"] = sorted(j["packages"] + ["ghost@1.0.0"]); f.write_text(json.dumps(j))
        e = []; vc.validate_repository(d, e); self.assertTrue(any("unknown package ghost@1.0.0" in x for x in e), e)

    def test_removing_a_published_release_record_is_caught(self):
        import build_catalog, check_repo
        d = self.copy(); (d / "releases/v0.1.0.json").unlink()
        e = []; check_repo.check(d, e); self.assertTrue(any("catalog/index.json is stale" in x for x in e), "a stale catalog is caught by the repository check")
        (d / "catalog/index.json").write_text(build_catalog.build(d))   # even a regenerated catalog cannot drop a published entry
        e = []; vc.validate_repository(d, e, REAL); self.assertTrue(any("was removed" in x for x in e), e)

    def test_backfilled_minimum_fails_against_baseline(self):
        """Declaring minimum_product_version on an already published package version is caught: it disappears from index.json and gains a field in index-3.json."""
        import build_catalog
        d = self.copy(); pj = d / "patches/genesis/streets-of-rage-2/widescreen/package.json"; j = json.loads(pj.read_text())
        j["packages"][0]["minimum_product_version"] = "0.11.0"; pj.write_text(json.dumps(j))
        for rel, text in build_catalog.documents(d).items(): (d / rel).write_text(text)
        e = []; vc.validate_repository(d, e, {"catalog/index.json": REAL, "catalog/index-3.json": REAL_3})
        self.assertTrue(any("catalog/index.json" in x and "was removed" in x for x in e), e)
        self.assertTrue(any("catalog/index-3.json" in x and "cannot be added" in x for x in e), e)

    def test_mutated_published_digest_fails_against_baseline(self):
        d = self.copy(); f = d / "catalog/index.json"; j = json.loads(f.read_text()); j["packages"][0]["package_sha256"] = "7" * 64; f.write_text(json.dumps(j))
        e = []; vc.validate_repository(d, e, REAL); self.assertTrue(any("package_sha256" in x for x in e), e)


class BuildCatalog(unittest.TestCase):
    """scripts/build_catalog.py: one source (package facts + release records), two deterministic documents. All added packages are SYNTHETIC."""
    def copy(self): return Repository.copy(self)

    def add_format_3_packages(self, d):
        """A published synthetic release with a native mod that declares minimum_product_version and a data-only schema 3 package (no real package, no image)."""
        keep = ("id", "version", "name", "schema_version", "native_abi", "capabilities", "trust", "executable_code", "package_sha256", "package_size", "package_identity",
                "images", "license", "evidence_tier", "gameplay", "supported_scope", "limitations", "build", "minimum_product_version")
        refs, pub = [], json.loads((d / "publication.json").read_text())
        for name, i, pid in (("late", LATE, "synthetic-format3-late"), ("data", DATA, "synthetic-format3-data")):
            e = {k: v for k, v in EXAMPLE_3["packages"][i].items() if k in keep}; e["id"] = pid
            e["package_sha256"], e["package_identity"] = (("e" if name == "late" else "f") + c * 63 for c in "01")
            pd = d / "patches/genesis/synthetic-format3" / name; pd.mkdir(parents=True)
            (pd / "package.json").write_text(json.dumps({"package_format": 1, "platform": "genesis", "source_identity_kind": "cartridge-image-sha256", "bios_requirement": "none",
                                                         "game": "Synthetic Format 3", "packages": [e]}, indent=2) + "\n")
            pub["patches"][f"genesis/synthetic-format3/{name}"] = {"state": "eligible", "review": "synthetic test fixture"}; refs.append(f"{pid}@{e['version']}")
        (d / "publication.json").write_text(json.dumps(pub, indent=2) + "\n")
        (d / "releases/v99.0.0.json").write_text(json.dumps({"release_format": 2, "release": "v99.0.0", "status": "published", "source_layout": "patch-dir",
            "source_revision": {"repository": "https://github.com/marinocg/segarecomp-patches", "commit": "d" * 40, "tag": "v99.0.0", "tag_commit": "d" * 40},
            "packages": sorted(refs)}, indent=2) + "\n")
        return sorted(refs)

    def test_documents_are_deterministic_and_current(self):
        import build_catalog
        self.assertEqual(build_catalog.documents(ROOT), build_catalog.documents(ROOT))
        self.assertEqual(build_catalog.build(ROOT), (ROOT / "catalog/index.json").read_text(), "index.json is byte-identical to today's file")
        self.assertEqual(build_catalog.build3(ROOT), (ROOT / "catalog/index-3.json").read_text())
        self.assertEqual(build_catalog.stale(ROOT), [])

    def test_format_3_entries_appear_only_in_index_3(self):
        import build_catalog
        d = self.copy(); legacy = (d / "catalog/index.json").read_text(); refs = self.add_format_3_packages(d)
        self.assertEqual(sorted(build_catalog.stale(d)), ["catalog/index-3.json", "catalog/index-4.json"], "only index-3.json and index-4.json change")
        self.assertEqual(build_catalog.build(d), legacy, "the legacy document stays byte-identical: entries it cannot represent are omitted, never degraded")
        docs = build_catalog.documents(d); doc3 = json.loads(docs["catalog/index-3.json"])
        by = {f"{p['id']}@{p['version']}": p for p in doc3["packages"]}
        self.assertTrue(set(refs) <= set(by))
        self.assertEqual(by[refs[1]]["minimum_product_version"], "0.11.0")
        data = by[refs[0]]; self.assertEqual((data["trust"], data["executable_code"]), ("data-only", False)); self.assertNotIn("native_abi", data)
        self.assertEqual([p for p in doc3["packages"] if f"{p['id']}@{p['version']}" not in refs], REAL_3["packages"], "every published entry is unchanged in index-3.json")
        self.assertEqual(build_catalog.documents(d), docs, "deterministic")
        for rel, text in docs.items(): (d / rel).write_text(text)
        e = []; vc.validate_repository(d, e, {"catalog/index.json": REAL, "catalog/index-3.json": REAL_3}); self.assertEqual(e, [])

    def test_a_format_3_only_successor_is_not_named_in_index_json(self):
        """A format-2 entry superseded by an entry only format 3 can list stays current in index.json (its pointer would name a missing entry there)."""
        import build_catalog
        d = self.copy(); self.add_format_3_packages(d)
        pj = d / "patches/genesis/synthetic-format3/late/package.json"; j = json.loads(pj.read_text()); late = j["packages"][0]
        old = {k: v for k, v in late.items() if k != "minimum_product_version"}
        old.update(version="0.1.0", package_sha256="c" * 64, package_identity="b" * 64, superseded_by=f"{late['id']}@{late['version']}")
        j["packages"].insert(0, old); pj.write_text(json.dumps(j, indent=2) + "\n")
        rf = d / "releases/v99.0.0.json"; r = json.loads(rf.read_text()); r["packages"] = sorted(r["packages"] + [f"{old['id']}@0.1.0"]); rf.write_text(json.dumps(r, indent=2) + "\n")
        docs = build_catalog.documents(d); legacy, doc3 = (json.loads(docs[k])["packages"] for k in ("catalog/index.json", "catalog/index-3.json"))
        in2 = next(p for p in legacy if (p["id"], p["version"]) == (old["id"], "0.1.0")); in3 = next(p for p in doc3 if (p["id"], p["version"]) == (old["id"], "0.1.0"))
        self.assertNotIn("superseded_by", in2); self.assertEqual(in3["superseded_by"], old["superseded_by"])
        for rel, text in docs.items(): (d / rel).write_text(text)
        e = []; vc.validate_repository(d, e); self.assertEqual(e, [])

    def test_check_covers_both_documents(self):
        d = self.copy(); self.add_format_3_packages(d)
        r = subprocess.run([sys.executable, str(ROOT / "scripts/build_catalog.py"), "--root", str(d), "--check"], capture_output=True, text=True)
        self.assertNotEqual(r.returncode, 0); self.assertIn("catalog/index-3.json", r.stderr); self.assertNotIn("catalog/index.json,", r.stderr)
        subprocess.run([sys.executable, str(ROOT / "scripts/build_catalog.py"), "--root", str(d)], check=True)
        self.assertEqual(subprocess.run([sys.executable, str(ROOT / "scripts/build_catalog.py"), "--root", str(d), "--check"]).returncode, 0)
        (d / "catalog/index-3.json").unlink(); e = []; vc.validate_repository(d, e); self.assertIn("catalog/index-3.json missing", e)

    def test_a_hand_edited_index_3_is_caught(self):
        d = self.copy(); f = d / "catalog/index-3.json"; j = json.loads(f.read_text()); j["packages"][SHARED]["name"] = "edited"; f.write_text(json.dumps(j, indent=2) + "\n")
        e = []; vc.validate_repository(d, e); self.assertTrue(any("differs between catalog/index.json and catalog/index-3.json" in x for x in e), e)


class Presentation(unittest.TestCase):
    """catalog/index-4.json (catalog_format 4, product ADR 0404): format 3 plus how a package is shown."""
    def setUp(self):
        self.doc3, self.doc4 = (json.loads((ROOT / f"catalog/index-{n}.json").read_text()) for n in (3, 4))

    def errors(self, edit=None):
        doc = copy.deepcopy(self.doc4)
        if edit: edit({p["id"]: p for p in doc["packages"]})
        return vc.validate_catalog(doc) or vc.presentation_errors(self.doc3, doc)

    def test_every_published_package_is_described(self):
        self.assertEqual(self.errors(), [])
        self.assertEqual([p["id"] for p in self.doc4["packages"] if "presentation" not in p], [])
        self.assertEqual({p["id"] for p in self.doc4["packages"] if p["presentation"].get("example")}, {p["id"] for p in self.doc3["packages"] if p["id"].startswith("synthetic-")})

    def test_every_mod_for_players_is_described_before_its_release(self):
        tools = {"castle-of-illusion-debug-fly", "castle-of-illusion-input-recorder", "castle-of-illusion-widescreen-practice", "sonic-cd-widescreen"}   # developer tools, a withdrawn package and an experiment
        facts = json.loads((ROOT / "catalog" / "presentation.json").read_text())
        for f in sorted((ROOT / "patches").glob("*/*/*/mod.toml")):
            doc = tomllib.loads(f.read_text(encoding="utf-8")); mod, target = doc["mod"], doc["target"]
            if mod["id"] in tools or "synthetic-fixture" in f.parts: continue
            self.assertTrue(mod["id"] in facts["packages"], f"{f}: write its title and summary in catalog/presentation.json")
            for image in [r["sha256"] for r in target.get("revision", [])] + [target[k] for k in ("disc_identity",) if k in target]: self.assertTrue(image in facts["images"], f"{f}: name its image in catalog/presentation.json")
        for name in {p["screenshot"] for p in facts["packages"].values() if "screenshot" in p}: self.assertTrue((ROOT / "catalog" / "screenshots" / name).is_file(), name)

    def test_it_adds_nothing_but_the_presentation(self):
        self.assertIn("differs from catalog/index-3.json", " ".join(self.errors(lambda p: p["aladdin-widescreen"].update(gameplay="edited"))))
        self.assertIn("unknown field", " ".join(self.errors(lambda p: p["aladdin-widescreen"]["presentation"].update(note="x"))))

    def test_card_limits_images_groups_and_screenshots(self):
        shown = lambda i, **v: lambda p: p[i]["presentation"].update(v)
        for edit, text in ((shown("aladdin-widescreen", summary="x" * 91), "summary longer"), (shown("aladdin-widescreen", title="x" * 29), "title longer"),
                           (shown("aladdin-widescreen", images=[{"sha256": "0" * 64, "name": "USA"}]), "other images"),
                           (shown("castle-of-illusion-activation-21x9", choice="16:9"), "twice in group"),
                           (shown("aladdin-widescreen", group="castle-of-illusion-widescreen", choice="4:3"), "different games"),
                           (lambda p: p["aladdin-widescreen"]["presentation"].update(group="alone"), "go together"),
                           (lambda p: p["sor2-widescreen"]["presentation"]["screenshot"].update(url=vc.build_catalog.SCREENSHOT_URL + "none.png"), "is not in catalog/screenshots"),
                           (lambda p: p["sor2-widescreen"]["presentation"]["screenshot"].update(url="https://example.com/a.png"), "does not match")):
            self.assertIn(text, " ".join(self.errors(edit)))

    def test_the_presentation_may_change_after_publication(self):
        new = copy.deepcopy(self.doc4); new["packages"][0]["presentation"]["summary"] = "Better words."
        base = {"catalog/index-3.json": self.doc3}
        self.assertEqual(vc._baseline_errors(base, "catalog/index-4.json", new), [])
        new["packages"][0]["name"] = "edited"
        self.assertTrue(vc._baseline_errors(base, "catalog/index-4.json", new))


if __name__ == "__main__": unittest.main()
