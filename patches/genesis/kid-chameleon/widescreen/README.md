# Kid Chameleon (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all 103 levels**, the status sprites at the ends of the view, a hologram room beside the screens that have no scenery, a pause menu with any level and any helmet, a level choice on the title and gamepad rumble. One native provider, guest routines and typed edits; with the default options the provider writes no guest memory.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (Japan, USA, Europe). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/streaming.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.rom` (one table of 512 bytes), `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the mode of the game, the level, the pause, the lives, hit points, diamonds, helmet and clock. **Writes only what the player chooses**: a level, a helmet, the lives, the hit points and the clock |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Kid Chameleon (Japan, USA, Europe) | `bc08b0188fb715ae469806843a8418d4937d2098b66d04227668865b3d4d5baa` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/kid-chameleon/widescreen
segarecomp mod build patches/genesis/kid-chameleon/widescreen --out kid-chameleon-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install kid-chameleon-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The level's plane is 64 cells wide, but the game keeps only the 41 columns of its own picture current. Guest routines keep the whole plane current instead, with the game's own two drawing routines, so the columns beside the picture are the real level. The view stays inside the level: near an end the picture moves sideways in it.

**The backdrop.** A backdrop that is one picture comes around in its plane. One that is laid in layers is put together from the game's own map of it, layer by layer.

**What moves.** Edits make enemies, blocks that change, bullets, pieces of broken blocks, platforms, the spiked wall and the geysers visible up to 64 pixels beside the picture. A sprite that would come around to the other side of a wide view is parked out of sight.

**The status sprites.** The clock and the hit points stand at the left end of the view, the lives and the diamonds at the right one. CLASSIC keeps the game's own places, OFF hides them.

**The hologram.** Levels of one screen's width, the title, the level cards, the options and the story stand in a room of light. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | all 103 levels | A leaves for that level the way the game restarts one, with a life lent for it. **Changes gameplay** |
| STATUS SPRITES | WIDE (default), CLASSIC, OFF | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost life, a helmet put on or lost, a new life, a diamond and a diamond power |
| HELMET | all nine | A puts it on, as picking it up does. **Changes gameplay** |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not kill is written back. **Changes gameplay** |
| ENDLESS TIME | OFF (default), ON | the clock stands still. **Changes gameplay** |
| REFILL HIT POINTS |  | all hit points of the helmet; never revives. **Changes gameplay** |

**Choose a level.** On the title, **C** opens a chooser: Left and Right change the level, A takes it, B leaves it. The next game starts there, for both players. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade in rocks, water and trees; blocks and figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/kid-chameleon/README.md).

| Check | Result |
|---|---|
| Every one of the 103 levels started at 2:1 and walked through by a script, 1,500 frames each | 103 runs, no stop, no fault; a picture of each looked at |
| The cells beside the picture against the same cells once they were in it, random play in every level | no wrong cell |
| GO TO, INFINITE LIVES, INVINCIBLE, ENDLESS TIME and the status sprites used in the running game | the last level was reached; a life and a hit taken away came back in the next frame; the clock stood still |
| The patched game against the unpatched one at 4:3, 2,400 frames of the first level | the same play; loading takes a few frames more or less, so the water, a diamond's sparkle and the letters of a card can be some frames apart |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Levels that are one screen wide have the hologram beside them, not scenery: the game has none there.
- Enemies wake by the game's own rules, some of them inside a margin of a wide view.
- For the one image above only.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
