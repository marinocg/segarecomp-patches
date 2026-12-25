# Golden Axe (World, v1.1): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, World, v1.1, product 00054018-01, 512 KiB |
| Cartridge SHA-256 | `e9f5340ecf8151253eb6fcda136c4d4d8940e373340ce2eeb2bf24f9f6c1004d` |
| Map | [`world.map.json`](world.map.json): 844 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/golden-axe/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 144.5 MB | 34.2 MB |
| **Map** | **22.9 MB** | **9.3 MB** |

6.3 times less C and a 3.7 times smaller program. Both contain the widescreen patch and the small tool that drove the measurements. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: 32 recordings over all 8 stages with one and two players, the title, the menus, the story and the ending, with 396 different addresses.
* With the finished map and the patch, every stage was then played by a script again, with one and with two players: 12 runs of 8,000 to 24,000 frames, one of them to the end of the credits. None stopped.
* At 4:3 the map build draws what the Compatibility build draws: 15,800 frames over all stages, compared pixel for pixel, without one difference.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map world.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world.map.json ...`.
