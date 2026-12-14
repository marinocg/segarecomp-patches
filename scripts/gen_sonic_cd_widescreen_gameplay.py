#!/usr/bin/env python3
"""Generates the disc code patches (disc/*.bps and the [[source]] entries of mod.toml) of patches/sega-cd/sonic-cd/widescreen-gameplay from YOUR disc,
and its provider (src/provider.c) from the presentation-only package's.

  gen_sonic_cd_widescreen_gameplay.py --cue <disc.cue>           (re)write disc/*.bps, the generated part of mod.toml and src/provider.c
  gen_sonic_cd_widescreen_gameplay.py --cue <disc.cue> --check   fail when the committed files differ from what this disc yields
  gen_sonic_cd_widescreen_gameplay.py --provider [--check]       the same for src/provider.c alone (no disc needed)

The provider is ../widescreen/src/provider.c with ONE line changed: SCD_OBJECT_COLUMNS becomes MARGIN, so no scenery is shown beyond the columns the patched game draws objects in.

The disc is only read. Nothing of it is stored: the routines are found by the SHA-256 of whole routine windows, each edit records the digest of the range it replaces,
and each payload is a BPS1 delta that keeps the range's unchanged bytes (SourceRead) and carries only new instruction bytes (the one value carried over is the branch
displacement of the shortened branch; the delta's footer also holds CRC-32s).

What is patched, in every stage program file (70 stage files; the 3 demo files are NOT patched, so recorded demos play the original game):
* The object draw routine culls an object when x + width < 0 or x - width >= 320 (screen x). Both limits move MARGIN pixels out, so objects within MARGIN pixels
  beside the picture are queued for drawing (and count as on screen for the game's own logic): `beq.w` becomes `beq.s` plus `moveq #MARGIN,d1`, `move.w d3,d1` becomes
  `add.w d3,d1` and `cmpi.w #320,d1` becomes `cmpi.w #320+MARGIN,d1`. Word arithmetic (no 8-bit overflow for any object width), same length, same cycle count.
* The sprite builder (all four flip variants) stored each piece's screen x with `andi.w #$1FF`, so a piece beyond the 9-bit X field (screen -128..383) reappeared on the
  other side. Each variant's `andi.w` becomes a call of a routine placed in an unused (unreachable) block just before it: a piece whose x does not fit the field keeps its full x
  word (the instructions after the call are the game's own) and gets its Y word rotated right by three bits, which puts it above or below the picture. Nothing is lost: the provider
  reads both coordinates back and draws such a piece where the view reaches it. In range, d0 and every condition code are as before. The decision uses the exact coordinate.
* Quartz Quadrant act 3 (two files) has a second, separate on-screen test (a projectile deletes itself when off screen): it is widened the same way.
"""
import argparse, hashlib, pathlib, re, struct, sys, zlib

