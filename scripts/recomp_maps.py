#!/usr/bin/env python3
"""Recompilation maps (maps/<platform>/<game>/): checks every map and generates the index the launcher reads.

  recomp_maps.py            write maps/<platform>/index.json
  recomp_maps.py --check    fail when a map is not acceptable or an index is stale

A map tells segarecomp where a title's executable code lies in the player's own copy. It holds names, numbers and SHA-256 digests, never bytes of the game. This checks
identity, canonical form and that property; the product's own strict parser and build are the authority on everything else. A map is independent of the patches of the
same game (patches/<platform>/<game>/): neither needs the other.

This module serves every console; a console is one row of PLATFORMS.
"""
import argparse, hashlib, json, pathlib, re, sys
from typing import NamedTuple

ROOT = pathlib.Path(__file__).resolve().parents[1]
# An instruction at the edge of the screen (`wide`): register, scale, and the dots of one step.
REGISTER, SCALE, STEP = re.compile(r"^r(?:[0-9]|1[0-5])$"), re.compile(r"^[+-][1-9][0-9]{0,6}$"), re.compile(r"^[1-9][0-9]{0,2}$")
LAYER = re.compile(r"[0-3]\Z")   # the scroll screen that shows a room
HEX64, NUMBER = re.compile(r"^[0-9a-f]{64}$"), re.compile(r"^0x(0|[1-9a-f][0-9a-f]{0,7})$")
SLUG = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")
ENVELOPE = {"format", "schema", "platform", "identity", "provenance", "sources", "code"}
FACTS = {"title", "product_code", "region", "evidence_tier", "status", "limitations"}
TIERS = {"synthetic-only", "maintainer-attested", "automated"}
TEXT_MEMBERS = {"id", "kind", "path", "source", "tool", "tool_version", "evidence", "format", "platform"}


class Platform(NamedTuple):
    identity: dict          # member of the map's `identity` -> field of the index row
    members: set = set()    # members beyond the envelope
    facts: set = set()      # facts beyond FACTS
    max_words: int = 0      # literal words one map may hold
    further: bool = False   # a map may name the further discs of its game


PLATFORMS = {
    "genesis": Platform({"cartridge": "cartridge_sha256"}),
    "saturn": Platform({"disc": "disc_sha256", "firmware": "firmware_sha256"}, {"stages", "derived", "sound", "dsp", "machine"}, {"firmware_label"}, 64, True),
    "sega-cd": Platform({"disc": "disc_sha256"}),
    "32x": Platform({"cartridge": "cartridge_sha256"}, {"main", "jumps", "sub", "sound"}, max_words=64),
    "dreamcast": Platform({"disc": "disc_sha256"}, {"main", "sound"}),
}


def canonical(document): return json.dumps(document, separators=(",", ":"), ensure_ascii=True) + "\n"


def render(index): return json.dumps(index, indent=2) + "\n"


def _strings(value, key=None):
    if isinstance(value, dict):
        for k, v in value.items(): yield from _strings(v, k)
    elif isinstance(value, list):
        for v in value: yield from _strings(v, key)
    else: yield key, value


def check_map(where, text, platform, errs):
    """The problems of one map document are appended to `errs`; returns the document or None."""
    p = PLATFORMS[platform]
    try: doc = json.loads(text)
    except ValueError: errs.append(f"{where}: not JSON"); return None
    if not isinstance(doc, dict) or doc.get("format") != "segarecomp-recompilation-map" or doc.get("schema") != 1:
        errs.append(f"{where}: not a schema 1 recompilation map"); return None
    if doc.get("platform") != platform: errs.append(f"{where}: platform differs from its directory"); return None
    if set(doc) - ENVELOPE - p.members: errs.append(f"{where}: unknown members {sorted(set(doc) - ENVELOPE - p.members)}")
    if text != canonical(doc): errs.append(f"{where}: not in canonical form (compact JSON, one trailing newline)")
    identity = doc.get("identity") if isinstance(doc.get("identity"), dict) else {}
    further = identity.get("discs", []) if p.further else []   # the other discs of one game, in order
    if set(identity) - ({"discs"} if p.further else set()) != set(p.identity) or not all(HEX64.match(str(identity[k])) for k in p.identity):
        errs.append(f"{where}: identity needs exactly the SHA-256 of: {', '.join(p.identity)}"); return None
    if "discs" in identity:
        known = [d.get("sha256") for d in further if isinstance(d, dict) and set(d) == {"sha256"}] if isinstance(further, list) else []
        if not 1 <= len(known) <= 7 or len(known) != len(further) or not all(HEX64.match(str(d)) for d in known) or len({identity["disc"], *known}) != len(known) + 1:
            errs.append(f"{where}: identity.discs needs one to seven further discs, each once"); return None
    words = 0
    for key, value in _strings(doc):   # nothing but names, numbers and digests: a map cannot carry content
        if key in ("words", "values", "value"): words += 1
        ok = isinstance(value, (bool, int)) or value is None or (isinstance(value, str) and (
            HEX64.match(value) if key == "sha256" or key in p.identity else REGISTER.match(value) if key == "register" else SCALE.match(value) if key == "scale" else STEP.match(value) if key == "per" else LAYER.match(value) if key == "layer" else len(value) <= 255 if key in TEXT_MEMBERS else NUMBER.match(value)))
        if not ok: errs.append(f"{where}: {key} holds something that is not a number, a name or a digest"); break
    if words > p.max_words: errs.append(f"{where}: {words} literal words (at most {p.max_words})")
    sources = doc.get("sources")
    if not isinstance(sources, list) or not all(isinstance(s, dict) and HEX64.match(str(s.get("sha256", ""))) for s in sources): errs.append(f"{where}: a source without a digest")
    return doc


