#!/usr/bin/env python3
"""Install validation of the synthetic example mods, one per platform, with the shipped product CLI path (docs/examples-validation.md).

  verify_examples.py --product SRC --segarecomp BIN [--cc CC] [--work DIR] [--platform P]...
      where the package bytes come from (exactly one):
        (default)            packed from this tree with `segarecomp mod pack`
        --assets DIR         the `<id>.segapatch` files of a rebuilt or downloaded release, checked against package.json
        --catalog URL|FILE   a published catalog (`--catalog hosted` = the GitHub Pages one): each package is downloaded from the entry's
                             release asset URL and checked against the ENTRY's size and SHA-256

For every example: generate the fixture with the product's own script (no game, ROM, BIOS or disc is stored anywhere), check size and digest,
refuse an altered artifact at the digest check (and, separately, in the product's package reader), refuse a different image, install without and
with approval, run the project's `mod test` scenarios, build the program from the INSTALLED package and run it with explicit bounds. On Genesis and
Master System the build must also refuse a wrong approval identity; Sega CD builds with an explicit `mod disc-build`, which takes no approval identity.
`SRC` is a product checkout at scripts/PRODUCT_REF and `BIN` the CLI built from it (scripts/build_product_cli.sh). Linux only.
Prints one JSON summary of aggregate outcomes; nothing it builds is meant to be published or committed.
"""
import argparse, hashlib, json, os, pathlib, subprocess, sys, tempfile, urllib.request
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import release_meta, validate_catalog

ROOT = pathlib.Path(__file__).resolve().parent.parent
HOSTED = "https://marinocg.github.io/segarecomp-patches/catalog/index.json"
EXAMPLES = {   # platform -> the published example project
    p: f"patches/{p}/synthetic-fixture/gameplay-example" for p in ("genesis", "master-system", "sega-cd")
}


class Failed(Exception):
    pass


def need(cond, what):
    if not cond: raise Failed(what)


def sha(data): return hashlib.sha256(data).hexdigest()


SIZE_MISMATCH = "the artifact's size differs from the published one"
DIGEST_MISMATCH = "the artifact's SHA-256 differs from the published one"


def check_artifact(data, size, digest):
    """The digest boundary: nothing is inspected or installed unless the bytes have the published size and SHA-256."""
    need(len(data) == size, SIZE_MISMATCH)
    need(sha(data) == digest, DIGEST_MISMATCH)


def require_digest_refusal(altered, size, digest):
    """`altered` must be refused by check_artifact on its SHA-256 (not merely on its size, and never accepted)."""
    try: check_artifact(altered, size, digest)
    except Failed as e:
        need(str(e) == DIGEST_MISMATCH, f"the altered artifact was not refused on its digest: {e}")
        return
    raise Failed("the altered artifact passed the digest check")


def run(args, timeout=900, env=None, cwd=None):
    """Every subprocess has a wall-clock timeout; generated programs additionally get explicit instruction/frame budgets by their callers."""
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=timeout, env=env, cwd=cwd)


def cli_json(cli, *args, timeout=900):
    r = run([cli, *args], timeout)
    for text in (r.stdout, r.stdout.strip().splitlines()[-1] if r.stdout.strip() else ""):
        try: return r.returncode, json.loads(text)
        except ValueError: pass
    return r.returncode, {"ok": False, "error": (r.stdout + r.stderr)[-400:]}


def ok(cli, what, *args):
    rc, doc = cli_json(cli, *args)
    need(rc == 0 and doc.get("ok") is True, f"{what}: {doc.get('class', '')} {doc.get('error', doc)}")
    return doc


def refused(cli, what, classes, *args):
    rc, doc = cli_json(cli, *args)
    need(rc != 0 and doc.get("ok") is False and doc.get("class") in classes, f"{what}: expected a refusal ({', '.join(classes)}), got rc={rc} {doc.get('class')} {doc.get('error', '')}")
    return doc["class"]


def log_tails(work, lines=25):
    """The last lines of every build log under a failed example's work folder. Everything built here comes from a generated fixture, so a log carries no game data."""
    out = []
    for f in sorted(pathlib.Path(work).rglob("*.log")):
        tail = f.read_text(errors="replace").splitlines()[-lines:]
        if tail: out.append("\n".join([f"--- {f.relative_to(work).as_posix()} (last {len(tail)} lines)", *tail]))
    return "\n".join(out)


