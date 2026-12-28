# Ristar (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all 21 stages**, points, lives and stars at the ends of the view, the whole sky of the title, a drawn night sky beside the screens that have no scenery, a pause menu with any stage, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, published in patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, Europe, September 1994). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/ranges.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: what runs and its step, the stage, the pause, the stars, the lives, a death. **Writes only what the player chooses**: a stage, the stars, the lives |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Ristar (USA, Europe, September 1994) | `1debdd6853a5630fb5602fbc2f5f03a4a929f833d00e072e733cac573414f05a` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/ristar/widescreen
segarecomp mod build patches/genesis/ristar/widescreen --out ristar-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install ristar-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The stage beside the picture.** The columns come from the game's own map of the stage in memory. Far backgrounds are whole planes that go around. The view stays inside the stage. The slide of snow that FREON begins with goes around: its camera falls back by 512 pixels about once a second. The view stands still there, and the slope goes on at both sides.

**Objects.** The edits and `src/ranges.asm` bring objects in 64 pixels earlier, put them away 64 pixels later and draw them there, so nothing appears or vanishes in the picture's new columns. Four kinds of shots and pieces fly 64 pixels further.

**A program that ran from work memory.** Before each stage the game unpacks a small program into work memory and runs it there, to place the camera and the player. A recompiled program has none there: without this package a build of this game stops before the first stage. `src/ranges.asm` does that work instead, from the tables the game keeps in memory. This works at 4:3 too.

**The display.** Points and lives stand at the left end of the view, the stars at the right end. CLASSIC leaves them to the game; OFF hides them.

**The title and the flight.** The game's sky is wider than its picture. The title stands at the left end of the view and its galaxy goes on to the right; the flight between two planets has its sky on both sides.

**The night sky.** The logo, the story, the options, the round and area cards and the credits have gold stars on violet beside them. So has the last stage, one room of the picture's width; the display stays in the picture there.

All side pictures are drawn by the package's own code, they are no asset, and they follow the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 21 places: all stages in order | A leaves for that place through the game's own loading. **Changes gameplay** |
| DISPLAY | WIDE (default), CLASSIC, OFF | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit and a death |
| FULL LIFE | OFF (default), ON | the four stars are written back after a hit; what kills at once still does. **Changes gameplay** |
| ENDLESS LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| REFILL LIFE |  | four stars; never revives. **Changes gameplay** |
| NINE LIVES |  | nine lives. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the place, A takes it, B leaves it. The next new game begins there, with its round card. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of skies, water and walls; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/ristar/README.md).

| Check | Result |
|---|---|
| Every one of the 21 stages started by number and walked at 2:1, pictures looked at | no stop, no fault |
| Random play in all 21 stages at 2:1, 4 runs through all stages with each of 2 random seeds, stars and lives kept | 8 runs, no stop, no fault |
| GO TO, the stage chooser, DISPLAY and the pause menu used in the running game; the end of a stage, the flight, Continue and the whole credits | as described |
| The package at 4:3 against the original game in an emulator, the untouched title and demonstrations to frame 5,300 | the same pictures but for the hint on the title and some small animated sprites; loading takes some frames more or less |
| The map read for the columns against the cells the game itself drew, 25 seconds of play in each of 10 stages at 16:9 | the same cells, in the picture and 8 columns to its right; on the slide the view does not move |
| Dither Blending on against off, 7 pictures | fine patterns are smoother, figures stay sharp |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Cards, logos and the last stage have a drawn sky beside them, not scenery: the game has none there.
- Continue and Game Over have dark sides: the drawn sky follows the brightness of the game's own palette.
- As the flight to the next planet begins, the planet left behind is cut at the edge of the original picture for about a second: the game draws no more of it.
- GO TO is not offered in the course of bosses alone.
- For the one image above only. Other releases are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