PROJECT = pathlib.Path(__file__).resolve().parent.parent / "patches" / "sega-cd" / "sonic-cd" / "widescreen-gameplay"
MARKER = "# BEGIN GENERATED (scripts/gen_sonic_cd_widescreen_gameplay.py; do not edit below this line)"
MARGIN = 106                     # the widest one side of a 16:9 view gets: all 426 - 320 extension columns (the picture at the other edge, at a level's end)
BASE_PROVIDER = PROJECT.parent / "widescreen" / "src" / "provider.c"
VARIANT_LINE = "#define SCD_OBJECT_COLUMNS 0\n"   # in BASE_PROVIDER, exactly once
LOAD_BASE = 0x200000             # a stage program file is loaded at the start of Word RAM
STAGE = re.compile(r"/R[1-8][1-3][A-D]__\.MMD;1")
SECOND_TEST_FILES = {"/R53C__.MMD;1", "/R53D__.MMD;1"}
DRAW_WINDOW = (32, "f276c88d4d5e2810993554f50e053c51b1b31ad1c3e45a902daf807cac73d45c")     # (length, SHA-256) of the draw routine's horizontal test
SPRITE_WINDOW = (410, "b5b05045017b4b62277a5a497a2f3d822b53bfc4e2f255980fe93bd9856f9a82")   # the unused block before the sprite builder and all four of its variants
SECOND_WINDOW = (34, "8d3a5c1153d62502eee5a27ef343de6920618be12717a46bbf587aede4b8f504")   # of the second on-screen test
SPRITE_CAVE = 2                  # the unused block, within the sprite window: 24 bytes
SPRITE_SITES = (162, 240, 310, 394)   # the `andi.w #$1FF,d0` (4 bytes) of each variant, within the sprite window; its `bne; addq.w #1,d0; move.w d0,(a2)+` stay
# x in d0, the entry's Y word at -6(a2): `cmpi.w #$200,d0; bcs.s t; ror.w -6(a2)` x3; `t: tst.w d0; rts`. For x in [0, 512) d0 and the condition codes are those of `andi.w #$1FF,d0`;
# otherwise the Y word is rotated right by 3 (low 9 bits, all the VDP reads: above or below the picture for every Y in [-512, 768)) and d0 keeps the full coordinate, which the next instructions store.
CAVE = bytes.fromhex("0c400200" "650c" "e6eafffa" "e6eafffa" "e6eafffa" "4a40" "4e75")


def provider_variant(base):
    """The gameplay package's provider (bytes) from the presentation-only package's (bytes)."""
    line = VARIANT_LINE.encode()
    if base.count(line) != 1: raise SystemExit("the provider source has no single variant line")
    return base.replace(line, f"#define SCD_OBJECT_COLUMNS {MARGIN}\n".encode())


def draw_runs(branch):
    """New words of the horizontal test at its offsets: beq.s, moveq #MARGIN,d1; add.w d3,d1; the immediate of cmpi.w #320+MARGIN,d1."""
    return [(0, bytes([0x67, branch, 0x72, MARGIN])), (16, bytes([0xD2, 0x43])), (28, struct.pack(">H", 320 + MARGIN))]


def second_runs():
    """New words of the second test, relative to its `moveq #0,d1` (the second instruction of its window)."""
    return [(0, bytes([0x72, MARGIN])), (16, bytes([0xD2, 0x43])), (28, struct.pack(">H", 320 + MARGIN))]


def sprite_runs(cave, sites):
    """The cave at offset `cave` and, at each site offset, `bsr.w cave` over the 4-byte `andi.w`."""
    return [(cave, CAVE)] + [(s, b"\x61\x00" + struct.pack(">h", cave - (s + 2))) for s in sites]


def _number(v):
    out = bytearray()
    while True:
        x, v = v & 0x7F, v >> 7
        if v == 0: out.append(0x80 | x); return bytes(out)
        out.append(x); v -= 1


def make_bps(original, runs):
    """(BPS1 delta, patched bytes): `runs` = [(offset, new bytes)] in ascending order; everything else is kept (SourceRead)."""
    new = bytearray(original); body = bytearray(b"BPS1" + _number(len(original)) * 2 + _number(0)); at = 0
    for off, data in runs:
        if off < at or off + len(data) > len(original): raise ValueError("overlapping or out-of-range run")
        if off > at: body += _number((off - at - 1) << 2)
        body += _number(((len(data) - 1) << 2) | 1) + data
        new[off:off + len(data)] = data; at = off + len(data)
    if at < len(original): body += _number((len(original) - at - 1) << 2)
    body += struct.pack("<II", zlib.crc32(original), zlib.crc32(bytes(new)))
    return bytes(body) + struct.pack("<I", zlib.crc32(body)), bytes(new)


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


