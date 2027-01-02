# Alien Storm (World): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, World, product 00001121-00, 512 KiB |
| Cartridge SHA-256 | `d96bec6f16889a9cc313a1eb9e31e12022547ff6c9cceb2129db9f4adf38357e` |
| Map | [`world.map.json`](world.map.json): 671 code starts |

The [widescreen patch](../../../patches/genesis/alien-storm/widescreen/README.md) is optional.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 156.6 MB |
| **Map** | **31.1 MB** |

5.0 times less C, both with the patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* The game was then played by a script, with the finished map and the widescreen patch: all eight missions, THE DUEL, the arena, a run into GAME OVER and the screens around them. None of the runs stopped, and none reached an address that the map lacks.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world.map.json ...`.
