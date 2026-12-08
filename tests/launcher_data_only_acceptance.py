#!/usr/bin/env python3
"""LOCAL acceptance of a data-only catalog package in the REAL product launcher (not run by CI: this repository does not build the launcher; Linux only).

It serves the release this repository's own scripts generate in a temporary repository (tests/data_mod_support.py: the real catalog/index-3.json and the real packed
.segapatch assets, byte for byte) through the launcher's SEGARECOMP_CATALOG_FIXTURE seam, which replaces the transport only: the folder is "the server". The launcher
window runs with SDL's dummy video driver; parsing, matching, version gating, digest and package verification, installation and the build are the product's.
Nothing touches a network and nothing is published.

  launcher_data_only_acceptance.py --launcher <build>/apps/segarecomp-launcher/Segarecomp --segarecomp <build>/apps/segarecomp/segarecomp --product <source of that build>
      --launcher-version X.Y.Z --sdl3 <SDL3 prefix> --pack-cli <CLI built at scripts/PRODUCT_REF> --pack-sdk-dir <its source>/platforms [--cc cc]

`--launcher-version` is the SEGARECOMP_RELEASE_VERSION the build was configured with; the launcher must read catalog_format 3. Build it with, for example:
  cmake -S <product> -B <build> -G Ninja -DSEGARECOMP_BUILD_LAUNCHER=ON -DSEGARECOMP_ENABLE_SDL3_VIEWER=ON -DSDL3_DIR=<sdl3>/lib/cmake/SDL3 -DSEGARECOMP_RELEASE_VERSION=X.Y.Z
  cmake --build <build> --target segarecomp segarecomp-launcher
Every generated program is run with a finite --instruction-budget and a timeout."""
import argparse, hashlib, json, os, pathlib, shutil, subprocess, sys, tempfile

HERE = pathlib.Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE))
import data_mod_support as support
from data_mod_support import DATA

