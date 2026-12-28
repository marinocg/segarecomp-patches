#!/usr/bin/env python3
"""Validate the static catalog and per-release metadata (standard library only; docs/catalog-format.md).

  validate_catalog.py                                  schemas + semantic rules for every package.json, releases/*.json, publication.json, catalog/index.json (format 2)
                                                       catalog/index-3.json (format 3) and catalog/index-4.json (format 4), and the agreement of the catalog documents
  validate_catalog.py --baseline-ref origin/main       also enforce immutability against both catalog documents at that Git ref
  validate_catalog.py --baseline FILE                  ... or against a catalog file (its entries stay unchanged in both documents)
  validate_catalog.py --catalog FILE                   validate one catalog document (examples, a built site's input)

The JSON Schemas under catalog/schema/ are the format contract. This script implements exactly the JSON Schema keywords those
files use (`SUPPORTED`); a schema using any other keyword is itself an error, so a schema can never silently weaken a check.
"""
import argparse, json, pathlib, re, subprocess, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import build_catalog
import launcher_compat
import release_meta

ROOT = pathlib.Path(__file__).resolve().parent.parent
SCHEMA_DIR = ROOT / "catalog" / "schema"
SUPPORTED = {"$schema", "$id", "title", "description", "type", "enum", "const", "pattern", "minLength", "minimum", "minItems", "required",
             "properties", "additionalProperties", "items", "oneOf"}
TYPES = {"object": dict, "array": list, "string": str, "boolean": bool, "integer": int}
CURRENT = {"catalog": 2, "release": 2, "package": 1}   # the schema version each document kind is validated against today (older schemas stay served for the formats they describe)
CATALOG_FORMATS = (1, 2, 3, 4)   # catalog/index.json is format 2 and catalog/index-3.json format 3 (scripts/build_catalog.py); format 1 stays valid for the documents published under it
CATALOG_DOCUMENTS = {"catalog/index.json": 2, "catalog/index-3.json": 3, "catalog/index-4.json": 4}
MAX_SUMMARY, MAX_TITLE, MAX_SCREENSHOT = 90, 28, 256 << 10   # what fits a launcher card; a screenshot is fetched for every card
NOT_BACKFILLED = ("minimum_product_version",)   # recorded with a package version or never: a published entry cannot gain it (that would change what older offers meant)
NULLABLE = "null"   # `"type": ["integer", "null"]`: data-only packages carry explicit nulls for native-only fields (release.json format 1 has always done so)


def _type_ok(v, t):
    if t == "integer": return isinstance(v, int) and not isinstance(v, bool)
    if t in ("string", "object", "array"): return isinstance(v, TYPES[t])
    return isinstance(v, bool)


def _ecma_anchors(pattern):
    """JSON Schema patterns are ECMA-262: an unescaped `$` matches only at the very end, while Python's `$` also matches before a final newline."""
    return re.sub(r"(?<!\\)\$", r"\\Z", pattern)


def schema_errors(value, schema, where="$"):
    """Errors of `value` against `schema` (the JSON Schema subset in SUPPORTED)."""
    errs = []
    for k in schema:
        if k not in SUPPORTED: errs.append(f"{where}: schema keyword {k!r} is not implemented by validate_catalog.py")
    if "oneOf" in schema:   # exactly one branch must accept the value; when none does, report the closest branch (fewest errors), not a wall of text
        branches = [schema_errors(value, b, where) for b in schema["oneOf"]]
        ok = [i for i, e in enumerate(branches) if not e]
        if len(ok) != 1: errs += [f"{where}: matches {len(ok)} of {len(branches)} alternatives"] + (min(branches, key=len) if not ok else [])
    t = schema.get("type")
    if t:
        ts = t if isinstance(t, list) else [t]
        if value is None and NULLABLE in ts: return errs
        if not any(_type_ok(value, x) for x in ts if x != NULLABLE): return errs + [f"{where}: expected {t}, got {type(value).__name__}"]
        t = None
    if "enum" in schema and not any(type(value) is type(x) and value == x for x in schema["enum"]): errs.append(f"{where}: {value!r} is not one of {schema['enum']}")
    if "const" in schema and value != schema["const"]: errs.append(f"{where}: {value!r} is not {schema['const']!r}")
    if isinstance(value, str):
        if "pattern" in schema and not re.search(_ecma_anchors(schema["pattern"]), value): errs.append(f"{where}: {value!r} does not match {schema['pattern']}")
        if len(value) < schema.get("minLength", 0): errs.append(f"{where}: shorter than {schema['minLength']}")
    if isinstance(value, int) and not isinstance(value, bool) and value < schema.get("minimum", value): errs.append(f"{where}: below {schema['minimum']}")
    if isinstance(value, list):
        if len(value) < schema.get("minItems", 0): errs.append(f"{where}: fewer than {schema['minItems']} items")
        if "items" in schema:
            for i, x in enumerate(value): errs += schema_errors(x, schema["items"], f"{where}[{i}]")
    if isinstance(value, dict):
        props = schema.get("properties", {})
        for k in schema.get("required", []):
            if k not in value: errs.append(f"{where}: missing required {k!r}")
        for k, v in value.items():
            if k in props: errs += schema_errors(v, props[k], f"{where}.{k}")
            elif schema.get("additionalProperties") is False: errs.append(f"{where}: unknown field {k!r}")
    return errs


