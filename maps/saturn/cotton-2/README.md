# Magical Night Dreams: Cotton 2 (Japan): recompilation map

An **experimental** [recompilation map](../../../docs/recompilation-maps.md) for segarecomp. It names where the title's code lies on your own disc; it contains no part of the game.

| | |
|---|---|
| Disc | Saturn, Japan, product T-9904G, version 1.001 |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `95607e2e2572af7bb62480f017f52be9623e39a2a33f26d14d3fa0e242d0bf7a` |
| Firmware | Saturn BIOS 1.00 (Japan), 512 KiB |
| Firmware SHA-256 | `ae4058627bb5db9be6d8d83c6be95a4aa981acc8a89042e517e73317886c8bc2` |
| Map | [`bios-1.00-j.map.json`](bios-1.00-j.map.json) |

The disc identity is the same for a CHD, a CUE/BIN and an ISO of this disc. Print it with `segarecomp saturn identify --disc <file>`.

## What it covers

* the resident program and all **28 overlays** found on the disc: title, options, ranking, every stage in both variants and every versus mode;
* the code the firmware and the title unpack at run time, as three isolated derivations;
* the firmware's and the title's sound drivers, and the SCU DSP program.

It builds from the disc, the firmware and the map alone, in about 90 seconds on a 16-thread desktop.

## How far it gets

**Stage 1 is playable.** With scripted controller input it goes through the opening, the title screen and menu, the story scene, play in stage 1 (movement, shots, magic, enemies, damage, score and levels), the Continue screen with its countdown, Game Over, the ranking and back to the title, and then a second game. Two sessions of about five minutes of console time ran this loop without a stop, and the pictures show no visible defects.

**Stages 2 to 7 load and play** when they are started directly for a test, the last one up to its boss, each for at least 3,000 fields without a stop.

Not checked: clearing a stage and going on to the next, the ending, the two-player and versus modes, saving and loading. One effect in the last boss's entrance looks odd for under a second, and may or may not be meant that way.

## Limits

* Tested with scripted input only, not by a person playing through.
* Music, voices and effects play, but the sound was checked by measurement and not compared with a console. CD audio tracks are not played.
* Needs Saturn BIOS 1.00 (Japan) and an NTSC-J machine profile, which the map states.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp saturn build --disc <disc> --firmware <bios> --map bios-1.00-j.map.json --output out --runtime-dir <runtime> --cc cc`.
