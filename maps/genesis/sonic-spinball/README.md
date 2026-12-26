# Sonic the Hedgehog Spinball (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product MK-1537, 1 MiB |
| Cartridge SHA-256 | `d64c3c6c8439e5e5fb899122025321bb3f33c7d343facfc21b93f0c62ca2dc16` |
| Map | [`usa.map.json`](usa.map.json): 1,208 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/sonic-spinball/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C |
|---|---|
| Compatibility | 228.2 MB |
| **Map** | **40.7 MB** |

5.6 times less C, without a patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play in an emulator adds what the analysis missed: random play on all four tables, the bonus rooms, the title, the options and the story. The map covers every address the emulator executed.
* All four tables were then played by a script with the finished map and the patch, 9,000 frames each: 4 runs. None stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
