# QuackShot Starring Donald Duck (World, Rev A): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, World, Rev A, product 00004054-01, 512 KiB |
| Cartridge SHA-256 | `44c96f106b966d55131473ea6554522279953c73cf33e2ad34abc73f1bcc465d` |
| Map | [`world-rev-a.map.json`](world-rev-a.map.json): 1984 code starts |

The [widescreen patch](../../../patches/genesis/quackshot/widescreen/README.md) is optional. **It needs a segarecomp newer than v0.14.0.** This cartridge holds its program in two pieces that stand at addresses far apart, which older versions refuse.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 167.6 MB |
| **Map** | **35.6 MB** |

4.7 times less C, both with the patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* The game was then played by a script, with the finished map and the widescreen patch: all nine places and the screens around them. None of the runs stopped, and none reached an address that the map lacks.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world-rev-a.map.json ...`.
