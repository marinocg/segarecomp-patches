# Mickey Mania (Sega CD, USA): recompilation map

An **experimental** [recompilation map](../../../docs/sega-cd-recompilation-maps.md) for segarecomp. It names files on your own disc that hold no code, so they are not compiled; it contains no part of the game.

| | |
|---|---|
| Disc | Mickey Mania - The Timeless Adventures of Mickey Mouse (USA) |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `4f049eaf5cce1b90f240382f3925b93743211f4d4e11e0d2a125c6907a5a83c6` |
| Map | [`usa.map.json`](usa.map.json) |

## What it covers

It lists 15 data files. Every other file compiles as it would without a map, so the built program is only about 2% smaller.

It was checked with automatic input: each of the 26 sections was started directly and played for a short while, and ended with the same picture and the same result with and without the map. No section was played to its end. Section 21 stops the program in both builds.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp sega-cd build --cue <disc> --firmware native --file-first auto --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`.
