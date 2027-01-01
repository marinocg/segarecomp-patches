# Recompilation maps for Dreamcast discs

A **recompilation map** tells segarecomp what of one exact Dreamcast disc is code: the boot program for the SH-4, the places in it that nothing in the program names, the parts that it moves before it runs them, and the sound driver for the ARM7.

A map holds paths, offsets, lengths, addresses and SHA-256 digests. It holds **no bytes of the game**, and it is not executable: segarecomp reads the code from your own disc image, checks the digests, and the generated program compares what it runs with what was compiled. A wrong or incomplete map can stop a game, with the address of the missing code; it cannot make it run something else. The format is specified by the product: [Dreamcast recompilation map](https://github.com/marinocg/segarecomp/blob/main/docs/product/dreamcast-recompilation-map.md).

## For players

**Experimental.** In the launcher, add the disc (a `.chd`): it finds the map here by itself, builds the game and plays it. There is no memory card yet. The same by hand, with a program that takes scripted input and writes pictures and sound to files:

```text
segarecomp dreamcast build --disc game.chd --map <name>.map.json --output out --runtime-dir <runtime> --cc cc
out/program game.chd --instruction-budget 20000000000 --fields 3600 --picture 900:picture.ppm --sound out.wav
```

The disc has to be a GD-ROM image in CHD form. No firmware image is needed.

## Layout

```text
maps/dreamcast/index.json              generated
maps/dreamcast/<game>/README.md        the exact disc digest, how far the game gets, and the limits
maps/dreamcast/<game>/game.json        the same facts for tools
maps/dreamcast/<game>/<name>.map.json  one map: one exact disc
```

The identity `disc` is the SHA-256 of the first 16 blocks of the high-density area (the boot header) followed by the boot program, so it does not depend on how an image was compressed. `segarecomp dreamcast map-new --disc game.chd` prints it. An index row holds `disc_sha256` (the identity), `map_sha256`, `size`, and `game`, `title` and `path` for people and tools.

Adding a map and the checks are the same as for [Genesis cartridges](genesis-recompilation-maps.md#adding-or-updating-a-map).
