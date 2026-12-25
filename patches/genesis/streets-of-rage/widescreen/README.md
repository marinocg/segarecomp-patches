# Streets of Rage (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all eight rounds**, the framed status bar over the whole view, brick walls at night where there is no street, a pause menu, a round choice on the title and gamepad rumble. One native provider and three typed 16-bit edits; with the default options no guest memory is written.

**Status: version 0.2.0, not in a release yet. The releases carry version 0.1.0 (since v0.8.0): 16:9 only, without the bar, the walls, the menu and the rumble.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11) and `edits/sprites.edits` (a typed edit set of three 16-bit values) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the round and its section, the camera, the pause flag, the demo flag, who plays, the energy of the fighters and the foes, lives and special attacks. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL ENERGY), the lives (INFINITE LIVES), the special attacks (ENDLESS SPECIALS), the clock (STOP THE CLOCK), the round and the state that loads it (GO TO ROUND, the chooser) |
| Geometry claim | `aspect_max = 2:1`; 8 scenes (`round-1` .. `round-8`), each `scenery` + `actors` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard`. Raw, because the package draws every row beside the picture itself; Comfort would darken the rows behind the status bar |

| Original image | SHA-256 |
|---|---|
| Streets of Rage (World) | `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly, traces or screenshots.

```sh
segarecomp mod check patches/genesis/streets-of-rage/widescreen
segarecomp mod build patches/genesis/streets-of-rage/widescreen --out streets-of-rage-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install streets-of-rage-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The street beside the picture.** The game keeps both of its planes loaded for 96 pixels on each side of the 320-pixel picture. The VDP's own words are the scenery, and the package decides only how much of them may be seen. The view stays inside the street: near an end the picture moves sideways in the view, so the end of a street is the edge of the screen. Round 8 runs from right to left; its start is the right end.

**The lift of Round 7.** It stands still in the middle of the view, between two walls: the game has nothing beside it.

**Fighters beside the picture.** The game drops every sprite piece that lies outside the television picture. Three typed edits widen that window to what the VDP can hold, and move one entry of the game's own mask out of the wide view. Where and when the game creates its enemies is unchanged.

**The status bar.** The framed board goes over the whole view: player 1 at the left, the time in the middle, player 2 at the right, and the fifth row with a boss's energy too. CLASSIC keeps the game's own place.

**The rain of Round 3.** The game's drops start over its own 320 columns and drift to the left, with every sprite the VDP has: in a wide view they reach the right end and hardly the left one. There the drops of the same frame are shown once more, 256 columns further left. Nothing is drawn at 4:3.

**ROUND 1 START.** The game leaves things of the street standing outside the picture while the letters fly in on black. In a wide view they would be seen: they are left out of these frames.

**Brick walls.** The title, the menus, the story and rooms of one screen have nothing beside the picture. A brick wall at night stands there. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette: it fades in and out with the picture.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1: a pause by player 2 is the game's own plain pause.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO ROUND | the eight rounds | A leaves for that round through the game's own setup. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a blow that lands, a special attack, a lost life, a new life and a meal |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. **Changes gameplay** |
| ENDLESS SPECIALS | OFF (default), ON | a spent special attack is written back. **Changes gameplay** |
| STOP THE CLOCK | OFF (default), ON | the time stands still. **Changes gameplay** |
| REFILL ENERGY | | full energy; never revives. **Changes gameplay** |

**Choose a round.** On the title, **C** opens a chooser: Left and Right change the round, A takes it, B leaves it. The next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game the dotted shades of the streets and the sky become smooth. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/streets-of-rage/README.md).

| Check | Result |
|---|---|
| Every round played from its start by a script at 2:1, with other random input each time, 12,000 to 16,000 frames | 24 runs, no stop, no fault. Eight of them with two players |
| The same at 16:9, 9,000 to 14,000 frames | 16 runs, no stop, no fault. Eight of them with two players |
| Pictures of these runs, one in 640 frames | a sample from every round looked at: no gap, no repeated scenery, no cut fighter seen beside the picture. |
| The patched game against the unpatched one at 4:3 | all eight rounds: 24,800 pictures, not one differs from the unpatched game |
| The provider's own tests, in [`tests/`](../../../../tests) | the options, the menu, the chooser, the walls, the status bar, the rain, the rumble and the edges of the rounds |

**This is not a natural-play claim**: the fighter had full energy, the foes were weak and were brought to the fighter, and nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- The view is moved by at most 78 pixels to one side, so at the two ends of a street a 2:1 view has 50 pixels of wall. 16:9 never needs a wall in a street.
- Enemies are still created by the game's own rules, so some appear inside a margin of a wide view.
- Rooms of one screen have walls beside them, not scenery: the game has none there.
- For the World image only. Other releases are other programs.
