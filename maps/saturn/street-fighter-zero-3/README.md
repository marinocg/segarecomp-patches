# Street Fighter Zero 3 (Japan): recompilation map

An **experimental** [recompilation map](../../../docs/recompilation-maps.md) for segarecomp. It names where the title's code lies on your own disc; it contains no part of the game.

| | |
|---|---|
| Disc | Saturn, Japan, product T-1246G, version 1.002 |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `06751ddca4c6e081a044b24428d271e0ba62371a3be5f8c7db2f58525cc4c6ef` |
| Firmware | Saturn BIOS 1.00 (Japan), 512 KiB |
| Firmware SHA-256 | `ae4058627bb5db9be6d8d83c6be95a4aa981acc8a89042e517e73317886c8bc2` |
| Map | [`bios-1.00-j.map.json`](bios-1.00-j.map.json) |

The disc identity is the same for a CHD, a CUE/BIN and an ISO of this disc. Print it with `segarecomp saturn identify --disc <file>`. An ISO has no CD audio: use a CHD or CUE/BIN.

**Needs a segarecomp newer than v0.14.0.** Older ones refuse this map or stop during play.

## What it covers

* the resident program and the modules found on the disc: the modes, the fighters and the stages;
* the firmware's and the title's sound drivers;
* the firmware's own menu for saved games.

It builds from the disc, the firmware and the map alone, in a few minutes.

## How far it gets

**Fights run in several modes**: the character selection, rounds, continues, Game Over, the button settings and the demos. In three sessions of 40,000 fields (11 minutes each) with random input, it ran without a stop and ended in exactly the state of the same disc built without a map.

Not checked: finishing the game by playing it.

## Limits

* The title uses the 4 MB RAM cartridge, which the map states.
* Tested with automatic input only, not by a person playing through.
* Widescreen shows the 4:3 picture: this map names no edges of the title's view.
* Neither pictures nor sound were compared with an emulator reference or a console.
* Needs Saturn BIOS 1.00 (Japan) and a Japanese machine profile, which the map states.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp saturn build --disc <disc> --firmware <bios> --map bios-1.00-j.map.json --output out --runtime-dir <runtime> --cc cc`.
