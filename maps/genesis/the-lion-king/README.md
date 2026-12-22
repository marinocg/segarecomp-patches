# The Lion King (USA, Europe, Japan): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, Europe, Japan, product T-70316-00, 3 MiB |
| Cartridge SHA-256 | `e112d181189304b2d2900bdc0d6d615211d547a544121921878c199e412170f5` |
| Map | [`world.map.json`](world.map.json): 873 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/the-lion-king/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

The Lion King (3 MiB), on an otherwise idle 4-core machine, Clang 18, four compiler jobs, no compiler cache, everything built from nothing:

| Build | Generated C | Program | Wall time | Processor time |
|---|---|---|---|---|
| Compatibility | 536.5 MB | 106.0 MB | 821 s | 3,053 s |
| Optimized, the launcher's learned model (`gen2`) | 290.8 MB | 55.2 MB | 440 s | 1,538 s |
| **Map** | **91.7 MB** | **16.0 MB** | **167, 223, 218 s** | 410, 543, 528 s |
| Compatibility with the widescreen patch | 536.7 MB | 107.0 MB | 849 s | 3,149 s |
| **Map with the widescreen patch** | **92.3 MB** | **17.1 MB** | **184 s** | 515 s |

The three map builds were made at the start, in the middle and at the end of this game's builds. Against Compatibility the map gives 5.9 times less C, a 6.6 times smaller program and, at the median, a 3.8 times shorter build.

The learned model's build is also usable: it drew the same pictures as the map build in a run of 9,000 frames from power-on with random buttons. The map's program is 3.4 times smaller than it and builds 2.0 times faster.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through, and every pointer in its data that leads to a plausible routine (this game keeps code addresses inside its object data).
* Recorded play of the Compatibility program names every address the running game jumps to: every level with a sweep, its end and random play, the bonus games, the lost life, the opening, title and demos. The analysis alone found all but 105 of the 34,325 recorded addresses; those were added from the recordings, so all are covered.
* The map build draws what the Compatibility build draws. Ten level ends with the cutscenes that follow (the chain from level 1 runs through to the ending), both bonus games, nine level sweeps, random play in all ten levels and four bonus stages, a lost life, the untouched opening and demos, and four long runs with random buttons from power-on: 43 runs without the patch and the same 43 with it, 3,000 to 9,000 frames each. Every picture (without its top 34 lines, where a start-up notice of the viewer fades by the clock) and the final report were identical, and no run stopped.
* Losing every life, Continue, Game Over and the options screen were looked at in the patched map build.

## Limits

* Nobody has played the game from start to finish with it: levels were entered and ended by a private tool that also holds the player's health. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map world.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world.map.json ...`.
