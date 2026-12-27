#!/usr/bin/env python3
"""Generates the disc code patches (disc/*.bps and the generated part of mod.toml) of patches/sega-cd/mickey-mania/widescreen from YOUR disc.

  gen_mickey_mania_widescreen.py --cue <disc.cue>           (re)write disc/*.bps and the generated part of mod.toml
  gen_mickey_mania_widescreen.py --cue <disc.cue> --check   fail when the committed files differ from what this disc yields

The disc is only read and nothing of it is stored: the screen tests are found by their instruction shapes, each edit records the digest of the range it replaces,
and each payload is a BPS1 delta that keeps the unchanged bytes of the range and carries only new immediate words.

What is patched, in every program of /COMPILED (27 files): the sprite emitters drop what lies outside the 320-pixel screen. Three horizontal tests move MARGIN pixels out
(camera offset, range and screen origin together, so positions do not change): the item loops, the object loop, and a single-sprite test.
The item loops add one origin to x and to y, so their y offset and y range move by the same amount, as does the player helper that reads their y offset.
"""
import argparse, hashlib, pathlib, re, struct, sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from gen_sonic_cd_widescreen_gameplay import make_bps, user_data  # noqa: E402

PROJECT = pathlib.Path(__file__).resolve().parent.parent / "patches" / "sega-cd" / "mickey-mania" / "widescreen"
MARKER = "# BEGIN GENERATED (scripts/gen_mickey_mania_widescreen.py; do not edit below this line)"
LOAD_BASE = 0xFF1000             # a program of /COMPILED is loaded here in work RAM
PROGRAM = re.compile(r"(MICMAIN|MMAIN[0-9]+)\.BIN;1")
PROGRAMS = 27
EDIT_RANGE, EDIT_WORDS = 4096, 24     # one edit: at most this many replaced bytes and new words
SHARED_ORIGIN = (32, 352, 96)
MARGIN = 54                      # one side of a 16:9 view: (426 - 320) / 2, rounded up
# (camera offset, range, origin) of a loop's horizontal test: `subi.w #offset,d4` ... `cmpa range` ... `move.w #origin,d6`
LOOPS = {(32, 352, 96): 80, (16, 336, 112): 27}
SINGLE = bytes.fromhex("06400080" "0c4001c0")   # addi.w #128,d0; cmpi.w #448,d0
SINGLES = 24
# The player helper called from the item loops: `subi.w #56,d1; sub.w d5,d1; addi.w #16 or #32,d1; cmpi.w #272,d1` reads their y offset without their origin.
PLAYER_Y = re.compile(rb"\x04\x41\x00\x38(?=\x92\x45\x06\x41\x00[\x10\x20]\x0c\x41\x01\x10)")
PLAYERS = 27


def sites(data):
    """[(offset of a word, new word)] in `data`, and the number of loops and single tests found."""
    out, loops, singles = [], {k: 0 for k in LOOPS}, 0
    for m in re.finditer(rb"\x04\x44(..)", data, re.S):
        o = m.start()
        if o & 1 or o < 24: continue
        before = data[o - 24:o]
        a4 = re.search(rb"(?:\x38\x7c|\x28\x7c\x00\x00)(..)", before, re.S)
        d6 = re.search(rb"\x3c\x3c(..)", before, re.S)
        if not a4 or not d6: continue
        key = tuple(struct.unpack(">H", x.group(1))[0] for x in (m, a4, d6))
        if key not in LOOPS: continue
        loops[key] += 1
        out += [(o - 24 + a4.start(1), key[1] + 2 * MARGIN), (o - 24 + d6.start(1), key[2] - MARGIN), (o + 2, key[0] + MARGIN)]
        if key == SHARED_ORIGIN:
            # this loop adds the one origin register to y as well: move the camera's y offset and the y range with it, so y positions and the bottom edge do not change
            a5 = re.search(rb"(?:\x3a\x7c|\x2a\x7c\x00\x00)\x01\x00", before, re.S)
            d5 = data.find(b"\x04\x45\x00\x20", o + 4, o + 16)
            if not a5 or d5 < 0: raise SystemExit("an item loop has an unexpected shape (another disc revision?)")
            out += [(o - 24 + a5.end() - 2, 256 + MARGIN), (d5 + 2, 32 + MARGIN)]
    at = data.find(SINGLE)
    while at >= 0:
        singles += 1; out.append((at + 6, 373 + 128)); at = data.find(SINGLE, at + 2)
    players = [m.start() for m in PLAYER_Y.finditer(data)]
    out += [(o + 2, 56 + MARGIN) for o in players]
    return sorted(out), loops, singles, len(players)


