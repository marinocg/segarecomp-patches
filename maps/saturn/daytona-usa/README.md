# Daytona USA (USA): recompilation map

An **experimental** [recompilation map](../../../docs/recompilation-maps.md) for segarecomp. It names where the title's code lies on your own disc; it contains no part of the game.

| | |
|---|---|
| Disc | Saturn, USA, product MK-81200, version 1.000 |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `928354ec216690211dbf12c71105f5bcdd00c10bd27d1a3570b1f6350c3266dc` |
| Firmware | Saturn BIOS 1.01a (USA), 512 KiB |
| Firmware SHA-256 | `96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f` |
| Map | [`bios-1.01a-u.map.json`](bios-1.01a-u.map.json) |

The disc identity is the same for a CHD, a CUE/BIN and an ISO of this disc. Print it with `segarecomp saturn identify --disc <file>`. An ISO has no CD audio: use a CHD or CUE/BIN.

**Needs a segarecomp newer than v0.14.0.** Older ones refuse this map or stop during play.

## What it covers

* the resident program;
* the firmware's and the title's sound drivers;
* the firmware's own menu for saved games.

It builds from the disc, the firmware and the map alone, in a few minutes.

## How far it gets

**Races run from the menus to the results**: the modes, the three circuits' selection, the ranking and the options. In three sessions of 40,000 fields (11 minutes each) with random input, it ran without a stop and ended in exactly the state of the same disc built without a map.

Not checked: finishing the game by playing it.

## Widescreen

The map names the twelve places where the title compares against the edges of its picture, so the title itself draws what lies at the sides. With the hardware renderer and *Widescreen Mode: Enhanced (Level 3)*, races fill 16:9, and wider.

* The displays stay where the game puts them: they are a background, which nothing can move yet.
* The dashboard of the view from inside the car is as wide as the 4:3 picture. The title logo and the menus stay 4:3, and some of these screens show a piece of other graphics at the sides.

## Limits

* Tested with automatic input only, not by a person playing through.
* Neither pictures nor sound were compared with an emulator reference or a console.
* Needs Saturn BIOS 1.01a (USA) and a North American machine profile, which the map states.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp saturn build --disc <disc> --firmware <bios> --map bios-1.01a-u.map.json --output out --runtime-dir <runtime> --cc cc`.
