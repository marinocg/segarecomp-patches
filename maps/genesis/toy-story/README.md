# Toy Story (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product T-239046-00, 4 MiB |
| Cartridge SHA-256 | `6f6557ad20811d377606264a9c616a88ffc72e0299b18dac1cb1f3388566d587` |
| Map | [`usa.map.json`](usa.map.json): 1,346 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/toy-story/widescreen/README.md): use the map, the patch, both or neither. Without the patch, segarecomp draws a part of the floors wrongly, with a map or without one.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 853.5 MB |
| **Map** | **90.1 MB** |

9.5 times less C, without a patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* The analysis was compared with recorded play in an emulator: random play in all 18 levels, the title and the story, several rounds. The map covers every address the emulator executed, 33,193 of them; the play added none that the analysis had missed.
* Every one of the 18 levels was then started and played by a script with the finished map and the patch, 4,300 frames each: 18 runs. None stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