def load_schema(name, root=ROOT, version=None):
    version = version or CURRENT[name]
    return json.loads((pathlib.Path(root) / "catalog" / "schema" / f"{name}-{version}.schema.json").read_text())


def _entries(doc): return doc.get("packages", []) if isinstance(doc, dict) else []


def _key(p): return (p.get("id"), p.get("version"))


def _semver(v):
    m = re.match(r"^(\d+)\.(\d+)\.(\d+)", str(v)); return tuple(map(int, m.groups())) if m else (0, 0, 0)


def _kind_errors(p, n, data_only_mods=True, luau_mods=True):
    """Rules every entry of a package.json or the catalog obeys, whatever its release: trust/schema agreement and the fields only one kind may carry.
    `data_only_mods`: whether a data-only schema 3 package may appear (package facts and catalog_format 3; never format 1 or 2).
    `luau_mods`: whether a Luau package may appear (package facts and catalog_format 4 only)."""
    errs, schema = [], p.get("schema_version")
    native = p.get("trust") == "trusted-native-source"
    if "abi_status" in p: errs.append(f"{n}: abi_status is derived by the site from native_abi and must not appear in the catalog (the launcher refuses unknown fields)")
    if schema == 3:
        if data_only_mods and p.get("trust") == "data-only":   # ADR 0351: no executable code, no native ABI (absent or null, never fabricated), capabilities optional
            if p.get("executable_code") is not False: errs.append(f"{n}: a data-only schema 3 package carries no executable code")
            if p.get("native_abi") is not None: errs.append(f"{n}: a data-only schema 3 package declares no native_abi")
        elif luau_mods and p.get("trust") == "trusted-luau-source":   # product ADR 0415: a script is code, and has no native ABI
            if p.get("executable_code") is not True: errs.append(f"{n}: a Luau package carries executable code")
            if p.get("native_abi") is not None: errs.append(f"{n}: a Luau package declares no native_abi")
            if not p.get("capabilities"): errs.append(f"{n}: a Luau package needs its capabilities")
        else:
            if not native or not p.get("executable_code"): errs.append(f"{n}: a schema 3 package is trusted native source and executable" + (" (or data-only)" if data_only_mods else ""))
            if p.get("native_abi") != 2 or not p.get("capabilities"): errs.append(f"{n}: a schema 3 package needs native_abi 2 and its capabilities")
        for k in ("source_image_sha256", "patched_image_sha256", "bps_sha256", "bps", "native_source_sha256", "revision", "region"):
            if k in p: errs.append(f"{n}: a schema 3 mod package has no {k}: it is not a BPS/ROM transformation (its images are listed in `images`)")
        if len({i.get("sha256") for i in p.get("images", [])}) != len(p.get("images", [])): errs.append(f"{n}: duplicate image digest")
        return errs
    if native != (schema == 2) or native != bool(p.get("executable_code")): errs.append(f"{n}: trust, schema_version and executable_code disagree")
    if native and not (p.get("native_abi") and p.get("native_source_sha256")): errs.append(f"{n}: a native package needs native_abi and native_source_sha256")
    if native and p.get("license") not in ("MIT", "MPL-2.0"): errs.append(f"{n}: a native package needs an established MIT or MPL-2.0 license")
    if not native and (p.get("native_abi") or p.get("native_source_sha256")): errs.append(f"{n}: a data-only package cannot carry native_abi/native_source_sha256")
    if p.get("source_image_sha256") == p.get("patched_image_sha256"): errs.append(f"{n}: patched image digest equals the source digest")
    return errs


