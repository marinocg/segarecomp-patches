# Sonic the Hedgehog 2 (World (REV00)): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, World (REV00), product GM 00001051-00, 1 MiB |
| Cartridge SHA-256 | `07329f4561044a504923eb0742894485c61fc42ebb0891eebff247ca2e086d61` |
| Map | [`world-rev00.map.json`](world-rev00.map.json): 2,470 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/sonic-2/native-widescreen-abi2-rev00/README.md): use the map, the patch, both or neither.

## What it saves

Sonic the Hedgehog 2 (1 MiB), one build each on an otherwise idle 4-core machine, Clang 18, four compiler jobs, no compiler cache, everything built from nothing:

| Build | Generated C | Program | Wall time | Processor time |
|---|---|---|---|---|
| Compatibility with the widescreen patch | 273.6 MB | 57.2 MB | 231 s | 841 s |
| **Map with the widescreen patch** | **44.0 MB** | **12.5 MB** | **57 s** | 181 s |
| **Map** | **43.9 MB** | **11.5 MB** | **46 s** | 149 s |

With the patch the map gives 6.2 times less C, a 4.6 times smaller program and a 4.1 times shorter build than Compatibility. The two builds with the patch also hold a small private test module. Compatibility without the patch and the launcher's learned model were not measured.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through, and every pointer in its data that leads to a plausible routine.
* Recorded play of the Compatibility program names every address the running game jumps to: 68 runs over every act with random play, running and jumping and the game's own debug flight, the special stages, the split screen, the title, the menus, the demos and the ending. The analysis alone found all but 114 of the 33,917 recorded addresses; those were added from the recordings.
* 2026-12-23: every jump table of the listed code was read again to its end. Five leftover routines were added; nothing in the image was found to call them. The sizes, times and comparisons on this page were made before, with 2,423 code starts.
* The map build draws what the Compatibility build draws, both with the patch: all acts, two input patterns each, 1,700 frames a run; the special stage; and 7,000 untouched frames from power-on. All 44 pairs gave the same picture on every one of 80,900 frames, and no run stopped. The pictures were compared at the original width.
* **2026-12-26, corrected: the earlier maps (2,423 and 2,428 code starts) stopped at the signpost at the end of an act.** The code after a small data table was taken for covered and was not compiled, although it was in the recordings; the runs above never finished an act. The map is now checked against the list of addresses segarecomp really compiles from it: every recorded address is on that list. Routines that a single entry of an object list names were added too.
* Act endings with the new map, against Compatibility: nine signpost acts into the next act; ten boss acts, six of them through the capsule into the next zone and Death Egg into the ending; game over, continue and time over. All 24 pairs gave the same picture on every one of 97,200 frames, and no run stopped. The sizes and times on this page were measured with the first map; the new one gives the same to within one per cent.

## Limits

* Nobody has played the game from start to finish with it: acts were entered by a private tool that also holds the player's rings and lives, and the bosses were defeated by it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map world-rev00.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world-rev00.map.json ...`.
