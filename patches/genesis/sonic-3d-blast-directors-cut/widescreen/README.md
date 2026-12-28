# Sonic 3D Blast Director's Cut (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all 22 stages**, the counters in the corners of the view, a garden beside the menus and the special stage, a pause menu with any stage, a stage choice on the main menu and gamepad rumble. It also brings back the picture effects of the logos and the film that a recompiled program loses. One native provider, guest routines and typed edits.

**Status: version 0.1.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (Director's Cut). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/mailbox.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the stage, the lives, rings, clock, shield and pause. **Writes**: in widescreen, a request for a piece of the level's art, in memory the game does not use; and what the player chooses (a stage, the lives, the rings, the clock, the invincibility). At 4:3 and with the default options nothing |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Sonic 3D Blast Director's Cut | `860b8615a2c09e565efa91716c130289dc13cc801c7aff278d581791c8005fa1` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/sonic-3d-blast-directors-cut/widescreen
segarecomp mod build patches/genesis/sonic-3d-blast-directors-cut/widescreen --out sonic-3d-blast-directors-cut-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install sonic-3d-blast-directors-cut-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The game keeps nothing beside its picture: each cell of the foreground has a tile of its own in video memory, made when it comes into view, and there is no room for more. So the package draws the margins itself, from the level's map and from its blocks and tiles. It has no right to read that much of the cartridge; a guest routine hands them over instead, 1,600 bytes in each frame, and the package remembers them while the zone lasts. Backdrop, colours, water and lava are those of the frame, and planes and sprites are drawn in the video chip's own order.

**The start of a stage.** The margins stay dark until all their art is there, half a second or so after the picture lights up, and then light up too.

**What moves.** Edits make objects, effects, lost rings and sparks visible 64 pixels further on both sides. Rings that lie in the level come from the game's own list. The name of the zone flies through the margins.

**The counters.** Rings, clock and lives stand at the left end of the view, score and medals at the right one. CLASSIC keeps the game's own places, OFF hides them. While the menu is open they are not shown.

**Effects that are back.** The logos and the film use a line interrupt whose routine lies in work memory. A recompiled program has no code there; `src/mailbox.asm` runs the cartridge's own copy of the same routine. This works at 4:3 too.

**The garden.** The title, the menus and the special stage have a hedge and a floor of diamonds beside them. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette. A screen whose lines end in one colour goes on in that colour, and the film and the story stand on black.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | all 22 stages | A leaves for that stage the way the game starts one again; it costs no life. **Changes gameplay** |
| COUNTERS | WIDE (default), CLASSIC, OFF | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for lost rings, a lost shield or life, a new life, springs, bumpers and hard landings |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | the game's own invincibility, renewed; pits and lava still kill. **Changes gameplay** |
| ENDLESS TIME | OFF (default), ON | the clock stops at 8:59, before the ten minutes are over. **Changes gameplay** |
| TAKE 50 RINGS |  | 50 rings more. **Changes gameplay** |

**Choose a stage.** On the main menu, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next NEW GAME starts there. A small line at the foot of the menu says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its pause menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the dithered shade on slopes, water and shadows; the pattern of the floors stays. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/sonic-3d-blast-directors-cut/README.md).

| Check | Result |
|---|---|
| Every one of the 22 stages played by a script at 2:1, 9,000 frames each, the lives kept | 22 runs, no stop, no fault; pictures of each looked at |
| The drawn cells against the game's own once they were in the picture, random play in every stage | no wrong cell of about 1,100 in each frame |
| GO TO and the chooser | all 22 stages were reached |
| COUNTERS, INFINITE LIVES, INVINCIBLE, ENDLESS TIME and TAKE 50 RINGS used in the running game | as described above |
| Line interrupts that found no code | none; the unpatched program loses 16,201 up to the first stage |
| The patched game against the unpatched one at 4:3, 3,700 frames | the same in every frame from the first stage on; before it only the logo and the film, whose effect is back, and the line on the main menu differ |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- The special stage has the garden beside it, not scenery: the game has none there.
- After a jump to another zone the margins are dark for a moment, see above.
- The level editor and the original game of the main menu play, but were not measured in widescreen beyond their start.
- For the one Director's Cut image above only. The original Sonic 3D Blast is another program.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