def collect(root, errs):
    """{platform: index document} of every map under `root`/maps."""
    base, out = pathlib.Path(root) / "maps", {}
    if not base.is_dir(): return out
    for directory in sorted(base.iterdir()):
        name = directory.name
        if name not in PLATFORMS or not directory.is_dir(): errs.append(f"maps/{name}: unknown platform"); continue
        p, entries, seen = PLATFORMS[name], [], {}
        for game in sorted(directory.iterdir()):
            where = f"maps/{name}/{game.name}"
            if game.name == "index.json": continue
            if not game.is_dir() or not SLUG.match(game.name): errs.append(f"{where}: a game directory is a lowercase slug"); continue
            files = {f.name for f in game.iterdir()}
            maps = sorted(f for f in files if f.endswith(".map.json"))
            if files - set(maps) != {"README.md", "game.json"} or not maps: errs.append(f"{where}: expected README.md, game.json and at least one <name>.map.json"); continue
            try: facts = json.loads((game / "game.json").read_text(encoding="utf-8"))
            except ValueError: errs.append(f"{where}/game.json: not JSON"); continue
            if not isinstance(facts, dict) or set(facts) != FACTS | p.facts or facts["evidence_tier"] not in TIERS or not isinstance(facts["limitations"], list):
                errs.append(f"{where}/game.json: needs exactly {sorted(FACTS | p.facts)}"); continue
            readme = (game / "README.md").read_text(encoding="utf-8")
            for file in maps:
                data = (game / file).read_bytes()
                doc = check_map(f"{where}/{file}", data.decode("utf-8", "replace"), name, errs)
                if doc is None: continue
                key = tuple(doc["identity"][k] for k in p.identity)
                if key in seen: errs.append(f"{where}/{file}: same {' and '.join(p.identity)} as {seen[key]}")
                seen[key] = f"{where}/{file}"
                for digest in (*key, *(d["sha256"] for d in doc["identity"].get("discs", []))):
                    if digest not in readme: errs.append(f"{where}/README.md: does not state {digest}")
                entries.append({"game": game.name, "title": facts["title"], **dict(zip(p.identity.values(), key)), "map_sha256": hashlib.sha256(data).hexdigest(),
                                "size": len(data), "path": f"{where}/{file}"})
        out[name] = {"format": 1, "platform": name, "maps": entries}
    return out


def problems(root):
    """What `--check` reports: unacceptable maps and stale indexes."""
    errs, root = [], pathlib.Path(root)
    for platform, index in collect(root, errs).items():
        path = root / "maps" / platform / "index.json"
        if not path.is_file() or path.read_text(encoding="utf-8") != render(index): errs.append(f"maps/{platform}/index.json is stale: run scripts/recomp_maps.py")
    return errs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true"); ap.add_argument("--root", default=str(ROOT))
    a = ap.parse_args(argv)
    root = pathlib.Path(a.root)
    if not a.check:
        for platform, index in collect(root, []).items(): (root / "maps" / platform / "index.json").write_text(render(index), encoding="utf-8")
    errs = problems(root)
    for e in errs: print("ERROR", e)
    if not errs: print("recompilation maps: ok")
    return 1 if errs else 0


if __name__ == "__main__": sys.exit(main())
