# Castlevania: Bloodlines (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product T-95076-00, 1 MiB |
| Cartridge SHA-256 | `5bfe171f5c251600972c412d30a7a2e751c8ab4098163920e51a280298818ebd` |
| Map | [`usa.map.json`](usa.map.json): 5,166 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/castlevania-bloodlines/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 311.2 MB | 66.2 MB |
| **Map, with the patch** | **73.6 MB** | **16.4 MB** |

4.3 times less C and a 4.1 times smaller program, although the second build contains the patch as well. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through. Routines nothing seems to call are listed too when they follow known code.
* Recorded play adds the addresses the running game jumps to: 239 runs over all 76 rooms, the title, the menus and the maps between the stages. Those runs named 26,362 different addresses, all of them in the map build; none stopped. The states of the game's 773 jump tables are listed to the last one, whether a run entered them or not.
* At 4:3 the map build draws what the Compatibility build of the unpatched game draws: pictures from power-on into play, compared pixel for pixel (the patch's own line on the title apart).

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
