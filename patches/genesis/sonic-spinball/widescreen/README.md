# Sonic the Hedgehog Spinball (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 on all four tables**, the scoreboard across the whole view, a backglass with bulbs beside the screens that have no table, a pause menu, a table choice on the title and gamepad rumble. One native provider, guest routines and typed edits; with the default options the provider writes no guest memory.

**Status: version 0.1.0, internal (see `publication.json`): not in a release yet.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/streaming.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the mode of the game, the table, the pause, whose turn it is, the balls, emeralds and speed. **Writes only what the player chooses**: the balls, and two words the game does not use that ask for a table |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Sonic the Hedgehog Spinball (USA) | `d64c3c6c8439e5e5fb899122025321bb3f33c7d343facfc21b93f0c62ca2dc16` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/sonic-spinball/widescreen
segarecomp mod build patches/genesis/sonic-spinball/widescreen --out sonic-spinball-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install sonic-spinball-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The table beside the picture.** The planes of a table are 64 cells wide, but the game keeps only the 41 columns of its own picture current. Guest routines make its own streaming step keep the whole of both planes current instead, so the columns beside the picture are the real table. The view stays inside the table: near an end the picture moves sideways in it.

**What moves.** The parts of a table that are awake, its flippers, rings, targets and effects reach 64 pixels further on both sides. A part that is awake earlier moves earlier, so a machine can stand in another phase than in the original.

**The scoreboard.** Its empty display cell goes on to both ends of the view. CLASSIC leaves black there.

**The backglass.** The title, the options, the story, the bonus rooms and the score table are one screen wide. A cabinet's side with bulbs and stars stands beside them. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | TOXIC CAVES, LAVA POWERHOUSE, THE MACHINE, SHOWDOWN | A leaves for that table the way the game goes to the next one. **Changes gameplay** |
| SCOREBOARD | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for bumpers, flippers and walls, an emerald, a lost ball and a new one |
| INFINITE BALLS | OFF (default), ON | a lost ball is written back. **Changes gameplay** |
| ONE MORE BALL |  | one ball more, nine at most. **Changes gameplay** |

**Choose a table.** On the title, **C** opens a chooser: Left and Right change the table, A takes it, B leaves it. The next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade in the caves and pipes; the ball and the rails stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/sonic-spinball/README.md).

| Check | Result |
|---|---|
| Every table played by a script at 2:1, 9,000 frames each | 4 runs, no stop, no fault; pictures of each looked at |
| The cells beside the picture against the same cells once they were in it, random play | no wrong cell on three tables; the third one's were judged by eye, its cells change too often to compare |
| GO TO, the chooser, INFINITE BALLS and the scoreboard used in the running game | every table was reached; a lost ball came back in the next frame |
| The patched game against the unpatched one at 4:3 | the same game, not the same frames: loading takes a frame or two more or less and parts wake earlier, and on a pinball table a small difference soon grows |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- The bonus rooms and the score table have the backglass beside them, not scenery: the game has none there.
- A machine beside the picture runs before the original would start it, so a table is not the same frame by frame.
- For the USA image only. Other releases are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
