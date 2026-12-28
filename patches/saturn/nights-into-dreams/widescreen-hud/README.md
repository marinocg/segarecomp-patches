# NiGHTS into Dreams... (Saturn): status display at the edges

> In widescreen the panel with the spheres and the Ideya and the bar of the drill dash go to the left edge of the window, the score to the right edge. The time stays in the middle.

**Status: version 0.1.0, not released yet. It needs a segarecomp newer than v0.13.0. Once it is in a patches release, the launcher offers it on the game's Mods tab and on the Mods page.**

| | |
|---|---|
| Platform | Sega Saturn, with the hardware renderer |
| Copy | NiGHTS into Dreams... (USA, Brazil), MK-81020: data track `2d968b2f2d7b86c23d2d5b19d471bf2f7975864958013642aab772bab024acbc` |
| BIOS | 1.01a (USA), the one the [recompilation map](../../../../maps/saturn/nights-into-dreams/README.md) needs |
| Package | schema 3, one Luau script. Trusted code: neither a script nor native code is behind a security boundary |
| Capabilities | `drawing.read`, `drawing.edit`. It reads and writes no memory and touches no controls |
| Starts with | Widescreen: Enhanced Gameplay, Renderer: hardware. Your own choice wins |

The game is not changed: only where the picture shows those sprites. In 4:3, and with the software renderer, the display stays where the game puts it.

```sh
segarecomp mod pack patches/saturn/nights-into-dreams/widescreen-hud --out nights-wide-hud.segapatch
```

To install the file yourself, open the game in the launcher, choose the file on its **Mods** tab, and build it.

## How it knows the display

The digits of the score and the bar always use the same places in video memory. The panel's textures lie elsewhere in every stage, so it is recognised by its place and by how its first part is
drawn; after that part the game draws nothing but the display.

## Tested

On Windows with an AMD card: every dream and every boss in 21:9, each started directly; the first dream also in 16:9. Not tested: the two-player mode, Metal (macOS) and Linux.
