# Castle of Illusion starring Mickey Mouse (USA, Europe): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, Europe, product 00001015-00, 512 KiB |
| Cartridge SHA-256 | `2d535ff7eda650a64a9093ba6fabf8d5ac87801b898a76b591db41a1c8e47c4f` |
| Map | [`usa-europe.map.json`](usa-europe.map.json): 1,416 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/castle-of-illusion/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 181.7 MB | 42.1 MB |
| **Map, with the patch** | **30.4 MB** | **9.5 MB** |

6.0 times less C and a 4.4 times smaller program, although the second build contains the patch as well. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through. Routines nothing seems to call are listed too when they follow known code.
* Recorded play adds the addresses the running game jumps to: 86 runs over all 28 stages and bonus rooms, the title, the options, the story and the hall. Those runs named 12,964 different addresses, all of them in the map build; none stopped.
* At 4:3 the map build draws what the Compatibility build of the unpatched game draws: pictures from power-on into play, compared pixel for pixel.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa-europe.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa-europe.map.json ...`.
