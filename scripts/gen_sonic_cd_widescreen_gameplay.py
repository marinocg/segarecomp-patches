#!/usr/bin/env python3
"""Generates the disc code patches (disc/*.code and the [[source]] entries of mod.toml) of patches/sega-cd/sonic-cd/widescreen-gameplay from YOUR disc.

  gen_sonic_cd_widescreen_gameplay.py --cue <disc.cue>           (re)write disc/*.code and the generated part of mod.toml
  gen_sonic_cd_widescreen_gameplay.py --cue <disc.cue> --check   fail when the committed files differ from what this disc yields

The disc is only read. Nothing of it is stored: the routines are found by the SHA-256 of the whole routine window, each edit records the digest of the
bytes it replaces, and the replacement is new instruction bytes (the one value carried over is the branch displacement of the shortened branch).

What is patched, in every stage program file (70 stage files and 3 demo files):
* The object draw routine culls an object when x + width < 0 or x - width >= 320 (screen x). The width it uses is widened by MARGIN, so objects
  within MARGIN pixels beside the picture are queued for drawing (and count as on screen for the game's own logic). `beq.w` becomes `beq.s`, which
  frees the two bytes for `moveq #MARGIN,d0`; the following `move.b width(a0),d0` becomes `add.b width(a0),d0`. Same length, same cycle count.
* Quartz Quadrant act 3 (two files) has a second, separate on-screen test (a projectile deletes itself when off screen): `moveq #0,d0` becomes
  `moveq #MARGIN,d0` and `move.b width(a0),d0` becomes `add.b width(a0),d0`.
"""
import argparse, hashlib, pathlib, re, struct, sys

PROJECT = pathlib.Path(__file__).resolve().parent.parent / "patches" / "sega-cd" / "sonic-cd" / "widescreen-gameplay"
MARKER = "# BEGIN GENERATED (scripts/gen_sonic_cd_widescreen_gameplay.py; do not edit below this line)"
MARGIN = 53                      # the 16:9 margin: (426 - 320) / 2 columns. A sprite's X field is 9 bits (screen x up to 383), and 320 + 53 = 373 stays inside it.
LOAD_BASE = 0x200000             # a stage program file is loaded at the start of Word RAM
STAGE = re.compile(r"/R[1-8][1-3][A-D]__\.MMD;1")
DEMO = re.compile(r"/DEMO(11A|43C|82A)\.MMD;1")
SECOND_TEST_FILES = {"/R53C__.MMD;1", "/R53D__.MMD;1"}
DRAW_WINDOW = (32, "f276c88d4d5e2810993554f50e053c51b1b31ad1c3e45a902daf807cac73d45c")     # (length, SHA-256) of the draw routine's horizontal test
SECOND_WINDOW = (34, "8d3a5c1153d62502eee5a27ef343de6920618be12717a46bbf587aede4b8f504")   # of the second on-screen test


def user_data(cue):
    """The 2048-byte user data of the sectors of the single MODE1/2352 data track of `cue` (read on demand)."""
    cue = pathlib.Path(cue)
    name = re.search(r'FILE\s+"([^"]+)"\s+BINARY', cue.read_text(encoding="utf-8", errors="replace"))
    if not name: raise SystemExit("the CUE names no BINARY file")
    f = open(cue.parent / name.group(1), "rb")
    def read(lba, size):
        out = bytearray()
        while len(out) < size:
            f.seek(lba * 2352 + 16); block = f.read(2048)
            if len(block) != 2048: raise SystemExit("the disc image is truncated")
            out += block; lba += 1
        return bytes(out[:size])
    read.close = f.close
    return read


def iso_files(read):
    """{"/NAME;1": (lba, size)} of the ISO9660 volume's root directory."""
    pvd = read(16, 2048)
    if pvd[:6] != b"\x01CD001": raise SystemExit("no ISO9660 volume (a MODE1/2352 single-BIN image is expected)")
    lba, size = struct.unpack_from("<I", pvd, 156 + 2)[0], struct.unpack_from("<I", pvd, 156 + 10)[0]
    if size > 1 << 20: raise SystemExit("implausible root directory")
    d, out, at = read(lba, size), {}, 0
    while at < len(d):
        n = d[at]
        if n == 0: at = (at // 2048 + 1) * 2048; continue
        rec = d[at:at + n]; at += n
        if len(rec) < 34 or len(rec) < 33 + rec[32]: raise SystemExit("malformed directory record")
        if rec[25] & 2: continue
        out["/" + rec[33:33 + rec[32]].decode("ascii", "replace")] = (struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0])
    return out


