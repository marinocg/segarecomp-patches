# NiGHTS into Dreams... (USA, Brazil): recompilation map

An **experimental** [recompilation map](../../../docs/recompilation-maps.md) for segarecomp. It names where the title's code lies on your own disc; it contains no part of the game.

| | |
|---|---|
| Disc | Saturn, USA and Brazil, product MK-81020, version 1.000 |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `2d968b2f2d7b86c23d2d5b19d471bf2f7975864958013642aab772bab024acbc` |
| Firmware | Saturn BIOS 1.01a (USA), 512 KiB |
| Firmware SHA-256 | `96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f` |
| Map | [`bios-1.01a-u.map.json`](bios-1.01a-u.map.json) |

The disc identity is the same for a CHD, a CUE/BIN and an ISO of this disc. Print it with `segarecomp saturn identify --disc <file>`. An ISO has no movies and no CD audio: use a CHD or CUE/BIN.

**Needs a segarecomp newer than v0.13.0.** That release refuses this map.

## What it covers

* the resident program and all **17 packed modules** found on the disc: the menus, the movie player, the seven dreams, their seven bosses and the ending;
* the code the firmware and the title unpack at run time, as 20 isolated derivations;
* the 14 instructions the title rewrites in its own code;
* the firmware's and the title's sound drivers, and the SCU DSP program.

It builds from the disc, the firmware and the map alone, in about 90 seconds on a 16-thread desktop.

## How far it gets

**The first dream plays from the title screen**: the opening movie, the title, the name entry, the dream selection and Spring Valley, with automatic input. When the time runs out, Night Over, the hint and the title follow.

**All seven dreams and all seven bosses load and play** when they are started directly for a test. In each, a session of 25,000 fields (about 7 minutes) with random input ran without a stop. The **ending, the staff credits, the rankings and Night Over** run when they are started directly.

The pictures were compared with those an emulator makes from the same video memory: 63 of them, three from each stage and the rest from menus, movies, results and credits, have no differing pixel.

The console's own questions about its memory work too: a console memory that was never set up, a full one, and a damaged save.

Not checked: winning a dream or a boss by playing, what follows directly after that, and the two-player mode.

## Widescreen

The map names the 14 comparisons by which the title leaves out what lies beyond the edge of its screen. With the hardware renderer and *Widescreen Mode: Enhanced (Level 3)* the title itself draws the scenery and objects at the sides, up to 32:9. All seven dreams and bosses were looked at in 16:9. The score and the time stay where they were. Without widescreen the program does exactly what it did.

## Controls

The pad works as on the console. If you move the analog stick of your gamepad, the game sees Sega's 3D Control Pad; pressing a direction button makes it the plain pad again.

## Limits

* Tested with automatic input only, not by a person playing through.
* The sound was not compared with a reference. Neither pictures nor sound were compared with a console.
* Needs Saturn BIOS 1.01a (USA) and a North American machine profile, which the map states.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp saturn build --disc <disc> --firmware <bios> --map bios-1.01a-u.map.json --output out --runtime-dir <runtime> --cc cc`.
