"""Generate the three catalog documents from the published releases (releases/*.json) and the package facts of the patches they list. `--check` fails if either is stale.

* `catalog/index.json` is catalog_format 2 (catalog/schema/catalog-2.schema.json, docs/catalog-format.md): catalog_format 1 plus schema 3 mod entries. Every entry
  published as format 1 keeps its exact fields and values. It is the document every released launcher reads, so it never changes shape: an entry format 2 cannot
  represent (a data-only schema 3 package, or one that declares `minimum_product_version`) is OMITTED here, never degraded. A `superseded_by` pointer to such an
  entry is not written here either: for a format-2 reader the successor does not exist, so the old entry stays its current package (`format_2_view`).
* `catalog/index-3.json` is catalog_format 3 (catalog/schema/catalog-3.schema.json, product ADR 0351): every published entry with exactly its format-2 fields, plus
  `minimum_product_version` where the package facts declare it, plus data-only schema 3 entries.

* `catalog/index-4.json` is catalog_format 4 (catalog/schema/catalog-4.schema.json, product ADR 0404): every format 3 entry unchanged, plus `presentation`, taken from the
  hand-written catalog/presentation.json: title, one-line summary, screenshot and the readable names of its game images. Presentation decides nothing and may change.
  Entries format 3 cannot represent (a Luau package, a Saturn package: product ADR 0415) are listed only here, omitted from the other two as above.

One source (the package facts and release records), three deterministic outputs. Validation lives in scripts/validate_catalog.py.
"""
import hashlib, json, pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import release_meta

ROOT = pathlib.Path(__file__).resolve().parent.parent
CATALOG_FORMAT = 2
CATALOG_FORMAT_3 = 3
CATALOG_FORMAT_4 = 4
PRESENTATION = "catalog/presentation.json"
SCREENSHOT_URL = "https://marinocg.github.io/segarecomp-patches/catalog/screenshots/"
OUTPUTS = {CATALOG_FORMAT: "catalog/index.json", CATALOG_FORMAT_3: "catalog/index-3.json", CATALOG_FORMAT_4: "catalog/index-4.json"}
REQUIRED = ("id", "version", "name", "revision", "region", "schema_version", "trust", "executable_code", "package_sha256", "package_size",
            "package_identity", "source_image_sha256", "patched_image_sha256", "bps_sha256", "evidence_tier", "gameplay", "license",
            "supported_scope", "limitations", "asset")
OPTIONAL = ("native_abi", "capabilities", "native_source_sha256", "license_declared_in_package", "default_widescreen", "default_side_style",
            "widescreen_width_max", "superseded_by")
# A schema 3 mod is not a BPS/ROM transformation: it lists the images it targets and carries no BPS, patched-image or single source-image digest.
MOD_REQUIRED = ("id", "version", "name", "schema_version", "native_abi", "capabilities", "trust", "executable_code", "package_sha256", "package_size",
                "package_identity", "images", "evidence_tier", "gameplay", "license", "supported_scope", "limitations")
MOD_OPTIONAL = ("superseded_by",)
DATA_MOD_ABSENT_OK = ("native_abi", "capabilities")   # a data-only schema 3 package declares no native ABI and may list no capabilities: never fabricated
FORMAT_3_ONLY = ("minimum_product_version",)            # fields a format 2 reader refuses as unknown


def data_only_mod(p): return p.get("schema_version") == release_meta.MOD_SCHEMA and p.get("trust") == "data-only"


def luau_mod(p): return p.get("schema_version") == release_meta.MOD_SCHEMA and p.get("trust") == "trusted-luau-source"


def needs_format_4(p, platform=None):
    """Whether formats 2 and 3 cannot represent this package version (or catalog entry): their readers refuse the whole document on a trust class or platform they do not know."""
    return luau_mod(p) or (platform or p.get("platform")) == "saturn"


def needs_format_3(p):
    """Whether format 2 cannot represent this package version (or catalog entry) truthfully: then it is listed only in catalog/index-3.json."""
    return needs_format_4(p) or data_only_mod(p) or any(k in p for k in FORMAT_3_ONLY)


def _view(items, left_out):
    omitted = {f"{e.get('id')}@{e.get('version')}" for e in items if left_out(e)}
    return [{k: v for k, v in e.items() if k != "superseded_by"} if e.get("superseded_by") in omitted else e for e in items if not left_out(e)]


def format_3_view(items):
    """The catalog/index-3.json entries derived from every published entry: the ones format 3 represents, unchanged except for a `superseded_by` naming an omitted one."""
    return _view(items, needs_format_4)


def format_2_view(items):
    """The catalog/index.json entries derived from the format 3 entries `items`: the format-2-representable ones, unchanged except that a `superseded_by`
    naming an entry format 2 omits is left out (the old entry stays current for readers that cannot install its successor)."""
    return _view(items, needs_format_3)


