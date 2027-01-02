#!/usr/bin/env python3
"""Layout and versioning lint for patch projects (docs/layout-and-versioning.md).

  lint_layout.py [--root DIR]

Checks the structure of every `patches/<platform>/<game>/<patch>/` directory and the versioning fields of its `package.json`.
The layout is always three levels: platform / game / patch. Digest, license, catalog and forbidden-content checks stay in check_repo.py,
which calls `lint()` so a pull request cannot skip it.
"""
import argparse, hashlib, json, pathlib, re, sys, zlib
try: import tomllib
except ImportError: tomllib = None   # Python < 3.11: schema 3 projects cannot be linted there (reported as a problem, never skipped)

PLATFORMS = {"genesis", "master-system", "game-gear", "sega-cd", "saturn"}
SLUG = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")
SEMVER = re.compile(r"^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-[0-9A-Za-z-]+(?:\.[0-9A-Za-z-]+)*)?$")
COLLECTION = re.compile(r"^v(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)$")
SCHEMAS = {1, 2}          # legacy .segapatch schemas (BPS delta, optional native C11 source) described by a patch's package.json
NATIVE_ABIS = {1}
PROJECT_ENTRIES = {"README.md", "package.json", "source", "tests"}                      # a schema 1/2 patch
MOD_SOURCE_DIRS = ("src", "scripts", "edits", "asm", "bps", "assets", "disc")   # disc/: the replacement instruction bytes of Sega CD main-CPU code patches (disc-extent-edit, DISC_* bounds below); assets/: the data assets a native provider reads at run time (product ADR 0355); asm/ is the product's convention for guest assembly (data-only mods); each is swept for undeclared files and reviewed per file (check_source_review.py)
ARTWORK_DIR = "artwork"   # retained authoring artwork (never packaged) and the provenance record of the project's artwork and data assets (docs/policy.md, Artwork)
TEXT_DIR = "text"   # the authored texts a generator makes disc edits from (never packaged): plain ASCII .txt files
ARTWORK_EXT = {".png", ".json"}
ART_CATEGORIES = {"authored", "ai-generated", "adapted"}
MOD_ENTRIES = {"README.md", "mod.toml", "package.json", *MOD_SOURCE_DIRS, ARTWORK_DIR, TEXT_DIR, "tests", "tests.toml"}   # a schema 3 patch; package.json exists only once a package version was pinned (prepare_release.py pin)
PROJECT_FILES = PROJECT_ENTRIES | MOD_ENTRIES | {"release.json"}
MOD_SOURCE_EXT = {"native-c11": {".c", ".h"}, "luau-source": {".luau"}, "rom-edit-set": {".edits"}, "guest-asm": {".asm"}, "bps-image": {".bps"}, "asset": None, "disc-extent-edit": {".code", ".bps"}}   # asset: class data only, under assets/, any extension check_repo.py does not forbid, bounded by ASSET_MAX_BYTES   # what a schema 3 project may commit as source: text, plus two small binary patches, never a game image: the one BPS delta (BPS_MAX_BYTES) and the Sega CD disc-extent-edit instruction bytes (DISC_*)
ASSET_MAX_BYTES = 512 * 1024   # a data asset of a schema 3 project (authored data such as painted art; never game data, which check_repo.py and review keep out)
BPS_MAX_BYTES = 4096        # a BPS delta of a schema 3 project (the same bound as a schema 1/2 patch, docs/layout-and-versioning.md)
MOD_NATIVE_ABI = 2
# disc-extent-edit (product ADRs 0328 and 0361), Sega CD schema 3 projects only: in-place main-M68K code patches of ISO9660 stage files. Not accepted: sub-CPU or Z80 code, a plain data edit
# (no code_cpu), a track replacement. The original bytes are named by digest only; the payload is only new instruction bytes (reviewed: no lint can tell what bytes mean).
# The bytes are given inline (`.code`, the whole range) or, to change several places of one routine with one edit, as a BPS1 delta (`replacement = "bps"`, `.bps`) that this lint decodes: it may only keep
# unchanged bytes (SourceRead) and carry new literal instruction words (TargetRead), so it cannot move or copy bytes and the literals it carries are bounded like an inline payload.
DISC_EDIT_KEYS = {"kind", "path", "target", "iso_file", "start", "length", "original_sha256", "code_cpu", "load_address", "replacement"}
DISC_BPS_MAX_RANGE = 4096          # the replaced range of one BPS edit
DISC_BPS_MAX_BYTES = 256           # the delta file of one BPS edit
DISC_EDIT_MAX_BYTES = 64           # one edit
DISC_PROJECT_MAX_BYTES = 4096      # all replacement bytes of one project (a payload file used by several edits counts once per edit)

