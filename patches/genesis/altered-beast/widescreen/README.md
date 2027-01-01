# Altered Beast (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all five rounds**, the status bar across the whole view, the title's own wall beside the title, a pause menu with every round and every beast, a round choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, internal (see `publication.json`): not in a release yet. It needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, Europe). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/columns.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the round and its length, the pause, who plays, the energy, the lives and the form of both fighters. **Writes only what the player chooses**: a round, the energy, the lives, a beast |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Altered Beast (USA, Europe) | `cbe8baeab2efe531a674f53bfddd0c7944cfe2dcda6446ef300f98254f8e80bc` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/altered-beast/widescreen
segarecomp mod build patches/genesis/altered-beast/widescreen --out altered-beast-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install altered-beast-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The round beside the picture.** The game draws its street 80 pixels ahead of the picture and keeps what has passed. With the edits a round's first drawing begins further right too, and the end of a round is not overwritten, so the plane holds what a wide view needs. The view stays between the first and the last column of a round: at its start the fighter stands a little left of the middle.

**Figures.** The game lets its figures live up to 128 pixels beside its picture, but draws them only near it. The edits widen that window to the whole view. Who comes from a side begins 84 pixels further out than in the original, beside a view of 2:1, and walks in from there; so it reaches the fighter a little later, at 4:3 too. Who rises from the ground or falls from above appears where it always did.

**Code and sound.** The game runs a small routine from work memory, and its voices each bring a sound program of their own. A recompiled program has no code there: without this package a build of this game stops at its start. The edits and `src/columns.asm` do the same work from the cartridge, at 4:3 too.

**The status bar.** The scores and the lives stand at the ends of the view and the band goes all the way; the energy stays in the middle, where the game draws it. CLASSIC keeps them where the game has them.

**Title, change and other screens.** The wall behind the title and the flames of a change are turned around at the picture's edges. The other screens stand on one colour, which goes on.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | ROUND 1 to ROUND 5 | A leaves for that round through the game's own loading. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost life, a power-up and the change into a beast |
| FULL ENERGY | OFF (default), ON | the energy is written back after a hit. **Changes gameplay** |
| ENDLESS LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| REFILL ENERGY |  | the full energy. **Changes gameplay** |
| BEAST NOW | THE ROUND'S, WOLF, TIGER, BEAR, DRAGON | A changes the fighter into that beast at once, with the game's own change. **Changes gameplay** |

**Choose a round.** On the title, **C** opens a chooser: Left and Right change the round, A takes it, B leaves it. The next new game begins there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of skies, ground and stone; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/altered-beast/README.md).

| Check | Result |
|---|---|
| All five rounds at 2:1, 5,000 to 9,000 frames each, pictures of the whole way looked at; round 3 also at 16:9 | no stop, no fault, no lost line interrupt |
| A run without any helper into GAME OVER | no stop, no fault |
| Title, demonstration, options, sound test, a won round, the ending and its credits at 2:1 | the sides are filled |
| GO TO, the round chooser, BEAST NOW, STATUS BAR and every other row used in the running game | as described |
| 41 moments of play against the original game in an emulator, at 4:3 | 39 the same to the pixel; in the other two a sliver of a figure stands at the picture's edge that the original leaves out |
| Five rounds of random play in an emulator, 2,400 frames each: figures that come into being inside the margins of a view of 2:1 | 3; without the edits for who comes from a side, 43 |
| Two players in a round at 2:1 | scores and lives stand at both ends, the energy of both in the middle |
| Dither Blending on against off | fine patterns are smoother, figures stay sharp |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Who comes from a side has a longer way than in the original, also at 4:3 (see above).
- For the one image above only. Other releases are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
