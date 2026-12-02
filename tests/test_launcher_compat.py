"""The publisher's catalog gate (scripts/launcher_compat.py, product ADR 0333): the published catalog is readable by the supported launcher, and each rule that launcher enforces refuses."""
import copy, json, pathlib, shutil, sys, tempfile, unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import launcher_compat  # noqa: E402
import validate_catalog  # noqa: E402

CATALOG = json.loads((ROOT / "catalog" / "index.json").read_text())


def entry(schema):
    return copy.deepcopy(next(p for p in CATALOG["packages"] if p["schema_version"] == schema and not p.get("superseded_by")))


def document(*entries, catalog_format=2):
    return {"catalog_format": catalog_format, "packages": list(entries)}


def set_in(*path, value):
    def edit(e):
        for key in path[:-1]:
            e = e[key]
        e[path[-1]] = value
    return edit


# (name, schema of the base entry, edit, accepted by the supported launcher)
VECTORS = [
    ("unchanged mod entry", 3, lambda e: None, True),
    ("unchanged native patch entry", 2, lambda e: None, True),
    ("new entry field", 3, set_in("homepage", value="x"), False),
    ("legacy field on a mod entry", 3, set_in("revision", value="x"), False),
    ("mod field on a legacy entry", 2, set_in("images", value=[]), False),
    ("new asset field", 3, set_in("asset", "signature", value="x"), False),
    ("new build field", 3, set_in("build", "compiler", value="x"), False),
    ("new source field", 3, set_in("source_revision", "branch", value="x"), False),
    ("new image field", 3, set_in("images", 0, "size", value=1), False),
    ("text of 4096 bytes", 3, set_in("gameplay", value="x" * 4096), True),
    ("text of 4097 bytes", 3, set_in("gameplay", value="x" * 4097), False),
    ("4097 bytes of two-byte characters", 3, set_in("gameplay", value="é" * 2048 + "x"), False),
    ("control character", 3, set_in("name", value="a\nb"), False),
    ("C1 control", 3, set_in("name", value="a\u0085b"), False),
    ("bidirectional override", 3, set_in("name", value="a‮b"), False),
    ("bidirectional isolate", 3, set_in("name", value="a⁦b"), False),
    ("empty optional text", 2, set_in("default_widescreen", value=""), False),
    ("empty required text", 3, set_in("supported_scope", value=""), False),
    ("64 limitations", 3, set_in("limitations", value=["x"] * 64), True),
    ("65 limitations", 3, set_in("limitations", value=["x"] * 65), False),
    ("unknown platform", 3, set_in("platform", value="saturn"), False),
    ("unknown trust", 3, set_in("trust", value="signed"), False),
    ("unknown evidence tier", 3, set_in("evidence_tier", value="verified"), False),
    ("another license", 3, set_in("license", value="GPL-3.0"), False),
    ("native ABI 3", 3, set_in("native_abi", value=3), False),
    ("boolean as integer", 3, set_in("package_size", value=True), False),
    ("fractional size", 3, set_in("package_size", value=1.5), False),
    ("package above the install limit", 3, set_in("package_size", value=(32 << 20) + 1), False),
    ("upper-case digest", 3, set_in("package_sha256", value="A" * 64), False),
    ("short commit", 3, set_in("source_revision", "commit", value="abc"), False),
    ("no capabilities", 3, set_in("capabilities", value=[]), False),
    ("schema 3 data-only", 3, set_in("trust", value="data-only"), False),
    ("version with a leading zero", 3, set_in("version", value="01.0.0"), False),
    ("version with a pre-release", 3, set_in("version", value="1.0.0-rc.1"), True),
    ("pre-release ending in a dot", 3, set_in("version", value="1.0.0-rc."), False),
    ("release without a v", 3, set_in("release", value="1.0.0"), False),
    ("asset on another host", 3, set_in("asset", "url", value="https://example.com/x.segapatch"), False),
    ("supersedes a missing version", 3, set_in("superseded_by", value="nothing@1.0.0"), False),
]


