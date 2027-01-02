# Akumajou Dracula X (Saturn): widescreen with the status display at the edges

> Starts the game in widescreen. The displays of Richter and Alucard go to the left edge of the window, the gauge of a stage's last enemy to the right edge.

**Status: version 0.1.0, not released yet. It needs a segarecomp newer than v0.14.0. Once it is in a patches release, the launcher offers it on the game's Mods tab and on the Mods page.**

| | |
|---|---|
| Platform | Sega Saturn, with the hardware renderer |
| Copy | Akumajou Dracula X: Gekka no Yasoukyoku (Japan), T-9527G: data track `1902b428c12b7cc2b095a05667d6f546f742340eff7ef726fa348f833d972c43` |
| BIOS | 1.00 (Japan), the one the [recompilation map](../../../../maps/saturn/akumajou-dracula-x/README.md) needs |
| Package | schema 3, one Luau script. Trusted code: neither a script nor native code is behind a security boundary |
| Capabilities | `drawing.read`, `drawing.edit`. It reads and writes no memory and touches no controls |
| Starts with | Widescreen: Enhanced Gameplay, Renderer: hardware. Your own choice wins |

The rooms at the sides are drawn by the game itself, through its recompilation map, and end where the room ends. This package only changes where the picture shows the display. In 4:3, and with the software renderer, the display stays where the game puts it.

```sh
segarecomp mod pack patches/saturn/akumajou-dracula-x/widescreen-hud --out dracula-x-wide-hud.segapatch
```

To install the file yourself, open the game in the launcher, choose the file on its **Mods** tab, and build it.

It works together with the [English text](../english/README.md): turn both on.

## What it changes

* **The display.** Richter's and Alucard's are recognised by one sprite each, and what is drawn after it in the same corner moves along.
* **The gauge of a stage's last enemy.** Until the fight the game parks it just past the right edge of its own picture, where a wide window would show it. It now waits past the edge of the window.

Menus, movies and texts stay 4:3.

## Tested

With automatic input: Richter's prologue and Alucard's first rooms. Not tested: Maria's game, later stages, macOS, and a real graphics processor on Linux.