def clusters(words):
    """`words` split into edits within the repository's bounds: a short range and few new bytes each."""
    out = [[words[0]]]
    for o, v in words[1:]:
        if o + 2 - out[-1][0][0] > EDIT_RANGE or len(out[-1]) >= EDIT_WORDS: out.append([])
        out[-1].append((o, v))
    return out


def programs(read):
    """[(iso path, lba, size)] of the programs of /COMPILED."""
    pvd = read(16, 2048)
    if pvd[:6] != b"\x01CD001": raise SystemExit("no ISO9660 volume (a MODE1/2352 single-BIN image is expected)")
    def entries(lba, size):
        if size > 1 << 20: raise SystemExit("implausible directory")
        d, at = read(lba, size), 0
        while at < len(d):
            n = d[at]
            if n == 0: at = (at // 2048 + 1) * 2048; continue
            rec = d[at:at + n]; at += n
            if len(rec) < 34 or len(rec) < 33 + rec[32]: raise SystemExit("malformed directory record")
            yield rec[33:33 + rec[32]].decode("ascii", "replace"), rec[25] & 2, struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0]
    root = entries(struct.unpack_from("<I", pvd, 158)[0], struct.unpack_from("<I", pvd, 166)[0])
    compiled = [(lba, size) for name, is_dir, lba, size in root if is_dir and name == "COMPILED"]
    if len(compiled) != 1: raise SystemExit("no /COMPILED directory (another disc revision?)")
    return sorted((f"/COMPILED/{name}", lba, size) for name, is_dir, lba, size in entries(*compiled[0]) if not is_dir and PROGRAM.fullmatch(name))


def edits(read):
    """[(payload file name, payload, iso_file, offset, length, sha256 of the replaced range)] for a disc."""
    found = programs(read)
    if len(found) != PROGRAMS: raise SystemExit(f"expected {PROGRAMS} programs, found {len(found)} (another disc revision?)")
    out, loops, singles, players = [], {k: 0 for k in LOOPS}, 0, 0
    for name, lba, size in found:
        if size > 1 << 16: raise SystemExit(f"{name}: implausibly large")
        data = read(lba, size)
        words, l, s, p = sites(data)
        if not words: raise SystemExit(f"{name}: no screen test found (another disc revision?)")
        for k in l: loops[k] += l[k]
        singles += s; players += p
        stem = name.split('/')[-1].split('.')[0].lower()
        for n, group in enumerate(clusters(words)):
            start, length = group[0][0], group[-1][0] + 2 - group[0][0]
            original = data[start:start + length]
            payload = make_bps(original, [(o - start, struct.pack(">H", v)) for o, v in group])[0]
            out.append((f"disc/{stem}-{n + 1}.bps", payload, name, start, length, hashlib.sha256(original).hexdigest()))
    if loops != LOOPS or singles != SINGLES or players != PLAYERS: raise SystemExit(f"unexpected number of screen tests: {loops}, {singles}, {players} (another disc revision?)")
    return out


def generate(cue, project=PROJECT):
    read = user_data(cue)
    try: found = edits(read)
    finally: read.close()
    toml = (project / "mod.toml").read_text(encoding="utf-8")
    if MARKER not in toml: raise SystemExit("mod.toml has no generated-part marker")
    out = toml.split(MARKER)[0] + MARKER + "\n"
    files = {}
    for path, payload, name, start, length, digest in found:
        files[path] = payload
        out += (f'\n[[source]]\nkind = "disc-extent-edit"\npath = "{path}"\ntarget = 0\niso_file = "{name};1"\nstart = {start}\nlength = {length}\n'
                f'original_sha256 = "{digest}"\nreplacement = "bps"\ncode_cpu = "main"\nload_address = "0x{LOAD_BASE + start:06x}"\n').replace(";1;1", ";1")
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