def mod_lines(text, tag):
    return [json.loads(l[len(tag) + 1:]) for l in text.splitlines() if l.startswith(tag + " ")]


def make_fixture(platform, product, work):
    """(arguments naming the image for install/test, the same for a DIFFERENT image, extra facts) using only product-repository generators."""
    py, ex = sys.executable, product / "platforms"
    if platform in ("genesis", "master-system"):
        name = "fixture.rom" if platform == "genesis" else "fixture.sms"
        r = run([py, ex / platform / "sdk/examples/gameplay/fixture_rom.py", work / name], 300)
        need(r.returncode == 0 and (work / name).is_file(), f"fixture generation failed: {r.stderr[-300:]}")
        (work / "other.rom").write_bytes((work / name).read_bytes() + b"\x60\xfe")
        return ["--rom", work / name], ["--rom", work / "other.rom"], {"rom": work / name}
    discs = {}
    for case, out in (("mod_game", "fx"), ("mod_audio", "other")):
        r = run([py, product / "tools/sega_cd_bios_loader_fixture.py", "build", "--case", case, "--out", work / out], 600)
        need(r.returncode == 0, f"disc fixture generation failed: {r.stderr[-300:]}")
        discs[case] = work / out
    cue, bios = discs["mod_game"] / "disc/disc.cue", discs["mod_game"] / "bios.bin"
    return ["--cue", cue], ["--cue", discs["mod_audio"] / "disc/disc.cue"], {"cue": cue, "bios": bios}


def build_and_run(platform, cli, cc, product, installed, identity, fx, work):
    """Build the generated program from the INSTALLED package bytes and run it once, bounded. Returns the mod's own run summary."""
    out = work / "build"
    if platform == "sega-cd":
        doc = ok(cli, "disc-build", "mod", "disc-build", installed, "--cue", fx["cue"], "--bios", fx["bios"], "--out", out, "--runtime-dir", product, "--cc", cc, "--budget", "3000000")
        need(doc.get("package_identity") == identity and doc.get("runtime_mod") is True, f"disc-build did not build this package: {doc}")
        r = run([out / "modded/program", "--disc-dir", pathlib.Path(fx["cue"]).parent, "--disc-overlay", out / "disc-overlay.bin", "--bios", fx["bios"], "--instruction-budget", "20000000", "--report", work / "report.json",
                 "--mod-frames", "45", "--mod-pad", "30:1:0x20,35:1:0x10,38:1:0x08,40:1:0x00"], 300)
        report = work / "report.json"
        need(r.returncode == 11 and report.is_file() and json.loads(report.read_text()).get("result") == "deadline",   # 11: the run ended at its instruction budget
             f"the bounded run did not end at its budget (exit {r.returncode}): {r.stderr[-300:]}")
    else:
        base = ["build", "--rom", fx["rom"], "--cc", cc, "--runtime-dir", product / "platforms" / platform, "--native-package", installed]
        if platform == "master-system": base += ["--platform", "master-system"]
        bad = run([cli, *base, "--native-identity", "0" * 64, "--output", work / "bad"], 900)
        status = work / "bad" / "status.json"
        need(bad.returncode != 0 and status.is_file() and json.loads(status.read_text()).get("diagnostic") == "NATIVE_IDENTITY_CHANGED", "a build with another approval identity was not refused")
        b = run([cli, *base, "--native-identity", identity, "--output", out], 1800)
        need(b.returncode == 0, f"the program did not build: {(b.stdout + b.stderr)[-600:]}")
        if platform == "genesis":
            (work / "capture").mkdir()
            env = dict(os.environ, SEGARECOMP_CAPTURE_DIR=str(work / "capture"), SEGARECOMP_CAPTURE_FIRST="1", SEGARECOMP_CAPTURE_COUNT="24", SEGARECOMP_CAPTURE_SLICE="16",
                       SEGARECOMP_CAPTURE_RAM="16:4", SEGARECOMP_PAD_SCRIPT="10:1:0x20,20:1:0x00")
            r = run([out / "game", "--instruction-budget", "4000000"], 300, env)
            need([c.get("outcome") for c in mod_lines(r.stderr, "CAPTURE_SUMMARY")] == ["window_complete"], f"the bounded run did not complete its window: {r.stderr[-300:]}")
        else:
            env = dict(os.environ, SEGARECOMP_PAD_SCRIPT="20:1:0x10,24:1:0x30,28:1:0x00")
            r = run([out / "game", "--frames", "60", "--cycle-budget", "4000000"], 300, env)
            need(r.returncode == 0, f"the bounded run failed with {r.returncode}: {r.stderr[-300:]}")
    summaries = mod_lines(r.stderr, "MOD_SUMMARY") + mod_lines(r.stdout, "MOD_SUMMARY")
    need(len(summaries) == 1, f"the program reported no mod summary (exit {r.returncode}): {r.stderr[-300:]}")
    s = summaries[0]
    need(s.get("faulted") is False and s.get("callbacks", 0) > 0 and s.get("committed_writes", 0) > 0, f"the mod did not run cleanly: faulted={s.get('faulted')} {s.get('fault')} writes={s.get('committed_writes')}")
    return {"callbacks": s["callbacks"], "committed_writes": s["committed_writes"]}


