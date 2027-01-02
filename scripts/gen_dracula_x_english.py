#!/usr/bin/env python3
"""Generates the disc edits (disc/*.bps and the generated part of mod.toml) of patches/saturn/akumajou-dracula-x/english from YOUR disc and the texts in its text/ folder.

  gen_dracula_x_english.py --disc <track>           (re)write disc/*.bps and the generated part of mod.toml
  gen_dracula_x_english.py --disc <track> --check   fail when the committed files differ from what this disc yields

<track> is the .cue of a single-BIN image, or the data track as 2048-byte sectors (the disc.track that `segarecomp saturn build` writes).

The disc is only read and nothing of it is stored: a text is found by its place or by the SHA-256 of the original, each edit records the digest of the file it changes, and each payload is a BPS1 delta that
keeps the unchanged bytes of the file and carries only the new ones.

How the game keeps its words, and what becomes of them:
- Dialogue is drawn in advance, as tiles and a map of them for each message (text/dialogue.txt). Both are drawn anew with the font of text/font.txt. A message keeps the number of places each line may fill,
  so the letters still appear in step with the voices.
- Messages, menus and the encyclopedia are Shift-JIS and a font of 16 x 16 dots. English letters are narrower than that, so each place of a line becomes a picture of its own, kept in the font in the place of a
  kanji that no text needs any more. There are two fonts: a full one on the disc, and a strip of a few kana and kanji that is always in memory ([small]).
- Names of things and enemies use the game's own small Latin letters (text/names.txt).
- Some words are part of pictures (menu pages, title pages). Their tiles are drawn anew and packed into exactly the room the original took.
No file changes its size, and no byte the recompilation map takes for code is touched (KEEP).
"""
import argparse, hashlib, pathlib, re, struct, sys, zlib

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from gen_sonic_cd_widescreen_gameplay import iso_files, user_data  # noqa: E402

PROJECT = pathlib.Path(__file__).resolve().parent.parent / "patches" / "saturn" / "akumajou-dracula-x" / "english"
MARKER = "# BEGIN GENERATED (scripts/gen_dracula_x_english.py; do not edit below this line)"

# Dialogue scenes: where GAME.PRG keeps the sizes of each message's tiles and of its map.
SCENES = {
    "S011": (0x1F810, 0x1F828), "S030": (0x1F9B8, 0x1F9CC), "S040": (0x1F880, 0x1F894), "S050": (0x1F8D0, 0x1F8EC), "S060": (0x1F8A8, 0x1F8BC), "S110": (0x1F908, 0x1F91C), "S140": (0x1F9A0, 0x1F9AC),
    "S160": (0x1F840, 0x1F858), "S190": (0x1F930, 0x1F968), "S302": (0x1F700, 0x1F71C), "S400": (0x1F9E0, 0x1F9E4), "S410": (0x1F9E8, 0x1FA08), "S430": (0x1FAB0, 0x1FAF4), "S440": (0x1FA28, 0x1FA6C),
    "SBO7": (0x1F698, 0x1F6CC), "SDRACULA": (0x1F798, 0x1F7D4), "SR14": (0x1F738, 0x1F768), "SWATA": (0x1F870, 0x1F878), "EVENT020": (0x1F5B0, 0x1F5C4), "EVENT070": (0x1F5D8, 0x1F638)}
FULL_FONT = (("KANJI.FON", 0), ("OYAJI.CHR", 0), ("TITLE.MAP", 0))
SMALL_FONT = (("ALUCARD.CHR", 0x2C800), ("RICHTER.CHR", 0x2C800), ("RICHTER2.CHR", 0x2C800), ("MARIA.CHR", 0x2C800), ("ITEM.CHR", 0xC800))
SMALL_TABLE = 0x43628            # 0.BIN: codes of the strip that are not kana, with their places
# The recompilation map takes these places inside texts for code: their bytes stay, and the text moves.
KEEP = {"GAME.PRG": (0x9BA, 0xAAE, 0xAEE, 0xB2C), "LIBRARY.PRG": (0x38F2, 0x8146, 0xC71A, 0x18A30), "MARIA.PRG": (0x1B426,), "RICHTER.PRG": (0x18ADA,), "RICHTER2.PRG": (0x18ADA,), "SUB.PRG": (0x2E8E,),
        "TITLE.PRG": (0x3ECA, 0x4232)}
CODE_IN_END = ("LIBRARY.PRG", 0x38E9, 0xA2)   # ... and here the last byte of a text, so its last letter needs a code that ends alike
# Messages that follow a parameter instead of being pointed at: file, digest of the original, its length.
INLINE = [(n, "5f544830214f9bf9", 20) for n in ("RSTAGE02.PRG", "RSTAGE03.PRG", "STAGE_02.PRG", "STAGE_03.PRG", "STAGE_06.PRG")] + [
    ("STAGE_09.PRG", "807e5e5150e7838b", 22), ("STAGE_09.PRG", "c2d51331639ea86c", 22)]
