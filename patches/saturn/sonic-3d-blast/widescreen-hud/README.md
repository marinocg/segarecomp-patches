# Sonic 3D Blast (Saturn): widescreen with the status display at the edges

> Starts the game in widescreen. The rings and the lives go to the left edge of the window, the five Flickies to the right edge.

**Status: version 0.1.0, not released yet. It needs a segarecomp newer than v0.13.0. Once it is in a patches release, the launcher offers it on the game's Mods tab and on the Mods page.**

| | |
|---|---|
| Platform | Sega Saturn, with the hardware renderer |
| Copy | Sonic 3D Blast (USA), MK-81062: data track `f76c7a303fb99c8ef300a6e89bcb517ced896921af2d2cfd1d07b81485d7141e` |
| BIOS | 1.01a (USA), the one the [recompilation map](../../../../maps/saturn/sonic-3d-blast/README.md) needs |
| Package | schema 3, one Luau script. Trusted code: neither a script nor native code is behind a security boundary |
| Capabilities | `drawing.read`, `drawing.edit`. It reads and writes no memory and touches no controls |
| Starts with | Widescreen: Enhanced Gameplay, Renderer: hardware. Your own choice wins |

The ground, scenery and enemies at the sides are drawn by the game itself, through its recompilation map. This package only changes where the picture shows the display. In 4:3, and with the software renderer, the display stays where the game puts it.

```sh
segarecomp mod pack patches/saturn/sonic-3d-blast/widescreen-hud --out sonic3d-wide-hud.segapatch
```

To install the file yourself, open the game in the launcher, choose the file on its **Mods** tab, and build it.

## What it changes

* **The display.** Its sprites use the same textures at the same places in every act.
* **The title card.** The game parks the card's coloured pieces just past the right edge of its own picture while an act starts. In widescreen they would be seen waiting there, so they are hidden.

The special stage's ring counter is in the middle and stays there. The pause picture, the menus and the movies stay 4:3.

## Tested

On Windows with an AMD card: all 22 acts and the special stage in 16:9, each started directly; the first act from the title screen also in 4:3 and 21:9. Not tested: Metal (macOS) and Linux.
