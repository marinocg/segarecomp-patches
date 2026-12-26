# Sonic 3 & Knuckles (lock-on composite): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, lock-on composite, product GM MK-1563-00 with GM MK-1079-00, 4 MiB |
| Cartridge SHA-256 | `fba0677fde9f76df93f3e98d6310d8af68b9847bde16e253d73cd4dd8134ed23` |
| Map | [`lock-on.map.json`](lock-on.map.json): 9,421 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/sonic-3-and-knuckles/native-widescreen-abi2/README.md): use the map, the patch, both or neither.

## What it saves

Sonic 3 & Knuckles (4 MiB), one build each on an otherwise idle 4-core machine, Clang 18, four compiler jobs, no compiler cache, everything built from nothing:

| Build | Generated C | Program | Wall time | Processor time |
|---|---|---|---|---|
| Compatibility with the widescreen patch | 804.9 MB | 162.2 MB | 666 s | 2,334 s |
| **Map with the widescreen patch** | **137.2 MB** | **25.6 MB** | **135 s** | 408 s |
| **Map** | **137.1 MB** | **24.6 MB** | **119 s** | 372 s |

With the patch the map gives 5.9 times less C, a 6.3 times smaller program and a 4.9 times shorter build than Compatibility. The two builds with the patch also hold a small private test module. Compatibility without the patch and the launcher's learned model were not measured.

A Compatibility build of this 4 MiB image needs a large compiler stack (`ulimit -s unlimited` in the shell that builds); with the map the usual 8 MiB is enough, but only just: Clang 18 needs a little under 8 MB. If the compiler crashes, use the same setting.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through, and every pointer in its data that leads to a plausible routine.
* Recorded play of the Compatibility program names every address the running game jumps to: 105 runs over every act with random play, running and jumping and the game's own debug flight, the bonus stages, the Blue Spheres, competition, data select, the title, the demos and the ending. The analysis alone found all but 315 of the 54,167 recorded addresses; those were added from the recordings.
* 2026-12-23: every jump table of the listed code was read again to its end. Three leftover routines were added; nothing in the image was found to call them. Unfinished tables in the part of the image that holds the Sonic 3 cartridge's own copy of the program were left as they are: nothing in the running game was found to refer to them. The sizes, times and comparisons on this page were made before, with 9,864 code starts.
* The map build draws what the Compatibility build draws, both with the patch: every act, the bosses with acts of their own and the bonus stages, two input patterns each, 1,700 frames a run; five Blue Spheres stages; and 7,000 untouched frames from power-on. All 64 pairs gave the same picture on every one of 118,100 frames, and no run stopped. The pictures were compared at the original width.
* **2026-12-26, corrected: the earlier maps stopped in Hydrocity 2, Marble Garden 1 and Flying Battery 2** when certain objects near the end of the act appeared. Their code is named by a single entry of an object list, which the analysis did not believe. Such entries are believed now. Pointers that stand in the image's copy of the Sonic 3 cartridge are no longer followed by themselves; what the running game uses of that copy is named from the game's own half. The map is also checked against the list of addresses segarecomp really compiles from it: every recorded address is on that list, 7,059 new ones included.
* New runs against Compatibility: all 24 acts of the twelve zones from end to end in flight, seven of them with a boss; giant rings in 12 acts, 10 of them through the Blue Spheres and their results and back into the act; game over, continue and time over. All 41 pairs gave the same picture on every one of 169,863 frames. One of them, a forced flight through Angel Island 1, stopped at the same frame in both. The sizes and times on this page were measured with the first map; the new one gives the same to within one per cent.

## Limits

* Nobody has played the game from start to finish with it: acts were entered by a private tool that also holds the player's rings and lives. Most bosses were not fought. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --mapper lock_on --recompilation-map lock-on.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch the same command with `--set-package <patch>.segapatch --set-identity <package_identity>` added (`segarecomp mod inspect <patch>.segapatch` prints the identity).
