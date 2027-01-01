# Recompilation maps for Saturn discs

Genesis cartridges and Sega CD discs have their own pages: [genesis-recompilation-maps.md](genesis-recompilation-maps.md), [sega-cd-recompilation-maps.md](sega-cd-recompilation-maps.md). So have 32X cartridges: [32x-recompilation-maps.md](32x-recompilation-maps.md). Checks, index and layout are the same.

A **recompilation map** tells segarecomp where a title's executable code lies on the player's own disc and in their own firmware, so that the title can be built ahead of time. Saturn titles need one: their code is spread over files that are loaded, moved and unpacked while the game runs, and nothing on the disc says which bytes are code.

A map holds paths, offsets, lengths, addresses and SHA-256 digests. It holds **no bytes of the game or of the firmware**, and it is not executable: segarecomp reads the code from the disc, checks every digest, admits every declared root itself, and each generated function compares its bytes before it runs. A wrong map can stop a game; it cannot make it run something else. The format is specified by the product: [recompilation map](https://github.com/marinocg/segarecomp/blob/main/docs/product/recompilation-map.md).

## For players

Nothing to install. Add the disc (`.chd`, `.cue` or `.iso`) to the segarecomp launcher and prepare it: the launcher looks the disc up here by the digest of its data track, checks the map's own digest, and asks once for the Saturn BIOS image the map names. To use a map by hand, save it beside the disc with a name ending in `.map.json`, or build from the command line:

```text
segarecomp saturn build --disc game.chd --firmware bios.bin --map <name>.map.json --output out --runtime-dir <runtime> --cc cc
```

This needs a segarecomp build that includes Saturn support (`segarecomp saturn`).

## Layout

```text
maps/<platform>/index.json              generated: what the launcher reads
maps/<platform>/<game>/README.md        the exact disc and firmware digests, coverage and limitations
maps/<platform>/<game>/game.json        the same facts for tools
maps/<platform>/<game>/<name>.map.json  one map: one disc with one firmware version
```

Published at `https://marinocg.github.io/segarecomp-patches/maps/<platform>/index.json` and `.../maps/<platform>/<map sha256>.json`. A map's URL names its digest, so a new version of a map is a new URL.

| Index field | Meaning |
|---|---|
| `format` | 1 |
| `platform` | `saturn` |
| `maps[].disc_sha256` | SHA-256 of the disc's data track as 2048-byte blocks: the same for CHD, CUE/BIN and ISO |
| `maps[].firmware_sha256` | SHA-256 of the firmware image the map is for |
| `maps[].map_sha256`, `size` | of the published document |
| `maps[].game`, `title`, `path` | for people and tools; never an identity |

## Adding or updating a map

1. Produce the map and prove it: `segarecomp saturn build` must succeed from the disc, the firmware and the map alone. A map that needs a memory dump of a running game is not accepted.
2. Write it in canonical form (compact JSON with one trailing newline).
3. State both digests, the coverage and what is known not to work in the game's `README.md` and `game.json`.
4. Run `python3 scripts/recomp_maps.py` and commit the regenerated index.

`scripts/recomp_maps.py --check` runs in CI. It refuses anything in a map that is not a number, a name or a digest, more than 64 literal words, a duplicate disc and firmware pair, and a stale index.
