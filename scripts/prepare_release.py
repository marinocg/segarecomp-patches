#!/usr/bin/env python3
"""Move patches and releases through their lifecycle (docs/releases.md). Edits only `patches/*/*/*/package.json`, `releases/*.json` and a release-notes stub.

  prepare_release.py pin PATCH_DIR --segarecomp BIN [--cc CC --sdk-dir DIR] --game NAME --gameplay TEXT --scope TEXT [--limitation TEXT ...] [--evidence-tier T]
                         [--minimum-product-version X.Y.Z]
      Record a schema 3 patch's package version in its package.json: the digest, size and identity come from the product's `segarecomp mod pack`
      (or `mod build` when --cc/--sdk-dir are given), everything else from mod.toml. The trust class is the product's: `native` is recorded as trusted
      native source (native ABI and at least one required capability), `data` as data-only (no executable code, no native ABI, the capabilities it declares,
      possibly none; not listed in catalog/index.json), `luau` as trusted Luau source (executable code, no native ABI, at least one capability; listed only
      in catalog/index-4.json). Re-running it for an unchanged version verifies; a changed one is refused
      (a published or pinned version is never rewritten: bump the version in mod.toml). `--minimum-product-version` records the oldest Segarecomp release the
      version needs; such a version is listed only in catalog/index-3.json (docs/catalog-format.md), and it can only be declared when the version is recorded.
  prepare_release.py begin   --tag v0.2.0 --package id@1.0.0 [--package ...]
      Start a release as `prepared` with this EXPLICIT allowlist (releases/v0.2.0.json). Only eligible patches can be selected; unknown, duplicate, internal,
      candidate and already released versions fail. Nothing else is touched: no other release, no other patch.
  prepare_release.py publish --tag v0.2.0 --commit SHA [--tag-commit SHA]
      After a maintainer published the draft: records the release as `published` with its exact source commit. The catalog then lists it.
  prepare_release.py supersede --old id@1.0.0 --new id@1.1.0
      Additive supersession pointer from one published package to another (docs/releases.md). Refused for an unpublished package or an invalid replacement.
      Nothing else of the old entry is touched; regenerate the catalog afterwards (build_catalog.py).
"""
import argparse, json, pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import release_meta

ROOT = pathlib.Path(__file__).resolve().parent.parent
REPO = "https://github.com/marinocg/segarecomp-patches"
LEGACY_WRITER = "segapatch.py write_zip"
MOD_WRITER = "segarecomp mod pack"
KINDS = {"cartridge-image": "cartridge-image-sha256", "disc-image": "disc-image-identity"}   # the product's source kind -> this repository's catalog vocabulary; anything else is refused


def dump(path, doc):
    path = pathlib.Path(path); path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(doc, indent=2, ensure_ascii=False) + "\n")


def _ref(root, name): return (root / "scripts" / name).read_text().strip() if (root / "scripts" / name).is_file() else ""


def begin(root, tag, refs):
    path = root / "releases" / f"{tag}.json"
    if not release_meta.TAG.match(tag): raise SystemExit(f"tag {tag!r} must look like v1.2.3")
    if path.exists(): raise SystemExit(f"release {tag} already exists (releases/{tag}.json): a release is created exactly once")
    refs = list(refs)
    if len(set(refs)) != len(refs): raise SystemExit(f"duplicate package selection: {sorted({r for r in refs if refs.count(r) > 1})}")
    by_ref = {pk.ref: pk for pk in release_meta.packages(root)}
    for r in refs:
        if r not in by_ref: raise SystemExit(f"unknown package {r}: no package.json records it (a schema 3 patch is recorded with `prepare_release.py pin`)")
    doc = {"release_format": 2, "release": tag, "status": "prepared", "source_layout": "patch-dir", "source_revision": {"repository": REPO}}
    if any(not by_ref[r].is_mod for r in refs):
        doc["build"] = {"writer": LEGACY_WRITER, "writer_ref": _ref(root, "SEGAPATCH_REF"), "deterministic": True}
    doc["packages"] = sorted(refs)
    dump(path, doc)
    errs = release_meta.consistency_errors(root)
    if errs:
        path.unlink()
        raise SystemExit("release not created:\n  " + "\n  ".join(errs))
    notes = root / "docs" / "release-notes" / f"{tag}.md"
    if not notes.exists():
        lines = [f"# segarecomp Patches {tag}", "", "Packages in this release:", ""] + [f"* `{r}`: {by_ref[r].p['name']}" for r in sorted(refs)] + ["", "Edit this file before running the release workflow."]
        notes.write_text("\n".join(lines) + "\n")


