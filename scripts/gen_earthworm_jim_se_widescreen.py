#!/usr/bin/env python3
"""Generates the disc code patches (disc/*.bps and the generated part of mod.toml) of patches/sega-cd/earthworm-jim-se/widescreen from YOUR disc.

  gen_earthworm_jim_se_widescreen.py --cue <disc.cue>           (re)write disc/*.bps and the generated part of mod.toml
  gen_earthworm_jim_se_widescreen.py --cue <disc.cue> --check   fail when the committed files differ from what this disc yields

The disc is only read and nothing of it is stored: each limit is found by the SHA-256 of a 16-byte window, each edit records the digest of the range it replaces,
and each payload is a BPS1 delta that keeps the unchanged bytes of the range and carries only the new limit words.

What is patched, in every level program (18 files, run by the second processor): the four flip variants of the sprite builder drop a piece whose sprite X is 447 or
more (screen x 319 or more). The limit becomes 501 (screen x 373), the right edge of a 16:9 view. The left edge already reaches screen x -128.
"""
import argparse, hashlib, pathlib, re, struct, sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from gen_sonic_cd_widescreen_gameplay import iso_files, make_bps, user_data  # noqa: E402

PROJECT = pathlib.Path(__file__).resolve().parent.parent / "patches" / "sega-cd" / "earthworm-jim-se" / "widescreen"
MARKER = "# BEGIN GENERATED (scripts/gen_earthworm_jim_se_widescreen.py; do not edit below this line)"
LOAD_BASE = 0x7A00               # a level program is loaded here in the second processor's program RAM
LEVEL = re.compile(r"/CODEA_[0-9A-Z]+\.BIN;1")
LEVELS = 18
WINDOWS = ("3cb0e5a462117f6a0ad328887030ef50a98f2eb1faaaef76f348f219dfd42309", "b2afe2a5620836fed1a3ac0168696cc2bf9199b78152eaeb4ecfbcbbe87cb847")         # SHA-256 of the 16 bytes that end with each form of the limit test
LIMIT_AT = 14                    # the compared word, within a window
LIMIT = struct.pack(">H", 373 + 128)


def edits(files, read):
    """[(payload file name, payload, iso_file, offset, length, sha256 of the replaced range)] for a disc."""
    names = sorted(n for n in files if LEVEL.fullmatch(n))
    if len(names) != LEVELS: raise SystemExit(f"expected {LEVELS} level programs, found {len(names)} (another disc revision?)")
    out = []
    for name in names:
        lba, size = files[name]
        if size > 1 << 19: raise SystemExit(f"{name}: implausibly large")
        data = read(lba, size)
        sites = [o + LIMIT_AT for o in range(0, len(data) - 15, 2) if hashlib.sha256(data[o:o + 16]).hexdigest() in WINDOWS]
        if len(sites) != 4: raise SystemExit(f"{name}: expected 4 limits, found {len(sites)} (another disc revision?)")
        start, length = sites[0], sites[-1] + 2 - sites[0]
        original = data[start:start + length]
        payload = make_bps(original, [(s - start, LIMIT) for s in sites])[0]
        stem = name[1:].split(".")[0].lower().replace("_", "-")
        out.append((f"disc/{stem}.bps", payload, name, start, length, hashlib.sha256(original).hexdigest()))
    return out


def generate(cue, project=PROJECT):
    read = user_data(cue)
    try: found = edits(iso_files(read), read)
    finally: read.close()
    toml = (project / "mod.toml").read_text(encoding="utf-8")
    if MARKER not in toml: raise SystemExit("mod.toml has no generated-part marker")
    out = toml.split(MARKER)[0] + MARKER + "\n"
    files = {}
    for path, payload, name, start, length, digest in found:
        files[path] = payload
        out += (f'\n[[source]]\nkind = "disc-extent-edit"\npath = "{path}"\ntarget = 0\niso_file = "{name}"\nstart = {start}\nlength = {length}\n'
                f'original_sha256 = "{digest}"\nreplacement = "bps"\ncode_cpu = "sub"\nload_address = "0x{LOAD_BASE + start:06x}"\n')
    files["mod.toml"] = out.encode("utf-8")
    return files


def main(argv=None):
    ap = argparse.ArgumentParser(); ap.add_argument("--cue", required=True); ap.add_argument("--check", action="store_true"); a = ap.parse_args(argv)
    files = generate(a.cue)
    if a.check:
        bad = [n for n, b in files.items() if not (PROJECT / n).is_file() or (PROJECT / n).read_bytes() != b]
        bad += sorted(f"disc/{f.name}" for f in (PROJECT / "disc").glob("*") if f"disc/{f.name}" not in files)
        for n in bad: print("differs:", n, file=sys.stderr)
        print("ok" if not bad else f"{len(bad)} file(s) differ"); return 1 if bad else 0
    for stale in (PROJECT / "disc").glob("*"): stale.unlink()
    for n, b in files.items():
        (PROJECT / n).parent.mkdir(parents=True, exist_ok=True); (PROJECT / n).write_bytes(b)
    print(f"wrote {len(files)} files under {PROJECT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
