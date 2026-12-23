# Aladdin (USA): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, product MK-1058-00, 2 MiB |
| Cartridge SHA-256 | `a3779fc77994780e80d05bb557f800110d0398d34b951baa8c0a14910014ded3` |
| Map | [`usa.map.json`](usa.map.json): 745 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/aladdin/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

Aladdin (2 MiB), on an otherwise idle 4-core machine, Clang 18, four compiler jobs, no compiler cache, everything built from nothing:

| Build | Generated C | Program | Wall time | Processor time |
|---|---|---|---|---|
| Compatibility | 423.6 MB | 81.9 MB | 605 s | 2,257 s |
| Optimized, the launcher's learned model (`gen2`) | 213.1 MB | 39.7 MB | 324 s | 1,171 s |
| **Map** | **55.6 MB** | **9.6 MB** | **61, 68, 60 s** | 194, 219, 195 s |
| Compatibility with the widescreen patch | 423.7 MB | 82.9 MB | 614 s | 2,285 s |
| **Map with the widescreen patch** | **56.4 MB** | **10.8 MB** | **86 s** | 280 s |

The three map builds were made at the start, in the middle and at the end of this game's builds. Against Compatibility the map gives 7.6 times less C, an 8.5 times smaller program and, at the median, a 9.9 times shorter build.

The learned model's build is also usable: it drew the same pictures as the map build in two runs of 9,000 frames from power-on (untouched, and with random buttons). The map's program is 4.1 times smaller than it and builds 5.3 times faster.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through, and every pointer in its data that leads to a plausible routine (this game keeps code addresses inside its object data).
* Recorded play of the Compatibility program names every address the running game jumps to: every level start, end sequence, bonus round, a fast sweep and random play in ten levels, the rug ride, the opening, title, story, demos, options and random menu input. The analysis alone found all but 24 of the 9,912 recorded addresses; those were added from the recordings, so all are covered.
* The map build draws what the Compatibility build draws. All ten selectable level starts to their ends, the rug ride, the three kinds of bonus round, the ending, random play in ten levels, the untouched opening and demos, the options screen and three long runs with random buttons from power-on: 29 runs without the patch and the same 29 with it, 3,000 to 9,000 frames each. Every picture (without its top 34 lines, where a start-up notice of the viewer fades by the clock) and the final report were identical, and no run stopped.
* Losing every life, Continue (yes and no) and the options screen were looked at in the map build, with and without the patch.

## Limits

* Nobody has played the game from start to finish with it: levels were entered and ended by a private tool that also holds the player's health. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa.map.json ...`.
