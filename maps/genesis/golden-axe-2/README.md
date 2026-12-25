# Golden Axe II (World): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, World, product 00001122-00, 512 KiB |
| Cartridge SHA-256 | `5fb310a3b4f25121d4340ad9e7d1ca8a305032d74a6a14b151d6911e41dd1005` |
| Map | [`world.map.json`](world.map.json): 923 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/golden-axe-2/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 139.4 MB | 33.0 MB |
| **Map** | **22.5 MB** | **9.3 MB** |

6.2 times less C and a 3.5 times smaller program. Both contain the widescreen patch and the small tool that drove the measurements. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: 37 recordings over all 7 stages with one and two players, the title, the menus, the story and the ending, with 489 different addresses.
* With the finished map and the patch, every stage was then played by a script again, with one and with two players: 16 runs of 9,000 to 20,000 frames, one of them to the end of the credits. None stopped. An earlier map had stopped with two players; the tool that writes the map was corrected.
* At 4:3 the map build draws what the Compatibility build draws: 14,700 frames over all stages, compared pixel for pixel, without one difference.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.
* Golden Axe II needs a segarecomp newer than v0.13.0, whose VDP it stops or draws wrong with; that is so in Compatibility too.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map world.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world.map.json ...`.