# Saturn (product ADR 0435): in-place edits of files on the disc's data track, such as a translation. Always a BPS1 delta that only keeps unchanged bytes (SourceRead) and carries new ones (TargetRead), so
# what stays of the original file is never committed, here or in the package. Texts and their letters need more room than a code patch. What the new bytes mean is reviewed, and the texts and the generator
# they come from are in the repository.
SATURN_EDIT_KEYS = {"kind", "path", "target", "iso_file", "start", "length", "original_sha256", "replacement"}
SATURN_MAX_RANGE = 4 * 1024 * 1024       # the replaced range of one edit
SATURN_PROJECT_MAX_BYTES = 1024 * 1024   # all new bytes of one project


def lint(root, errs):
    root = pathlib.Path(root)
    pr = root / "patches"
    if not pr.is_dir():
        errs.append("layout: patches/ is missing"); return
    ids = {}
    for platform in sorted(pr.iterdir()):
        if not platform.is_dir():
            errs.append(f"layout: unexpected file patches/{platform.name} (projects live in patches/<platform>/<game>/<patch>/)"); continue
        if platform.name not in PLATFORMS:
            errs.append(f"layout: unknown platform directory patches/{platform.name} (allowed: {', '.join(sorted(PLATFORMS))})")
        for game in sorted(platform.iterdir()):
            where = f"patches/{platform.name}/{game.name}"
            if not game.is_dir():
                errs.append(f"layout: unexpected file {where} (a game directory holds patch directories only)"); continue
            if not SLUG.match(game.name): errs.append(f"layout: {where}: directory name must be a lowercase slug")
            for e in sorted(game.iterdir()):
                if e.name in PROJECT_FILES or not e.is_dir():
                    errs.append(f"layout: {where}/{e.name}: patch files belong in {where}/<patch>/ (the layout is platform/game/patch)")
                    continue
                _project(e, platform.name, f"{where}/{e.name}", errs, ids)


def mod_projects(root):
    """Every `patches/<platform>/<game>/<patch>/` directory that holds a `mod.toml` (schema 3)."""
    return sorted(p.parent for p in pathlib.Path(root).glob("patches/*/*/*/mod.toml"))


def _safe_relpath(value):
    return isinstance(value, str) and value != "" and "\\" not in value and not value.startswith("/") and ".." not in value.split("/") and not re.match(r"^[A-Za-z]:", value)


def _claim(ids, pid, where, errs):
    """A package identity (id) is unique across the whole repository: two projects can never publish the same id."""
    if pid in ids and ids[pid] != where: errs.append(f"layout: package id {pid!r} is declared by both {ids[pid]} and {where}")
    ids.setdefault(pid, where)


