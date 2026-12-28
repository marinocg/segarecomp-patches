# Castlevania: Bloodlines (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every room of the six stages**, the status bar over the whole view, candle-lit crypt walls where there is nothing to see beside the picture, a pause menu, a stage choice on the title and gamepad rumble. One native provider: no ROM edit and no guest code, and with the default options no guest memory is written.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11), nothing else |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.rom`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the game mode and its step, the pause flag, the room, the camera, the energy, the lives, and three small tables of the image that say how the saws of 4-8 are put together. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL ENERGY), the lives (INFINITE LIVES), the room and the mode that loads it (GO TO STAGE, the chooser), and the title's countdown while the chooser is open |
| Geometry claim | `aspect_max = 2:1`; 6 scenes (`stage-1` .. `stage-6`), each `scenery` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Comfort, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Castlevania: Bloodlines (USA) | `5bfe171f5c251600972c412d30a7a2e751c8ab4098163920e51a280298818ebd` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/castlevania-bloodlines/widescreen
segarecomp mod build patches/genesis/castlevania-bloodlines/widescreen --out castlevania-bloodlines-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install castlevania-bloodlines-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The room beside the picture.** The game keeps both of its planes right for at least 80 pixels on each side of the 320-pixel picture. So nothing is streamed or invented: the VDP's own words are the scenery, and the package decides only how much of them may be seen. The view stays inside the room: near an end the picture moves sideways in the view, so the end of a room is the edge of the screen.

**Backdrops of one screen.** Some far backdrops fill only 40 to 60 of the plane's 64 columns; what follows is empty. They are continued by their own mirror image, which has no seam.

**The black curtain of 2-5 and 6-1.** Here the game hides a broken column at the left edge of the television picture behind six black sprites. In a wide view that strip would stand inside the picture: the package leaves it out and gives the column behind it the height of its neighbour.

**The leaning tower of 3-5.** The game leans the tower by giving every column of 16 pixels its own height, and the VDP holds such heights for the 20 columns of its own picture only. The lean is a straight line, so the package carries it on to both ends of the view, at every angle.

**The saws of 4-8.** Each saw is two halves and the discs that cut its notches, and the game hides each of these parts as soon as it has left the television picture. Beside it the package draws the missing parts with the frame's own tiles, so a saw is whole until it has left the view.

**The status bar.** Its frame goes to the ends of the view, the score and the energy stand at the left, the weapon in the middle, the stage and the gems at the right. CLASSIC keeps the game's own arrangement.

**Crypt walls.** The title, the menus, the maps, GAME OVER and rooms of one screen have nothing beside the picture. A stone wall with candles in arched niches stands there. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette: it fades in and out with the picture.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO STAGE | the game's stages and their sections, 1-1 to 6-11 | A leaves for that section through the game's own setup. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost life and a new life |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. Falls still count. **Changes gameplay** |
| REFILL ENERGY | | full energy; never revives. **Changes gameplay** |

**Choose a stage.** On the title's menu, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only difference the package makes to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults. With the default options the provider writes no guest memory.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game the dotted waterfall of 2-2 becomes translucent and the dotted skies smooth. *Lines* looks good as well. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/castlevania-bloodlines/README.md).

| Run | Result |
|---|---|
| All 76 rooms at 2:1 and again at 16:9, each entered directly and played to the right with jumps and the whip | 152 of 152 ran to the end, no typed stop, no provider fault; every room was looked at |
| From power-on through the title, the choice of John and of Eric, the map and the opening into stage 1-1 | complete with both |
| The leaning tower of 3-5, 474 frames in a row at 2:1, leaning to both sides and upright | the scenery reaches both ends in every frame |
| The saws of 4-8, 361 frames in a row at 2:1 | whole at both sides in every frame, no seam between a drawn half and the game's own |
| The pause menu in the running game | REFILL ENERGY, INVINCIBLE and INFINITE LIVES write back one frame after the loss; GO TO STAGE left 1-2 for 1-4 |
| 4:3 with the package against the original game, 36 pictures from power-on into stage 1-1 | the same pixels, but for the chooser's line on the title |

**This is not a natural-play claim**: rooms were entered directly with full energy and nobody played the game from start to end. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Objects are still created by the game's own rules, so some appear inside a margin of a wide view.
- One-screen rooms have walls beside them, not scenery: the game has none there.
- For the USA image only. The European and Japanese releases are other programs.
