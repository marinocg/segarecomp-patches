# Earthworm Jim 2 (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product T-132056-00, 3 MiB |
| Cartridge SHA-256 | `2ad42010f092b7f481bd0079a385e8bc3e856eb29d8977803208d2bda81cf755` |
| Map | [`usa.map.json`](usa.map.json): 1,103 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/earthworm-jim-2/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build, with the patch | Generated C | Program |
|---|---|---|
| Compatibility | 565.5 MB | 125.2 MB |
| **Map** | **70.4 MB** | **14.6 MB** |

8.0 times less C and a 8.6 times smaller program. Both contain the small tool that drove the measurements. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: every level from its start, and 34 runs of random play over all seventeen levels at two widths, with 17,676 different addresses.
* With the finished map and the patch, every level was then played by a script twice more, with other random input: 34 runs of 7,000 and 8,000 frames. None stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
