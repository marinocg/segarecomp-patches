# Golden Axe (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every stage**, the magic at the top and the lives and energy at the bottom moved to the ends of the view, stone walls where the game has only one screen, a pause menu, a stage choice on the title and gamepad rumble. One native provider and six typed 16-bit edits; with the default options no guest memory is written.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World, v1.1). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11) and `edits/scenery.edits` (a typed edit set of six 16-bit values) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the stage, the camera, the pause flag, the counts of both players and the energy of the foes. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL ENERGY), the lives (INFINITE LIVES), the magic (MAGIC ALWAYS FULL), the stage and the state that loads it (GO TO STAGE, the chooser) |
| Geometry claim | `aspect_max = 2:1`; 8 scenes (`stage-1` .. `stage-8`), each `scenery` + `actors` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Golden Axe (World, v1.1) | `e9f5340ecf8151253eb6fcda136c4d4d8940e373340ce2eeb2bf24f9f6c1004d` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/golden-axe/widescreen
segarecomp mod build patches/genesis/golden-axe/widescreen --out golden-axe-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install golden-axe-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The street beside the picture.** The street is a plane 512 pixels wide, and the game fills one column of blocks at the picture's edge as the camera moves. Five typed edits move that column further out, so the game itself draws 80 pixels of street on each side. The viewer shows the plane's own cells there.

**The ends of a stage.** The view stays inside the stage: near an end the picture moves sideways in the view. The view then goes further than the game's own name tables do. The package keeps the columns that the game has drawn, and shows them again there; the game's first drawing of a stage is moved to the right for the start. Columns that were never on the screen, after a state is loaded at the end of a stage for example, are the ones beside them turned around. A room narrower than the view goes on in its own edge, turned around.

**The iris.** The game closes and opens a stage with a dark frame of cells, only as wide as its own picture. Beside the picture each row goes on as the picture's edge does.

**The status bar.** Player 1's part stands at the left end of the view, player 2's at the right end. CLASSIC keeps the game's own place.

**Fighters beside the picture.** One edit widens the window in which the game keeps a sprite piece, from 64 to 96 pixels left of the picture. Movement and collision are unchanged.

**The water.** The crests at the shore of stage 2 are twelve sprites, only as wide as the picture. The package draws the same pieces beside it.

**Walls.** The title, the menus, the night camp, the map, the story and the ending are one screen wide. A wall of stone blocks stands beside them. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette. No street has it: neither the end of a stage nor a room narrower than the view.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1: a pause by player 2 is the game's own plain pause.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO STAGE | Stages 1 to 8 | A leaves for that stage through the game's own setup. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a blow that lands, a magic, a lost life, a new life and a meal |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. **Changes gameplay** |
| MAGIC ALWAYS FULL | OFF (default), ON | the magic is always as full as the character can carry. **Changes gameplay** |
| REFILL ENERGY | | full energy; never revives. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the shade at the edges of the ground and the dark walls of the caves; outlines and fighters stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/golden-axe/README.md).

| Check | Result |
|---|---|
| Every stage played from its start by a script at 2:1, 12,000 frames each, and the last one to the end of the credits | 8 runs, no stop, no fault |
| The same with two players at 2:1, 8,000 frames | 4 runs over stages 2, 4, 6 and 8, no stop, no fault |
| The start of every stage at 16:9, 3,600 frames each | 8 runs, no stop, no fault |
| Pictures of these runs | a sample from every run looked at: no gap, no repeated scenery, no cut fighter seen beside the picture |
| GO TO STAGE, INFINITE LIVES, INVINCIBLE and MAGIC ALWAYS FULL used in the running game against foes of full strength | the last stage was reached, energy, lives and magic stayed full |
| The patched game against the unpatched one at 4:3 | all eight stages: 15,800 frames, the camera and the state of the game the same in every one, and the pictures too, but for the title: it is 256 pixels wide, and the wall also fills the narrow strips beside it |
| The provider's own tests, in [`tests/`](../../../../tests) | the options, the menu, the chooser, the walls, the status bar, the rumble and the ends of the stages |

**This is not a natural-play claim**: the fighters had their energy and lives kept, the foes were weak, and nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Beside a room narrower than the view (stage 6 and the last one) stands its own edge turned around, not scenery of the game.
- The night camps are one screen, with walls beside it.
- For the World v1.1 image only. The World 1.0 release is another program.
- Foes are still created by the game's own rules, so some appear inside a margin of a wide view.