def recorded(root, platform):
    """The facts this repository records for the example's current version."""
    pt = release_meta.Patch(root, root / EXAMPLES[platform])
    version = pt.mod["mod"]["version"]
    found = [p for p in (pt.meta or {}).get("packages", []) if p["version"] == version]
    need(len(found) == 1, f"{platform}: package.json records no {version}")
    return pt, found[0]


def fetch(url, limit):
    need(url.startswith("https://"), f"refusing a non-HTTPS URL: {url}")
    with urllib.request.urlopen(url, timeout=60) as r:
        need(r.geturl().startswith("https://"), "redirected away from HTTPS")
        data = r.read(limit + 1)
    need(len(data) <= limit, "the download exceeds the published size")
    return data


def load_catalog(source):
    if source == "hosted": source = HOSTED
    text = fetch(source, 1 << 20).decode() if source.startswith("https://") else pathlib.Path(source).read_text()
    doc = json.loads(text)
    errs = validate_catalog.validate_catalog(doc)
    need(not errs, f"the catalog is invalid: {errs[:3]}")
    return doc


def check_example(platform, a, catalog, work):
    root, product, cli = ROOT, pathlib.Path(a.product).resolve(), str(pathlib.Path(a.segarecomp).resolve())
    pt, facts = recorded(root, platform)
    result = {"id": facts["id"], "version": facts["version"], "platform": platform}
    if catalog is not None:
        found = [e for e in catalog["packages"] if (e["id"], e["version"]) == (facts["id"], facts["version"])]
        need(len(found) == 1, f"{facts['id']}@{facts['version']} is not published in this catalog")
        entry = found[0]
        for k in ("package_sha256", "package_size", "package_identity", "capabilities", "images", "platform"):
            if k == "platform": need(entry[k] == platform, "the catalog platform differs"); continue
            need(entry[k] == facts[k], f"the catalog's {k} differs from package.json")
        data = fetch(entry["asset"]["url"], entry["package_size"])
        result.update(release=entry["release"], source_commit=entry["source_revision"]["commit"], source="catalog")
    elif a.assets:
        data = (pathlib.Path(a.assets) / f"{facts['id']}.segapatch").read_bytes(); result["source"] = "assets"
    else:
        doc = ok(cli, "mod pack", "mod", "pack", pt.dir, "--out", work / "packed.segapatch")
        data = (work / "packed.segapatch").read_bytes(); result["source"] = "tree"
        need(doc["package_identity"] == facts["package_identity"], "the packed identity differs from package.json")
    check_artifact(data, facts["package_size"], facts["package_sha256"])
    package = work / f"{facts['id']}.segapatch"; package.write_bytes(data)
    result["package_sha256"] = facts["package_sha256"]

    image, other, fx = make_fixture(platform, product, work)
    identity = facts["package_identity"]
    inspected = ok(cli, "inspect", "mod", "inspect", "--json", package)
    need((inspected["id"], inspected["version"], inspected["package_identity"]) == (facts["id"], facts["version"], identity), "mod inspect disagrees with the published facts")

    altered = bytearray(data); altered[len(altered) // 2] ^= 1
    require_digest_refusal(bytes(altered), facts["package_size"], facts["package_sha256"])   # the same length, so only the digest can refuse it
    result["altered_digest_refused"] = True
    (work / "altered.segapatch").write_bytes(bytes(altered))
    # a separate, independent check: the product's package reader refuses the same bytes even if a user skips the digest
    result["altered_reader_refused"] = refused(cli, "altered artifact", {"E_ARCHIVE_ENTRY", "E_ARCHIVE_LAYOUT", "E_APPROVAL_IDENTITY"}, "mod", "install", work / "altered.segapatch", *image, "--library", work / "lib-altered", "--approve", identity)
    result["wrong_image_refused"] = refused(cli, "different image", {"E_IMAGE_MISMATCH", "E_DISC_IDENTITY"}, "mod", "install", package, *other, "--library", work / "lib-other", "--approve", identity)

    unapproved = ok(cli, "install without approval", "mod", "install", package, *image, "--library", work / "lib-unapproved")
    need(unapproved.get("approved") is False, "an install without --approve must not be approved")
    installed_doc = ok(cli, "install", "mod", "install", package, *image, "--library", work / "lib", "--approve", identity)
    need(installed_doc.get("approved") is True and installed_doc.get("approval_kind") == "native", f"native approval was not recorded: {installed_doc}")
    installed = work / "lib" / "mods" / f"{identity}.segapatch"
    need(installed.is_file() and installed.read_bytes() == data, "the installed package is not the verified bytes")

    test_args = [*image, "--bios", fx["bios"]] if platform == "sega-cd" else image
    tested = ok(cli, "mod test", "mod", "test", pt.dir, *test_args, "--cc", a.cc, "--sdk-dir", product / "platforms", "--work", work / "test")
    need(tested.get("package_identity") == identity and tested["scenarios"] and all(s["passed"] for s in tested["scenarios"]), "a mod test scenario failed")
    result["scenarios_passed"] = len(tested["scenarios"])
    result["run"] = build_and_run(platform, cli, a.cc, product, installed, identity, fx, work)
    result["ok"] = True
    return result


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--product", required=True); ap.add_argument("--segarecomp", required=True); ap.add_argument("--cc", default="cc"); ap.add_argument("--work")
    g = ap.add_mutually_exclusive_group(); g.add_argument("--assets"); g.add_argument("--catalog")
    ap.add_argument("--platform", action="append", choices=sorted(EXAMPLES))
    a = ap.parse_args(argv)
    if not sys.platform.startswith("linux"): print("verify_examples.py runs on Linux only", file=sys.stderr); return 2
    product = pathlib.Path(a.product)
    head = run(["git", "-C", product, "rev-parse", "HEAD"], 60).stdout.strip()
    pinned = (ROOT / "scripts/PRODUCT_REF").read_text().strip()
    if head != pinned: print(f"FAIL: the product checkout is at {head[:12]}, not at scripts/PRODUCT_REF {pinned[:12]}", file=sys.stderr); return 1
    summary = {"product_revision": head, "results": []}; failed = 0
    try: catalog = load_catalog(a.catalog) if a.catalog else None
    except (Failed, OSError, ValueError) as e: print(f"FAIL: {e}", file=sys.stderr); return 1
    with tempfile.TemporaryDirectory() as tmp:
        base = pathlib.Path(a.work).resolve() if a.work else pathlib.Path(tmp)
        for platform in a.platform or sorted(EXAMPLES):
            work = base / platform; work.mkdir(parents=True)
            try: summary["results"].append(check_example(platform, a, catalog, work))
            except (Failed, OSError, ValueError, KeyError, subprocess.TimeoutExpired) as e:
                failed += 1; summary["results"].append({"platform": platform, "ok": False, "error": f"{type(e).__name__}: {e}"})
                print(log_tails(work), file=sys.stderr)
    summary["ok"] = not failed
    print(json.dumps(summary, indent=2))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
