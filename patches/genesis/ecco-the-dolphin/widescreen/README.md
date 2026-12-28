# Ecco the Dolphin (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all 23 levels**, the health and air bars at the end of the view, a pause menu with any level, a level choice on the title and gamepad rumble. One native provider, guest routines and typed edits; with the default options the provider writes no guest memory.

**Status: version 0.1.0, published in patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, Europe). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/widescreen.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the graphics in use, the level, its clock, a demonstration, the dolphin's state, health and air, and the pause. **Writes only what the player chooses**: a level, the health and the air |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Ecco the Dolphin (USA, Europe) | `48b280520c4f1b36d43a252d4a137443a714f78832e17b729811ac0d28eefef7` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/ecco-the-dolphin/widescreen
segarecomp mod build patches/genesis/ecco-the-dolphin/widescreen --out ecco-the-dolphin-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install ecco-the-dolphin-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The game keeps 96 pixels of its level and of its backdrop ready on each side of the picture. Beside a picture in the middle of the view that is enough; the view stays inside the level, so near an end the picture moves sideways in it, and a guest routine keeps the ready part inside the level too.

**What moves.** Edits and guest routines make fish, shells, crystals, bubbles and enemies visible up to 64 pixels beside the picture, and as far as the view goes at the right end of a level. A sprite that would come around to the other side of a wide view is parked out of sight.

**The status bars.** Health and air stand at the left end of the view. CLASSIC keeps the game's own place, OFF hides them.

**Pictures without a level.** Pages of text stand in their own water, which goes on beside them as in a mirror. The title and the echo map go on in the colours of their own edges, and the logo in black.

**Pause menu.** Start pauses the game as always; once the game's own pause is on, a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | all 23 levels | A leaves for that level, the way the dolphin leaves one through its end. **Changes gameplay** |
| STATUS BARS | WIDE (default), CLASSIC, OFF | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a bite or a sting, health lost without air, the end of a try, a meal and a breath |
| ENDLESS HEALTH | OFF (default), ON | lost health is written back; never revives. **Changes gameplay** |
| ENDLESS AIR | OFF (default), ON | used air is written back. **Changes gameplay** |
| REFILL HEALTH AND AIR |  | both bars full; never revives. **Changes gameplay** |

**Choose a level.** On the title, or in the cave behind it, **C** opens a chooser: Left and Right change the level, A takes it, B leaves it. In the cave the level then starts at once. A small line in the picture says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of the water and of the rocks; the dolphin and the fish stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/ecco-the-dolphin/README.md).

| Check | Result |
|---|---|
| Every one of the 23 levels started at 2:1 and swum through by a script with health kept full, 3,500 frames each | 23 runs, no stop, no fault; a picture of each looked at |
| The game left alone at 2:1 for 7,000 frames: logo, title, story and demonstrations | no stop, no fault |
| The pause menu and GO TO used in the running game at 16:9 | the chosen level was reached |
| The patched game against the unpatched one at 4:3 in a reference emulator, the same input | the same frames in six of the levels compared; in the others things that wake up earlier make the play differ |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Things wake up to 64 pixels earlier than in the original, so what they do can differ from it.
- Around the title and the echo map there are colours, not scenery: the game has none there.
- Without the package, segarecomp before [segarecomp#366](https://github.com/marinocg/segarecomp/pull/366) stops this game with a named reason soon after the start (it keeps interrupt routines in work memory). The package leads them to the cartridge and works with segarecomp before and after that change.
- For the one image above only.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