def publish(root, tag, commit, tag_commit=None):
    path = root / "releases" / f"{tag}.json"
    if not path.is_file(): raise SystemExit(f"no prepared release {tag}")
    doc = json.loads(path.read_text())
    if doc.get("status") != "prepared": raise SystemExit(f"release {tag} is {doc.get('status')}, not prepared")
    sr = {"repository": doc["source_revision"]["repository"], "commit": commit, "tag": tag}
    if tag_commit: sr["tag_commit"] = tag_commit
    doc["status"], doc["source_revision"] = "published", sr; dump(path, doc)


def supersede(root, old, new):
    """Only between PUBLISHED packages, and only if the resulting catalog is valid (same platform and game directory, every image covered, no cycle). Nothing is
    written otherwise."""
    import build_catalog, validate_catalog
    (oid, _, over) = old.partition("@")
    published = {pk.ref for pk in release_meta.published(root)}
    for r in (old, new):
        if r not in published: raise SystemExit(f"{r} is not a published package: supersede only after both releases are published and recorded (prepare_release.py publish)")
    for pt in release_meta.patches(root):
        meta = pt.meta
        for p in (meta or {}).get("packages", []):
            if (p["id"], p["version"]) == (oid, over):
                if p.get("superseded_by") not in (None, new): raise SystemExit(f"{old} is already superseded by {p['superseded_by']}")
                path = pt.dir / "package.json"; before = path.read_text()
                p["superseded_by"] = new; dump(path, meta)
                errs = validate_catalog.supersession_errors(json.loads(build_catalog.build4(root))["packages"])   # every published entry (catalog/index-4.json)
                if errs:
                    path.write_text(before)
                    raise SystemExit("supersession not recorded:\n  " + "\n  ".join(errs))
                return
    raise SystemExit(f"{old} not found")


