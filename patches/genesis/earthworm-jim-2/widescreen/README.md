# Earthworm Jim 2 (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all seventeen levels**, the energy, the ammunition and the counters at the two ends of the view, a theatre curtain where a level ends, a pause menu, a level choice on the title and gamepad rumble. One native provider, typed edits and a few short 68000 routines; with the default options the provider writes no guest memory.

**Status: version 0.1.1, selected for patches release v0.10.0 (0.1.0 is in v0.9.0); it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11), `edits/earthworm-jim-2.edits` (typed edits) and `src/streaming.asm` (guest-asm, in the image's unused bytes at `0x2FEE00`) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the level and its width, the camera, Jim, the lives, the energy, the weapon and its ammunition, the pause flag. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL), the lives (INFINITE LIVES), the ammunition (ENDLESS AMMO, REFILL), the level and the way into it (GO TO, the chooser) |
| Geometry claim | `aspect_max = 2:1`; 17 scenes (`level-00` .. `level-16`), each `scenery` + `actors` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Earthworm Jim 2 (USA) | `2ad42010f092b7f481bd0079a385e8bc3e856eb29d8977803208d2bda81cf755` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/earthworm-jim-2/widescreen
segarecomp mod build patches/genesis/earthworm-jim-2/widescreen --out earthworm-jim-2-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install earthworm-jim-2-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** A plane of the console is 512 pixels wide, and the game fills 368 of them. The edits make it fill all 512: 64 pixels and more on both sides of the picture, in the plane in front and in the backdrop. Doors, bags and everything else the levels change are therefore right beside the picture too.

**Things beside the picture.** What stands in a level sleeps until the game loads its column or its row. Everything still wakes at exactly the game's own columns and rows: a lift chair, for one, hangs up to 320 pixels from its place in the map and is removed at once when it wakes any earlier. Only simple things, which depend on nothing but their place, also wake up to 80 pixels earlier for the wide picture, and only while there is plenty of room for the others; when room gets short they go back to sleep. The game drops every sprite piece that lies outside the television picture; eight edits widen that window.

**The ends of a level.** The view stays inside the level: near an end the picture moves sideways in the view. A picture that is narrower than the view, as in LORENZEN'S SOIL's tunnel, stands between two halves of a theatre curtain.

**Backdrops.** Some levels stand before a painted picture of exactly 320 pixels. The package carries it on with its own mirrored edge. THE FLYIN' KING flies along a diagonal, and the map is empty beside it: there the ground goes on.

**The black strip.** Behind a strip of black sprites at the left of the picture, the original hides its loading of columns. The wide view goes past that place, so the strip is left out.

**The figures.** Lives, energy, ammunition and Jim's face stand at the left end of the view, the clock and the count of the puppies at the right end. CLASSIC keeps the game's own places.

**The curtain.** It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette: it fades in and out with the picture. It hangs beside the picture with the cows between two levels, too.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO | the seventeen levels, in the order of the game | A leaves for that level through the game's own end of a level; the game goes on from there. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit (the harder, the stronger), the kick of the gun, a lost life, a new life and energy found |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. **Changes gameplay** |
| ENDLESS AMMO | OFF (default), ON | what a shot used is written back, weapon by weapon. **Changes gameplay** |
| REFILL ENERGY AND AMMO | | full energy and at least 1000 rounds; never revives. **Changes gameplay** |

**Choose a level.** On the title, **C** opens a chooser: Left and Right change the level, A takes it, B leaves it. The next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Changes

- **0.1.1**: lift chairs, cats and other things are there again when the original has them. In 0.1.0 everything woke 64 pixels earlier: a lift chair was removed in the moment it woke when Jim came from the right, the big cats refused to wake until he came back, and at the ends of a level some things never woke.
- **0.1.0**: first version.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, because the game shades its backdrops with checkerboards; a change in the menu wins and is saved for this package. In a wide view it needs a segarecomp with marinocg/segarecomp#352; up to v0.13.0 the viewer leaves this picture unblended there. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/earthworm-jim-2/README.md).

| Check | Result |
|---|---|
| Every level played by a script with random input | 0.1.1: 17 runs in the default wide view (5,000 frames); 0.1.0: 34 at 2:1 (8,000) and 34 at 16:9 (6,000 and 7,000): no stop, no fault |
| 0.1.1 beside the original image in an emulator, the first level: Jim flown over the same 12 random paths of 4,000 frames | every kind of thing that is awake on the screen in the original is awake here too; none sleeps on the screen longer than in the original |
| The same in the other levels, 6 to 14 paths of 2,000 frames | the same but for moments: a thing that walks away from its place goes back to sleep a little sooner or later; in ISO 9000, where room is short, fewer things sleep on the screen than in the original |
| A lift chair approached from the right | the original and 0.1.1: on the screen for the same 102 frames; 0.1.0: never there |
| Pictures of these runs | a sample from every level looked at: no gap and no repeated scenery seen beside the picture |
| Every option of the menu and the level chooser | used in the running game |
| The provider's own tests, in [`tests/`](../../../../tests) | the options, the menu, the chooser, the walls, the status bar, the rumble and the edges of the view |

**This is not a natural-play claim**: Jim had full energy and a level was entered directly, and nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- The rightmost 64 pixels a sprite can reach end at 383 pixels from the left of the picture. At the start of a level, where the whole margin is at the right, things further out appear when they come nearer.
- Simple things (platforms, items and the like) wake up to 80 pixels earlier than in the original game. Lift chairs, cats and other things that depend on more than their place wake where the original wakes them, so in a wide view they can appear inside the margin instead of coming in from its edge.
- THE FLYIN' KING has black corners inside the picture where its map is empty. They are the game's own.
- For the USA image only. Other releases are other programs.
