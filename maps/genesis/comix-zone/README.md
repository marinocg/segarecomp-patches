# Comix Zone (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product MK-1569-00, 2 MiB |
| Cartridge SHA-256 | `6b0b00905ee519bf5ad04d6ab598190a7c9c140fffbffb8ae0ed54eca2d1cdf0` |
| Map | [`usa.map.json`](usa.map.json): 1,804 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/comix-zone/widescreen/README.md), but the original image does not run in segarecomp by itself: use both together.

## What it saves

| Build, with the patch | Generated C | Program |
|---|---|---|
| Compatibility | 546.5 MB | 123.0 MB |
| **Map** | **53.3 MB** | **13.2 MB** |

10.3 times less C and a 9.4 times smaller program. Both contain the small tool that drove the measurements. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: every one of the 66 panels, and 12 runs of random play over all six pages at two widths, with 21,871 different addresses.
* With the finished map and the patch, every page was then played by a script twice more, with other random input: 12 runs of 11,000 frames. None stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