def _artwork(d, where, declared, errs):
    """Artwork and data assets need a provenance record (artwork/provenance.json) that lists every file under artwork/source/ and assets/ with its current SHA-256, a
    category for each source (authored, ai-generated, adapted), a generation summary and a rights statement. Retained artwork is never a declared source (it is not packaged)."""
    art, assets = d / ARTWORK_DIR, d / "assets"
    if not art.exists() and not assets.exists(): return
    rec = art / "provenance.json"
    if not rec.is_file(): errs.append(f"layout: {where}: artwork or data assets need a provenance record at {ARTWORK_DIR}/provenance.json"); return
    try: doc = json.loads(rec.read_text())
    except ValueError as e: errs.append(f"layout: {where}/{ARTWORK_DIR}/provenance.json is not valid JSON: {e}"); return
    if doc.get("format") != 1 or not doc.get("summary") or not doc.get("generation") or not doc.get("rights"): errs.append(f"layout: {where}: the provenance record needs format 1, a summary, generation and rights")
    listed = {}
    for e in (doc.get("sources") or []) + (doc.get("assets") or []):
        listed[e.get("path")] = e
    for e in doc.get("sources") or []:
        if e.get("category") not in ART_CATEGORIES: errs.append(f"layout: {where}: provenance of {e.get('path')}: category must be one of {sorted(ART_CATEGORIES)}")
    files = [f for base in (art, assets) if base.exists() for f in sorted(base.rglob("*")) if f.is_file() and f != rec]
    for f in files:
        rel = f.relative_to(d).as_posix()
        if f.is_relative_to(art) and f.suffix not in ARTWORK_EXT: errs.append(f"layout: {where}/{rel}: retained artwork is PNG (with its JSON provenance) only")
        if f.is_relative_to(art) and rel in declared: errs.append(f"layout: {where}/{rel}: retained artwork is not a package source (only assets/ is packaged)")
        e = listed.get(rel)
        if e is None: errs.append(f"layout: {where}/{rel}: not listed in {ARTWORK_DIR}/provenance.json")
        elif e.get("sha256") != hashlib.sha256(f.read_bytes()).hexdigest(): errs.append(f"layout: {where}/{rel}: its digest differs from {ARTWORK_DIR}/provenance.json (update the record)")
    for rel in sorted(set(listed) - {f.relative_to(d).as_posix() for f in files}):
        errs.append(f"layout: {where}: {ARTWORK_DIR}/provenance.json lists {rel}, which does not exist")


def bps_disc_literals(data, length, most=DISC_BPS_MAX_BYTES, words=True):
    """The new literal bytes of a BPS1 disc delta over a range of `length` bytes, or a problem text. Only SourceRead and TargetRead, sizes equal to the range, no metadata, a matching patch CRC, and every
    literal run a whole number of instruction words at an even offset (`words`)."""
    if not (most >= len(data) >= 19 and data[:4] == b"BPS1"): return f"a BPS1 delta of at most {most} bytes"
    if zlib.crc32(data[:-4]) != int.from_bytes(data[-4:], "little"): return "the delta's own CRC does not match"
    body, at = data[4:-12], 0
    def number():
        nonlocal at
        value, shift = 0, 1
        for _ in range(5):
            if at >= len(body): break
            x = body[at]; at += 1; value += (x & 0x7F) * shift
            if x & 0x80: return value
            shift <<= 7; value += shift
        raise ValueError
    literals, out = bytearray(), 0
    try:
        if number() != length or number() != length or number() != 0: return "source, target and range have the same size and no metadata"
        while at < len(body):
            word = number(); mode, n = word & 3, (word >> 2) + 1
            if mode not in (0, 1) or out + n > length: return "only SourceRead and TargetRead actions inside the range"
            if mode == 1:
                if words and (out % 2 or n % 2) or at + n > len(body): return "a literal run is a whole number of instruction words at an even offset"
                literals += body[at:at + n]; at += n
            out += n
    except ValueError: return "a malformed number"
    if out != length: return "the actions do not cover the range"
    return bytes(literals)