def semantic_errors(doc, kind="catalog"):
    """Rules a JSON Schema cannot express for a catalog document (flat entries, each carrying its own release and source revision)."""
    errs, seen, hashes = [], set(), set()
    data_only_mods, luau_mods = (isinstance(doc, dict) and doc.get("catalog_format") in f for f in ((3, 4), (4,)))
    ids = {_key(p) for p in _entries(doc)}
    for p in _entries(doc):
        n = f"{p.get('id')}@{p.get('version')}"
        if _key(p) in seen: errs.append(f"{n}: duplicate (id, version): a published version exists exactly once")
        seen.add(_key(p))
        if p.get("package_sha256") in hashes: errs.append(f"{n}: package_sha256 shared with another entry")
        hashes.add(p.get("package_sha256"))
        a = p.get("asset", {}) if isinstance(p.get("asset"), dict) else {}
        if a.get("name") != f"{p.get('id')}.segapatch": errs.append(f"{n}: asset name must be '<id>.segapatch'")
        rev = p.get("source_revision") or {}
        want = f"{rev.get('repository')}/releases/download/{p.get('release')}/{a.get('name')}"
        if a.get("url") != want: errs.append(f"{n}: asset URL must be the version-pinned release URL {want} (never 'latest' or a branch)")
        errs += _kind_errors(p, n, data_only_mods, luau_mods)
    return errs + supersession_errors(_entries(doc))


def _images(p): return {i.get("sha256") for i in p.get("images", [])} if p.get("schema_version") == 3 else {p.get("source_image_sha256")}


def supersession_errors(entries):
    """Whether each `superseded_by` can be trusted to replace its predecessor, which the site hides from its current-package view (site/src/lib/catalog.mjs
    `supersessionErrors` applies the same rules)."""
    errs, by = [], {_key(x): x for x in entries}
    for p in entries:
        sup = p.get("superseded_by")
        if not sup: continue
        n = f"{p.get('id')}@{p.get('version')}"; sid, _, sver = sup.partition("@")
        if (sid, sver) == _key(p): errs.append(f"{n}: supersedes itself"); continue
        new = by.get((sid, sver))
        if new is None: errs.append(f"{n}: superseded_by {sup} is not in this catalog"); continue
        if sid == p.get("id") and _semver(sver) <= _semver(p.get("version")): errs.append(f"{n}: superseded_by must name a higher version")
        if (new.get("platform"), new.get("game_path")) != (p.get("platform"), p.get("game_path")): errs.append(f"{n}: successor {sup} is for another platform or game directory")
        if not _images(p) <= _images(new): errs.append(f"{n}: successor {sup} does not target every image of the package it replaces")
        seen, cur = {_key(p)}, new
        while cur:   # bounded: every step adds a new entry to `seen`
            if _key(cur) in seen: errs.append(f"{n}: supersession cycle"); break
            seen.add(_key(cur)); nid, _, nver = str(cur.get("superseded_by") or "").partition("@"); cur = by.get((nid, nver))
    return errs


def validate_catalog(doc, schema=None):
    """A catalog is validated against the schema of its own `catalog_format` (1 to 4); anything else falls to the current one and fails its enum."""
    fmt = doc.get("catalog_format") if isinstance(doc, dict) else None
    return schema_errors(doc, schema or load_schema("catalog", version=fmt if fmt in CATALOG_FORMATS else None)) + (semantic_errors(doc) if isinstance(doc, dict) else [])


def format_2_representable(p):
    """Whether catalog_format 2 can list this entry truthfully: not a data-only schema 3 package and no format-3-only field (scripts/build_catalog.py omits the others)."""
    return not build_catalog.needs_format_3(p)


def cross_format_errors(doc2, doc3):
    """catalog/index.json is exactly the format-2-representable part of catalog/index-3.json: the same entries, in the same order, with identical fields (a
    `superseded_by` naming an omitted entry is left out, build_catalog.format_2_view)."""
    errs = []
    want = build_catalog.format_2_view([p for p in _entries(doc3) if isinstance(p, dict)])
    have = _entries(doc2)
    if [_key(p) for p in have] != [_key(p) for p in want]:
        errs.append("catalog/index.json does not list exactly the format-2-representable entries of catalog/index-3.json, in the same order")
    for o, c in zip(have, want):
        if o != c: errs.append(f"{o.get('id')}@{o.get('version')}: differs between catalog/index.json and catalog/index-3.json")
    for p in have:
        if isinstance(p, dict) and not format_2_representable(p): errs.append(f"{p.get('id')}@{p.get('version')}: needs catalog_format 3 and must be omitted from catalog/index.json")
    return errs


