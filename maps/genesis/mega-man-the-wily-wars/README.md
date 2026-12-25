# Mega Man: The Wily Wars (Europe): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, Europe, product T-12046-00, 2 MiB |
| Cartridge SHA-256 | `98f36274e4d73feefaba0e812024a6cecda2d864a2cbed7363b9d357f2e6a582` |
| Map | [`europe.map.json`](europe.map.json): 3,184 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/mega-man-the-wily-wars/widescreen/README.md), but the original image does not run in segarecomp by itself: use both together.

## What it saves

| Build, with the patch | Generated C | Program |
|---|---|---|
| Compatibility | 370.7 MB | 86.9 MB |
| **Map** | **76.7 MB** | **19.5 MB** |

4.8 times less C and a 4.5 times smaller program. Both contain the small tool that drove the measurements. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: every one of the fifty stages from its start, and 75 runs of random play at two widths, 50 of them with every weapon, with 43,801 different addresses.
* With the finished map and the patch, every stage was then played by a script twice more, with every weapon and other random input: 100 runs of 6,000 and 7,000 frames. None stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map europe.map.json ...`.
