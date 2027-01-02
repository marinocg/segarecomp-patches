# Alien Storm (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1** in the streets, the runs and the rooms, the status panel across the whole view, a pause menu with every mission, a choice of the scene for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, internal (see `publication.json`): not in a release yet.** It needs segarecomp v0.14.0 or later.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/columns.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: what runs, the scene and its length, the pause, who plays, the life, the special energy and the credits. **Writes only what the player chooses**: a scene, the life, the special energy, the credits |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Alien Storm (World) | `d96bec6f16889a9cc313a1eb9e31e12022547ff6c9cceb2129db9f4adf38357e` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/alien-storm/widescreen
segarecomp mod build patches/genesis/alien-storm/widescreen --out alien-storm-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install alien-storm-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The street beside the picture.** The game draws its street in columns ahead of the picture, on a plane of 512 pixels. With the edits it draws as far as a view of 2:1 looks, and a scene's first drawing begins further left. The view stays between the two ends of a street: at its beginning the players stand left of the middle. Where a street is shorter than the view, its own walls go on.

**Aliens and people.** The game draws its figures only near its picture and lets them in at its edge. The edits widen both: everybody is drawn in the margins, and who comes from a side begins beside the wide view. So it reaches the players a little later, at 4:3 too. What stands in a street is there before the wide view shows its place.

**Rooms.** In the rooms seen through a player's eyes the planes hold more than the picture. Where a layer ends, the same furniture goes on.

**The status panel.** Each player's half stands at an end of the view and the steel between them goes on. CLASSIC keeps them in the middle.

**Other scenes.** The light of a missile covers the whole view; the gunship comes in from the edge of the view and is left out once it has parked there. The arena of 1P VS 2P, the stadium behind the scores and the title go on at both sides. The maker's logo and the battle signs of THE DUEL stand in the middle.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 22 places, MISSION 1 to 8 THE BRAIN | A leaves for that scene through the game's own loading. **Changes gameplay** |
| STATUS PANEL | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost life and a special attack of player 1 |
| FULL LIFE | OFF (default), ON | the life is written back after a hit. **Changes gameplay** |
| FULL ENERGY | OFF (default), ON | the energy of the special attack and the weapon stays full. **Changes gameplay** |
| ENDLESS CREDITS | OFF (default), ON | a used credit is given back. **Changes gameplay** |
| REFILL BOTH |  | life and energy of everybody who plays. **Changes gameplay** |

**Choose a scene.** On the title, **C** opens a chooser: Left and Right change the scene, A takes it, B leaves it. The next new game begins there. A small line at the top of the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of skies, smoke and ground; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/alien-storm/README.md).

| Check | Result |
|---|---|
| All eight missions at 2:1, with their streets, runs and rooms; some also at 16:9; pictures of the whole way looked at | no stop, no fault |
| Aliens, people and things in the margins of the street scenes | drawn and moving there |
| The special attacks of all three characters | the whole view is filled |
| The ending, the scores after GAME OVER, the maker's logo, 1P VS 2P and the battles of THE DUEL | the sides are filled, or the screen stands in the middle |
| GO TO, REFILL BOTH, STATUS PANEL and the scene chooser used in the running game | as described |
| A script that plays every kind of street scene in an emulator, with and without the edits | the scenes are finished either way |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: two players together in a mission, ENDLESS CREDITS over a whole game, a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Who comes from a side has a longer way than in the original, also at 4:3 (see above).
- For the one image above only. Other releases are other programs.
- At the end of the gunship's attack a piece of smoke shows for about four frames at the right edge, in the first picture of a street.
- Measured with a segarecomp build newer than v0.14.0; v0.14.0 itself was not tried.