def find_window(data, window, what):
    """The even offsets where a window of the given length and digest starts."""
    length, digest = window
    view = memoryview(data)
    hits = [o for o in range(0, len(data) - length + 1, 2) if hashlib.sha256(view[o:o + length]).hexdigest() == digest]
    if len(hits) != 1: raise SystemExit(f"{what}: expected exactly one match, found {len(hits)} (another disc revision?)")
    return hits[0]


def payloads(branch):
    return {"draw.code": bytes([0x67, branch, 0x70, MARGIN, 0xD0, 0x28]),   # beq.s; moveq #MARGIN,d0; add.b d16(a0),d0 (its operand stays on the disc)
            "onscreen-a.code": bytes([0x70, MARGIN]),                       # moveq #MARGIN,d0
            "onscreen-b.code": bytes([0xD0, 0x28])}                         # add.b d16(a0),d0


def edits(files, read):
    """([(payload, iso_file, offset, sha256 of the replaced bytes)], branch displacement) for a disc."""
    names = sorted(n for n in files if STAGE.fullmatch(n) or DEMO.fullmatch(n))
    stages, demos = sum(bool(STAGE.fullmatch(n)) for n in names), sum(bool(DEMO.fullmatch(n)) for n in names)
    if (stages, demos) != (70, 3): raise SystemExit(f"expected 70 stage files and 3 demo files, found {stages} and {demos} (another disc revision?)")
    out, branches = [], set()
    for name in names:
        lba, size = files[name]
        if size > 1 << 19: raise SystemExit(f"{name}: implausibly large")
        data = read(lba, size)
        at = find_window(data, DRAW_WINDOW, name)
        branches.add(data[at + 3])
        out.append(("draw.code", name, at, data[at:at + 6]))
        if name in SECOND_TEST_FILES:
            r = find_window(data, SECOND_WINDOW, name)
            out.append(("onscreen-a.code", name, r, data[r:r + 2]))
            out.append(("onscreen-b.code", name, r + 6, data[r + 6:r + 8]))
    if len(branches) != 1: raise SystemExit("the draw routine differs between files")
    return [(p, n, o, hashlib.sha256(b).hexdigest()) for p, n, o, b in out], branches.pop()


def generate(cue, project=PROJECT, header=None):
    read = user_data(cue)
    try: found, branch = edits(iso_files(read), read)
    finally: read.close()
    toml = (project / "mod.toml").read_text(encoding="utf-8") if header is None else header
    if MARKER not in toml: raise SystemExit("mod.toml has no generated-part marker")
    out = toml.split(MARKER)[0] + MARKER + "\n"
    content, files = payloads(branch), {}
    for payload, name, offset, digest in found:
        path = f"disc/{name[1:].split('.')[0].strip('_').lower()}-{payload}"   # one file per edit: the product refuses a payload path used twice
        files[path] = content[payload]
        out += (f'\n[[source]]\nkind = "disc-extent-edit"\npath = "{path}"\ntarget = 0\niso_file = "{name}"\nstart = {offset}\n'
                f'original_sha256 = "{digest}"\ncode_cpu = "main"\nload_address = "0x{LOAD_BASE + offset:06x}"\n')
    files["mod.toml"] = out.encode("utf-8")
    return files


def main(argv=None):
    ap = argparse.ArgumentParser(); ap.add_argument("--cue", required=True); ap.add_argument("--check", action="store_true"); a = ap.parse_args(argv)
    files = generate(a.cue)
    if a.check:
        bad = [n for n, b in files.items() if not (PROJECT / n).is_file() or (PROJECT / n).read_bytes() != b]
        bad += sorted(f"disc/{f.name}" for f in (PROJECT / "disc").glob("*.code") if f"disc/{f.name}" not in files)
        for n in bad: print("differs:", n, file=sys.stderr)
        print("ok" if not bad else f"{len(bad)} file(s) differ"); return 1 if bad else 0
    for stale in (PROJECT / "disc").glob("*.code"): stale.unlink()
    for n, b in files.items():
        (PROJECT / n).parent.mkdir(parents=True, exist_ok=True); (PROJECT / n).write_bytes(b)
    print(f"wrote {len(files)} files under {PROJECT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
