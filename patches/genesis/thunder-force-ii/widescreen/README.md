# Thunder Force II (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all nine stages**, enemies that fly in from the end of the wide view, the status bar in two halves at the ends of the view, a hangar's walls beside the screens that have no scenery, a pause menu with any stage, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/stage.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the area and its part, the pause, the ship, the score, the weapons, the claws, the ships that are left. **Writes only what the player chooses**: a stage, the ships, the weapons, the claws, NO DAMAGE. The guest code keeps its own notes in work memory that the game never uses |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Thunder Force II (USA), 512 KiB | `d7015bd489cd6168d300f80f219d24007e590cbb1b7455fa2ef6ec7b734c4173` |

**Look at the SHA-256 first.** The header of this image does not match its content (its checksum is wrong, and the game refuses it with ROM ERROR); the package repairs the checksum. Another copy of the game is another image, and the package is refused for it.

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/thunder-force-ii/widescreen
segarecomp mod build patches/genesis/thunder-force-ii/widescreen --out thunder-force-ii-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install thunder-force-ii-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The stage beside the picture.** The guest code draws the game's own maps 64 pixels further on both sides, seen from above and from the side, so the console's own planes hold the stage around the picture. Three side stages end with their last boss at the edge of the map: there the last columns of the far plane are drawn once more, or the right end of the view would be black.

**Enemies and shots.** Enemies of the side stages are called early and fly in from the end of the wide view; each one starts to act at the moment the game has for it. Seen from above, the places from which enemies come lie 64 pixels further out. An enemy that is still outside the original picture holds its fire. Shots and bullets live until they have left the wide view.

**Code in work memory.** The game puts its interrupt routine and two instructions together in work memory and runs them there. A recompiled program has none there: without this package a build of this game stops as it starts. `src/stage.asm` and the edits choose the same routines in the cartridge. This works at 4:3 too.

**The status bar.** The score and the weapons stand at the left end of the view, the best score and the ships at the right end. CLASSIC keeps them where the game has them, and only makes the bar longer.

**The hangar.** Logo, title, options, the texts between the stages, Continue, the ending and the credits have the steel walls of a hangar beside them.

All side pictures are drawn by the package's own code, they are no asset, and they follow the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 9 stages: AREA 1 ABOVE and AREA 1 SIDE to AREA 4 SIDE, then AREA 5 | A leaves for that stage through the game's own loading. An overhead or a side stage begins as after a finished one, with GOOD LUCK while it loads. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a lost ship, a base or a boss, and lightly for each hit enemy |
| ENDLESS SHIPS | OFF (default), ON | a lost ship is given back. **Changes gameplay** |
| ALL WEAPONS | OFF (default), ON | every weapon, seen from above and from the side; never taken away again by OFF. **Changes gameplay** |
| NO DAMAGE | OFF (default), ON | nothing hits the ship. **Changes gameplay** |
| CLAWS |  | two claws. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next new game begins there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. In the scenes compared this game has no pattern that the filter touches: the pictures were the same with it on and off, so it does no harm. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/thunder-force-ii/README.md).

| Check | Result |
|---|---|
| Every one of the nine stages started by number and played at 2:1 with random input, four of them for about 13,000 frames, pictures looked at | no stop, no fault |
| The console's planes against the game's maps, all stages, 984 places each | the same everywhere |
| Two side stages finished into the next area, the last area into the whole ending and the credits | as in the game, with the hangar beside the texts |
| GO TO, every option, the stage chooser, Game Over, Continue and the demonstrations; 16:9 and 4:3 with random input | as described, no stop |
| The same input at 4:3 and at 16:9 (areas 1 above, 1 side and 3 side; a picture every 100 frames, below the status bar) | the 4:3 picture is in the wide one, pixel for pixel |
| Dither Blending on against off | the same pictures: nothing in them is dithered in the way the filter looks for |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the status bar, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a picture-by-picture comparison with the original game at 4:3, a save state in the running game, a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Enemies live up to 64 pixels outside the original picture, at 4:3 too.
- Screens of one picture's width have a hangar's walls beside them, not scenery: the game has none there.
- An overhead stage was not finished by destroying its last base in a test run: the routine that ends it is the game's own and is not changed.
- The last columns of the far plane are repeated at the end of the side stages of areas 1 to 3: the game's maps end there.
- For the one image above only. Other releases, and other copies of this one, are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
