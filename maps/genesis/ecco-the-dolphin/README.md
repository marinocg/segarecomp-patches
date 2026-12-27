# Ecco the Dolphin (USA, Europe): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, Europe, product MK-1042-00, 1 MiB |
| Cartridge SHA-256 | `48b280520c4f1b36d43a252d4a137443a714f78832e17b729811ac0d28eefef7` |
| Map | [`world.map.json`](world.map.json): 863 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/ecco-the-dolphin/widescreen/README.md): use the map, the patch, both or neither. Without the patch, segarecomp before [segarecomp#366](https://github.com/marinocg/segarecomp/pull/366) stops this game with a named reason soon after the start, with a map or without one: the game keeps interrupt routines in work memory, which the patch leads to the cartridge.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 211.0 MB |
| **Map** | **35.8 MB** |

5.9 times less C, without a patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* The analysis was compared with recorded play in an emulator: random play in all 23 levels, the title and the story, several rounds. The map covers every address the emulator executed, 27,675 of them; the play added none that the analysis had missed.
* Every one of the 23 levels was then started and played by a script with the finished map and the patch, 3,500 frames each: 23 runs. None stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map world.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world.map.json ...`.
