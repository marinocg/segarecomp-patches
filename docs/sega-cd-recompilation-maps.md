# Recompilation maps for Sega CD discs

Saturn discs and Genesis cartridges have their own pages: [recompilation-maps.md](recompilation-maps.md), [genesis-recompilation-maps.md](genesis-recompilation-maps.md). Checks, index and layout are the same.

A Sega CD **recompilation map** names, by size and SHA-256, files on your disc and the ranges of each that hold code; a file listed without a range is data and is not compiled. It holds **no bytes of the game or of the BIOS**, and it never adds code: a file it does not name compiles as without it. The format is specified by the product: [Sega CD recompilation maps](https://github.com/marinocg/segarecomp/blob/main/docs/product/sega-cd-recompilation-map.md).

The launcher looks a disc up by the digest of its data track (`maps[].disc_sha256` in the index; there is no firmware field). A map is used by File-first builds only. This needs a segarecomp release with Sega CD recompilation maps.

To add one: prove that a build with the map behaves as a build without it on everything you can run, state what was not run, then run `python3 scripts/recomp_maps.py`.
