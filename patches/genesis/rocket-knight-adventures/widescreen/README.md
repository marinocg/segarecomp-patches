# Rocket Knight Adventures (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every section**, the status bar across the whole view, castle hangings beside the screens that have no scenery, a pause menu with any stage, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, published in patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/ram_code.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the section, the pause, the fade, the shaking of the picture, the life and the lives. **Writes only what the player chooses**: a section, the life, the lives |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Rocket Knight Adventures (USA) | `85831d4f7d35bf233b5581c3ed8c05bac64721f65713426bfa00d2f9a792a7aa` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/rocket-knight-adventures/widescreen
segarecomp mod build patches/genesis/rocket-knight-adventures/widescreen --out rocket-knight-adventures-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install rocket-knight-adventures-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The section beside the picture.** With the edits the game keeps its plane current for 96 pixels beside the picture instead of 32. What the plane does not hold comes from the game's own block map in memory. The game already draws its sprites 64 pixels beside the picture. The view stays inside the section, and inside the room where several rooms share one map.

**Code that ran from work memory.** The game keeps a small calculation and its line effects (colours under water, lava, the bending ground) as code in work memory. A recompiled program has none there: without this package a build of this game stops in the first section. `src/ram_code.asm` does the same work from the cartridge, at 4:3 too.

**Loose things.** One section stands on a slope of light that the game draws once: beside it stands its mirror image. Two sprites that the console uses as a mask hide what rises behind the bar in the prologue; the viewer does not know that trick, so the package leaves those pieces out, at 4:3 too.

**The status bar.** Lives and score stand at the left end of the view, the life at the right end, the bar's own ornaments between them. CLASSIC keeps them where the game has them, and only makes the bar longer.

**The castle wall.** Logos, title, options, stage cards, the story, the ending and the rooms of one screen have a stone wall with a blue hanging beside them. So has the first fight with the machine of stage 5, where the plane is the machine itself.

All side pictures are drawn by the package's own code, they are no asset, and they follow the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 28 places: the stages and their parts | A leaves for that place through the game's own loading. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a death, and a landing or an explosion that shakes the picture |
| FULL LIFE | OFF (default), ON | the life is written back after a hit; what kills at once still does. **Changes gameplay** |
| ENDLESS LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| REFILL LIFE |  | the full life; never revives. **Changes gameplay** |
| NINE LIVES |  | nine lives. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the place, A takes it, B leaves it. The next new game leaves its prologue for that place. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of skies, rock and water; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/rocket-knight-adventures/README.md).

| Check | Result |
|---|---|
| Every one of the 54 sections started by number and walked at 2:1, pictures at two moments of each looked at | no stop, no fault |
| Random play in the first 44 sections at 2:1, 9,000 frames in each of 8 runs, the lives kept | no stop, no fault, no lost line interrupt |
| GO TO, the stage chooser, STATUS BAR and the pause menu used in the running game | as described |
| The prologue, one fight and two scenes against the original game in an emulator | the same pictures inside the 320 pixels |
| Dither Blending on against off, 7 sections | fine patterns are smoother, figures stay sharp |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Rooms and scenes of one screen have a drawn wall beside them, not scenery: the game has none there.
- In the first fight with the machine of stage 5 the wall stands beside the picture for the whole fight.
- The slope of light in stage 7 is mirrored beside the picture, not continued.
- For the one image above only. Other releases are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
