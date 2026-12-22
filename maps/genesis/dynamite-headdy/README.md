# Dynamite Headdy (USA, Europe): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, Europe, product MK-1543-00, 2 MiB |
| Cartridge SHA-256 | `697af64f489935f9d2ca5f1b89b2467c042a0113edfbe913e354f4765ce221e0` |
| Map | [`usa-europe.map.json`](usa-europe.map.json): 7,194 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/dynamite-headdy/widescreen/README.md): use the map, the patch, both or neither.

Pending: the clean measurements and the picture comparison over all stage starts are still running.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through. Routines nothing seems to call are listed too when they follow known code.
* Recorded play names every address the running game jumps to: 60 runs over all 30 stage starts, with two input patterns, 30 runs with random input and three of the title, menus and demos. **All 31,919 recorded addresses are covered**, and none of them had to be added by hand.
* Pending: the clean measurements and the picture comparison over all stage starts are still running.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. A patch that rewrites the cartridge makes another image, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa-europe.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa-europe.map.json ...`.
