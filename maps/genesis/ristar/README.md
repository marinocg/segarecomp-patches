# Ristar (USA, Europe, September 1994): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, Europe, September 1994, product MK-1555, 2 MiB |
| Cartridge SHA-256 | `1debdd6853a5630fb5602fbc2f5f03a4a929f833d00e072e733cac573414f05a` |
| Map | [`usa.map.json`](usa.map.json): 5,702 code starts |

**Use it with the [widescreen patch](../../../patches/genesis/ristar/widescreen/README.md).** With the segarecomp version tested, the game without the patch stops before the first stage, because the game runs a program from work memory. No map can change that; the patch does, at 4:3 too. A Compatibility build without the patch was tried too and stops at the same place.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 466.6 MB |
| **Map** | **106.4 MB** |

4.4 times less C, without a patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play in an emulator adds what the analysis missed: random play in all 21 stages, their ends, deaths and bosses, the title, the options, Continue and the credits. The map covers every address the emulator executed.
* The same places were then played by a script with the finished map and the patch. None of the runs stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game with the patch in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