def presentation_errors(doc3, doc4, root=ROOT):
    """catalog/index-3.json is exactly the format-3-representable part of catalog/index-4.json without `presentation`, which describes exactly the entry's images, fits a card and names a screenshot this repository holds."""
    errs, groups = [], {}
    if build_catalog.format_3_view([{k: v for k, v in p.items() if k != "presentation"} for p in _entries(doc4)]) != _entries(doc3): errs.append("catalog/index-4.json without `presentation` and the entries only it can list differs from catalog/index-3.json")
    for p in _entries(doc4):
        n, v = f"{p.get('id')}@{p.get('version')}", p.get("presentation")
        if v is None: continue   # shown by its plain name (tests/test_validate_catalog.py keeps every published package described)
        if len(v["summary"]) > MAX_SUMMARY: errs.append(f"{n}: summary longer than {MAX_SUMMARY} characters")
        if len(v["title"]) > MAX_TITLE: errs.append(f"{n}: title longer than {MAX_TITLE} characters")
        if {i["sha256"] for i in v["images"]} != _images(p): errs.append(f"{n}: presentation names other images than the entry")
        if s := v.get("screenshot"):
            f = pathlib.Path(root) / "catalog" / "screenshots" / s["url"].rsplit("/", 1)[1]
            if not f.is_file(): errs.append(f"{n}: screenshot {f.name} is not in catalog/screenshots/")
            elif f.stat().st_size > MAX_SCREENSHOT: errs.append(f"{n}: screenshot larger than {MAX_SCREENSHOT >> 10} KiB")
        if ("group" in v) != ("choice" in v): errs.append(f"{n}: `group` and `choice` go together")
        elif "group" in v:
            g = groups.setdefault(v["group"], {"of": (p.get("platform"), p.get("game"), sorted(_images(p))), "choices": set()})
            if g["of"] != (p.get("platform"), p.get("game"), sorted(_images(p))): errs.append(f"{n}: group {v['group']} holds packages for different games or images")
            if v["choice"] in g["choices"]: errs.append(f"{n}: choice {v['choice']} is twice in group {v['group']}")
            g["choices"].add(v["choice"])
    return errs


def validate_package(doc, schema=None):
    """One patch's package.json: its schema plus the per-entry rules (a data-only schema 3 package and `minimum_product_version` are package facts since ADR 0351).
    Duplicate versions across patches are release_meta.consistency_errors."""
    errs = schema_errors(doc, schema or load_schema("package"))
    if isinstance(doc, dict):
        for p in _entries(doc):
            if isinstance(p, dict):
                errs += _kind_errors(p, f"{p.get('id')}@{p.get('version')}")
                if p.get("package_file", f"{p.get('id')}.segapatch") != f"{p.get('id')}.segapatch": errs.append(f"{p.get('id')}: package_file must be '<id>.segapatch'")
        keys = [_key(p) for p in _entries(doc)]
        if len(set(keys)) != len(keys): errs.append("duplicate (id, version) in one package.json")
    return errs


def withdrawn(root=ROOT):
    """`withdrawn.json` lists `id@version` entries the maintainer deliberately removed from a published release; only those may disappear from the catalog."""
    f = pathlib.Path(root) / "withdrawn.json"
    return {w["package"] for w in json.loads(f.read_text()).get("withdrawn", [])} if f.is_file() else set()


def immutability_errors(old, new):
    """A published (id, version) never changes: every field it already had keeps its exact value, and none is removed. Permitted evolution is purely additive:
    new entries, new optional fields introduced by a compatible format revision (the v0.1.0 entries gained `source_revision` and `build` this way), and a
    `superseded_by` pointer, which once set is itself immutable. `minimum_product_version` (NOT_BACKFILLED) is never added to a published entry."""
    errs, cur = [], {_key(p): p for p in _entries(new)}
    for o in _entries(old):
        n = f"{o.get('id')}@{o.get('version')}"
        c = cur.get(_key(o))
        if c is None and n in withdrawn(): continue
        if c is None: errs.append(f"{n}: a published release entry was removed"); continue
        for k in sorted(o):
            if k not in c: errs.append(f"{n}: published field {k!r} was removed"); continue
            if o[k] != c[k]: errs.append(f"{n}: published field {k!r} changed ({o[k]!r} -> {c[k]!r}); publish a new version instead")
        for k in NOT_BACKFILLED:
            if k in c and k not in o: errs.append(f"{n}: {k!r} cannot be added to a published entry; publish a new version that declares it")
    return errs


def baseline_from_ref(root, ref, path="catalog/index.json"):
    r = subprocess.run(["git", "show", f"{ref}:{path}"], cwd=root, capture_output=True, text=True)
    if r.returncode != 0: return None
    return json.loads(r.stdout)


