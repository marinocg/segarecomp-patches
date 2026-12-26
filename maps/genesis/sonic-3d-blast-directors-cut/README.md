# Sonic 3D Blast Director's Cut (Director's Cut): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, Director's Cut, product FINAL, 4,191,682 bytes |
| Cartridge SHA-256 | `860b8615a2c09e565efa91716c130289dc13cc801c7aff278d581791c8005fa1` |
| Map | [`directors-cut.map.json`](directors-cut.map.json): 1,064 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/sonic-3d-blast-directors-cut/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 918.7 MB |
| **Map** | **86.5 MB** |

10.6 times less C, without a patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play in an emulator adds what the analysis missed: random play in all 22 stages, the special stage, the menus, the film and the story. The map covers every address the emulator executed.
* All 22 stages were then played by a script with the finished map and the patch, 9,000 frames each: 22 runs. None stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* The original game that the main menu offers and the level editor were started, not played through.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map directors-cut.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map directors-cut.map.json ...`.
