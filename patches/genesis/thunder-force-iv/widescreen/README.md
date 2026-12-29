# Thunder Force IV (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all ten stages**, enemies that fly in from the end of the wide view, the status bar in three parts over the whole view, a ship's hull beside the screens that have no scenery, a pause menu with any stage, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, published in patches release v0.10.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (Japan). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/stage.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the stage and the order of the first four, the pause, the ship, its claw and its shield, the score, the weapons, the ships that are left. **Writes only what the player chooses**: a stage, the ships, the weapons, the shield, the claw. The guest code keeps its own notes in work memory that the game never uses |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Thunder Force IV (Japan), 1 MiB | `1950560594416d2bba700c05c6ce21591647c59863fa4afe2d10f871f290679d` |

**Look at the SHA-256 first.** This is the Japanese release. The American one, Lightening Force, is another program. Another copy of the game is another image, and the package is refused for it.

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/thunder-force-iv/widescreen
segarecomp mod build patches/genesis/thunder-force-iv/widescreen --out thunder-force-iv-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install thunder-force-iv-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**A Japanese game on an overseas console.** The game starts on a console sold in Japan only, and it adds up its own first bytes and stops when one of them is changed. The edits tell it that the console is a Japanese one and leave those tests out, at 4:3 too.

**The stage beside the picture.** The game keeps both planes filled around the camera, 64 pixels to the left and more to the right, and gives every line its own scroll. The view shows them. In the last stage a great fire waits exactly beside the original picture until the machine lights it; it stays out of the view until then. The wipe between two stages goes on to the ends of the view.

**The last stage's gate and last room.** The game has the left half of the gate alone, the half that the original picture shows, and makes it late. The package shows the gate as soon as its place comes into the view, adds the right half (the left one, turned over) and covers the machine that hides behind it. The last room's map ends with the original picture too: the strip of wall on its left, which the game fills only in part, is completed from the rows the game has shown, and stands turned over on the right.

**Enemies.** They are called early and fly in from the end of the wide view; each one starts to act at the moment the game has for it. They live until they have left the wide view.

**The title.** The game fills the planes of its title with a console feature that segarecomp and the console do not carry out alike. The edits write the same values one by one.

**The status bar.** The score stands at the left end of the view, the weapons in the middle, the ships at the right end. CLASSIC keeps the three parts where the game has them.

**The hull.** Logos, title, choice of the stages, options, Continue, the list of pilots and the ending have the plates and lit windows of a great ship beside them.

All side pictures are drawn by the package's own code, they are no asset, and they follow the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 10 stages: STRITE, RUIN, AIR-RAID, DASER, VIOS, VOLBADOS, DESVIO, BIO-BASE, WALL, VERSUS | A leaves for that stage through the game's own loading. One of the first four stages keeps its place in the order the player chose; from VIOS on, all four count as finished. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a lost ship, a hit on the shield, a boss, and lightly for each destroyed enemy |
| ENDLESS SHIPS | OFF (default), ON | a lost ship is given back. **Changes gameplay** |
| ALL WEAPONS | OFF (default), ON | every weapon. **Changes gameplay** |
| SHIELD |  | a full shield. **Changes gameplay** |
| CLAW |  | the claw. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next new game begins there and skips the choice of the stages. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the shade of clouds, water and rock; ships and texts stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/thunder-force-iv/README.md).

| Check | Result |
|---|---|
| Every one of the ten stages started by number and toured at 2:1, pictures looked at | no stop, no fault |
| Random play at 16:9 and at 4:3 | no stop, no fault |
| GO TO, the stage chooser, the menu, the end of a stage, Game Over and Continue, the demonstration and the ending | as described |
| The same input at 4:3 and at 16:9 (STRITE, VIOS and WALL; a picture every 60 frames, below the status bar) | the 4:3 picture is in the wide one, pixel for pixel but for the list of pilots, a 256-pixel picture that has the hull in its own border too |
| VERSUS from the gate through the fight in the last room, at 4:3, 16:9 and 2:1 (a picture every 20 frames; the gate's strength lowered for the test) | the gate whole, the machine hidden until it breaks, no empty place beside the picture, the 4:3 picture in the 2:1 one pixel for pixel |
| Dither Blending on against off | the shade of clouds and rock is smoother, figures and texts stay sharp |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the status bar, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a picture-by-picture comparison with the original game at 4:3, a save state in the running game, a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Enemies live up to 64 pixels outside the original picture, at 4:3 too.
- Screens of one picture's width have a ship's hull beside them, not scenery: the game has none there.
- For the one image above only. Other releases, and other copies of this one, are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
