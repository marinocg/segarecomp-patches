# Dynamite Headdy (USA, Europe): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, USA, Europe, product MK-1543-00, 2 MiB |
| Cartridge SHA-256 | `697af64f489935f9d2ca5f1b89b2467c042a0113edfbe913e354f4765ce221e0` |
| Map | [`usa-europe.map.json`](usa-europe.map.json): 7,210 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/dynamite-headdy/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

Dynamite Headdy (2 MiB), one uninterrupted session on an otherwise idle 4-core machine, Clang 18, four compiler jobs, no compiler cache, everything built from nothing:

| Build | Generated C | Program | Wall time | Processor time |
|---|---|---|---|---|
| Compatibility | 528.7 MB | 102.0 MB | 814 s | 2,926 s |
| Optimized, the launcher's learned model (`gen2`) | 227.5 MB | 43.7 MB | 352 s | 1,176 s |
| **Map** | **90.6 MB** | **17.2 MB** | **115, 135, 140 s** | 359, 422, 441 s |
| Compatibility with the widescreen patch | 528.7 MB | 103.0 MB | 848 s | 3,010 s |
| **Map with the widescreen patch** | **90.6 MB** | **18.1 MB** | **144 s** | 448 s |

The three map builds were made at the start, in the middle and at the end of the session, and their spread is the machine's own. Against Compatibility the map gives 5.8 times less C, a 5.9 times smaller program and, at the median, a 6.0 times shorter build.

The learned model's build is not a working alternative for this game: from power-on it draws the same pictures as Compatibility up to frame 1,743 and then stops with `unresolved_indirect_target`, during the opening.

## How it was made and checked

* The code starts were found by analysis of the image: every table, pointer and register the game jumps through. Routines nothing seems to call are listed too when they follow known code.
* Recorded play names every address the running game jumps to: 60 runs over all 30 stage starts, with two input patterns, 30 runs with random input and three of the title, menus and demos. **All 31,919 recorded addresses are covered**, and none of them had to be added by hand.
* 2026-12-23: every jump table of the listed code was read again to its end. Nine routines behind three tables were added; nothing in the image was found to call those three. The sizes and times above were measured before, with 7,194 code starts.
* The map build draws what the Compatibility build draws. All 30 stage starts, two input patterns each, 1,500 frames a run, with the patch: 60 of 60 runs identical in every picture (without its top 34 lines, where a start-up notice of the viewer fades by the clock), every recorded state line and the final report. From power-on, 4,500 frames, with and without the patch: identical as well. No run stopped.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map usa-europe.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map usa-europe.map.json ...`.
