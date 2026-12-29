# Panzer Dragoon (Saturn): status display at the edges

> In widescreen the energy bars go to the left edge of the window and the radar to the right edge.

**Status: version 0.1.0, not released yet. It needs a segarecomp newer than v0.13.0. Once it is in a patches release, the launcher offers it on the game's Mods tab and on the Mods page.**

| | |
|---|---|
| Platform | Sega Saturn, with the hardware renderer |
| Copy | Panzer Dragoon (Japan), GS-9015: data track `bf512662804c6010ecd15225c217125064ad1280ed1c68027118d23edbbe44f4` |
| BIOS | 1.00 (Japan), the one the [recompilation map](../../../../maps/saturn/panzer-dragoon/README.md) needs |
| Package | schema 3, one Luau script. Trusted code: neither a script nor native code is behind a security boundary |
| Capabilities | `drawing.read`, `drawing.edit`. It reads and writes no memory and touches no controls |
| Starts with | Widescreen: Enhanced Gameplay, Renderer: hardware. Your own choice wins |

The game is not changed: only where the picture shows those sprites. In 4:3, and with the software renderer, the display stays where the game puts it.

```sh
segarecomp mod pack patches/saturn/panzer-dragoon/widescreen-hud --out panzer-dragoon-wide-hud.segapatch
```

To install the file yourself, open the game in the launcher, choose the file on its **Mods** tab, and build it.

## How it knows the display

Its textures lie at the same places in video memory in every episode, and nothing else uses them.

## Tested

On Windows with an AMD card: all seven episodes in 21:9, two of them also in 16:9. Not tested: Metal (macOS) and Linux.