def pin(root, patch_dir, cli, extra, game, gameplay, scope, limitations, tier, minimum_product_version=None):
    import tempfile, check_repo
    pt = release_meta.Patch(root, (root / patch_dir).resolve())
    if not pt.is_mod: raise SystemExit(f"{patch_dir}: only a schema 3 project (mod.toml) is pinned this way; schema 1/2 packages are recorded by hand with their BPS")
    mod = pt.mod; m = mod["mod"]
    rc, chk = check_repo._cli(cli, "mod", "check", pt.dir, *extra)
    if rc != 0 or chk.get("ok") is not True: raise SystemExit(f"segarecomp mod check refused {patch_dir}: {chk.get('error', chk)}")
    trust = chk.get("trust_class")
    if trust not in ("native", "data", "luau"): raise SystemExit(f"{patch_dir}: trust class {trust!r}; only native (trusted source), Luau and data-only schema 3 packages are published today")
    if chk.get("source_identity_kind") not in KINDS: raise SystemExit(f"{patch_dir}: unsupported source identity kind {chk.get('source_identity_kind')!r}")
    with tempfile.TemporaryDirectory() as t:
        ok, info, data = check_repo.pack_mod_project(cli, pt.dir, pathlib.Path(t) / "p.segapatch", extra)
        ok2, info2, data2 = check_repo.pack_mod_project(cli, pt.dir, pathlib.Path(t) / "q.segapatch", extra)
    if not (ok and ok2) or data != data2: raise SystemExit(f"{patch_dir}: the product build failed or is not deterministic: {info.get('error', '')}")
    import hashlib
    if info.get("trust_class") != trust: raise SystemExit(f"{patch_dir}: `mod check` says trust class {trust!r} but the packed package is {info.get('trust_class')!r}; nothing was recorded")
    required = mod.get("capabilities", {}).get("required") or []
    if trust in ("native", "luau"):
        if not required: raise SystemExit(f"{patch_dir}: mod.toml needs a [capabilities] table with at least one `required` capability the provider uses; nothing was recorded")
        if trust == "native": kind = {"native_abi": mod["abi"]["native"], "capabilities": required, "trust": "trusted-native-source", "executable_code": True}
        else:
            payloads = info.get("payloads") or {}
            if info.get("abi_native") != 0 or payloads.get("native") != 0 or not payloads.get("luau") or mod.get("abi") or info.get("capabilities") != required:
                raise SystemExit(f"{patch_dir}: the product reports a Luau package, but its ABI, payloads or capabilities disagree with that or with mod.toml; nothing was recorded")
            kind = {"capabilities": required, "trust": "trusted-luau-source", "executable_code": True}
    else:   # data-only: the product's own report of the packed package must agree that nothing in it runs on the host; no ABI and no capability is invented
        payloads = info.get("payloads") or {}
        if info.get("abi_native") != 0 or payloads.get("native") != 0 or payloads.get("luau") != 0 or mod.get("abi") or info.get("capabilities") != required:
            raise SystemExit(f"{patch_dir}: the product reports a data-only package, but its ABI, payloads or capabilities disagree with that or with mod.toml; nothing was recorded")
        kind = {"capabilities": required, "trust": "data-only", "executable_code": False}
    entry = {"id": m["id"], "version": m["version"], "name": m["name"], "schema_version": 3, **kind,
             "package_sha256": hashlib.sha256(data).hexdigest(), "package_size": len(data), "package_identity": info["package_identity"],
             "images": release_meta.mod_images(mod), "license": m["license"],
             "author": m.get("author"), "evidence_tier": tier, "gameplay": gameplay, "supported_scope": scope, "limitations": limitations,
             "build": {"writer": MOD_WRITER, "writer_ref": _ref(root, "PRODUCT_REF"), "deterministic": True},
             "minimum_product_version": minimum_product_version}
    entry = {k: v for k, v in entry.items() if v is not None}
    meta = pt.meta or {"package_format": 1, "platform": pt.platform, "source_identity_kind": KINDS[chk["source_identity_kind"]], "bios_requirement": release_meta.mod_bios_requirement(mod), "game": game, "packages": []}
    if not meta["packages"] and not game: raise SystemExit("--game NAME is required the first time a patch is recorded")
    for p in meta["packages"]:
        if p["version"] == entry["version"]:
            if p != entry: raise SystemExit(f"{entry['id']}@{entry['version']} is already recorded with different facts: a recorded version is never rewritten, bump `version` in mod.toml")
            print(f"ok: {entry['id']}@{entry['version']} already recorded and unchanged"); return
    meta["packages"] = sorted(meta["packages"] + [entry], key=lambda p: release_meta.semver(p["version"]))
    # A recorded version is never rewritten, so a record the repository would reject (a license outside the vocabulary, a missing fact) must never be written.
    import validate_catalog
    problems = validate_catalog.validate_package(meta, validate_catalog.load_schema("package", root))
    if problems: raise SystemExit(f"{patch_dir}: the repository would reject this record, so nothing was recorded: " + "; ".join(problems[:6]))
    dump(pt.dir / "package.json", meta)
    pinfile = pt.dir / "tests" / "package.json"
    if pinfile.is_file(): dump(pinfile, {"package_identity": entry["package_identity"], "package_sha256": entry["package_sha256"]})
    print(f"recorded {entry['id']}@{entry['version']} in {pt.path}/package.json ({entry['package_sha256'][:12]}, {entry['package_size']} bytes)")


def main(argv=None):
    ap = argparse.ArgumentParser(); ap.add_argument("--root", default=str(ROOT)); sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("begin"); b.add_argument("--tag", required=True); b.add_argument("--package", action="append", required=True)
    p = sub.add_parser("publish"); p.add_argument("--tag", required=True); p.add_argument("--commit", required=True); p.add_argument("--tag-commit")
    s = sub.add_parser("supersede"); s.add_argument("--old", required=True); s.add_argument("--new", required=True)
    n = sub.add_parser("pin"); n.add_argument("patch_dir"); n.add_argument("--segarecomp", required=True); n.add_argument("--cc"); n.add_argument("--sdk-dir")
    n.add_argument("--game", default=""); n.add_argument("--gameplay", required=True); n.add_argument("--scope", required=True)
    n.add_argument("--limitation", action="append", default=[]); n.add_argument("--evidence-tier", default="synthetic-only", choices=["synthetic-only", "maintainer-attested", "automated"])
    n.add_argument("--minimum-product-version", help="oldest Segarecomp release this version needs (plain MAJOR.MINOR.PATCH)")
    a = ap.parse_args(argv); root = pathlib.Path(a.root)
    if a.cmd == "begin": begin(root, a.tag, a.package)
    elif a.cmd == "publish": publish(root, a.tag, a.commit, a.tag_commit)
    elif a.cmd == "supersede": supersede(root, a.old, a.new)
    else: pin(root, a.patch_dir, a.segarecomp, [x for k, v in (("--cc", a.cc), ("--sdk-dir", a.sdk_dir)) if v for x in (k, v)], a.game, a.gameplay, a.scope, a.limitation, a.evidence_tier, a.minimum_product_version)
    return 0


if __name__ == "__main__":
    sys.exit(main())
