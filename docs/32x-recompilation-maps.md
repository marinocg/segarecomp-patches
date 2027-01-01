# Recompilation maps for 32X cartridges

A **recompilation map** tells segarecomp where the code of one exact 32X cartridge lies, for the 68000, the two SH-2 and the sound processor. 32X games need one: the SH-2 code is copied into memory before it runs, and nothing in a cartridge says which bytes are code.

A map holds offsets, lengths, addresses and SHA-256 digests. It holds **no bytes of the game**, and it is not executable: segarecomp reads the code from your own cartridge image, checks the digest, and each generated SH-2 function compares what it runs with what was compiled. A wrong or incomplete map can stop a game, with the address of the missing code; it cannot make it run something else. The format is specified by the product: [32X recompilation map](https://github.com/marinocg/segarecomp/blob/main/docs/product/32x-recompilation-map.md).

## For players

Nothing to install. Add the cartridge (`.32x`, or a ZIP with one) to the segarecomp launcher and prepare it: the launcher looks beside the game file for a `*.map.json`, then in this list, by the digest of your image. From the command line:

```text
segarecomp 32x build --rom game.32x --map <name>.map.json --output out --runtime-dir <runtime> --cc cc
```

This needs a segarecomp build that includes 32X support (`segarecomp 32x`). No 32X boot ROM is needed.

## Layout

```text
maps/32x/index.json              generated: what the launcher reads
maps/32x/<game>/README.md        the exact cartridge digest, how far the game gets, and the limits
maps/32x/<game>/game.json        the same facts for tools
maps/32x/<game>/<name>.map.json  one map: one exact cartridge image
```

Published at `https://marinocg.github.io/segarecomp-patches/maps/32x/index.json` and `.../maps/32x/<map sha256>.json`. An index row holds `cartridge_sha256` (the identity), `map_sha256`, `size`, and `game`, `title` and `path` for people and tools.

Adding a map and the checks are the same as for [Genesis cartridges](genesis-recompilation-maps.md#adding-or-updating-a-map).
