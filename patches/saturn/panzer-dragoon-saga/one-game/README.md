# Panzer Dragoon Saga (Saturn): four discs, one game

> The game changes its own discs: no screen to open the drive at, and no menus on the way to your save. In widescreen the radar sits at the right edge.

**Status: version 0.1.0, not released yet. It needs a segarecomp newer than v0.14.0.**

| | |
|---|---|
| Platform | Sega Saturn |
| Copy | Panzer Dragoon Saga (USA), MK-81307, four discs. Disc 1's data track: `134600b0ede85d1464aef8744000228f56b11921817d3887abc2f4249193872a` |
| BIOS | 1.01a (USA), the one the [recompilation map](../../../../maps/saturn/panzer-dragoon-saga/README.md) needs |
| Package | schema 3, one Luau script. Trusted code: neither a script nor native code is behind a security boundary |
| Capabilities | `disc.change`, `input.read`, `input.intercept`, `memory.read.sh2.high_ram`, `drawing.read`, `drawing.edit`. It writes no memory |
| Starts with | Widescreen: Enhanced Gameplay, Renderer: hardware. Your own choice wins |

Build the game from all four discs with its recompilation map: that makes one program. This package is for that program.

```sh
segarecomp mod pack patches/saturn/panzer-dragoon-saga/one-game --out panzer-dragoon-saga-one-game.segapatch
```

To install the file yourself, open the game in the launcher, choose the file on its **Mods** tab, and build it.

## What it does

* **At the end of a disc** the game lets you save and then asks for the next disc. After two seconds the package puts that disc in and starts the console again, as the game expects, and taps Start until the list of saves is there. Choose your save and play on. Any button you press stops the tapping.
* **Loading a save of another disc** works the same way: the game asks for its disc and gets it. You then choose the save once more.
* **In widescreen** the radar of the flights and battles moves to the right edge of the window. Where the game hides it, it stays hidden: without this package a wide window shows it during scenes.

The game still restarts at a disc change, because it does so itself. Save when it asks you to: nothing else carries over, as on a console.

## Widescreen

The map makes the 3D parts of the game fill the window; this package only moves the radar. The other texts of a battle stay where the game puts them, and movies and menus stay 4:3. With the software renderer, or in 4:3, nothing moves.

## Tested

With automatic input: saving on the disc 2 request, the change from disc 1 to 2, the way to the list of saves, a save of disc 1 loaded on disc 2, and the change back. The request was reached by a test that started it directly, not by playing disc 1 to its end. The requests for discs 3 and 4 use the same rule and were not tried with a save. The radar was looked at in 480x224 in a flight, a scene and over water, on Windows.

Not tested: playing the game through, macOS and Linux.
