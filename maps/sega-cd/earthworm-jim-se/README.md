# Earthworm Jim Special Edition (Sega CD, USA): recompilation map

An **experimental** [recompilation map](../../../docs/sega-cd-recompilation-maps.md) for segarecomp. It names files on your own disc that hold no code, so they are not compiled; it contains no part of the game.

| | |
|---|---|
| Disc | Earthworm Jim - Special Edition (USA) (RE), product T-125045 |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `61ace706fc987b24abc7d3fca11e5bf7538a87d26673bae048600bd71c386b10` |
| Map | [`usa.map.json`](usa.map.json) |

## What it covers

It lists 164 data files. Every other file compiles as it would without a map.

It was made and checked with automatic input: a game started on each of the 31 level entries and played for a short while. No level was played to its end.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp sega-cd build --cue <disc> --bios <bios> --file-first auto --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`.
