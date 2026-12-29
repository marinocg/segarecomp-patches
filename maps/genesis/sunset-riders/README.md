# Sunset Riders (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product T-95026-00, 512 KiB |
| Cartridge SHA-256 | `37b3254d63b73d81341069e49909fd8a020cc8fbdb936de34364e19d6722f140` |
| Map | [`usa.map.json`](usa.map.json): 950 code starts |

**Use it with the [widescreen patch](../../../patches/genesis/sunset-riders/widescreen/README.md).** With the segarecomp version tested, the game without the patch stops a second after its start: it notes the console's line counter in a way segarecomp does not support. No map can change that; the patch does, at 4:3 too.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 157.0 MB |
| **Map** | **30.4 MB** |

5.2 times less C, both with the patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play in an emulator adds what the analysis missed: random play in all stages and rides with one and two players, the demonstration and the menus. The map covers every address the emulator executed.
* The game was then played by a script with the finished map and the patch: all stages and rides, two players, a duel, GAME OVER and the screens around them. None of the runs stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game with the patch in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
