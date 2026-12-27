# Thunder Force II (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, header `GM M--8010`, 512 KiB |
| Cartridge SHA-256 | `d7015bd489cd6168d300f80f219d24007e590cbb1b7455fa2ef6ec7b734c4173` |
| Map | [`usa.map.json`](usa.map.json): 522 code starts |

**Look at the SHA-256 first.** The header of this image does not match its content (its checksum is wrong, and the game refuses it with ROM ERROR); the package repairs the checksum. Another copy of the game is another image, and this map is refused for it.

**Use it with the [widescreen patch](../../../patches/genesis/thunder-force-ii/widescreen/README.md).** With the segarecomp version tested, the game without the patch stops as it starts, because it runs an interrupt routine from work memory.

## What it saves

| Build | Generated C for the main processor |
|---|---|
| Compatibility | 150.8 MB |
| **Map** | **27.7 MB** |

5.4 times less C, both with the patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* 30,000 frames of random play in an emulator were compared with it. The map covers every address the emulator executed.
* All nine stages, the title, the options, a demonstration, Continue and the ending were then run by a script with the finished map and the patch. None of the runs stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game with the patch in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