SPEAKERS = bytes.fromhex("060475700605aec00604757a")   # three addresses of the program behind the pointers to the names over the portraits
BASES = {"GAME.PRG": 0x6066000, "TITLE.PRG": 0x60A5000, "SUB.PRG": 0x60D6000, "0.BIN": 0x6004080, "ALUCARD.PRG": 0x60A5000, "RICHTER.PRG": 0x60A5000, "RICHTER2.PRG": 0x60A5000, "MARIA.PRG": 0x60A5000}
OVERLAY = 0x60DC000
LARGEST_PROGRAM = 400000
BLANK = 0x8140
SPACE, GAP = 3, 1


class Error(Exception):
    pass


class Disc:
    """The original files, and the edited copies of those that change."""

    def __init__(self, read):
        self.places = {name[1:].split(";")[0]: place for name, place in iso_files(read).items()}
        self.read, self.original, self.edited = read, {}, {}

    def file(self, name):
        if name not in self.original:
            if name not in self.places: raise Error(f"{name} is not on this disc")
            lba, size = self.places[name]
            if size > 1 << 24: raise Error(f"{name}: implausibly large")
            self.original[name] = self.read(lba, size)
        return self.original[name]

    def edit(self, name): return self.edited.setdefault(name, bytearray(self.file(name)))

    def programs(self): return [n for n in sorted(self.places) if (n.endswith(".PRG") or n == "0.BIN") and self.places[n][1] < LARGEST_PROGRAM]


# ---- letters

GLYPHS = {}


def load_font(path):
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.startswith("# ") and "font" in line: continue
        letter, top, rows = line[0], line[2:].split(" ")[0], line[2:].split(" ")[1]
        GLYPHS[letter] = (int(top), rows.split("/"))


def width(text): return sum(SPACE if c == " " else len(GLYPHS[c][1][0]) + GAP for c in text)


def draw(text, w=None, top=0, h=16):
    """Rows of 0 and 1; the text starts at x 0."""
    w = w or width(text)
    out, x = [[0] * w for _ in range(h)], 0
    for c in text:
        if c == " ": x += SPACE; continue
        first, rows = GLYPHS[c]
        for y, row in enumerate(rows):
            for i, dot in enumerate(row):
                if dot == "#" and x + i < w and top + first + y < h: out[top + first + y][x + i] = 1
        x += len(rows[0]) + GAP
    return out


def read_lines(path):
    """[(section, first word, the rest)] of a text file."""
    out, section = [], None
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line or line[0] == "#": continue
        if line[0] == "[": section = line[1:-1]; continue
        first, rest = line.split(" ", 1)
        out.append((section, first, rest))
    return out


# ---- dialogue

def dialogue_cells(text, count, indent):
    """`count` cells of 16 x 16 dots, each as four tiles of 4 bits a dot."""
    rows = [[0] * indent + row[:count * 16 - indent] for row in draw(text, count * 16, top=5)]
    out = []
    for i in range(count):
        cell = []
        for cy in (0, 8):
            for cx in (0, 8):
                tile = bytearray(32)
                for y in range(8):
                    for x in range(8):
                        if rows[cy + y][i * 16 + cx + x]: tile[y * 4 + (x >> 1)] |= 1 if x & 1 else 16
                cell.append(bytes(tile))
        out.append(cell)
    return out


