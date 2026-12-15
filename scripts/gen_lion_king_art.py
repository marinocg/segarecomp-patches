#!/usr/bin/env python3
"""Builds The Lion King widescreen package's runtime art (assets/art.lkart) and its tables (src/art.h) from the retained artwork and local references.

  gen_lion_king_art.py --refs DIR [--package DIR] [--check]

Inputs:
  * the retained source artwork, <package>/artwork/source/*.png: the AI-generated extension regions only (see artwork/provenance.json);
  * --refs DIR: LOCAL original-game reference material that is never committed: per screen the frame's backdrop planes rendered without sprites (<task>.png) and a
    JSON file with the picture width, the backdrop colour index, the per-line 64-colour palettes and, for still screens, the recognition signature; the Stampede's
    three canyon images (stampede-phase<k>.png/.json); level 1's panorama canvas and its palette (level1-backdrop.png/.json). A maintainer produces them from an
    authorized local copy of the game (the private tooling that does so is not part of this repository).

Transformations (deterministic, documented in artwork/provenance.json):
  1. seam: within SEAM px of the picture edge each row is crossfaded from the picture's own edge, mirrored (original-game pixels), into the artwork;
  2. palette: every pixel becomes the index (palette line * 16 + colour) of the nearest colour of the reference frame's palette on that line (weighted RGB);
  3. the Stampede: a receding-wall model (vanishing point x 128, line 140; depth step 0.0018 per canyon image) builds a looping wall texture from the artwork and
     the game's own canyon wall just inside the picture edge (original-game samples), shifted by a third per phase, then steps 1 and 2 per phase;
  4. run-length coding into chunks of the LKA1 container (below), and the recognition tables of src/art.h.
LKA1: "LKA1", a big-endian u32 chunk count N, N x (u32 offset, u32 length) from the file start, then the chunks; a chunk is a strip of palette indices stored row by row
(left strips from the outer edge inward, right strips from the picture outward), run-length coded: a byte < 0x80 is one index, 0x80 + (n - 1) repeats the next index n times.
--check compares the outputs with the committed files instead of writing them. Needs numpy and Pillow."""
import argparse, json, os, pathlib, struct, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PACKAGE = ROOT / "patches/genesis/the-lion-king/widescreen"
SEAM = 12
STILLS = [("title", "title", 0, "title"), ("bug_toss", "bug-toss", 11, "bug-toss"), ("bug_hunt_1", "bug-hunt-1", 12, "bug-hunt-1"), ("bug_hunt_2", "bug-hunt-2", 13, "bug-hunt-2"),
          ("bug_hunt_3", "bug-hunt-3", 14, "bug-hunt-3"),
          ("title_cutscene", "title-cutscene", 0, "title")]   # C name, task (the references), level (0 = any), artwork name; the last is the title backdrop under the palette of the cutscene after level 1
PAL_ROWS = [12 + 24 * i for i in range(8)]   # the rows whose reference colours tell the stills that share a backdrop (and differ in palette) apart
STAMPEDE_SCROLL = [-256, -512, 0]   # plane A's horizontal scroll of canyon image k (the game keeps the three side by side in its 1024-pixel plane)
VX, VY, DS, STAMP_SIDE, STAMP_W, BLEND = 128.0, 140.0, 0.0018, 96, 256, 0.0006
PANO_W, PANO_EXT = 512, 128


def load(np, Image, path, alpha=False):
    img = Image.open(path)
    return np.array(img)[..., :3].astype(float) if alpha else np.array(img.convert("RGB")).astype(float)


def canvas(np, Image, art, name, width, side):
    """the artwork's extension regions placed on a canvas of the delivered size (the centre, never sampled, is empty)"""
    left, right = load(np, Image, art / f"{name}.left.png"), load(np, Image, art / f"{name}.right.png")
    c = np.zeros((left.shape[0], width + 2 * side, 3))
    c[:, :side] = left
    c[:, side + width:] = right
    return c


def quantize(np, rgb, pal):
    w = np.array([0.30, 0.59, 0.11]) * 3
    return ((((rgb[:, None, :] - pal[None, :, :]) ** 2) * w).sum(-1)).argmin(1)


def still(np, Image, art, refs, task, art_name):
    meta = json.load(open(refs / f"{task}.json"))
    w = meta["width"]; side = (448 - w) // 2
    bg = load(np, Image, refs / f"{task}.png")
    a = canvas(np, Image, art, art_name, w, side)
    pals = [np.array(p, float) for p in meta["palettes"]]
    back_idx = meta["back_index"]; back = pals[100][back_idx]
    left = np.zeros((224, side), np.uint8); right = np.zeros((224, side), np.uint8)
    for y in range(224):
        if not (bg[y] != back).any():
            left[y, :] = back_idx; right[y, :] = back_idx; continue
        for strip, sgn in ((left, -1), (right, 1)):
            row = np.zeros((side, 3))
            for k in range(side):
                x = side - 1 - k if sgn < 0 else side + w + k
                v = a[y, x]
                if k < SEAM:
                    mx = k if sgn < 0 else w - 1 - k
                    t = (k + 0.5) / SEAM
                    v = (1 - t) * bg[y, mx] + t * v
                row[k] = v
            idx = quantize(np, row, pals[y])
            strip[y, :] = idx[::-1] if sgn < 0 else idx
    ref = [(r, int(left[r, 0]), *(int(v) for v in pals[r][int(left[r, 0])])) for r in PAL_ROWS]   # row, index, the reference colour that index shows on that line
    return {"side": side, "width": w, "left": left, "right": right, "signature": meta["signature"], "pal": ref}


