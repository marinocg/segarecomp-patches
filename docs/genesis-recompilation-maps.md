# Recompilation maps for Genesis cartridges

A **recompilation map** tells segarecomp where the code of one exact cartridge starts. Without one, segarecomp's Compatibility mode has to compile every place in the cartridge that *could* be code, graphics and music included, because a cartridge does not say which bytes are instructions.

A map holds offsets and SHA-256 digests. It holds **no bytes of the game**, and it is not executable: segarecomp reads the code from your own cartridge image, checks the digest, checks that every listed offset is an instruction start, and follows the code from there itself. A map can only leave code out, never add or change any. If a game reaches code its map left out, the program stops with a named reason and the launcher starts the game again in Compatibility.

The format is specified by the product: [cartridge recompilation map](https://github.com/marinocg/segarecomp/blob/main/docs/product/cartridge-recompilation-map.md).

## Maps and patches are separate

| You have | You get |
|---|---|
| neither | the original game |
| a map | the original game, from a smaller program that is prepared faster |
| a patch | the patched game |
| both | the patched game, from a smaller program that is prepared faster |

One map serves the original game and every package of this repository for it. When a package changes the cartridge (ROM edits, guest code), segarecomp compares the original with the changed image and compiles what the package wrote besides the code the map names.

## For players

Nothing to install. In the segarecomp launcher, prepare the game in **Optimized** mode: the launcher looks beside the game file for a `*.map.json`, then in this list, by the digest of your cartridge image. **Game settings > Recompilation map** switches it off for one game, or looks again for a newer map. From the command line:

```text
segarecomp build --rom game.md --recompilation-map usa-europe.map.json --output out --runtime-dir <runtime> --cc cc
segarecomp mod set build <patch>.segapatch --rom game.md --recompilation-map usa-europe.map.json --out out ...
```

This needs a segarecomp build that knows `--recompilation-map`.

## Layout

```text
maps/genesis/index.json              generated: what the launcher reads
maps/genesis/<game>/README.md        the exact cartridge digest, how the map was made and checked, and its limits
maps/genesis/<game>/game.json        the same facts for tools
maps/genesis/<game>/<name>.map.json  one map: one exact cartridge image
```

Published at `https://marinocg.github.io/segarecomp-patches/maps/genesis/index.json` and `.../maps/genesis/<map sha256>.json`. A map's URL names its digest, so a new version of a map is a new URL. An index row holds `cartridge_sha256` (the identity), `map_sha256`, `size`, and `game`, `title` and `path` for people and tools.

## Adding or updating a map

1. Produce the map, and prove it: play the whole game, or drive every stage, with the program built from it, and compare it with the Compatibility program.
2. Write it in canonical form (compact JSON with one trailing newline).
3. State the cartridge digest, how it was checked and what was not in the game's `README.md` and `game.json`.
4. Run `python3 scripts/recomp_maps.py` and commit the regenerated index.

`scripts/recomp_maps.py --check` runs with `scripts/check_repo.py` in CI. It refuses anything in a map that is not a number, a name or a digest, a second map for the same cartridge, and a stale index. A new console is one row in that script.