def dialogue_tiles(cells):
    """(tiles, map) of a message: 32 cells a row; tile 0 is empty."""
    tiles, index = [bytes(32)], {bytes(32): 0}
    names = [[0] * 64 for _ in range(max(1, (len(cells) + 31) // 32) * 2)]
    for i, cell in enumerate(cells):
        for q, tile in enumerate(cell):
            if tile not in index: index[tile] = len(tiles); tiles.append(tile)
            names[i // 32 * 2 + (q >> 1)][i % 32 * 2 + (q & 1)] = index[tile]
    if len(tiles) > 1023: raise Error("too many tiles in a message")
    return b"".join(tiles), b"".join(struct.pack(">64H", *row) for row in names)


def build_dialogue(disc, path):
    scenes = {}
    for section, cells, rest in read_lines(path):
        scenes.setdefault(section, []).append(([int(x) for x in cells.split("+")], rest[2:].split(" / ")))
    if set(scenes) != set(SCENES): raise Error("text/dialogue.txt does not have exactly the scenes of the game")
    game, sizes = disc.file("GAME.PRG"), disc.edit("GAME.PRG")
    for scene, messages in scenes.items():
        tiles_at, maps_at = SCENES[scene]
        tiles_file, maps_file = (scene + ".001", scene + ".002") if scene.startswith("EVENT") else (scene + ".CHR", scene + ".PTN")
        room, map_sizes = len(disc.file(tiles_file)), struct.unpack_from(f">{len(messages)}I", game, maps_at)
        for most in (3, 2, 1, 0):   # dots that keep the text clear of the portrait, if the tiles leave room for it
            tiles, maps, lengths = b"", b"", []
            for (layout, lines), size in zip(messages, map_sizes):
                if len(layout) != len(lines): raise Error(f"{scene}: {lines}: {len(layout)} lines are needed")
                spare = min(count * 16 - width(line) for count, line in zip(layout, lines))
                if spare < 0: raise Error(f"{scene}: {lines}: too wide")
                cells = [c for count, line in zip(layout, lines) for c in dialogue_cells(line, count, min(most, spare))]
                t, m = dialogue_tiles(cells)
                if len(m) > size: raise Error(f"{scene}: {lines}: too many rows")
                tiles, maps = tiles + t, maps + m.ljust(size, b"\0")
                lengths.append(len(t))
            if len(tiles) <= room: break
        else: raise Error(f"{scene}: the tiles do not fit")
        disc.edit(tiles_file)[:len(tiles)] = tiles
        disc.edit(maps_file)[:len(maps)] = maps
        struct.pack_into(f">{len(lengths)}I", sizes, tiles_at, *lengths)


# ---- messages, names

def is_lead(byte): return 0x81 <= byte <= 0x9F or 0xE0 <= byte <= 0xEA


def sjis_at(data, at):
    """The bytes of a Shift-JIS text (1 is a line break) that ends with 0, or None."""
    k = at
    while k + 1 < len(data):
        if is_lead(data[k]) and 0x40 <= data[k + 1] <= 0xFC:
            try: data[k:k + 2].decode("shift_jis")
            except UnicodeDecodeError: return None
            k += 2
        elif data[k] == 1 and k > at: k += 1
        else: break
    return data[at:k] if k > at and k < len(data) and data[k] == 0 else None


def name_end(data, at, limit):
    """Where a name ends: FF, unless it puts an accent over the letter before."""
    while at < limit and not (data[at] == 0xFF and (at + 1 >= limit or data[at + 1] not in (0x9E, 0x9F))): at += 1
    return at


def slot_end(data, at, sjis):
    """The end of a text with its padding."""
    k = at
    if sjis:
        while data[k] or (k - at) & 1: k += 1 if data[k] == 1 else 2
    else: k = name_end(data, k, len(data))
    k += 1
    while k % 4 and data[k] in (0, 9): k += 1
    return k


def pointers(disc, name):
    """{place in the file: [places of pointers to it]}"""
    data, base, out = disc.file(name), BASES.get(name, OVERLAY), {}
    for o in range(0, len(data) - 3, 4):
        at = struct.unpack_from(">I", data, o)[0] - base
        if 0 <= at < len(data): out.setdefault(at, []).append(o)
    return out


def small_codes(disc):
    """[(code, place)] of the strip, without the figures."""
    out = [(c, 0x140 + (c - 0x829F) * 32) for c in range(0x829F, 0x82F2)]
    out += [(c, 0x140 + 94 * 32 + (c - 0x8340 - (c > 0x837F)) * 32) for c in range(0x8340, 0x8397) if c != 0x837F]
    data, at = disc.file("0.BIN"), SMALL_TABLE
    while True:
        code, place = struct.unpack_from(">HH", data, at)
        if not 0x8100 <= code < 0xEA00: return out
        if code != BLANK and not 0x824F <= code <= 0x8258: out.append((code, place))
        at += 4


def full_index(code):
    row, column = struct.pack(">H", code).decode("shift_jis").encode("euc_jp")
    return (row - 0xA1) * 94 + column - 0xA1


def full_codes():
    """The codes of the kanji."""
    for row in range(0xB0, 0xF4):
        for column in range(0xA1, 0xFF):
            try: yield struct.unpack(">H", bytes((row, column)).decode("euc_jp").encode("shift_jis"))[0]
            except UnicodeError: continue


class Cells:
    """Pictures of 16 x 16 dots and the codes they get."""

    def __init__(self, codes): self.free, self.codes = iter(codes), {bytes(32): BLANK}

    def code(self, picture):
        if picture not in self.codes:
            code = next(self.free, None)
            if code is None: raise Error("the font is full")
            self.codes[picture] = code
        return self.codes[picture]

    def line(self, text):
        count, out = (width(text) + 14) // 16, []
        rows = draw(text, count * 16, top=3)
        for i in range(count):
            picture = bytearray(32)
            for y in range(16):
                for x in range(16):
                    if rows[y][i * 16 + x]: picture[y * 2 + (x >> 3)] |= 0x80 >> (x & 7)
            out.append(self.code(bytes(picture)))
        return out

    def text(self, text):
        """The bytes of a text: "\\" breaks a line, " / " pads it to 16 places."""
        lines = []
        for line in text.split("\\"):
            parts, codes = line.split(" / "), []
            for j, part in enumerate(parts):
                c = self.line(part)
                if j < len(parts) - 1:
                    if len(c) > 16: raise Error(f"too wide: {part}")
                    c += [BLANK] * (16 - len(c))
                codes += c
            lines.append(b"".join(struct.pack(">H", c) for c in codes))
        return b"\1".join(lines) + b"\0"


class Texts:
    """Puts texts into the programs. One that does not fit, or stands where code is taken to be, moves to the room others left, and its pointers with it."""

    def __init__(self, disc):
        self.disc, self.room, self.late = disc, {n: [] for n in disc.places}, []
        self.packed = {n: pointers(disc, n) for n in ("GAME.PRG", "LIBRARY.PRG")}

    def put(self, name, at, new, sjis=True):
        end, keep = slot_end(self.disc.file(name), at, sjis), KEEP.get(name, ())
        if end - 2 in keep: end -= 2   # the filler before a function
        if any(at <= k < end for k in keep): self.late.append((name, at, new, at)); return
        if at in self.packed.get(name, ()): self.late.append((name, at, new, end)); return   # most of these move: they are packed anew
        if len(new) > end - at: self.late.append((name, at, new, end)); return
        self.disc.edit(name)[at:end] = new.ljust(end - at, b"\0")
        rest = (at + len(new) + 3) & ~3
        if end - rest >= 4 and at % 4 == 0: self.room[name].append([rest, end])

    def gather(self):
        for name, at, _, end in self.late:
            if end > at: self.room[name].append([at, end & ~3])
        for name, room in self.room.items():
            joined = []
            for a, e in sorted(room):
                if joined and a <= joined[-1][1]: joined[-1][1] = max(e, joined[-1][1])
                else: joined.append([a, e])
            self.room[name] = joined

    def place(self, name, new):
        room = min((r for r in self.room[name] if r[1] - r[0] >= len(new)), key=lambda r: r[1] - r[0], default=None)
        if not room: raise Error(f"{name}: no room for {len(new)} bytes")
        at = room[0]
        self.disc.edit(name)[at:at + len(new)] = new
        room[0] = (at + len(new) + 3) & ~3
        return at

    def settle(self):
        pointing = {}
        for name, at, new, _ in sorted(self.late, key=lambda x: -len(x[2])):
            if name not in pointing: pointing[name] = pointers(self.disc, name)
            if at not in pointing[name]: raise Error(f"{name}: {at:#x}: too long, and nothing points at it")
            to = BASES.get(name, OVERLAY) + self.place(name, new)
            for o in pointing[name][at]: struct.pack_into(">I", self.disc.edit(name), o, to)


def build_texts(disc, folder):
    strip = small_codes(disc)
    reserved = {c for c, _ in strip}   # these have their place in the full font as well
    full, small = Cells(c for c in full_codes() if c not in reserved), Cells(c for c, _ in strip)
    texts, copies, extra = Texts(disc), {}, []
    for file, name in (("game.txt", "GAME.PRG"), ("enemies.txt", "LIBRARY.PRG"), ("title.txt", "TITLE.PRG")):
        for section, place, text in read_lines(folder / file):
            at = int(place, 16)
            original = sjis_at(disc.file(name), at)
            if original is None: raise Error(f"{name}: {place}: there is no text here")
            # the title writes every line over the one of the text before
            if name == "TITLE.PRG": text += "\\ " * (original.count(b"\1") - text.count("\\"))
            cells = small if section == "small" else full
            new = cells.text(text)
            if (name, at) == CODE_IN_END[:2]:
                code = [c for c in full_codes() if c & 255 == CODE_IN_END[2] and c not in reserved][-1]
                extra.append((next(p for p, c in full.codes.items() if c == struct.unpack(">H", new[-3:-1])[0]), code))
                new = new[:-3] + struct.pack(">H", code) + b"\0"
            texts.put(name, at, new)
            copies[original] = (text, cells)
    messages = {digest: (text, small if section == "small" else full) for section, digest, text in read_lines(folder / "stages.txt")}
    names = {}
    for section, place, text in read_lines(folder / "names.txt"):
        name, at = section or "GAME.PRG", int(place, 16)
        data = disc.file(name)
        names[data[at:name_end(data, at, at + 44)]] = bytes(ord(c) - 0x20 for c in text) + b"\xff\0"
        if len(text) > (15 if name == "GAME.PRG" and at < 0x4370 else 26): raise Error(f"too long: {text}")
    for name in disc.programs():
        data = disc.file(name)
        for at in sorted(pointers(disc, name)):
            if at >= len(data) - 2: continue
            if at % 4 == 0:
                original = data[at:name_end(data, at, min(len(data), at + 44))]
                if original in names and (len(original) > 2 or name in texts.packed): texts.put(name, at, names[original], False); continue
            if name in ("GAME.PRG", "TITLE.PRG") or name == "LIBRARY.PRG" and 0xB40 <= at < 0x3A00: continue
            original = sjis_at(data, at)
            if not original or len(original) < 4: continue
            text, cells = messages.get(hashlib.sha256(original).hexdigest()[:16]) or copies.get(original) or (None, None)
            if text and disc.edit(name)[at:at + len(original)] == original: texts.put(name, at, cells.text(text))
    for name, digest, length in INLINE:
        data, found = disc.file(name), 0
        for run in re.finditer(rb"(?:[\x81-\x9f\xe0-\xea][\x40-\xfc]){5,}", data):
            for at in range(run.start(), run.start() + 4):
                if hashlib.sha256(data[at:at + length]).hexdigest()[:16] != digest: continue
                new = small.text(messages[digest][0])[:-1]
                if len(new) > length: raise Error(f"{name}: too long: {messages[digest][0]}")
                disc.edit(name)[at:at + length] = new + struct.pack(">H", BLANK) * ((length - len(new)) // 2)
                found += 1
        if not found: raise Error(f"{name}: a message is missing (another disc revision?)")
    texts.gather()
    build_speakers(disc, folder / "speakers.txt", texts)
    texts.settle()
    places = dict(strip)
    for picture, code in list(full.codes.items()) + extra + list(small.codes.items()):
        if code == BLANK: continue
        for name, at in FULL_FONT: put_cell(disc, name, at + full_index(code) * 32, picture)
    for picture, code in small.codes.items():
        if code == BLANK: continue
        for name, at in SMALL_FONT: put_cell(disc, name, at + places[code], picture)


def put_cell(disc, name, at, picture): disc.edit(name)[at:at + 32] = picture


def build_speakers(disc, path, texts):
    """The names over the portraits: two bytes a letter. They go to GAME.PRG, which stays in memory."""
    kept = {}
    for _, name, people in read_lines(path):
        people, data, edited = people.split(", "), disc.file(name), disc.edit(name)
        at = data.find(SPEAKERS)
        if at < 8: raise Error(f"{name}: no speakers (another disc revision?)")
        counts = struct.unpack_from(">I", data, at - 8)[0] - OVERLAY
        if not 4 <= counts < len(data) - 4: raise Error(f"{name}: no speakers (another disc revision?)")
        new = b"".join(bytes((0, ord(c) - 0x20)) for person in people for c in person)
        if new not in kept: kept[new] = BASES["GAME.PRG"] + texts.place("GAME.PRG", new)
        struct.pack_into(">I", edited, at - 4, kept[new])
        for k, person in enumerate(people): edited[counts + k] = edited[counts - 4 + k] = len(person)


# ---- pictures: LZSS with a ring of 1024 bytes, matches of 3 to 34, flags low bit first

RING_START = 0x3DE


def unpack(stream):
    """(bytes, groups of eight tokens); a group is (its place in the stream, in the bytes, [(place, length, source or None)])"""
    ring, r, out, groups, p = bytearray(1024), RING_START, bytearray(), [], 0
    while p < len(stream):
        flags, tokens = stream[p], []
        groups.append((p, len(out), tokens))
        p += 1
        for k in range(8):
            if p >= len(stream): break
            if flags >> k & 1: new, source = stream[p:p + 1], None; p += 1
            else:
                if p + 1 >= len(stream): raise Error("a packed picture ends early")
                q, length = stream[p] | (stream[p + 1] & 0x60) << 3, (stream[p + 1] & 31) + 3
                source, new, p = len(out) - ((len(out) - (q - RING_START) - 1 & 1023) + 1), None, p + 2
            tokens.append((len(out), 1 if new else length, source))
            for i in range(tokens[-1][1]):
                byte = new[0] if new else ring[q + i & 1023]
                out.append(byte)
                ring[r] = byte
                r = r + 1 & 1023
    return bytes(out), groups + [(p, len(out), [])]


def encode(data, start, end, size, last):
    """data[start:end] in exactly `size` bytes of whole groups, or None."""
    n = end - start
    longest, source = [0] * n, [0] * n
    for i in range(start, end):
        for p in range(max(0, i - 1000), i):
            if data[p] != data[i] or data[p:p + 3] != data[i:i + 3]: continue
            m = 3
            while m < 34 and i + m < end and data[p + m] == data[i + m]: m += 1
            if i + m <= end and m > longest[i - start]: longest[i - start], source[i - start] = m, p
    cost, take = [0] * (n + 1), [1] * n
    for i in range(n - 1, -1, -1):
        cost[i] = 9 + cost[i + 1]
        for m in range(3, longest[i] + 1):
            if 17 + cost[i + m] < cost[i]: cost[i], take[i] = 17 + cost[i + m], m
    tokens, i = [], 0
    while i < n: tokens.append((i, take[i])); i += take[i]
    payload = sum(1 if m == 1 else 2 for _, m in tokens)
    if payload + (len(tokens) + 7) // 8 > size: return None
    # Written longer on purpose: a match as its bytes, or with its last byte apart. Which of them make whole groups of that size?
    reach = {(payload, len(tokens)): ()}
    def hit(): return next((w for (x, y), w in reach.items() if x + (y + 7) // 8 == size and (last or y % 8 == 0)), None)
    found = hit()
    for i, m in tokens:
        if found is not None: break
        if m == 1: continue
        for (x, y), ways in list(reach.items()):
            for dx, dy, apart in ((m - 2, m - 1, False), (1, 1, True)):
                key = (x + dx, y + dy)
                if (m > 3 or not apart) and key[0] + (key[1] + 7) // 8 <= size and key not in reach and len(reach) < 60000: reach[key] = ways + ((i, m, apart),)
        found = hit()
    if found is None: return None
    for i, m, apart in found:
        if apart: take[i], take[i + m - 1] = m - 1, 1
        else: take[i:i + m] = [1] * m
    out, i = bytearray(), 0
    while i < n:
        flags, group = 0, bytearray()
        for k in range(8):
            if i >= n: break
            if take[i] == 1: flags |= 1 << k; group.append(data[start + i])
            else: q = source[i] + RING_START & 1023; group += bytes((q & 255, q >> 3 & 0x60 | take[i] - 3))
            i += take[i]
        out += bytes((flags,)) + group
    return bytes(out)


def repack(stream, new):
    """`stream`, changed to give `new`. Groups that still give what they should stay as they are, in their places."""
    old, groups = unpack(stream)
    if len(old) != len(new): raise Error("a picture changed its size")
    def good(group): return all(new[o:o + m] == old[o:o + m] and (q is None or q < 0 or all(new[q + k] == new[o + k] for k in range(m))) for o, m, q in group[2])
    bad, out, i = [not good(g) for g in groups[:-1]], bytearray(stream), 0
    while i < len(bad):
        if not bad[i]: i += 1; continue
        low = high = i
        while high < len(bad) and bad[high]: high += 1
        while True:
            packed = encode(new, groups[low][1], groups[high][1], groups[high][0] - groups[low][0], high == len(bad))
            if packed is not None: break
            if high < len(bad):   # more room: the next good groups as well
                high += 1
                while high < len(bad) and bad[high - 1] and bad[high]: high += 1
            elif low > 0: low -= 1
            else: raise Error("a picture does not fit its place")
        out[groups[low][0]:groups[high][0]] = packed
        i = high
    if unpack(bytes(out))[0] != new: raise Error("a picture was packed wrongly")
    return bytes(out)


def dot_place(x, y, size): return (y >> 3) * 64 * (size > 8) + (x >> 3) * 32 + (y & 7) * 4 + (x & 7) // 2


def tile_rows(tiles, index, size):
    at = index * size * size // 2
    return [[tiles[at + dot_place(x, y, size)] >> (0 if x & 1 else 4) & 15 for x in range(size)] for y in range(size)]


def tile_bytes(rows, size):
    out = bytearray(size * size // 2)
    for y in range(size):
        for x in range(size): out[dot_place(x, y, size)] |= rows[y][x] << (0 if x & 1 else 4)
    return bytes(out)


def flipped(rows, across, down):
    rows = rows[::-1] if down else rows
    return [r[::-1] for r in rows] if across else rows


class Screen:
    """A picture of cells of `size` dots, `columns` in a row, made of names of tiles."""

    def __init__(self, tiles, names, columns, size):
        self.names, self.columns, self.size = list(names), columns, size
        self.rows = [bytearray(columns * size) for _ in range(len(self.names) // columns * size)]
        for i, name in enumerate(self.names):
            if ((name & 0x3FF) + 1) * size * size // 2 > len(tiles): continue
            for y, row in enumerate(flipped(tile_rows(tiles, name & 0x3FF, size), name & 0x400, name & 0x800)):
                self.rows[i // columns * size + y][i % columns * size:(i % columns + 1) * size] = bytes(row)
        self.before = [bytes(r) for r in self.rows]

    def cell(self, rows, i):
        x, y = i % self.columns * self.size, i // self.columns * self.size
        return [list(r[x:x + self.size]) for r in rows[y:y + self.size]]

    def wipe(self, x, y, w, h):
        for row in self.rows[y:y + h]: row[x:x + w] = bytes(w)

    def copy(self, x, y, w, h, to_x, to_y):
        for i in range(h): self.rows[to_y + i][to_x:to_x + w] = self.rows[y + i][x:x + w]

    def text(self, text, x, y, kx=1, ky=1, middle=None, right=None, gap=0):
        letters = [draw(c) for c in text] if gap else [draw(text)]
        rows = [sum((r[i] + [0] * gap for r in letters), []) for i in range(16)]
        if middle is not None: x = middle - len(rows[0]) * kx // 2
        if right is not None: x = right - len(rows[0]) * kx
        for i, row in enumerate(rows):
            for j, dot in enumerate(row):
                if dot:
                    for a in range(ky): self.rows[y + i * ky + a][x + j * kx:x + (j + 1) * kx] = b"\1" * kx


def retile(tiles, screens):
    """The tiles of changed cells go where no screen needs one any more."""
    size, tiles = screens[0].size, bytearray(tiles)
    length = size * size // 2
    changed = [(s, i) for s in screens for i in range(len(s.names)) if s.cell(s.rows, i) != s.cell(s.before, i)]
    which = {(id(s), i) for s, i in changed}
    used = {name & 0x3FF for s in screens for name in s.names}
    keep = {name & 0x3FF for s in screens for i, name in enumerate(s.names) if (id(s), i) not in which}
    have = {}
    def know(rows, tile):
        for f in range(4): have.setdefault(tile_bytes(flipped(rows, f & 1, f & 2), size), tile | f << 10)
    for tile in sorted(keep):
        if (tile + 1) * length <= len(tiles): know(tile_rows(tiles, tile, size), tile)
    free = iter(sorted(t for t in used - keep if (t + 1) * length <= len(tiles)))
    for screen, i in changed:
        rows = screen.cell(screen.rows, i)
        picture = tile_bytes(rows, size)
        if picture not in have:
            tile = next(free, None)
            if tile is None: raise Error("no free tiles")
            tiles[tile * length:(tile + 1) * length] = picture
            know(rows, tile)
        screen.names[i] = screen.names[i] & 0xF000 | have[picture]
    return bytes(tiles)


def unpacked(data, place): return unpack(bytes(data[place[0]:sum(place)]))[0]


def pack_back(data, place, new): data[place[0]:sum(place)] = repack(bytes(data[place[0]:sum(place)]), new)


def build_menu(disc):
    """The pages of the menu, which have twice the usual dots each way. Places are (start, length) of packed tiles and maps."""
    data = disc.edit("SUB_DISP.MAP")

    def page(tiles_at, map_at, paint):
        tiles, names = unpacked(data, tiles_at), unpacked(data, map_at)
        w, h = struct.unpack_from(">HH", names)
        screen = Screen(tiles, struct.unpack_from(f">{w * h}H", names, 4), w, 16)
        paint(screen)
        pack_back(data, tiles_at, retile(tiles, [screen]))
        pack_back(data, map_at, names[:4] + struct.pack(f">{w * h}H", *screen.names) + names[4 + 2 * w * h:])

    def main(s):
        s.wipe(274, 202, 117, 165)
        for i, text in enumerate(("Equip", "Skills", "Relics", "System", "Familiars")): s.text(text, 0, 206 + 34 * i, 2, 2, middle=332)
        for text, y in (("Attack", 178), ("Defense", 224)): s.wipe(440, y, 80, 32); s.text(text, 442, y + 5, 2, 2)

    def system(s):
        for i, text in enumerate(("Buttons", "Cape lining", "Cape color", "Window color", "Time attack")): s.wipe(70, 120 + 48 * i, 122, 20); s.text(text, 72, 124 + 48 * i, 2)

    def familiars(s):
        s.wipe(246, 72, 178, 36)
        s.text("Familiars", 0, 76, 2, 2, middle=334)
        for text, y in (("Bat", 136), ("Half-Fairy", 232), ("Sword", 328)): s.wipe(100, y, 80, 18); s.text(text, 0, y + 3, 2, right=178)
        for text, y in (("Ghost", 136), ("Devil", 216), ("Fairy", 296), ("Nose Devil", 376)): s.wipe(398, y, 90, 18); s.text(text, 0, y + 3, 2, right=490)
        for y in (296, 376):   # the last two have no figures of their own yet
            for dy in (0, 32): s.wipe(494, y + dy, 90, 18); s.copy(494, 136 + dy, 90, 18, 494, y + dy)

    page((0xE600, 0x1093), (0xF6B7, 0x27A), main)
    page((0xF931, 0x474), (0xFDA5, 0x130), system)
    page((0xFED5, 0x909), (0x107DE, 0x1D1), familiars)


TITLE_TILES = (0x624CC, 0x4D46)
TITLE_MAPS = (0x3CFC0, 0x3E3C0, 0x3F7C0, 0x40BC0)   # two screens of 40 x 32 names each


def build_title(disc):
    data = disc.edit("TITLE.MAP")
    tiles = unpacked(data, TITLE_TILES)
    screens = [Screen(tiles, struct.unpack_from(">2560H", data, at), 40, 8) for at in TITLE_MAPS]

    def legend(text, dx, w, h, places):
        for k, x, y in places:
            screens[k].wipe(x + dx, y, w, h)
            screens[k].text(text, x + dx + 2 + 3 * (dx < 0), y + h // 2 - 5)
    select = [(0, 74, 207), (0, 74, 463), (1, 242, 39), (1, 242, 295), (2, 74, 463), (3, 66, 189), (3, 74, 463)]
    legend("Select", -7, 38, 17, select)
    for k, x, y in select: screens[k].wipe(x - 8, y + 10, 5, 7)   # a stroke under the dots
    legend("OK", 17, 36, 17, [(0, 155, 207), (0, 155, 463), (1, 227, 87), (1, 227, 343), (2, 155, 463), (3, 67, 207), (3, 155, 463)])
    legend("Cancel", 2, 35, 17, [(0, 251, 207), (0, 251, 463), (1, 235, 71), (1, 235, 327), (2, 251, 463), (3, 251, 463)])
    legend("Enter", 0, 35, 16, [(1, 260, 55), (1, 260, 311)])
    for s in (screens[0], screens[2], screens[3]):
        s.wipe(32, 336, 80, 16); s.text("System RAM", 0, 338, middle=72, gap=1)
        s.wipe(161, 336, 125, 16); s.text("Cartridge RAM", 0, 338, middle=224, gap=2)
    s = screens[2]
    s.wipe(24, 78, 31, 14); s.text("System", 0, 82, middle=39)
    s.wipe(78, 66, 36, 28); s.text("Cartridge", 0, 82, middle=95)
    for text, x in (("Select", 70), ("OK", 173), ("Cancel", 254)): s.wipe(x, 216, 33, 16); s.text(text, x + 2, 219)
    pack_back(data, TITLE_TILES, retile(tiles, screens))
    for at, s in zip(TITLE_MAPS, screens): struct.pack_into(">2560H", data, at, *s.names)


# ---- output

def bps(old, new):
    """A BPS1 delta of equal lengths: every unchanged byte is a reference to the original."""
    def number(n):
        out = bytearray()
        while True:
            x, n = n & 127, n >> 7
            if not n: return bytes(out) + bytes((x | 128,))
            out.append(x)
            n -= 1
    out, i, n = bytearray(b"BPS1" + number(len(old)) + number(len(new)) + number(0)), 0, len(old)
    while i < n:
        j, same = i, old[i] == new[i]
        while j < n and (old[j] == new[j]) == same: j += 1
        out += number((j - i - 1) << 2 | (not same))
        if not same: out += new[i:j]
        i = j
    out += struct.pack("<II", zlib.crc32(old), zlib.crc32(new))
    return bytes(out + struct.pack("<I", zlib.crc32(out)))


def generate(read, project=PROJECT):
    """{path: contents} of everything generated."""
    load_font(project / "text" / "font.txt")
    disc = Disc(read)
    build_dialogue(disc, project / "text" / "dialogue.txt")
    build_texts(disc, project / "text")
    build_menu(disc)
    build_title(disc)
    toml = (project / "mod.toml").read_text(encoding="utf-8")
    if MARKER not in toml: raise Error("mod.toml has no generated-part marker")
    out, files = toml.split(MARKER)[0] + MARKER + "\n", {}
    for name in sorted(disc.edited):
        old, new = disc.file(name), bytes(disc.edited[name])
        if old == new: continue
        if len(old) != len(new): raise Error(f"{name} changed its size")
        path = f"disc/{name.lower().replace('.', '-').replace('_', '-')}.bps"
        files[path] = bps(old, new)
        out += (f'\n[[source]]\nkind = "disc-extent-edit"\npath = "{path}"\ntarget = 0\niso_file = "/{name};1"\nstart = 0\nlength = {len(old)}\n'
                f'original_sha256 = "{hashlib.sha256(old).hexdigest()}"\nreplacement = "bps"\n')
    files["mod.toml"] = out.encode("utf-8")
    return files


def sectors(path):
    """Reads user data from a CUE or from a track of 2048-byte sectors."""
    if path.suffix.lower() == ".cue": return user_data(path)
    file = open(path, "rb")

    def read(lba, size):
        file.seek(lba * 2048)
        data = file.read(size)
        if len(data) != size: raise Error("the track is truncated")
        return data
    return read


def main(argv=None):
    a = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    a.add_argument("--disc", type=pathlib.Path, required=True)
    a.add_argument("--check", action="store_true")
    a = a.parse_args(argv)
    try: files = generate(sectors(a.disc))
    except Error as e: raise SystemExit(f"error: {e}")
    kept = {p.relative_to(PROJECT).as_posix() for p in (PROJECT / "disc").glob("*.bps")}
    stale = sorted(kept - set(files))
    if a.check:
        wrong = stale + [p for p, b in files.items() if not (PROJECT / p).is_file() or (PROJECT / p).read_bytes() != b]
        if wrong: raise SystemExit("these files differ from what the disc yields: " + ", ".join(wrong))
        print(f"{len(files) - 1} edits are up to date")
        return
    (PROJECT / "disc").mkdir(exist_ok=True)
    for p in stale: (PROJECT / p).unlink()
    for p, b in files.items(): (PROJECT / p).write_bytes(b)
    print(f"{len(files) - 1} files of the disc, {sum(map(len, files.values()))} bytes of edits")


if __name__ == "__main__":
    main()
