# QuackShot Starring Donald Duck (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all nine places of the world**, with everybody who lives there beside the old picture too, the status panel across the whole view, a menu with all 47 ways in, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, internal (see `publication.json`): not in a release yet.** **It needs a segarecomp newer than v0.14.0**, one that knows cartridges in two pieces (product ADR 0433); older ones refuse the game.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World, Rev A). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/pieces.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: what runs, the place and its area, the map of the area, the power, the temper, the lives and the ammunition. **Writes only what the player chooses**: a place, the power, the lives, the ammunition |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| QuackShot (World) (Rev A) | `44c96f106b966d55131473ea6554522279953c73cf33e2ad34abc73f1bcc465d` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/quackshot/widescreen
segarecomp mod build patches/genesis/quackshot/widescreen --out quackshot-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install quackshot-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The game keeps the whole map of an area in work memory, for both planes. The provider reads the margins from there, so they show what the game itself would draw. The view stays between the two ends of an area.

**Everybody in it.** With the edits the game's people and things are drawn beside the old picture, live further out on its left, and come in from there earlier, at 4:3 too. What already lived far enough on the right needed no change.

**The status panel.** Power, temper and lives stand at the left end, the ammunition in the middle and the points at the right end; the blue between them goes on. CLASSIC keeps them together in the middle.

**The cartridge.** It holds its program in two pieces that stand at addresses far apart, and says so in its header. The package leaves the header as it is, and one edit takes out the game's own check of its sum.

**The menu.** Start opens the screen of Donald's things, as always. There **B**, which the game does not use, opens this package's menu. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start goes back to the game.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 47 ways in, DUCKBURG 1 to THE ISLAND 4 | A leaves for that place through the game's own loading. **Changes gameplay** |
| STATUS PANEL | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost life and Donald's temper |
| FULL POWER | OFF (default), ON | the power is written back after a hit. **Changes gameplay** |
| ENDLESS LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| ENDLESS AMMO | OFF (default), ON | popcorn, and bubble gum once Donald has it, stay full. **Changes gameplay** |
| REFILL ALL |  | power and ammunition. **Changes gameplay** |

**Choose a stage.** On the screen with START and OPTIONS, **C** opens a chooser: Left and Right change the place, A takes it, B leaves it. The next new game begins there. Things that Donald finds elsewhere are not given to him, so some places cannot be finished from there. A small line at the foot of that screen says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of skies, walls and water; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/quackshot/README.md).

| Check | Result |
|---|---|
| The nine places at 2:1, one of them at 16:9, by GO TO into their areas; pictures looked at | no stop, no fault; the margins show the area's own map |
| The map in memory against the picture that the game draws, in all 42 areas | every cell the same |
| People and things in the margins | drawn and moving there |
| The title, the world map, Donald's things, GAME OVER and the way to continue | the sides are filled, or the screen stands in the middle |
| GO TO, FULL POWER, STATUS PANEL and the stage chooser used in the running game | as described |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: ENDLESS LIVES and ENDLESS AMMO over a whole game, every area's whole length, a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Who comes from the left begins 128 pixels further out, also at 4:3.
- For the one image above only. Other releases are other programs.
- GO TO and the chooser do not give Donald the things that the story would have.
- Two rooms are not wider than the old picture: the margins there repeat the room.
