# Golden Axe II (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every stage**, the status bar at the two ends of the view, stone walls where the game has only one screen, a pause menu, a stage choice on the title and gamepad rumble. One native provider and 35 typed 16-bit edits; with the default options no guest memory is written.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.14.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11) and `edits/scenery.edits` (a typed edit set of 35 16-bit values) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the stage, the camera, the pause flag, the energy, lives and magic books of the fighters and the energy of the foes. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL ENERGY), the lives (INFINITE LIVES), the magic books (MAGIC ALWAYS FULL), the stage and the state that loads it (GO TO STAGE, the chooser) |
| Geometry claim | `aspect_max = 2:1`; 7 scenes (`stage-1` .. `stage-7`), each `scenery` + `actors` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Golden Axe II (World) | `5fb310a3b4f25121d4340ad9e7d1ca8a305032d74a6a14b151d6911e41dd1005` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/golden-axe-2/widescreen
segarecomp mod build patches/genesis/golden-axe-2/widescreen --out golden-axe-2-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install golden-axe-2-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The street beside the picture.** The street is a plane 512 pixels wide, and the game fills one column of blocks at the picture's edge as the camera moves. Typed edits move that column two blocks further out, so the game itself draws 88 pixels of street on each side. The viewer shows the plane's own cells there. The game already keeps its fighters and things that far beside the picture.

**The ends of a stage.** The view stays inside the stage: near an end the picture moves sideways in the view. The view then goes further than the game's own name tables do. The package keeps the columns that the game has drawn, and shows them again there; the game's first drawing of a stage is moved to the right for the start. Columns that were never on the screen, after a state is loaded at the end of a stage for example, are the ones beside them turned around. A room narrower than the view goes on in its own edge, turned around.

**The status bar.** Player 1's part stands at the left end of the view, player 2's at the right end. CLASSIC keeps the game's own place.

**Walls.** The title, the menus, the map, the story, the duels and the ending are one screen wide. A wall of stone blocks stands beside them. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette. No street has it: neither the end of a stage nor a room narrower than the view.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1: a pause by player 2 is the game's own plain pause.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO STAGE | Stages 1 to 7 | A leaves for that stage through the game's own map. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a blow that lands, a magic, a lost life, a new life and a meal |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. **Changes gameplay** |
| MAGIC ALWAYS FULL | OFF (default), ON | the magic is always as full as the character can carry. **Changes gameplay** |
| REFILL ENERGY | | full energy; never revives. **Changes gameplay** |

**Choose a stage.** On the title and in its menu, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the dark rocks and the scenery behind a magic; outlines and fighters stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/golden-axe-2/README.md).

| Check | Result |
|---|---|
| Every stage played from its start by a script at 2:1, 12,000 frames each, and the last one to the end of the credits | 7 runs, no stop, no fault |
| The same with two players at 2:1 and 16:9, 9,000 frames | 7 runs over all stages, no stop, no fault. The duel mode in 4 more |
| The start of every stage at 16:9, 3,600 frames each | 7 runs, no stop, no fault |
| Pictures of these runs | a sample from every run looked at: no gap, no repeated scenery, no cut fighter seen beside the picture |
| GO TO STAGE, INFINITE LIVES, INVINCIBLE and MAGIC ALWAYS FULL used in the running game against foes of full strength | the last stage was reached, energy, lives and magic stayed full |
| The patched game against the unpatched one at 4:3 | all seven stages: 14,700 frames, the camera and the state of the game the same in every one, and the pictures too, but for 13 frames at the start of a stage, where the game's own opening wipe draws its columns in another order |
| The provider's own tests, in [`tests/`](../../../../tests) | the options, the menu, the chooser, the walls, the status bar, the rumble and the ends of the stages |

**This is not a natural-play claim**: the fighters had their energy and lives kept, the foes were weak, and nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- For the World image only. Other releases are other programs.
- Golden Axe II needs a segarecomp build with the VDP fixes of December 2026 (a write after a finished fill, a register word between two data words, the display-enable bit). Without them pictures are damaged and the game can stop; v0.13.0 does not have them.
- Foes are still created by the game's own rules, so some appear inside a margin of a wide view.
