# Streets of Rage 3 (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product MK-1539-00, 3 MiB |
| Cartridge SHA-256 | `c29f54a1f4aa65e5d2494b9e0b7da66a298fdc35e09e604acac315b5e9aaed7b` |
| Map | [`usa.map.json`](usa.map.json): 2,660 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/streets-of-rage-3/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 588.7 MB | 114.6 MB |
| **Map, with the patch** | **97.7 MB** | **17.4 MB** |

6.0 times less C and a 6.6 times smaller program, although the second build contains the patch as well. Both contain the small tool that drove the measurements. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: 98 recordings over all rounds with one and two players, the title, the menus and the story, with 39,108 different addresses.
* With the finished map and the patch, every round was then played by a script three more times, once with one player and twice with two: 24 runs of 9,000 to 12,000 frames. None stopped.
* At 4:3 the map build draws what the Compatibility build draws: pictures from the start of each round, compared pixel for pixel, without one difference.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
