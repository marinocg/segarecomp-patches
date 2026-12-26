# Sonic the Hedgehog (USA, Europe (REV00)): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, Europe (REV00), product GM 00001009-00, 512 KiB |
| Cartridge SHA-256 | `46160baa06362c711c9f1a5017cb7371026444936c8af5e93a78996cf32ff2a6` |
| Map | [`usa-europe-rev00.map.json`](usa-europe-rev00.map.json): 1,088 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/sonic-1/native-widescreen-abi2/README.md): use the map, the patch, both or neither.

## What it saves

Sonic the Hedgehog (512 KiB), one build each on an otherwise idle 4-core machine, Clang 18, four compiler jobs, no compiler cache, everything built from nothing:

| Build | Generated C | Program | Wall time | Processor time |
|---|---|---|---|---|
| Compatibility with the widescreen patch | 160.8 MB | 36.1 MB | 149 s | 539 s |
| **Map with the widescreen patch** | **24.5 MB** | **9.8 MB** | **48 s** | 155 s |
| **Map** | **24.4 MB** | **8.8 MB** | **32 s** | 101 s |

With the patch the map gives 6.6 times less C, a 3.7 times smaller program and a 3.1 times shorter build than Compatibility. The two builds with the patch also hold a small private test module. Compatibility without the patch and the launcher's learned model were not measured.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through, and every pointer in its data that leads to a plausible routine.
* Recorded play of the Compatibility program names every address the running game jumps to: 61 runs over every act with random play, running and jumping and the game's own debug flight, the special stages, the title, the demos and the ending. The analysis alone found all but 29 of the 18,860 recorded addresses; those were added from the recordings.
* The map build draws what the Compatibility build draws, both with the patch: all 19 acts, two input patterns each, 1,700 frames a run; the special stage; and 7,000 untouched frames from power-on. All 40 pairs gave the same picture on every one of 74,100 frames, and no run stopped. The pictures were compared at the original width.
* **2026-12-26, corrected: the first map (1,072 code starts) stopped at the signpost at the end of every act, with or without the giant ring.** The code after a small data table was taken for covered and was not compiled, although it was in the recordings; the runs above never finished an act. The map is now checked against the list of addresses segarecomp really compiles from it: every recorded address is on that list.
* Act endings with the new map, against Compatibility: the signpost of all 12 acts that have one; the giant ring of all 10 acts that have one, through the special stage and its results into the next act; five boss acts, four of them through the capsule into the next zone; the Final Zone; game over, continue and time over. All 34 pairs gave the same picture on every one of 116,600 frames, and no run stopped. The sizes and times on this page were measured with the first map; the new one gives the same to within one per cent.

## Limits

* Nobody has played the game from start to finish with it: acts were entered by a private tool that also holds the player's rings and lives, and the bosses were defeated by it. The boss of the Final Zone was not defeated. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa-europe-rev00.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa-europe-rev00.map.json ...`.
