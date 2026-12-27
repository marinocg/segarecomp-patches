# Thunder Force III (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, header `GM T-18033`, 512 KiB |
| Cartridge SHA-256 | `ca2db5bca57f09f0c4d81ba0d4785adb35af7b4e84e3d6efe5fb0e7cd88bb048` |
| Map | [`usa.map.json`](usa.map.json): 730 code starts |

**Look at the SHA-256 first.** This image is damaged: the data of its SEGA logo is destroyed, and one bit of the title's logo is wrong. The package leaves the SEGA logo out and corrects that bit. Another copy of the game is another image, and this map is refused for it.

**Use it with the [widescreen patch](../../../patches/genesis/thunder-force-iii/widescreen/README.md).** With the segarecomp version tested, the game without the patch stays black, because it runs an interrupt routine from work memory.

## What it saves

| Build | Generated C for the main processor |
|---|---|
| Compatibility | 147.9 MB |
| **Map** | **33.7 MB** |

4.4 times less C, both with the patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* 30,000 frames of random play in an emulator were compared with it. The map covers every address the emulator executed.
* All eight stages, the title, the options, a demonstration, Continue and the ending were then run by a script with the finished map and the patch. None of the runs stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game with the patch in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