def _saturn_edit(d, where, path, src, errs):
    """One disc-extent-edit source of a Saturn project; returns the new bytes it carries."""
    w = f"{where}/{path}: disc-extent-edit"
    extra = sorted(set(src) - SATURN_EDIT_KEYS)
    if extra: errs.append(f"layout: {w}: key(s) {', '.join(extra)} are not accepted ({', '.join(sorted(SATURN_EDIT_KEYS))})")
    if not re.fullmatch(r"(/[A-Z0-9_.]+)+;1", str(src.get("iso_file"))): errs.append(f"layout: {w}: iso_file names a file of the disc (\"/NAME.EXT;1\")")
    for k in ("target", "start"):
        if type(src.get(k)) is not int or src[k] < 0: errs.append(f"layout: {w}: {k} is a non-negative integer")
    if not re.fullmatch(r"[0-9a-f]{64}", str(src.get("original_sha256", ""))): errs.append(f"layout: {w}: the original bytes are identified by original_sha256 (a SHA-256) only")
    if src.get("replacement") != "bps" or not path.endswith(".bps"): errs.append(f"layout: {w}: a Saturn edit is a .bps delta (replacement = \"bps\")"); return 0
    length = src.get("length")
    if type(length) is not int or not 1 <= length <= SATURN_MAX_RANGE: errs.append(f"layout: {w}: an edit states its length, up to {SATURN_MAX_RANGE} bytes"); return 0
    f = d / path
    if not f.is_file(): return 0
    lit = bps_disc_literals(f.read_bytes(), length, 2 * SATURN_PROJECT_MAX_BYTES, False)
    if isinstance(lit, str): errs.append(f"layout: {w}: {lit}"); return 0
    if not lit: errs.append(f"layout: {w}: the delta changes nothing")
    return len(lit)


def _disc_edit(d, platform, where, path, src, errs):
    """One disc-extent-edit source against the repository's bounds; returns the replacement bytes it carries (0 when the file is missing)."""
    w = f"{where}/{path}: disc-extent-edit"
    if platform != "sega-cd": errs.append(f"layout: {w}: only Sega CD projects may patch disc code, and only Saturn projects may edit other files of a disc")
    extra = sorted(set(src) - DISC_EDIT_KEYS)
    if extra: errs.append(f"layout: {w}: key(s) {', '.join(extra)} are not accepted (no original bytes, no track replacement: {', '.join(sorted(DISC_EDIT_KEYS))})")
    cpu = src.get("code_cpu")
    if cpu not in ("main", "sub"): errs.append(f"layout: {w}: only M68K code patches (code_cpu = \"main\" or \"sub\"): no Z80 or plain data edit")
    iso = src.get("iso_file")
    if not (isinstance(iso, str) and re.fullmatch(r"(/[A-Z0-9_.]+)+;1", iso)): errs.append(f"layout: {w}: iso_file names the ISO9660 stage file (\"/NAME.EXT;1\")")
    load = src.get("load_address")
    at = int(load, 16) if isinstance(load, str) and re.fullmatch(r"0x[0-9a-f]{1,8}", load) else None
    ram = ((0x0, 0xE0000),) if cpu == "sub" else ((0x200000, 0x240000), (0xFF0000, 0x1000000))   # sub: program RAM and Word RAM as that processor sees them
    if at is None or at % 2 or not any(lo <= at < hi for lo, hi in ram): errs.append(f"layout: {w}: load_address is an even address in that processor's program, Word or work RAM (\"0x...\")")
    for k in ("target", "start"):
        if type(src.get(k)) is not int or src[k] < 0: errs.append(f"layout: {w}: {k} is a non-negative integer")
    if type(src.get("start")) is int and src["start"] % 2: errs.append(f"layout: {w}: a code patch starts at an even offset")
    if not re.fullmatch(r"[0-9a-f]{64}", str(src.get("original_sha256", ""))): errs.append(f"layout: {w}: the original bytes are identified by original_sha256 (a SHA-256) only")
    f = d / path
    if not f.is_file(): return 0
    size = f.stat().st_size
    rep = src.get("replacement", "inline")
    if rep not in ("inline", "bps") or (rep == "bps") != path.endswith(".bps"):
        errs.append(f"layout: {w}: replacement is inline (a .code payload) or bps (a .bps delta)"); return size
    if rep == "bps":
        length = src.get("length")
        if type(length) is not int or not 2 <= length <= DISC_BPS_MAX_RANGE or length % 2:
            errs.append(f"layout: {w}: a bps replacement states its length, an even number of bytes up to {DISC_BPS_MAX_RANGE}"); return size
        lit = bps_disc_literals(f.read_bytes(), length)
        if isinstance(lit, str): errs.append(f"layout: {w}: {lit}"); return size
        if not 2 <= len(lit) <= DISC_EDIT_MAX_BYTES: errs.append(f"layout: {w}: an edit carries 2 to {DISC_EDIT_MAX_BYTES} new bytes (got {len(lit)})")
        return len(lit)
    if not 2 <= size <= DISC_EDIT_MAX_BYTES or size % 2: errs.append(f"layout: {w}: a payload is 2 to {DISC_EDIT_MAX_BYTES} bytes, a whole number of instruction words (got {size})")
    if "length" in src and src["length"] != size: errs.append(f"layout: {w}: the replacement has exactly the length of what it replaces (length {src['length']!r}, payload {size})")
    return size