def serialized(vector):
    _, schema, edit, _ = vector
    e = entry(schema)
    edit(e)
    return json.dumps(document(e), ensure_ascii=False).encode("utf-8")


def whole_documents():
    one, other = entry(3), entry(2)
    base = json.dumps(document(one)).encode()
    many = []
    for i in range(513):
        e = entry(3)
        e["id"] = f"p{i}"
        e["asset"]["name"] = f"p{i}.segapatch"
        e["asset"]["url"] = f"{launcher_compat.REPOSITORY}/releases/download/{e['release']}/p{i}.segapatch"
        e["package_sha256"] = "%064x" % i
        many.append(e)
    return [
        ("the published catalog", (ROOT / "catalog" / "index.json").read_bytes(), True),
        ("empty package list", json.dumps(document()).encode(), True),
        ("a newer format", json.dumps(document(one, catalog_format=3)).encode(), False),
        ("format 1 with a mod entry", json.dumps(document(one, catalog_format=1)).encode(), False),
        ("a third top-level member", json.dumps(dict(document(one), generated="today")).encode(), False),
        ("duplicate member name", base.replace(b'"catalog_format": 2', b'"catalog_format": 2, "catalog_format": 2'), False),
        ("one version twice", json.dumps(document(one, one)).encode(), False),
        ("one digest twice", json.dumps(document(one, dict(other, package_sha256=one["package_sha256"]))).encode(), False),
        ("over 1 MiB", base + b" " * (1 << 20), False),
        ("513 entries", json.dumps(document(*many), separators=(",", ":")).encode(), False),
    ]


class SupportedLauncher(unittest.TestCase):
    def test_published_catalog_is_readable(self):
        self.assertEqual(launcher_compat.errors((ROOT / "catalog" / "index.json").read_bytes()), [])

    def test_entry_vectors(self):
        for vector in VECTORS:
            with self.subTest(vector[0]):
                self.assertEqual(not launcher_compat.errors(serialized(vector)), vector[3], launcher_compat.errors(serialized(vector)))

    def test_document_vectors(self):
        for name, raw, accepted in whole_documents():
            with self.subTest(name):
                self.assertEqual(not launcher_compat.errors(raw), accepted, launcher_compat.errors(raw))

    def test_the_pin_and_the_verified_parser_revision_move_together(self):
        self.assertEqual(launcher_compat.PARSER_VERIFIED_AT_REF, (ROOT / "scripts" / "PRODUCT_REF").read_text().strip(),
                         "the product pin moved: re-read the launcher's catalog parser files, update the rules in scripts/launcher_compat.py if they differ, then set PARSER_VERIFIED_AT_REF")

    def test_the_compatibility_window_does_not_move_with_the_pin(self):
        self.assertEqual(launcher_compat.SUPPORTED_LAUNCHER_REF, "3daa429d9b8abb8336df382ab677917e8a48dec0",
                         "the oldest supported launcher changes only by an explicit decision, recorded in docs/catalog-format.md and the product's ADR 0333")

    def test_repository_validation_applies_the_gate(self):
        """A catalog the JSON Schema accepts but the launcher refuses fails `validate_catalog.py`."""
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp) / "repo"
            for part in ("catalog", "patches", "releases"):
                shutil.copytree(ROOT / part, root / part)
            for name in ("publication.json", "withdrawn.json"):
                if (ROOT / name).is_file():
                    shutil.copyfile(ROOT / name, root / name)
            path = root / "catalog" / "index.json"
            doc = json.loads(path.read_text())
            doc["packages"][0]["limitations"] = ["x"] * 65
            self.assertEqual(validate_catalog.validate_catalog(doc), [], "the schema alone does not catch it")
            path.write_text(json.dumps(doc))
            errs = []
            validate_catalog.validate_repository(root, errs)
            self.assertTrue(any("supported launcher" in e and "bounded list" in e for e in errs), errs)


if __name__ == "__main__":
    unittest.main()
