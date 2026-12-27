# Thunder Force IV (Japan): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, Japan, header `GM T-18063`, 1 MiB |
| Cartridge SHA-256 | `1950560594416d2bba700c05c6ce21591647c59863fa4afe2d10f871f290679d` |
| Map | [`japan.map.json`](japan.map.json): 1,724 code starts |

**Look at the SHA-256 first.** This is the Japanese release. The American one, Lightening Force, is another program. Another copy of the game is another image, and this map is refused for it.

**Use it with the [widescreen patch](../../../patches/genesis/thunder-force-iv/widescreen/README.md).** With the segarecomp version tested, the game without the patch shows only its notice that it is for consoles sold in Japan, because segarecomp presents an overseas console.

## What it saves

| Build | Generated C for the main processor |
|---|---|
| Compatibility | 257.1 MB |
| **Map** | **69.4 MB** |

3.7 times less C, both with the patch. Program sizes and build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* 30,000 frames of random play in an emulator were compared with it. The map covers every address the emulator executed.
* All ten stages, the title, the options, a demonstration, Continue and the ending were then run by a script with the finished map and the patch. None of the runs stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game with the patch in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map japan.map.json ...`.
