# Ecco: The Tides of Time (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every level and in the stages seen from behind the dolphin**, the bars and the rings at the ends of the view, a pause menu with any level, a level choice on the title and gamepad rumble. One native provider, guest routines and typed edits; with the default options the provider writes no guest memory.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/widescreen.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the level, its graphics and clock, a demonstration, the dolphin's state, health and air, a stage's own health and the pause. **Writes only what the player chooses**: a level, the health and the air |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Ecco: The Tides of Time (USA) | `f185a304522cb3dddb7459c85d429d61ac15f11760fa057d3f8857b717164df7` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/ecco-the-tides-of-time/widescreen
segarecomp mod build patches/genesis/ecco-the-tides-of-time/widescreen --out ecco-the-tides-of-time-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install ecco-the-tides-of-time-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The game keeps 96 pixels of its level and of its backdrop ready on each side of the picture. Beside a picture in the middle of the view that is enough; the view stays inside the level, so near an end the picture moves sideways in it, and a guest routine keeps the ready part inside the level too. A backdrop that is no wider than the screen goes on as in a mirror.

**Levels that scroll in strips.** Eight levels scroll in strips of 16 pixels. The console has no scroll of its own for the strip that is only partly in the picture at the left edge, and the game hides it behind plain sprites. In the wide view these sprites are left out and the strip goes on with its neighbour.

**The stages seen from behind.** The sea bed of these stages, and of the title, is 1,024 pixels wide in the game itself: a wide view shows it. The water above, the surf and the night sky are 320 pixels wide and go on as in a mirror.

**What moves.** Edits and guest routines make fish, shells, crystals, bubbles and enemies visible up to 64 pixels beside the picture, and as far as the view goes at the right end of a level. A sprite that would come around to the other side of a wide view is parked out of sight.

**The status bars.** Health, air and the pause sign stand at the right end of the view, the rings still to swim through at the left one. CLASSIC keeps the game's own places, OFF hides them.

**Pictures without a level.** They stand in their own backdrop, as in a mirror. The golden frame of the echo map goes on to the ends of the view.

**Pause menu.** Start pauses the game as always; once the game's own pause is on, a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 37 levels | A leaves for that level, the way the dolphin leaves one through its end; out of a stage seen from behind too. **Changes gameplay** |
| STATUS BARS | WIDE (default), CLASSIC, OFF | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a bite or a sting, health lost without air, the end of a try, a meal and a breath |
| ENDLESS HEALTH | OFF (default), ON | lost health is written back; never revives. In a stage seen from behind, the stage's own health. **Changes gameplay** |
| ENDLESS AIR | OFF (default), ON | used air is written back. **Changes gameplay** |
| REFILL HEALTH AND AIR |  | both bars full; never revives. **Changes gameplay** |

**Choose a level.** On the title, or in the cave behind it, **C** opens a chooser: Left and Right change the level, A takes it, B leaves it. In the cave the level then starts at once. A small line in the picture says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of the water, the sky and the rocks; the dolphin and the fish stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/ecco-the-tides-of-time/README.md).

| Check | Result |
|---|---|
| Every one of the 37 levels of the chooser started at 2:1 and swum through by a script with health kept full, 2,900 frames each | 37 runs, no stop, no fault; a picture of each looked at |
| The game left alone at 2:1 for 6,000 frames: title, story and demonstrations | no stop, no fault |
| The pause menu and GO TO used in the running game at 16:9, in a level and in a stage seen from behind | the chosen level was reached |
| The patched game against the unpatched one at 4:3 in a reference emulator, the same input | the same frames for the opening stretch; then things that wake up earlier make the play differ |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Things wake up to 64 pixels earlier than in the original, so what they do can differ from it.
- A backdrop or a sky of the screen's width is mirrored, not new scenery: the game has none there.
- Without the package, segarecomp before [segarecomp#366](https://github.com/marinocg/segarecomp/pull/366) stops this game with a named reason soon after the start (it keeps interrupt routines in work memory). With that change the unpatched game runs too, but its stages seen from behind the dolphin still lose their line effects. The package leads the routines to the cartridge, keeps these effects, and works with segarecomp before and after that change.
- For the one image above only.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
