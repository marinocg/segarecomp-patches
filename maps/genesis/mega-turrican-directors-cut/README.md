# Mega Turrican - Director's Cut (World): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, World, product T-13086-00, 3 MiB |
| Cartridge SHA-256 | `f3be9ef778dbdcbcb7884ed98a8f6dae21fafbbe40f0368e52d9a2ca54722317` |
| Map | [`world-directors-cut.map.json`](world-directors-cut.map.json): 2127 code starts |

The [widescreen patch](../../../patches/genesis/mega-turrican-directors-cut/widescreen/README.md) is optional. **It needs a segarecomp newer than v0.14.0.** This cartridge uploads its sound driver only after a menu and writes copy routines into work memory; older versions stop there.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 377.9 MB |
| **Map** | **132.0 MB** |

2.9 times less C, both with the patch. The image holds the game twice, and both copies are code. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* The game was then played by a script, with the finished map and the widescreen patch: all seven stages, Score Attack and the screens around them. None of the runs stopped, and none reached an address that the map lacks.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world-directors-cut.map.json ...`.
