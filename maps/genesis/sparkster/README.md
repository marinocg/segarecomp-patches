# Sparkster (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product T-95166, 1 MiB |
| Cartridge SHA-256 | `294a86923ca3aaeabcd8edcf27e428b7ace30d6774937e6db83563d80932b654` |
| Map | [`usa.map.json`](usa.map.json): 3,135 code starts |

**Use it with the [widescreen patch](../../../patches/genesis/sparkster/widescreen/README.md).** With the segarecomp version tested, the game without the patch stops in the logos, because two routines return past a number that stands behind their call. No map can change that; the patch does, at 4:3 too. A Compatibility build without the patch was tried too and stops at the same place.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 220.7 MB |
| **Map** | **65.3 MB** |

3.4 times less C, without a patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play in an emulator adds what the analysis missed: random play in every section, the title, the options, the password screen, the story and the credits. The map covers every address the emulator executed.
* The same places were then played by a script with the finished map and the patch. None of the runs stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game with the patch in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
