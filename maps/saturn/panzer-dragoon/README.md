# Panzer Dragoon (Japan): recompilation map

An **experimental** [recompilation map](../../../docs/recompilation-maps.md) for segarecomp. It names where the title's code lies on your own disc; it contains no part of the game.

| | |
|---|---|
| Disc | Saturn, Japan, product GS-9015, version 1.001 (the "2M" pressing) |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `bf512662804c6010ecd15225c217125064ad1280ed1c68027118d23edbbe44f4` |
| Firmware | Saturn BIOS 1.00 (Japan), 512 KiB |
| Firmware SHA-256 | `ae4058627bb5db9be6d8d83c6be95a4aa981acc8a89042e517e73317886c8bc2` |
| Map | [`bios-1.00-j.map.json`](bios-1.00-j.map.json) |

The disc identity is the same for a CHD, a CUE/BIN and an ISO of this disc. Print it with `segarecomp saturn identify --disc <file>`. An ISO has no CD audio: use a CHD or CUE/BIN.

**Needs a segarecomp newer than v0.13.0.** Older ones refuse this map or do not run the title.

## What it covers

* the resident program and all **13 modules** found on the disc: the logo, the title, the demos, and the seven episodes with their bosses;
* the firmware's own menu, which the title leaves to with A+B+C+Start: the CD player, the memory manager and the clock, as isolated derivations;
* the firmware's and the title's sound drivers, and the SCU DSP program.

It builds from the disc, the firmware and the map alone, in about three minutes on a 16-thread desktop.

## How far it gets

**All seven episodes run with their bosses**, and each leads into the next. In each, sessions of 30,000 to 40,000 fields (8 to 11 minutes) with random input ran without a stop, with and without invincibility. The episodes were entered with the title's own code for choosing one. The options, the demos, the results, Game Over, the ending and the credits run too.

Leaving for the console's menu, clearing its memory and starting the title again works.

The pictures were compared with those an emulator makes from the same video memory: 33 of them, four from each episode and the rest from menus, a movie and texts, have no differing pixel.

Not checked: finishing the game by playing it.

## Widescreen

The map names the 12 places where the title leaves out what lies beyond the edge of its screen. With the hardware renderer and *Widescreen Mode: Enhanced (Level 3)* the title itself draws the scenery and enemies at the sides, up to 32:9. Five episodes were looked at in 16:9. The energy bar and the radar stay where they were. Without widescreen the program does exactly what it did.

The title draws 20 pictures a second. *Smooth Motion* shows as many as your display.

## Limits

* Tested with automatic input only, not by a person playing through.
* The sound was not compared with a reference. Neither pictures nor sound were compared with a console.
* Needs Saturn BIOS 1.00 (Japan) and a Japanese machine profile, which the map states. The Japanese texts are the disc's own.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp saturn build --disc <disc> --firmware <bios> --map bios-1.00-j.map.json --output out --runtime-dir <runtime> --cc cc`.