URL = "https://marinocg.github.io/segarecomp-patches/catalog/index-3.json"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("launcher", "segarecomp", "product", "launcher-version", "sdl3", "pack-cli", "pack-sdk-dir"): ap.add_argument("--" + name, required=True)
    ap.add_argument("--cc", default="cc")
    a = ap.parse_args()
    product, sdl, cli, exe = (pathlib.Path(x).resolve() for x in (a.product, a.sdl3, a.segarecomp, a.launcher))
    sys.path.insert(0, str(product / "apps/segarecomp-launcher"))
    from launcher_mods_gui_test import MODS, OPEN, Profile, Runner, expect   # the product's own window-driving helpers
    os.environ["LD_LIBRARY_PATH"] = str(sdl / "lib") + os.pathsep + os.environ.get("LD_LIBRARY_PATH", "")
    cleanups, r = [], Runner()

    def temporary():
        d = pathlib.Path(tempfile.mkdtemp(prefix="segarecomp-data-acceptance-")); cleanups.append(lambda: shutil.rmtree(d)); return d

    try:
        major, minor, patch = map(int, a.launcher_version.split("."))
        releases = {}   # "met": minimum = the launcher's version; "unmet": one patch higher
        for label, minimum in (("met", a.launcher_version), ("unmet", f"{major}.{minor}.{patch + 1}")):
            life = support.Lifecycle(lambda f, *args: cleanups.append(lambda: f(*args)), a.pack_cli, a.pack_sdk_dir, a.cc, minimum)
            native, data = life.publish_all()
            for check in life.repo.checks(): assert check.returncode == 0, check.stdout + check.stderr
            releases[label] = (life, native, data)
        tmp = temporary(); image = releases["met"][0].image

        # a real installation root: this build's CLI, the product's runtime sources and SDL3; the host compiler stands in for the bundled Zig (as in the product's own flow test)
        install = tmp / "install"
        for d in ("bin", "toolchain", "sdl3"): (install / d).mkdir(parents=True)
        for f in (cli, cli.parent / "segarecomp-luau-compile"):
            if f.exists(): os.symlink(f, install / "bin" / f.name)
        os.symlink(product, install / "runtime")
        for d in ("include", "lib"): os.symlink(sdl / d, install / "sdl3" / d)
        zig = install / "toolchain/zig"
        zig.write_text(f'#!/bin/sh\ndriver="$1"\nshift 3\ncase "$driver" in c++) exec "{shutil.which("c++")}" "$@" ;; *) exec "{shutil.which(a.cc)}" "$@" ;; esac\n'); zig.chmod(0o755)

        def serve(name, label, edit=None, data_bytes=None):
            """The release's real files as the server's content; `edit` / `data_bytes` tamper with a copy for the refusal cases."""
            life, native, data = releases[label]; server = tmp / f"server-{name}"; server.mkdir()
            shutil.copy(life.document("index-3.json"), server / "index-3.json")
            shutil.copy(native, server / native.name); shutil.copy(data, server / data.name)
            if edit:
                doc = json.loads((server / "index-3.json").read_text()); edit({p["id"]: p for p in doc["packages"]}); (server / "index-3.json").write_text(json.dumps(doc))
            if data_bytes is not None: (server / data.name).write_bytes(data_bytes)
            return server

        def profile(name, server, rom=image):
            p = Profile(tmp, name, str(exe), str(cli), "/bin/true", rom, "game0.md")
            p.env.update(SEGARECOMP_HOME=str(install), SEGARECOMP_CATALOG_FIXTURE=str(server))
            return p

        def requests(server):
            log = server / "requests.log"; return log.read_text().splitlines() if log.exists() else []

        def step(p, name, script):
            script = script + ["quit"]; trace = p.run(script); r.check(name, script, trace); return trace

        def left(p):
            q = p.cache / "catalog-downloads/quarantine"; return sorted(f.name for f in q.iterdir()) if q.exists() else []

        def installed(p): return sorted((p.lib / "patches").glob("*.segapatch"))

        life, _, asset = releases["met"]
        entry = life.entries("index-3.json")[DATA]; identity, url = entry["package_identity"], entry["asset"]["url"]

        # 1. a running version below the minimum: listed with its reason, never offered or downloaded
        server = serve("unmet", "unmet"); p = profile("unmet", server)
        trace = step(p, "incompatible version", OPEN + MODS + ["catalog_wait", "frames 12"] + expect(catalog_state="fresh", mod_offers="-") + ["catalog_open game", "frames 8"]
                     + expect(catalog_entries=2, catalog_status="requires_update,superseded") + ["catalog_download 0", "frames 10"] + expect(catalog_downloading=0, modal=0, patches=0))
        r.expect(requests(server) == [URL] and not installed(p) and "catalog=download_blocked" in trace, f"only the catalog was requested: {requests(server)} {trace!r}")

        # 2. Vanilla first, then offer, download, verification, install and the data-package build
        server = serve("met", "met"); p = profile("met", server)
        step(p, "vanilla build", OPEN + ["build", "wait_idle", "frames 40"] + expect(build_outcome="ok", status="Ready", patches=0, variant="vanilla"))
        vanilla = p.builds()[0]
        snapshot = {f.name: f.read_bytes() for f in vanilla.iterdir() if f.name in ("game", "metadata.json")}
        trace = step(p, "offer and install", OPEN + MODS + ["catalog_wait", "frames 12"] + expect(mod_offers=DATA) + ["mod_offer_install 0", "catalog_wait", "frames 12"]
                     + expect(modal=1, modal_code=0, patches=0) + ["patch_confirm", "frames 20"] + expect(modal=0, patches=1, variant="vanilla", mod_status="installed"))
        r.expect(requests(server) == [URL, url] and "catalog=download_verified" in trace and "patch=installed" in trace and left(p) == [], f"offered, downloaded and verified: {requests(server)} {trace!r}")
        r.expect([f.read_bytes() for f in installed(p)] == [asset.read_bytes()], "the installed file is the packed release asset, byte for byte")
        step(p, "build the variant", OPEN + MODS + ["variant patched", "frames 20"] + expect(variant="patched", mod_status="selected_needs_preparation", can_play=0)
             + ["build", "wait_idle", "frames 40"] + expect(build_outcome="ok", mod_status="selected_prepared", status="Ready", can_play=1) + ["variant vanilla", "frames 20"] + expect(variant="vanilla", can_play=1))
        builds = p.builds(); variants = [b for b in builds if b != vanilla]
        r.expect(len(builds) == 2 and len(variants) == 1, f"one Vanilla build and one variant build: {builds}")
        r.expect({n: (vanilla / n).read_bytes() for n in snapshot} == snapshot and len(snapshot) == 2, "the Vanilla program and its record are unchanged")

        # the launcher builds the PLAYED program (no headless frame capture): its own build record says which package and which effective image it was made from, and both
        # programs start and end within a finite instruction budget. That the edit shows on screen is checked by tests/test_data_only_lifecycle.py (headless build).
        if variants:
            meta = json.loads((variants[0] / "metadata.json").read_text())
            r.expect((meta.get("mod_kind"), meta.get("luau_identity"), meta.get("rom_sha256")) == ("data", identity, hashlib.sha256(image).hexdigest()) and meta.get("luau_effective_sha256") not in (None, meta.get("rom_sha256")),
                     f"the variant record names the data package, the original image and a different effective image: {meta}")   # the product's `luau_*` keys carry data mods too
            r.expect((variants[0] / "game").read_bytes() != snapshot["game"], "the variant program differs from Vanilla")
            for name, game in (("vanilla", vanilla / "game"), ("data variant", variants[0] / "game")):
                done = subprocess.run([str(game), "--instruction-budget", "200000"], env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy"), capture_output=True, text=True, timeout=120)
                print(f"  {name}: bounded run exit {done.returncode}")
                r.expect(done.returncode == 0, f"{name}: the bounded run ends normally: {done.stdout[-400:]}{done.stderr[-400:]}")
        print(f"  installed package identity {identity[:16]}, offered from {url}")

        # 3. another image: nothing matches, nothing is downloaded, and the package file itself is refused
        server = serve("image", "met"); p = profile("image", server, image + b"\x60\xfe")
        trace = step(p, "wrong source image", OPEN + MODS + ["catalog_wait", "frames 12"] + expect(mod_offers="-") + ["catalog_open game", "catalog_only 0", "frames 8"]
                     + expect(catalog_entries=2, catalog_status="no_match,no_match") + ["catalog_download 0", "frames 8"] + expect(catalog_downloading=0, modal=0, patches=0)
                     + ["catalog_back", "frames 6", f"patch_pick {asset}", "frames 14"] + expect(modal=1, refusal=1) + ["key Escape", "frames 8"] + expect(modal=0, patches=0))
        r.expect(requests(server) == [URL] and not installed(p), f"wrong image: {requests(server)} {trace!r}")

        # 4. wrong package identity (the catalog names another manifest), then one flipped byte under the pinned URL: both discarded
        def other_identity(entries): entries[DATA]["package_identity"] = "0" * 64
        good = asset.read_bytes(); flipped = good[:-1] + bytes([good[-1] ^ 1])
        for name, server, code in (("identity", serve("identity", "met", edit=other_identity), "metadata"), ("bytes", serve("bytes", "met", data_bytes=flipped), "digest")):
            p = profile(name, server)
            trace = step(p, f"wrong package ({name})", OPEN + MODS + ["catalog_wait", "frames 12", "mod_offer_install 0", "catalog_wait", "frames 12"] + expect(modal=0, patches=0))
            failed = [l for l in trace if l.startswith("catalog=download_failed")]
            r.expect(requests(server) == [URL, url] and failed == [f"catalog=download_failed code={code}"] and not installed(p) and left(p) == [], f"{name}: {requests(server)} {trace!r}")
            print(f"  wrong package ({name}): {failed}")
    finally:
        for c in reversed(cleanups): c()
    for failure in r.failures: print("FAIL:", failure)
    print("launcher_data_only_acceptance:", "FAILED" if r.failures else "ok")
    return 1 if r.failures else 0


if __name__ == "__main__":
    sys.exit(main())
