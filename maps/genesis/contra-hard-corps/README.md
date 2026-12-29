# Contra: Hard Corps (USA, Korea): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, Korea, product T-95106-00, 2 MiB |
| Cartridge SHA-256 | `f8feee8e3f2768bec97419c3b278a87827e248fa4d5ae35a1af46a14366c6856` |
| Map | [`usa.map.json`](usa.map.json): 6,299 code starts |

**Use it with the [widescreen patch](../../../patches/genesis/contra-hard-corps/widescreen/README.md).** With the segarecomp version tested, the game without the patch stops in its opening: two small parts of it run from work memory, where a recompiled program has no code. No map can change that; the patch does, at 4:3 too.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 496.7 MB |
| **Map** | **133.6 MB** |

3.7 times less C, both with the patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play in an emulator adds what the analysis missed: random play in every scene with each of the four characters, with two players too, the briefings, talks and endings included. The map covers every address the emulator executed.
* The game was then played by a script with the finished map and the patch: all scenes started by number, random play from 18 places, two players and the screens around them. None of the runs stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game with the patch in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