def stampede(np, Image, art, refs):
    imgs = [load(np, Image, refs / f"stampede-phase{k}.png") for k in range(3)]
    metas = [json.load(open(refs / f"stampede-phase{k}.json")) for k in range(3)]
    a = canvas(np, Image, art, "stampede", STAMP_W, STAMP_SIDE)
    p0 = imgs[0]
    s_hi, s_lo_paint, period = 1.0 / VX, 1.0 / (VX + STAMP_SIDE), 3 * DS

    def sample(img, x, y):
        return img[int(round(min(max(y, 26), 179))), int(round(min(max(x, 0), img.shape[1] - 1)))]

    def texture(side, s, h):
        s = s_hi - ((s_hi - s) % period)
        def paint(sv):
            d = 1.0 / sv; y = VY + h * d
            return sample(a, min(STAMP_SIDE - (d - VX), STAMP_SIDE - 1) if side < 0 else (STAMP_SIDE + STAMP_W + (d - VX)), y)   # the artwork's own columns only (the first left picture column is not artwork)
        def game(sv):
            d = 1.0 / (sv + period); y = VY + h * d
            return sample(p0, VX - d if side < 0 else VX + d, y)
        if s >= s_lo_paint + BLEND: return paint(s)
        if s < s_lo_paint: return game(s)
        t = (s - s_lo_paint) / BLEND
        return (1 - t) * game(s) + t * paint(s)

    phases = []
    for k in range(3):
        back_idx = metas[k]["back_index"]
        strips = []
        for side in (-1, 1):
            strip = np.zeros((224, STAMP_SIDE), np.uint8)
            for y in range(224):
                if y < 24 or y > 183:
                    strip[y, :] = back_idx; continue
                pal = np.array(metas[k]["palettes"][y], float)
                row = np.zeros((STAMP_SIDE, 3))
                for j in range(STAMP_SIDE):
                    x = -1 - j if side < 0 else STAMP_W + j
                    dd = (VX - x) if side < 0 else (x - VX)
                    c = texture(side, 1.0 / dd - k * DS, (y - VY) / dd)
                    if j < SEAM:
                        mx = j if side < 0 else STAMP_W - 1 - j
                        t = (j + 0.5) / SEAM
                        c = (1 - t) * imgs[k][y, mx] + t * c
                    row[j] = c
                idx = quantize(np, row, pal)
                strip[y, :] = idx[::-1] if side < 0 else idx
            strips.append(strip)
        phases.append(strips)
    return phases


def panorama(np, Image, art, refs):
    kit = load(np, Image, refs / "level1-backdrop.png", alpha=True)
    a = canvas(np, Image, art, "level1-backdrop", PANO_W, PANO_EXT)
    h = kit.shape[0]
    pal = np.array(json.load(open(refs / "level1-backdrop.json"))["palette"], float)
    left = np.zeros((h, PANO_EXT), np.uint8); right = np.zeros((h, PANO_EXT), np.uint8)
    for y in range(h):
        for strip, sgn in ((left, -1), (right, 1)):
            row = np.zeros((PANO_EXT, 3))
            for k in range(PANO_EXT):
                x = PANO_EXT - 1 - k if sgn < 0 else PANO_EXT + PANO_W + k
                v = a[y, x]
                if k < SEAM:
                    mx = PANO_EXT + k if sgn < 0 else PANO_EXT + PANO_W - 1 - k
                    t = (k + 0.5) / SEAM
                    v = (1 - t) * kit[y, mx] + t * v
                row[k] = v
            idx = quantize(np, row, pal)
            strip[y, :] = idx[::-1] if sgn < 0 else idx
    return left, right, h


def rle(seq):
    out, i = [], 0
    while i < len(seq):
        j = i
        while j < len(seq) and seq[j] == seq[i] and j - i < 128: j += 1
        n = j - i
        out += [0x7F + n, seq[i]] if n >= 2 else [seq[i]]
        i = j
    return out


def flat(strip):
    return [int(v) for row in strip for v in row]


