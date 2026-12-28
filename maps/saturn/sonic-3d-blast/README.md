# Sonic 3D Blast (USA): recompilation map

An **experimental** [recompilation map](../../../docs/recompilation-maps.md) for segarecomp. It names where the title's code lies on your own disc; it contains no part of the game.

| | |
|---|---|
| Disc | Saturn, USA, product MK-81062, version 1.000 |
| Disc identity (SHA-256 of the data track as 2048-byte blocks) | `f76c7a303fb99c8ef300a6e89bcb517ced896921af2d2cfd1d07b81485d7141e` |
| Firmware | Saturn BIOS 1.01a (USA), 512 KiB |
| Firmware SHA-256 | `96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f` |
| Map | [`bios-1.01a-u.map.json`](bios-1.01a-u.map.json) |

The disc identity is the same for a CHD, a CUE/BIN and an ISO of this disc. Print it with `segarecomp saturn identify --disc <file>`. An ISO has no CD audio: use a CHD or CUE/BIN.

**Needs a segarecomp newer than v0.13.0**, with product ADR 0412. Older ones refuse this map.

## What it covers

* the resident program and its three modules: the acts, the movies and the special stage;
* the code the firmware unpacks at run time, as 2 isolated derivations;
* the firmware's and the title's sound drivers, and the SCU DSP program.

It builds from the disc, the firmware and the map alone, in a few minutes.

## How far it gets

**Act 1 of Green Grove plays from the title screen**: the logos, the opening movie, the title, the menu and the island map, with automatic input. The attract demos run too.

**The other 21 acts run** when they are started directly for a test, and so do the **special stage**, **Game Over**, and the **ending with its movie and credits**. In each act, sessions of 6,000 fields and more with random input ran without a stop.

Not checked: finishing an act by playing it, and leaving for the console's menu.

## Widescreen

The map names the 84 places where the title leaves out what lies beyond the edge of its screen: 72 in the acts, 12 in the special stage. With the hardware renderer and *Widescreen Mode: Enhanced (Level 3)* the title itself draws the ground, scenery, enemies and rings at the sides. All acts and the special stage were looked at in 16:9.

* **Up to about 18:9.** The title keeps its map in a page with room for 64 dots on each side. A wider choice shows black beside that.
* **Enemies at the sides wake a little earlier** than in 4:3, because the title treats them as on the screen. The same button presses can therefore lead to another result.
* Menus, movies, results and the loading pictures stay 4:3. The coloured shapes that slide in with an act's name end at the 4:3 edge.
* The status display stays where it was; [this package](../../../patches/saturn/sonic-3d-blast/widescreen-hud/README.md) moves it to the edges.

Without widescreen the program does exactly what it did.

## Limits

* Tested with automatic input only, not by a person playing through.
* Neither pictures nor sound were compared with an emulator reference or a console.
* Needs Saturn BIOS 1.01a (USA) and a North American machine profile, which the map states.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp saturn build --disc <disc> --firmware <bios> --map bios-1.01a-u.map.json --output out --runtime-dir <runtime> --cc cc`.