def baselines_from_ref(root, ref):
    """{document path: catalog at `ref`} for each catalog document that existed there (catalog/index-3.json is absent before format 3); None when neither did."""
    out = {rel: doc for rel in CATALOG_DOCUMENTS if (doc := baseline_from_ref(root, ref, rel)) is not None}
    return out or None


def _baseline_errors(baseline, rel, doc):
    """Immutability of one current document against the baseline: a format-2 entry stays unchanged in BOTH documents (index-3.json lists every published entry),
    a format-3 entry in index-3.json. `baseline` is a catalog (applied to both documents) or {document path: catalog}."""
    if baseline is None: return []
    if "packages" in baseline or "catalog_format" in baseline: baseline = {p: baseline for p in CATALOG_DOCUMENTS}
    errs = []
    if rel == "catalog/index-4.json":   # `presentation` is allowed to change, on both sides
        bare = lambda d: {"packages": [{k: v for k, v in p.items() if k != "presentation"} for p in _entries(d)]}
        doc = bare(doc)
        baseline = {**baseline, rel: bare(baseline[rel]) if baseline.get(rel) else baseline.get("catalog/index-3.json")}
    sources = [baseline.get(rel)] + ([baseline.get("catalog/index.json")] if rel in ("catalog/index-3.json", "catalog/index-4.json") else [])
    for old in sources:
        if old is not None: errs += [e for e in immutability_errors(old, doc) if e not in errs]
    return errs


def validate_repository(root, errs, baseline=None):
    """`baseline`: a catalog document, or {document path: catalog} (baselines_from_ref)."""
    root = pathlib.Path(root)
    pkg_schema, rel_schema = load_schema("package", root), load_schema("release", root)
    for pj in sorted((root / "patches").glob("*/*/*/package.json")):
        for e in validate_package(json.loads(pj.read_text()), pkg_schema): errs.append(f"{pj.relative_to(root).as_posix()}: {e}")
    for rj in sorted((root / "releases").glob("*.json")):
        for e in schema_errors(json.loads(rj.read_text()), rel_schema): errs.append(f"{rj.relative_to(root).as_posix()}: {e}")
    for e in release_meta.consistency_errors(root): errs.append(f"releases: {e}")
    docs = {}
    for rel, fmt in CATALOG_DOCUMENTS.items():
        cp = root / rel
        if not cp.is_file(): errs.append(f"{rel} missing"); continue
        doc = docs[rel] = json.loads(cp.read_text())
        if not isinstance(doc, dict) or doc.get("catalog_format") != fmt: errs.append(f"{rel}: catalog_format must be {fmt}")
        for e in validate_catalog(doc, load_schema("catalog", root, fmt)): errs.append(f"{rel}: {e}")
        gate = {2: launcher_compat.errors, 3: launcher_compat.errors3}.get(fmt, lambda raw: [])   # a format 4 reader skips what it cannot read; index.json: the oldest supported launcher; index-3.json: the first launcher reading format 3
        for e in gate(cp.read_bytes()): errs.append(f"{rel}: {e}")
        for e in _baseline_errors(baseline, rel, doc): errs.append(f"{rel}: {e}")
    if len(docs) == len(CATALOG_DOCUMENTS):
        for e in cross_format_errors(docs["catalog/index.json"], docs["catalog/index-3.json"]): errs.append(f"catalog: {e}")
        for e in presentation_errors(docs["catalog/index-3.json"], docs["catalog/index-4.json"], root): errs.append(f"catalog: {e}")


def main(argv=None):
    ap = argparse.ArgumentParser(); ap.add_argument("--root", default=str(ROOT)); ap.add_argument("--catalog"); ap.add_argument("--baseline"); ap.add_argument("--baseline-ref")
    a = ap.parse_args(argv); errs = []
    base = None
    if a.baseline: base = json.loads(pathlib.Path(a.baseline).read_text())
    elif a.baseline_ref:
        base = baselines_from_ref(a.root, a.baseline_ref)
        if base is None: print(f"note: no catalog at {a.baseline_ref}; immutability not checked", file=sys.stderr)
    if a.catalog:
        doc = json.loads(pathlib.Path(a.catalog).read_text()); errs += validate_catalog(doc)
        if base is not None: errs += _baseline_errors(base, {3: "catalog/index-3.json", 4: "catalog/index-4.json"}.get(doc.get("catalog_format"), "catalog/index.json"), doc)
    else: validate_repository(a.root, errs, base)
    for e in errs: print("FAIL:", e, file=sys.stderr)
    print("ok" if not errs else f"{len(errs)} problem(s)")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
