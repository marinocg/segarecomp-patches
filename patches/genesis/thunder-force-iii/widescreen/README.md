# Thunder Force III (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all eight stages**, enemies that fly in from the end of the wide view, the status bar in three parts over the whole view, a ship's hull beside the screens that have no scenery, a pause menu with any stage, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/stage.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the stage and the finished ones, the cameras and the game's maps, the pause, the ship and its shield, the score, the ships that are left. **Writes only what the player chooses**: a stage, the ships, the weapons, the shield, the claw. The guest code keeps its own notes in work memory that the game never uses |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Thunder Force III (USA), 512 KiB | `ca2db5bca57f09f0c4d81ba0d4785adb35af7b4e84e3d6efe5fb0e7cd88bb048` |

**Look at the SHA-256 first.** This image is damaged: the data of its SEGA logo is destroyed, and one bit of the title's logo is wrong. The package leaves the SEGA logo out and corrects that bit. Another copy of the game is another image, and the package is refused for it.

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/thunder-force-iii/widescreen
segarecomp mod build patches/genesis/thunder-force-iii/widescreen --out thunder-force-iii-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install thunder-force-iii-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The stage beside the picture.** What the console's planes hold is shown as it is; the columns that lie further ahead come from the game's own maps in work memory. Water, clouds and other lines that scroll on their own are whole planes that go around. Before the first column of a stage stands its mirror image.

**Enemies and shots.** Enemies are called early and fly in from the end of the wide view; each one starts to act at the moment the game has for it. Enemies, their bullets and the player's shots live until they have left the wide view.

**Code in work memory.** The game puts its interrupt routine and two instructions together in work memory and runs them there. A recompiled program has none there: without this package a build of this game stays black. `src/stage.asm` and the edits choose the same routines in the cartridge. This works at 4:3 too.

**The status bar.** The score stands at the left end of the view, the weapons in the middle, the ships at the right end, with a girder between them. CLASSIC keeps the three parts where the game has them.

**The hull.** Title, choice of a stage, briefing, options, Continue and the ending have the plates and lit windows of a great ship beside them.

All side pictures are drawn by the package's own code, they are no asset, and they follow the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 8 stages: HYDRA, GORGON, SEIREN, HAIDES, ELLIS, CERBERUS, ORN BASE, ORN CORE | A leaves for that stage through the game's own loading. From ORN BASE on, the first five stages count as finished. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a lost ship, a hit on the shield, a boss, and lightly for each destroyed enemy |
| ENDLESS SHIPS | OFF (default), ON | a lost ship is given back. **Changes gameplay** |
| ALL WEAPONS | OFF (default), ON | every weapon. **Changes gameplay** |
| SHIELD |  | a full shield; never revives. **Changes gameplay** |
| CLAW |  | the claw. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next new game begins there and skips the choice of a stage. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the shade of water and far scenery, about 4 of 100 points of a picture; ships and texts stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/thunder-force-iii/README.md).

| Check | Result |
|---|---|
| Every one of the eight stages started by number and toured at 2:1, pictures looked at | no stop, no fault |
| Random play for 6,000 frames at 2:1 and at 16:9, and a run at 4:3 | no stop, no fault |
| GO TO, the stage chooser, the menu, Game Over and Continue, the demonstration and the ending | as described |
| The same input at 4:3 and at 16:9 (HYDRA, HAIDES and ORN BASE; a picture every 100 frames, below the status bar) | the 4:3 picture is in the wide one, pixel for pixel |
| Dither Blending on against off | the shade of the water is smoother, figures and texts stay sharp |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the status bar, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a picture-by-picture comparison with the original game at 4:3, a save state in the running game, a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Enemies live up to 64 pixels outside the original picture, at 4:3 too.
- Screens of one picture's width have a ship's hull beside them, not scenery: the game has none there.
- Before the first column of a stage the view shows the mirror image of its beginning.
- For the one image above only. Other releases, and other copies of this one, are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