def edits(files, read):
    """[(payload file name, payload, iso_file, offset, length, sha256 of the replaced range)] for a disc."""
    names = sorted(n for n in files if STAGE.fullmatch(n))
    if len(names) != 70: raise SystemExit(f"expected 70 stage files, found {len(names)} (another disc revision?)")
    out, branches = [], set()
    for name in names:
        lba, size = files[name]
        if size > 1 << 19: raise SystemExit(f"{name}: implausibly large")
        data = read(lba, size)
        draw = find_window(data, DRAW_WINDOW, name)
        sprite = find_window(data, SPRITE_WINDOW, name)
        if data[draw] != 0x67 or data[draw + 1] or data[draw + 2] or not 0 < data[draw + 3] < 128: raise SystemExit(f"{name}: unexpected draw routine")
        if not draw + DRAW_WINDOW[0] <= sprite or sprite + SPRITE_SITES[-1] + 10 - draw > 4096: raise SystemExit(f"{name}: unexpected routine layout")
        branches.add(data[draw + 3])
        stem = name[1:].split(".")[0].strip("_").lower()
        cave = sprite + SPRITE_CAVE - draw
        length = sprite + SPRITE_SITES[-1] + 10 - draw   # the range up to the end of the last variant's store
        runs = draw_runs(data[draw + 3]) + sprite_runs(cave, [sprite + s - draw for s in SPRITE_SITES])
        original = data[draw:draw + length]
        out.append((f"disc/{stem}.bps", make_bps(original, runs)[0], name, draw, original))
        if name in SECOND_TEST_FILES:
            at = find_window(data, SECOND_WINDOW, name) + 2
            original = data[at:at + 30]
            out.append((f"disc/{stem}-onscreen.bps", make_bps(original, second_runs())[0], name, at, original))
    if len(branches) != 1: raise SystemExit("the draw routine differs between files")
    return [(path, payload, name, at, len(o), hashlib.sha256(o).hexdigest()) for path, payload, name, at, o in out]


def generate(cue, project=PROJECT, header=None):
    read = user_data(cue)
    try: found = edits(iso_files(read), read)
    finally: read.close()
    toml = (project / "mod.toml").read_text(encoding="utf-8") if header is None else header
    if MARKER not in toml: raise SystemExit("mod.toml has no generated-part marker")
    out = toml.split(MARKER)[0] + MARKER + "\n"
    files = {}
    for path, payload, name, start, length, digest in found:   # one file per edit: the product refuses a payload path used twice
        files[path] = payload
        out += (f'\n[[source]]\nkind = "disc-extent-edit"\npath = "{path}"\ntarget = 0\niso_file = "{name}"\nstart = {start}\nlength = {length}\n'
                f'original_sha256 = "{digest}"\nreplacement = "bps"\ncode_cpu = "main"\nload_address = "0x{LOAD_BASE + start:06x}"\n')
    files["mod.toml"] = out.encode("utf-8")
    files["src/provider.c"] = provider_variant(BASE_PROVIDER.read_bytes())
    return files


def main(argv=None):
    ap = argparse.ArgumentParser(); what = ap.add_mutually_exclusive_group(required=True); what.add_argument("--cue"); what.add_argument("--provider", action="store_true")
    ap.add_argument("--check", action="store_true"); a = ap.parse_args(argv)
    files = {"src/provider.c": provider_variant(BASE_PROVIDER.read_bytes())} if a.provider else generate(a.cue)
    if a.check:
        bad = [n for n, b in files.items() if not (PROJECT / n).is_file() or (PROJECT / n).read_bytes() != b]
        if a.cue: bad += sorted(f"disc/{f.name}" for f in (PROJECT / "disc").glob("*") if f"disc/{f.name}" not in files)
        for n in bad: print("differs:", n, file=sys.stderr)
        print("ok" if not bad else f"{len(bad)} file(s) differ"); return 1 if bad else 0
    if a.cue:
        for stale in (PROJECT / "disc").glob("*"): stale.unlink()
    for n, b in files.items():
        (PROJECT / n).parent.mkdir(parents=True, exist_ok=True); (PROJECT / n).write_bytes(b)
    print(f"wrote {len(files)} files under {PROJECT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