def _mod_project(d, platform, where, errs, ids):
    """Schema 3 source project (docs/layout-and-versioning.md): `mod.toml` plus the files it declares. The product's `segarecomp mod check/pack` is the authority for the manifest and package;
    this lint only checks what the repository itself promises: layout, declared files, safe paths, text-only sources and the schema/ABI combination.
    A project is publishable only when publication.json makes it eligible and a release lists one of its package versions (scripts/release_meta.py)."""
    if not SLUG.match(d.name): errs.append(f"layout: {where}: directory name must be a lowercase slug")
    for e in sorted(d.iterdir()):
        if e.name == "release.json": errs.append(f"layout: {where}: release.json no longer exists: package facts live in package.json and release membership in releases/<tag>.json")
        elif e.name not in MOD_ENTRIES: errs.append(f"layout: {where}: unexpected entry {e.name!r} (allowed: README.md, mod.toml, tests.toml, package.json, src/, scripts/, edits/, asm/, bps/, assets/, disc/, artwork/, text/, tests/)")
    if not (d / "README.md").is_file(): errs.append(f"layout: {where}: missing README.md")
    tests = d / "tests"
    if tests.is_dir():
        for f in tests.rglob("*"):
            if f.is_file() and f.suffix not in {".json", ".md"}: errs.append(f"layout: {where}/tests/{f.name}: only synthetic .json/.md expectations are allowed")
    for f in sorted((d / TEXT_DIR).rglob("*")):
        if f.is_dir() or f.suffix != ".txt" or not f.read_bytes().isascii(): errs.append(f"layout: {where}/{TEXT_DIR}/{f.name}: only plain ASCII .txt files are allowed")
    if tomllib is None:
        errs.append(f"layout: {where}: Python 3.11+ is required to lint a schema 3 project"); return
    try: m = tomllib.loads((d / "mod.toml").read_text(encoding="utf-8"))
    except (ValueError, UnicodeDecodeError) as e:
        errs.append(f"layout: {where}/mod.toml is malformed: {e}"); return
    if (m.get("target") or {}).get("platform") != platform: errs.append(f"layout: {where}: mod.toml target platform differs from directory {platform!r}")
    mid = (m.get("mod") or {}).get("id")
    if not (isinstance(mid, str) and SLUG.match(mid)): errs.append(f"layout: {where}: mod.toml [mod] id must be a lowercase slug")
    else: _claim(ids, mid, where, errs)
    pj = d / "package.json"
    if pj.is_file():
        try: pkgs = json.loads(pj.read_text()).get("packages", [])
        except (ValueError, AttributeError) as e: errs.append(f"layout: {where}/package.json is not valid JSON: {e}"); pkgs = []
        for p in pkgs:
            if p.get("id") != mid: errs.append(f"layout: {where}/package.json: package id {p.get('id')!r} differs from mod.toml id {mid!r}")
            if p.get("schema_version") != 3: errs.append(f"layout: {where}/package.json: a schema 3 project can only pin schema 3 packages")
    sources = m.get("source") or []
    if not isinstance(sources, list) or not sources:
        errs.append(f"layout: {where}: mod.toml declares no [[source]]"); return
    declared, kinds, disc_bytes = set(), set(), 0
    for src in sources:
        kind, path = (src or {}).get("kind"), (src or {}).get("path")
        if not _safe_relpath(path): errs.append(f"layout: {where}: unsafe or empty source path {path!r}"); continue
        kinds.add(kind)
        if kind not in MOD_SOURCE_EXT: errs.append(f"layout: {where}: source kind {kind!r} is not accepted in a repository project (allowed: {', '.join(sorted(MOD_SOURCE_EXT))})"); continue
        if MOD_SOURCE_EXT[kind] is not None and pathlib.PurePosixPath(path).suffix not in MOD_SOURCE_EXT[kind]: errs.append(f"layout: {where}/{path}: disallowed file type for {kind}")
        top = pathlib.PurePosixPath(path).parts[0]
        if top not in MOD_SOURCE_DIRS: errs.append(f"layout: {where}/{path}: sources live under src/, scripts/, edits/, asm/, bps/, assets/ or disc/")
        elif (top == "bps") != (kind == "bps-image"): errs.append(f"layout: {where}/{path}: bps/ holds the bps-image source and nothing else")
        elif (top == "assets") != (kind == "asset"): errs.append(f"layout: {where}/{path}: assets/ holds the asset sources and nothing else")
        elif (top == "disc") != (kind == "disc-extent-edit"): errs.append(f"layout: {where}/{path}: disc/ holds the disc-extent-edit sources and nothing else")
        if kind == "disc-extent-edit": disc_bytes += _saturn_edit(d, where, path, src, errs) if platform == "saturn" else _disc_edit(d, platform, where, path, src, errs)
        if kind == "asset":
            if (src or {}).get("asset_class") != "data": errs.append(f"layout: {where}/{path}: only data assets (asset_class = \"data\") are accepted in a repository project")
            if (d / path).is_file() and (d / path).stat().st_size > ASSET_MAX_BYTES: errs.append(f"layout: {where}/{path}: a data asset is limited to {ASSET_MAX_BYTES} bytes")
        if not (d / path).is_file(): errs.append(f"layout: {where}: declared source {path} is missing")
        elif kind == "bps-image":
            data = (d / path).read_bytes()
            if len(data) > BPS_MAX_BYTES or data[:4] != b"BPS1": errs.append(f"layout: {where}/{path}: a bps-image source must be a BPS1 delta of at most {BPS_MAX_BYTES} bytes")
            if not re.fullmatch(r"[0-9a-f]{64}", str((src or {}).get("target_sha256", ""))): errs.append(f"layout: {where}: the bps-image source declares no target_sha256 (a SHA-256)")
        declared.add(path)
    most = SATURN_PROJECT_MAX_BYTES if platform == "saturn" else DISC_PROJECT_MAX_BYTES
    if disc_bytes > most: errs.append(f"layout: {where}: disc-extent-edit replacements total {disc_bytes} bytes, more than {most}")
    abi = (m.get("abi") or {}).get("native")
    if "native-c11" in kinds and abi != MOD_NATIVE_ABI: errs.append(f"layout: {where}: native-c11 source requires [abi] native = {MOD_NATIVE_ABI} (got {abi!r})")
    if "native-c11" not in kinds and abi is not None: errs.append(f"layout: {where}: [abi] native is declared but no native-c11 source is")
    _artwork(d, where, declared, errs)
    for top in MOD_SOURCE_DIRS:
        base = d / top
        if not base.exists(): continue
        for f in sorted(base.rglob("*")):
            if not f.is_file(): continue
            rel = f.relative_to(d).as_posix()
            if f.is_symlink(): errs.append(f"layout: {where}/{rel}: links are not allowed")
            elif rel not in declared: errs.append(f"layout: {where}/{rel}: not a declared source file (declare it as a [[source]] in mod.toml or remove it)")


