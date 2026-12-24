# Streets of Rage (World): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, World, product MK 00001019-00, 512 KiB |
| Cartridge SHA-256 | `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0` |
| Map | [`world.map.json`](world.map.json): 1,688 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/streets-of-rage/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 158.6 MB | 33.2 MB |
| **Map, with the patch** | **37.6 MB** | **9.8 MB** |

4.2 times less C and a 3.4 times smaller program, although the second build contains the patch as well. Both contain the small tool that drove the measurements. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: 84 recordings over all rounds with one and two players, the title, the menus and the story, with 17,799 different addresses.
* With the finished map and the patch, every round was then played by a script three more times, once with one player and twice with two: 24 runs of 9,000 to 12,000 frames. None stopped. An earlier map did stop once, in Round 3 with two players; the code starts it lacked, and the others of the same tables, are in this one.
* At 4:3 the map build draws what the Compatibility build draws: pictures from the start of each round, compared pixel for pixel, without one difference.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map world.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world.map.json ...`.
