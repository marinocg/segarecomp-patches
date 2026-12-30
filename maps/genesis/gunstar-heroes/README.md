# Gunstar Heroes (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product MK-01077, 1 MiB |
| Cartridge SHA-256 | `f177810ce614be21c1a9214c0ca4d8f8d357b04a497c02fae185e4b2f97b6b87` |
| Map | [`usa.map.json`](usa.map.json): 3,940 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/gunstar-heroes/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 265.7 MB |
| **Map** | **65.2 MB** |

4.1 times less C, without a patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play in an emulator adds what the analysis missed: random play in every stage, the title, the options, the story and the ending. The map covers every address the emulator executed.
* 13 places in all stages were then played by a script with the finished map and the patch, 9,000 frames each: 13 runs. None stopped.
* A program that tries inputs ahead then played the whole game with the patch, from the title to the credits. It found one missing code start, in deep space, which the map now has.

## Limits

* No person has played the game from start to finish with it, only a program, along one route. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
