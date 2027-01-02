# Mega Turrican - Director's Cut (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all seven stages and in Score Attack**, with enemies, shots and things beside the old picture too, the score and the energy at the ends of the view, a pause menu with every stage, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, internal (see `publication.json`): not in a release yet.** **It needs a segarecomp newer than v0.14.0** (product ADR 0434 and 0435); older ones stop in this game.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/pieces.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: what runs, the stage and its map, the camera, the energy, the lives, the mines and the time. **Writes only what the player chooses**: a stage, the energy, the lives, the time, the mines |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard`, Processor Speed 140 % |

| Original image | SHA-256 |
|---|---|
| Mega Turrican - Director's Cut (World) (Aftermarket) (Unl) | `f3be9ef778dbdcbcb7884ed98a8f6dae21fafbbe40f0368e52d9a2ca54722317` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/mega-turrican-directors-cut/widescreen
segarecomp mod build patches/genesis/mega-turrican-directors-cut/widescreen --out mega-turrican-directors-cut-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install mega-turrican-directors-cut-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The Director's Cut, not the cartridge of 1994.** This package is for the later release of 3 MiB with a menu in front. It holds the game twice: the first choices of its menu run one copy and SCORE ATTACK the other, so every edit is made in both.

**The stage beside the picture.** The game keeps the whole map of a stage in work memory. The provider reads the margins from there, each layer with its own speed. The game draws a layer in blocks of 16 pixels; where the map and the layer stand a part of a block apart, the margins follow the blocks that the picture shows. The view stays between the two ends of a stage. A layer that the game does not fill from a map goes around and is shown as it stands.

**Enemies, shots and things.** The game makes them near its picture and takes them away beyond it. The edits move both limits out as far as a view of 2:1 looks, and every piece of them is drawn there. So an enemy comes to life earlier than in the original, at 4:3 too.

**The HUD.** Score and lives stand at the left end, the time in the middle, the energy and the mines at the right end. CLASSIC keeps them together where the old picture was, OFF leaves them out.

**Pause menu.** Start pauses the game; over its pause a menu opens. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | STAGE 1 to STAGE 7 | A leaves for that stage through the game's own end of a stage. **Changes gameplay** |
| HUD | WIDE (default), CLASSIC, OFF | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a mine and a lost life |
| ENDLESS ENERGY | OFF (default), ON | the energy is written back. **Changes gameplay** |
| ENDLESS LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| ENDLESS TIME | OFF (default), ON | the clock of a stage stands still. **Changes gameplay** |
| REFILL ALL |  | energy and mines. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next new game begins there, in Score Attack too. A small line on the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) and **Processor Speed** (140 %) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game Dither Blending smooths the checkered shade of skies, rock and metal; figures stay sharp. Processor Speed removes the slowdown of stage 4: the game has it by itself, and the enemies beside the picture nearly double it. Choose Original to have it back. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/mega-turrican-directors-cut/README.md).

| Check | Result |
|---|---|
| All seven stages at 2:1, at their beginning and deep inside, with their great enemies; pictures looked at | no stop, no fault; the margins show the stage's own map |
| Enemies and things in the margins | drawn and moving there |
| Score Attack, the other copy of the game | the same |
| The title, the maker's logo, the story and the ending | the sides are filled or plain |
| GO TO, every form of the HUD, ENDLESS ENERGY, LIVES and TIME, REFILL ALL and the stage chooser used in the running game | as described |
| Late pictures (the game makes no step) in three scripted plays of stage 4 | at the console's speed 434 of 1,342, at 140 % none; the same plays without the wider reach of the enemies, at the console's speed: 244 |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: every stage's whole length, a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Enemies come to life earlier than in the original, also at 4:3 (see above).
- For the one image above only. Other releases are other programs.
- The pictures of the story and of the ending are 320 pixels wide and keep dark sides.
- The original cartridge of 1994 is another program; this package refuses it.
