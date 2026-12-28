# Sparkster (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every section**, the status bar across the whole view, an airship's hull beside the screens that have no scenery, a pause menu with any stage, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: where the game stands, the section, the pause, the shaking of the ground, the life and the lives. **Writes only what the player chooses**: a section, the life, the lives |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Sparkster (USA) | `294a86923ca3aaeabcd8edcf27e428b7ace30d6774937e6db83563d80932b654` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/sparkster/widescreen
segarecomp mod build patches/genesis/sparkster/widescreen --out sparkster-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install sparkster-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The section beside the picture.** The game keeps its planes current for 32 pixels beside the picture. What lies further away comes from the game's own maps in memory, for the far plane too where it has one. Far backgrounds without a map are whole planes that go around. The view stays inside the section.

**Objects.** The edits bring objects in 64 pixels earlier and put them away later, so nothing appears or vanishes in the picture's new columns.

**A pause the game takes.** Two routines wait for a number of frames that stands behind their call, and return past it in a way a recompiled program cannot follow: without this package a build of this game stops in the logos. Two edits let them return by a computed jump. This works at 4:3 too.

**The status bar.** Lives, life and rocket stand at the left end of the view, gems and the item at the right end. CLASSIC keeps them where the game has them, and only makes the bar longer.

**The hull.** Logos, title, options, password, the story, the ending and the credits have the steel hull of an airship beside them. The two halls of the last fights are as wide as the picture and symmetrical: they go on as their own mirror image.

All side pictures are drawn by the package's own code, they are no asset, and they follow the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 21 places: the stages and their parts | A leaves for that place through the game's own loading. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a death and shaking ground |
| FULL LIFE | OFF (default), ON | the life is written back after a hit; what kills at once still does. **Changes gameplay** |
| ENDLESS LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| REFILL LIFE |  | five hearts; never revives. **Changes gameplay** |
| NINE LIVES |  | nine lives. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the place, A takes it, B leaves it. The next new game leaves the last scene of its story for that place. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of water, sand and stone; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/sparkster/README.md).

| Check | Result |
|---|---|
| Every section started by number and walked at 2:1, pictures looked at | no stop, no fault |
| Random play in every stage at 2:1, 9,000 frames in each of 8 runs, the lives kept | no stop, no fault |
| GO TO, the stage chooser, STATUS BAR and the pause menu used in the running game | as described |
| The package at 4:3 against the original game in an emulator, start-up to the first stage | the same pictures but for the hint on the title (its 256-pixel pictures were judged by eye); loading takes some frames more or less |
| Dither Blending on against off, 7 sections | fine patterns are smoother, figures stay sharp |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Screens of one picture's width have a drawn hull beside them, not scenery: the game has none there.
- The two halls at the end are mirrored beside the picture, not continued.
- Section names in GO TO are this package's own.
- For the one image above only. Other releases are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