def _project(d, platform, where, errs, ids):
    if (d / "mod.toml").exists():
        _mod_project(d, platform, where, errs, ids); return
    if not SLUG.match(d.name): errs.append(f"layout: {where}: directory name must be a lowercase slug")
    for e in sorted(d.iterdir()):
        if e.name == "release.json": errs.append(f"layout: {where}: release.json no longer exists: package facts live in package.json and release membership in releases/<tag>.json")
        elif e.name not in PROJECT_ENTRIES:
            errs.append(f"layout: {where}: unexpected entry {e.name!r} (allowed: README.md, package.json, source/, tests/; a schema 3 project has mod.toml)")
        elif e.is_dir() and any(((e / n).exists() for n in ("mod.toml", "package.json"))): errs.append(f"layout: {where}/{e.name}: nested project (a patch is exactly platform/game/patch)")
    for need, kind in (("README.md", "is_file"), ("package.json", "is_file"), ("source", "is_dir")):
        if not getattr(d / need, kind)(): errs.append(f"layout: {where}: missing {need} (a patch needs mod.toml, or package.json with source/)")
    tests = d / "tests"
    if tests.exists():
        if not tests.is_dir(): errs.append(f"layout: {where}/tests must be a directory")
        else:
            for f in tests.rglob("*"):
                if f.is_file() and f.suffix not in {".json", ".md"}:
                    errs.append(f"layout: {where}/tests/{f.name}: only synthetic .json/.md expectations are allowed")
    pj = d / "package.json"
    if not pj.is_file(): return
    try: rel = json.loads(pj.read_text())
    except ValueError as e:
        errs.append(f"layout: {where}/package.json is not valid JSON: {e}"); return
    if rel.get("platform") != platform: errs.append(f"layout: {where}: package.json platform {rel.get('platform')!r} differs from directory {platform!r}")
    if rel.get("package_format") != 1: errs.append(f"layout: {where}: unsupported package_format {rel.get('package_format')!r}")
    pkgs = rel.get("packages")
    if not isinstance(pkgs, list) or not pkgs:
        errs.append(f"layout: {where}: packages must be a non-empty list"); return
    allowed = set(); native = False
    for p in pkgs:
        pid = str(p.get("id", ""))
        n = f"{where}:{pid or '?'}"
        if not SLUG.match(pid): errs.append(f"layout: {n}: package id must be a lowercase slug")
        else: _claim(ids, pid, where, errs)
        if not SEMVER.match(str(p.get("version", ""))): errs.append(f"layout: {n}: version {p.get('version')!r} is not SemVer (MAJOR.MINOR.PATCH)")
        if p.get("schema_version") not in SCHEMAS: errs.append(f"layout: {n}: unsupported schema_version {p.get('schema_version')!r} (a BPS project is schema 1 or 2; schema 3 needs mod.toml)")
        if p.get("package_file") != f"{pid}.segapatch": errs.append(f"layout: {n}: package_file must be '{pid}.segapatch'")
        allowed |= {f"{pid}.bps", f"{pid}.manifest.json"}
        if p.get("schema_version") == 2:
            native = True
            if p.get("native_abi") not in NATIVE_ABIS: errs.append(f"layout: {n}: native_abi {p.get('native_abi')!r} is not a supported SDK ABI")
            if not p.get("capabilities"): errs.append(f"layout: {n}: native package must declare capabilities")
        elif p.get("native_abi") is not None: errs.append(f"layout: {n}: only schema 2 packages declare native_abi")
    if native: allowed.add("provider.c")
    src = d / "source"
    if src.is_dir():
        for f in sorted(src.iterdir()):
            if f.name not in allowed: errs.append(f"layout: {where}/source/{f.name}: not a declared package file (allowed: {', '.join(sorted(allowed))})")


def main(argv=None):
    ap = argparse.ArgumentParser(); ap.add_argument("--root", default=str(pathlib.Path(__file__).resolve().parent.parent))
    errs = []; lint(ap.parse_args(argv).root, errs)
    for e in errs: print("FAIL:", e, file=sys.stderr)
    print("ok" if not errs else f"{len(errs)} problem(s)")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())
