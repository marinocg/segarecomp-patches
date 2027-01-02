# Akumajou Dracula X: Gekka no Yasoukyoku (Japan): recompilation map

An **experimental** [recompilation map](../../../docs/recompilation-maps.md) for segarecomp. It names where the title's code lies on your own disc; it contains no part of the game.

| | |
|---|---|
| Disc | Saturn, Japan, product T-9527G, version 1.400 |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `1902b428c12b7cc2b095a05667d6f546f742340eff7ef726fa348f833d972c43` |
| Firmware | Saturn BIOS 1.00 (Japan), 512 KiB |
| Firmware SHA-256 | `ae4058627bb5db9be6d8d83c6be95a4aa981acc8a89042e517e73317886c8bc2` |
| Map | [`bios-1.00-j.map.json`](bios-1.00-j.map.json) |

The disc identity is the same for a CHD, a CUE/BIN and an ISO of this disc. Print it with `segarecomp saturn identify --disc <file>`. An ISO has no CD audio: use a CHD or CUE/BIN.

**Needs a segarecomp newer than v0.14.0.** Older ones refuse this map or stop during play.

## What it covers

* the resident program and the modules found on the disc: the stages, the enemies and the bosses;
* the firmware's and the title's two sound drivers;
* the firmware's own menu for saved games.

It builds from the disc, the firmware and the map alone, in a few minutes.

## How far it gets

**The prologue and the first areas play** from the title screen, with the opening movie, the name entry and the saved games. In three sessions of 40,000 fields (11 minutes each) with random input, it ran without a stop and ended in exactly the state of the same disc built without a map.

Not checked: finishing the game by playing it.

## Limits

* Random input does not get far into the castle: most stages and bosses are in the map, but were not seen running.
* Tested with automatic input only, not by a person playing through.
* Widescreen shows the 4:3 picture: this map names no edges of the title's view.
* Neither pictures nor sound were compared with an emulator reference or a console.
* Needs Saturn BIOS 1.00 (Japan) and a Japanese machine profile, which the map states.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp saturn build --disc <disc> --firmware <bios> --map bios-1.00-j.map.json --output out --runtime-dir <runtime> --cc cc`.
