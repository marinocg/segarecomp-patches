# Kid Chameleon (Japan, USA, Europe): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, Japan, USA, Europe, product MK-1010, 1 MiB |
| Cartridge SHA-256 | `bc08b0188fb715ae469806843a8418d4937d2098b66d04227668865b3d4d5baa` |
| Map | [`world.map.json`](world.map.json): 983 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/kid-chameleon/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 276.9 MB |
| **Map** | **37.4 MB** |

7.4 times less C, without a patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play in an emulator adds what the analysis missed: random play in all 103 levels, the title, the options and the story, until no new address came. The map covers every address the emulator executed, 26,704 of them.
* Every one of the 103 levels was then started and walked through by a script with the finished map and the patch, 1,500 frames each: 103 runs. None stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map world.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world.map.json ...`.
