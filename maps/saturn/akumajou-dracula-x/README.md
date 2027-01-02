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

## Widescreen

The map makes the title load its rooms further to both sides and names where it keeps the ends of a room. With the hardware renderer and *Widescreen Mode: Enhanced (Level 3)*, rooms go on at the sides up to 16:9.

* **A room ends where it ends**: beyond its last wall the side is black. A room as wide as the original picture has black sides.
* Enemies appear where the original game places them, just outside the old picture, so some may be seen appearing.
* Some far backgrounds, such as the clouds of the courtyard, end where the original picture ended.
* Menus, movies and texts stay 4:3.
* The gauge of a stage's last enemy waits beside the original picture, where a wide window shows it. [This package](../../../patches/saturn/akumajou-dracula-x/widescreen-hud/README.md) puts that right and moves the displays to the edges.

## In English

[This package](../../../patches/saturn/akumajou-dracula-x/english/README.md) puts the game's text into English, alone or together with widescreen.

## Limits

* One more session played the whole prologue and entered the castle. Most stages and bosses are in the map, but were not seen running.
* Tested with automatic input only, not by a person playing through.
* Neither pictures nor sound were compared with an emulator reference or a console.
* Needs Saturn BIOS 1.00 (Japan) and a Japanese machine profile, which the map states.

## Use it

Add the disc to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp saturn build --disc <disc> --firmware <bios> --map bios-1.00-j.map.json --output out --runtime-dir <runtime> --cc cc`.