def build(refs, art):
    import numpy as np
    from PIL import Image
    chunks = []
    def chunk(strip):
        chunks.append(bytes(rle(flat(strip)))); return len(chunks) - 1
    parts = ["/* GENERATED by scripts/gen_lion_king_art.py from the retained artwork (artwork/source, see artwork/provenance.json): do not edit.",
             " * The side strips themselves are the data asset assets/art.lkart (read at run time through SegaGenesisFeatures::asset, ABI minor 7): \"LKA1\", a big-endian",
             " * u32 chunk count N, N x (u32 offset, u32 length) from the file start, then the chunks. Each chunk is a strip run-length coded as CRAM indices (palette",
             " * line * 16 + colour): a byte below 0x80 is one index, a byte 0x80 + (n - 1) repeats the next index n times. Strips are stored row by row, left strip columns",
             " * from the outer edge inward, right strip columns from the picture outward. No game data: indices into the frame's own palette. */",
             "",
             "typedef struct LkArtSig { uint8_t plane, col, row; uint16_t word; } LkArtSig;",
             "typedef struct LkPalRef { uint8_t row, idx, r, g, b; } LkPalRef;   /* a palette line and index of the strip, and the colour the reference frame shows there */",
             "#define LK_PAL_REFS 8U",
             "/* left / right: chunk numbers. Stills that share a backdrop and differ in palette (the title and the cutscene after level 1) are told apart by pal: the one whose reference colours fit the frame's palette best is used. */",
             "typedef struct LkStill { uint8_t level; uint16_t width, side, rows; int16_t hscroll_a, vscroll_a; LkArtSig sig[16]; uint8_t left, right; LkPalRef pal[LK_PAL_REFS]; } LkStill;",
             ""]
    table = []
    for cname, task, level, art_name in STILLS:
        s = still(np, Image, art, refs, task, art_name)
        L, R = chunk(s["left"]), chunk(s["right"])
        sig = s["signature"]
        assert len(sig["cells"]) == 16, task
        cells = ", ".join(f"{{{p}U, {c}U, {r}U, 0x{w:04X}U}}" for p, c, r, w in sig["cells"])
        pal = ", ".join(f"{{{r}U, {i}U, {cr}U, {cg}U, {cb}U}}" for r, i, cr, cg, cb in s["pal"])
        table.append(f"  {{{level}U, {s['width']}U, {s['side']}U, 224U, {sig['hscroll_a']}, {sig['vscroll_a']}, {{{cells}}}, {L}U, {R}U, {{{pal}}}}},   /* {cname} */")
    parts += [f"#define LK_STILLS {len(table)}U", "static const LkStill k_stills[LK_STILLS] = {"] + table + ["};", ""]
    rows = [f"  {{{chunk(l)}U, {chunk(r)}U}}," for l, r in stampede(np, Image, art, refs)]
    parts += [f"#define LK_STAMP_SIDE {STAMP_SIDE}U  /* the Stampede's panels: 96 px beside its 256-pixel picture */",
              "typedef struct LkStrip { uint8_t left, right; } LkStrip;   /* chunk numbers */",
              "/* The Stampede loops three canyon images, kept side by side in plane A and shown by its horizontal scroll; phase k of the panels belongs to the image",
              " * shown at scroll k_stampede_scroll[k] (the walls slide toward the vanishing point by one third of the looping texture per image). */",
              "static const LkStrip k_stampede[3] = {"] + rows + ["};",
              "static const int32_t k_stampede_scroll[3] = {" + ", ".join(str(v) for v in STAMPEDE_SCROLL) + "};", ""]
    pl, pr, prow = panorama(np, Image, art, refs)
    parts += [f"#define LK_PANO1_L {chunk(pl)}U  /* chunk numbers of level 1's panorama strips */", f"#define LK_PANO1_R {chunk(pr)}U",
              f"#define LK_PANO_W {PANO_W}  /* the panorama's width in pixels (plane B x 0 .. W - 1) */",
              f"#define LK_PANO_EXT {PANO_EXT}  /* the strips' width: plane x -EXT .. -1 (left) and W .. W + EXT - 1 (right) */",
              f"#define LK_PANO_ROWS {prow}  /* plane B rows 0 .. ROWS - 1 (line + vertical scroll) */",
              f"#define LK_ART_CHUNKS {len(chunks)}U", '#define LK_ART_PATH "assets/art.lkart"', ""]
    head = b"LKA1" + struct.pack(">I", len(chunks))
    off, index, body = len(head) + 8 * len(chunks), b"", b""
    for c in chunks:
        index += struct.pack(">II", off + len(body), len(c)); body += c
    return head + index + body, "\n".join(parts) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--refs", required=True, type=pathlib.Path)
    ap.add_argument("--package", type=pathlib.Path, default=PACKAGE)
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    blob, header = build(a.refs, a.package / "artwork" / "source")
    targets = ((a.package / "assets" / "art.lkart", blob), (a.package / "src" / "art.h", header.encode()))
    if a.check:
        bad = [str(p.relative_to(a.package)) for p, data in targets if not p.is_file() or p.read_bytes() != data]
        print("art: identical" if not bad else "art: DIFFERS: " + ", ".join(bad))
        return 1 if bad else 0
    for p, data in targets:
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    print(f"art.lkart {len(blob)} bytes, art.h {len(header)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
