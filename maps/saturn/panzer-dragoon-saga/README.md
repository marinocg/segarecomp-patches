# Panzer Dragoon Saga (USA): recompilation map

An **experimental** [recompilation map](../../../docs/recompilation-maps.md) for segarecomp. It makes **one program from the game's four discs**. It names where the title's code lies on your own discs; it contains no part of the game.

| | |
|---|---|
| Discs | Saturn, USA, product MK-81307, version 1.000, four discs |
| Disc 1, identity (SHA-256 of the data track as 2048-byte blocks) | `134600b0ede85d1464aef8744000228f56b11921817d3887abc2f4249193872a` |
| Disc 2 | `6b8933737b658da9a37a5f56ae7e7c4dc8264600044293a8073ae84a0ae325a3` |
| Disc 3 | `ce9fe49d5294e1917cbe7b4a23d9aebc84b6306d362a78835ac0141fd14e200d` |
| Disc 4 | `9bd71f617c5885031aa31c428d471eccfc5a8071883422d7182557e73866bca8` |
| Firmware | Saturn BIOS 1.01a (USA), 512 KiB |
| Firmware SHA-256 | `96e106f740ab448cf89f0dd49dfbac7fe5391cb6bd6e14ad5e3061c13330266f` |
| Map | [`bios-1.01a-u.map.json`](bios-1.01a-u.map.json) |

The disc identity is the same for a CHD, a CUE/BIN and an ISO of this disc. Print it with `segarecomp saturn identify --disc <file>`. An ISO has no CD audio: use CHDs or CUE/BINs.

**Needs a segarecomp newer than v0.14.0.** Older ones refuse this map.

## What it covers

* the resident program and the modules of all four discs: the towns, the flights, the battles, the camp, the scenes and the menus. Code that several discs share is in the program once;
* the two places where the resident program changes its own code;
* the firmware's and the title's sound drivers, and the firmware's own menu for saved games.

It needs all four discs to build, and takes about ten minutes.

## How far it gets

**Every part of the game runs**: each of the title's 127 modes was started directly for a test, on every disc that holds it, and ran for 2,600 fields (43 seconds) with automatic input without a stop. From the title screen, the opening and the first flight play.

Changing the disc works as on a console: the end of a disc saves the game and asks for the next one. [This package](../../../patches/saturn/panzer-dragoon-saga/one-game/README.md) does it for you.

Not checked: finishing the game by playing it.

## Widescreen

The map names the two places where the title sets the edges of its view, so the title itself draws what lies at the sides. With the hardware renderer and *Widescreen Mode: Enhanced (Level 3)*, towns, flights, battles and scenes fill 16:9. Without widescreen the program does exactly what it did.

* A new window shape takes effect in the next area or scene.
* Movies, menus and texts stay 4:3.
* The radar stays where it was, and a wide window also shows it where the game has moved it out of the picture. [The package](../../../patches/saturn/panzer-dragoon-saga/one-game/README.md) puts both right. The other texts of a battle stay in the middle.

## Limits

* Tested with automatic input only, not by a person playing through.
* The pictures were looked at but, apart from single ones, not compared with an emulator reference. Neither pictures nor sound were compared with a console.
* Needs Saturn BIOS 1.01a (USA) and a North American machine profile, which the map states.

## Use it

Add the four discs to the segarecomp launcher and prepare the first: the map is found by itself. By hand: `segarecomp saturn build --disc <disc 1> --disc <disc 2> --disc <disc 3> --disc <disc 4> --firmware <bios> --map bios-1.01a-u.map.json --output out --runtime-dir <runtime> --cc cc`.
