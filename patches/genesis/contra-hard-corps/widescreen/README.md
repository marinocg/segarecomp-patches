# Contra: Hard Corps (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every scene of every route**, the briefings and the endings, the status bar across the whole view, a pause menu with eighteen places, an area choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, internal (see `publication.json`): not in a release yet. It needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, Korea). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/ram_code.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the scene, the pause, the players that take part, what they do, their weapons, bombs and lives. **Writes only what the player chooses**: a scene, the lives, the weapons, the time nothing hurts a player |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Contra: Hard Corps (USA, Korea) | `f8feee8e3f2768bec97419c3b278a87827e248fa4d5ae35a1af46a14366c6856` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/contra-hard-corps/widescreen
segarecomp mod build patches/genesis/contra-hard-corps/widescreen --out contra-hard-corps-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install contra-hard-corps-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The scene beside the picture.** With the edits the game keeps its planes current for 96 pixels beside the picture. What the plane does not hold comes from the game's own block map in memory. The view stays inside the scene: at its ends the picture moves to one side of the view.

**Who comes in from a side.** The original makes what stands in a scene 32 pixels beside its picture. Now it is 104 pixels, beside a view of 2:1, and so it is for enemies whose maker, or a scene's script, puts them at the picture's side. The game takes away whoever stands too far beside its picture; those limits lie beyond that view as well. Shots, sparks and wreckage live until they have left it. What can be hit is hit only as far out as a view of 16:9 and some 10 pixels, so nobody dies long before he is seen. So enemies act earlier or have a longer way, at 4:3 too.

**Rooms.** A room that is as wide as the picture, or that has nothing drawn beside it, shows its own walls turned around at its edges. The walls of the hive's shaft go on in their own pattern. The highway that is seen from behind is drawn line by line, its road in the middle and its verge going on to both sides.

**Pictures.** Title, choice of the player, briefings, talks and endings are turned around at the picture's edges; faces and framed pictures stand alone.

**Code that ran from work memory.** The game keeps two small routines as code in work memory. A recompiled program has none there. `src/ram_code.asm` does the same work from the cartridge, at 4:3 too.

**The status bar.** Player 1 stands at the left end of the view, player 2 at the right end. The game hides the explosions that rise behind the bar with a trick the viewer does not know, so the package draws the bar itself while that is needed, at 4:3 too. CLASSIC keeps the bar in the middle.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | THE CITY, THE HIGHWAY, THE RUINS, THE MOUNTAINS, THE BASE, THE TRAIN, THE DESERT, THE JUNGLE, THE PIPE, THE SEA, THE FORTRESS, THE MISSILE, LABORATORY, THE HIVE, HEADQUARTERS, SPACE, ALIEN CELL, THE ARENA | A leaves for that place through the game's own loading. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a death, a bomb and a new weapon |
| NEVER HURT | OFF (default), ON | nothing hurts the players. **Changes gameplay** |
| ENDLESS LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| KEEP WEAPONS | OFF (default), ON | the players have the four weapons all the time, after a death too. **Changes gameplay** |
| ALL WEAPONS NOW |  | the four weapons at once. **Changes gameplay** |

**Choose an area.** On the title, **C** opens a chooser: Left and Right change the place, A takes it, B leaves it. The next new game leaves for it from its first scene. A small line above the title says so, at 4:3 too.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it changes little: it smooths a few checkered shades of sky, walls and ground; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/contra-hard-corps/README.md).

| Check | Result |
|---|---|
| All 71 scenes started by number at 2:1, the briefings, talks and endings too, pictures of each looked at | no stop, no fault; filled to both edges |
| Random play from 18 places at 2:1, 9,000 frames each, nothing hurting the player, pictures looked at | no stop, no fault, no lost line interrupt |
| Six scenes at 16:9 | filled to both edges |
| Random play in 59 scenes, two runs of 3,360 frames each, with and without the edits for who comes in from a side | the same scenes in the same order, as far on; enemies come from beyond a view of 2:1 |
| Random play in 59 scenes, 1,600 frames each, in an emulator: things that stood in the old picture for 15 frames or more | 10,462 in the original, 10,420 with the edits; no kind of enemy is missing in a scene |
| Frames of 800 in which the game does not finish its work, 59 scenes, in an emulator | as in the original, up to 5 more in a few scenes, 10 to 40 more in five |
| Two players in the first scene at 2:1 | both parts of the bar and both players stand as described |
| GO TO, the area chooser, STATUS BAR and every other row used in the running game | as described |
| 34 moments of a briefing and the first scene against the original game in an emulator, at 4:3 | the same pictures |
| Dither Blending on against off, in three scenes | a few shades are smoother, figures stay sharp |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Enemies begin further out and shots reach further than in the original, also at 4:3 (see above). A few bosses still begin at the old picture's edge.
- Beside a room as wide as the picture stands its mirror image; there is nothing else to show.
- GO TO begins a place at its first scene; the talks between two scenes are not offered on their own.
- For the one image above only. Other releases are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
