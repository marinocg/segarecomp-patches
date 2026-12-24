# Beyond Oasis (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product MK-1354-00, 3 MiB |
| Cartridge SHA-256 | `eb19bda4982366a2fd43d65ab8a7f9709d83a8cc902c14a682c088c16359c263` |
| Map | [`usa.map.json`](usa.map.json): 2,505 code starts |

It is independent of the [enhanced patch](../../../patches/genesis/beyond-oasis/enhanced/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 750.1 MB | 142.8 MB |
| **Map, with the patch** | **129.7 MB** | **16.8 MB** |

5.8 times less C and a 8.6 times smaller program, although the second build contains the patch as well. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through, the three routines of each of the game's map records among them. Routines nothing seems to call are listed too when they follow known code.
* Recorded play adds the addresses the running game jumps to: 72 runs over maps of every region, the opening and the menus. Those runs named 24,593 different addresses, all of them in the map build. A second tour then entered 119 maps one by one with the finished map; none stopped.
* At 4:3 the map build draws what the Compatibility build of the unpatched game draws: pictures from power-on into play, compared pixel for pixel.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
