# Castle of Illusion starring Mickey Mouse (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 21:9 in every stage and in the castle's hall**, the status bar spread over the whole view, castle walls where there is nothing to see beside the picture, a pause menu, a stage choice and gamepad rumble. One native provider, plus the small guest routine that keeps the objects beside the picture alive.

**Status: version 0.1.0, published in patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, Europe). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`) with one `before` hook. Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11), `src/retry.asm` (guest-asm), `edits/activation.edits` (rom-edit-set) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `hook.function`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `host.log`, `output.rumble` |
| Guest memory | reads: the scroll records, maps and block tables of both planes, the objects' flags and the sprite buffer, the game mode, the pause flag, the stage, the power, the tries. **The provider writes only what the player chooses**: the power (INVINCIBLE, REFILL POWER), the tries (INFINITE TRIES), the stage and the mode that loads it (GO TO STAGE, the chooser) |
| Geometry claim | `aspect_max = 21:9`; 19 scenes (18 level shapes and `hall`), each `scenery` + `hud` + `actors` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Comfort, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Castle of Illusion starring Mickey Mouse (USA, Europe) | `2d535ff7eda650a64a9093ba6fabf8d5ac87801b898a76b591db41a1c8e47c4f` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/castle-of-illusion/widescreen
segarecomp mod build patches/genesis/castle-of-illusion/widescreen --out castle-of-illusion-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install castle-of-illusion-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9**, **2:1** or **21:9** in the viewer's widescreen setting.

## Which Castle of Illusion package?

This one replaces `activation-16x9`, `activation-21x9` and `widescreen-practice` for a player: it has their scenery, actors and early activation, and adds everything below. The older packages stay as they are; `activation-32x9` remains the choice for a 32:9 screen. Use one of them at a time.

## How it works

**The stage beside the picture.** The game keeps the whole level in work RAM. The provider rebuilds the columns beside the picture from that map for the exact frame being drawn; a backdrop that tiles is answered with the VDP's own words. The view slides smoothly to the stage's first and last column, so nothing beyond a stage is ever shown.

**The room that turns over.** In the toy stage the whole room turns upside down. The game does it with a squeezed picture and then builds its columns from the bottom of the map; the package follows both, so the columns beside the picture turn with the room and stay turned.

**Everything alive.** The game drops every sprite piece that lies more than 32 pixels beside its own picture, and creates objects only near it. The guest routine (the same as in `activation-21x9`) creates them a view earlier, and the provider draws the dropped pieces with the frame's own tiles. It compares the pieces with the frame's own sprite table first, so a piece is never drawn a frame early or late. **Earlier activation changes gameplay a little**: an enemy starts to move while it is still in a margin.

**The status bar.** Its ornamented borders run over the whole width, and POWER, TRIES, ITEMS and SCORE spread out to the corners. CLASSIC keeps the four together where the game has them.

**The castle's hall.** The hall with the doors is shown at full width too: its planes hold 512 pixels, of which the game keeps 88 beside the picture right. A 21:9 view ends in a stone pillar.

**Castle walls.** The title, the options, the story scenes and GAME OVER have nothing beside the picture. A stone wall with a gold cord and starlit windows stands there. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette: it fades in and out with the picture and is black when the picture is.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO STAGE | the game's 28 stages and bonus rooms | A leaves for that stage through the game's own stage loader. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost try, a new try and power back |
| INFINITE TRIES | OFF (default), ON | a lost try is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the power is written back. Falls still count. **Changes gameplay** |
| REFILL POWER | | full power; never revives. **Changes gameplay** |

**Choose a stage.** On the options screen, which the game opens after its title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next game starts there.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults. With the default options the provider writes no guest memory.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package.

**Know this first:** the viewer applies no picture enhancement to a frame that carries extra sprites from a package, and this package adds extra sprites in the stages of a wide view (the pieces beside the picture that the game drops). There the setting has no effect: Dither Blending off, *checkerboard* and *lines* gave the same pixels. It works at 4:3, and on the title, the options and the story scenes in every view.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/castle-of-illusion/README.md).

| Run | Result |
|---|---|
| All 28 stages and bonus rooms at 21:9, each entered directly and played to the right with jumps | 28 of 28 ran to the end, no typed stop, no provider fault; every one was looked at: complete scenery on both sides, no edge of a stage in view |
| From the options screen through the story, the hall and its first door into stage 1-1, at 16:9 | complete, walls beside the story scenes, scenery in the hall and the stage |
| The pause menu in the running game | REFILL POWER, INVINCIBLE and INFINITE TRIES write back one frame after the loss; GO TO STAGE left 1-3 for 2-1; STATUS BAR changes at once |
| The toy stage turning over, every frame of it at 21:9 | the columns beside the picture turn with it; no gap and no upright piece afterwards |
| The camera crossing 512 pixels, where the VDP's scroll wraps (two takes in 4-2) | the sides stay complete; before, their upper part was missing for one frame |
| The stage chooser | a start at 1-4 |
| 4:3 with the package against the original game | the six pictures compared are the same, pixel for pixel |

**This is not a natural-play claim**: stages were entered directly and nobody played the game from start to end. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- **Changes gameplay a little in every view**: objects beside the picture are created earlier than in the original game.
- The room of the boss in 4-3 shows a few pieces of scenery that the original hides with a sprite mask at the left edge of the picture: the product does not have this VDP rule yet, with or without the package.
- Enhancements that work on the picture have no effect in the wide view of a stage (see above).
- One-screen scenes have walls beside them, not scenery: the game has none there.