def entries(root=ROOT):
    """[(entry, needs format 3 or later)] for every PUBLISHED package, in catalog order. A prepared release has no download yet and must never be advertised."""
    out = []
    for pk in sorted(release_meta.published(root), key=release_meta.sort_key):
        pt, p, meta = pk.patch, pk.p, pk.patch.meta
        e = {"platform": meta["platform"], "game": meta["game"], "game_path": pt.game_path}
        if pk.layout != "game-dir": e["source_path"] = pt.path   # older releases kept their sources directly under game_path (see docs/catalog-format.md)
        e.update({"source_identity_kind": meta["source_identity_kind"], "bios_requirement": meta["bios_requirement"], "release": pk.release,
                  "source_revision": pk.source_revision, "build": pk.build})
        if pk.is_mod:
            skip = DATA_MOD_ABSENT_OK if data_only_mod(p) else ("native_abi",) if luau_mod(p) else ()
            e.update({k: p[k] for k in MOD_REQUIRED if k in p or k not in skip}); e["asset"] = pk.asset
            e.update({k: p[k] for k in MOD_OPTIONAL if k in p})
        else:
            e.update({k: p[k] for k in REQUIRED})
            e.update({k: p[k] for k in OPTIONAL if k in p})
            # Native ABI 1 is deprecated but supported (docs/abi1-retention.md). That label is NOT written here: the launcher reads this file and refuses an unknown field (product ADR 0333), so the site derives it from native_abi. The successor is `superseded_by`, set only once it is published.
        e.update({k: p[k] for k in FORMAT_3_ONLY if k in p})
        out.append((e, needs_format_3(e)))
    return out


def render(fmt, items):
    return json.dumps({"catalog_format": fmt, "packages": items}, indent=2, ensure_ascii=False) + "\n"


def build(root=ROOT):
    """catalog/index.json (format 2): only the entries format 2 represents, each exactly as before."""
    return render(CATALOG_FORMAT, format_2_view([e for e, _ in entries(root)]))


def build3(root=ROOT):
    """catalog/index-3.json (format 3): every published entry format 3 represents."""
    return render(CATALOG_FORMAT_3, format_3_view([e for e, _ in entries(root)]))


def image_digests(e): return [i["sha256"] for i in e["images"]] if e.get("schema_version") == release_meta.MOD_SCHEMA else [e["source_image_sha256"]]


def present(e, facts, root=ROOT):
    """The `presentation` of a catalog entry from catalog/presentation.json, or None when nothing is written for its package id yet (the entry is then shown by its name)."""
    p = facts["packages"].get(e["id"])
    if p is None: return None
    out = {"title": p["title"], "summary": p["summary"]}
    if "screenshot" in p:
        data = (pathlib.Path(root) / "catalog" / "screenshots" / p["screenshot"]).read_bytes()
        out["screenshot"] = {"url": SCREENSHOT_URL + p["screenshot"], "sha256": hashlib.sha256(data).hexdigest(), "size": len(data)}
    out.update({k: p[k] for k in ("group", "choice", "example") if k in p})
    labels = {i["sha256"]: i["label"] for i in e.get("images", [])}
    out["images"] = [{"sha256": s, **facts["images"].get(s, {"name": labels.get(s) or e.get("revision")})} for s in image_digests(e)]
    return out


def build4(root=ROOT):
    """catalog/index-4.json (format 4): every published entry, each with its presentation."""
    f = pathlib.Path(root) / PRESENTATION
    facts = json.loads(f.read_text()) if f.is_file() else {"images": {}, "packages": {}}
    out = []
    for e, _ in entries(root):
        p = present(e, facts, root)
        out.append({**e, "presentation": p} if p else e)
    return render(CATALOG_FORMAT_4, out)


def documents(root=ROOT):
    """{repo-relative path: generated text} for the catalog documents."""
    return {OUTPUTS[CATALOG_FORMAT_4]: build4(root), OUTPUTS[CATALOG_FORMAT]: build(root), OUTPUTS[CATALOG_FORMAT_3]: build3(root)}


def stale(root=ROOT):
    """The catalog documents whose file differs from a fresh generation (missing counts as stale)."""
    root = pathlib.Path(root)
    return [rel for rel, text in documents(root).items() if not (root / rel).is_file() or (root / rel).read_text() != text]


if __name__ == "__main__":
    args = sys.argv[1:]
    root = pathlib.Path(args[args.index("--root") + 1]) if "--root" in args else ROOT
    if "--check" in args:
        bad = stale(root)
        sys.exit(0 if not bad else f"{', '.join(bad)} stale: run scripts/build_catalog.py")
    for rel, text in documents(root).items():
        (root / rel).write_text(text)
