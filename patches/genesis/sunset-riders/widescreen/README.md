# Sunset Riders (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every stage and all three rides**, the status bar across the whole view, the arena of the duel and every other screen filled to both edges, a pause menu with any stage, a stage choice for a new game and gamepad rumble. With the default options the provider writes no guest memory.

**Status: version 0.1.0, internal (see `publication.json`): not in a release yet. It needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/columns.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: what is shown, the section, the stage, the pause, the camera, the state of both riders, their weapons, lives and credits. **Writes only what the player chooses**: a stage, the lives, the weapons, the time nothing hurts a rider |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Sunset Riders (USA) | `37b3254d63b73d81341069e49909fd8a020cc8fbdb936de34364e19d6722f140` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/sunset-riders/widescreen
segarecomp mod build patches/genesis/sunset-riders/widescreen --out sunset-riders-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install sunset-riders-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The stage beside the picture.** This game's picture is 256 pixels wide, so a view of 2:1 shows 96 more at each side. The two planes hold 512 pixels; with the edits the next column of each is drawn beyond the view. The view stays between the first and the last column of a stage: at its start the rider stands a little left of the middle.

**Figures and shots.** With the edits, people, things and shots are shown, and live, until 96 pixels beside the picture. The original drops shots 8 pixels beside it and everything else 32 to 48. So a shot can hit somebody who stands beside the old picture, but no further out than 12 pixels beside a view of 16:9: nobody dies long before he is seen.

**Who comes in from a side.** The original makes its people 16 pixels beside its picture. With the edits and `src/columns.asm` the stage's list is read 96 pixels ahead, so whoever stands at a place of the stage is there before the view reaches it, and riders from the left begin 104 pixels beside the picture. They act earlier or have a longer way, at 4:3 too. The list's other entries, music and bosses, keep their moment. The list also loads the pictures of the next kind of people into video memory, over those of people who have been left behind. Where the next ones follow at once, their pictures come early as well; at the two stampedes of the first stage, and once on the train, the next people wait for theirs.

**The last man's house.** At the end of the town and of the estate the game loads the boss over scenery that its own picture no longer shows. There the front of the house goes on to the left, turned around.

**The title's evening.** The title is drawn from the game's own sky, with one sun: its plane holds two, and a wide view would show both.

**Other screens.** The options, the best ten, the score, GAME OVER and the ending are turned around at the picture's edges. The arena of a duel is as wide as the picture: its street is turned around too.

**The line counter.** The title notes the console's line counter, which a recompiled program does not serve. The edits leave that note out, at 4:3 too.

**The status bar.** Player 1 stands at the left end of the view, player 2 at the right end. CLASSIC keeps them in the middle, where the game has them.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | TOWN 1, TOWN 2, RIDE 1, TRAIN 1, TRAIN 2, RIDE 2, CANYON 1, CANYON 2, RIDE 3, ESTATE 1, ESTATE 2 | A leaves for that stage through the game's own loading. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a lost life and a better weapon |
| NEVER HURT | OFF (default), ON | nothing hurts the riders. **Changes gameplay** |
| ENDLESS LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| KEEP THE GUNS | OFF (default), ON | both riders keep quick fire and two guns. **Changes gameplay** |
| BEST GUNS NOW |  | quick fire and two guns at once. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next new game begins there. A small line above the title says so, at 4:3 too; it is the only thing the package adds to a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of the evening sky and of the canyon's rock; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/sunset-riders/README.md).

| Check | Result |
|---|---|
| Every stage and every ride played by a script at 2:1, their ends and their bosses, pictures of the whole way looked at | no stop, no fault; filled to both edges |
| Random play in eight of the stages at 2:1, 9,000 frames each | no stop, no fault, no lost line interrupt |
| The town, the canyon and the estate at 16:9 | filled to both edges |
| Dither Blending on against off, in the same three stages | sky and rock are smoother, figures stay sharp |
| Sixteen runs of random play in an emulator, 1,500 frames each: things made inside the margins of a view of 2:1 | 39, among them who jumps out of a wall, falls or lies there at a scene's start; without the edits for who comes in from a side, 150 |
| Random play in the eight stages on foot, in an emulator, six of them to their last quarter or end, two climbs to their middle or beyond: people and things shown with a picture that the original did not show for them in play of the same kind | none; before their pictures were loaded in time, dogs, gunmen and others in the first stage, on the train and at the estate |
| Random play in all eleven stages, four runs of 6,000 frames each | no stop, no stage that hangs |
| Two players in a stage and in a duel at 2:1 | the bar, the riders and the arena stand as described |
| Title, demonstration, riders' pages, GAME OVER, score and best ten at 2:1 | filled to both edges |
| GO TO, the stage chooser, STATUS BAR and every other row used in the running game | as described |
| 40 moments from the logos to the demonstration against the original game in an emulator, at 4:3 | the same pictures but for the title's hint line and a demonstration that runs a few frames apart |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Enemies begin further out than in the original, also at 4:3 (see above). Who steps out of a door, rises or falls appears where it always did.
- The status bar stands in the middle while the picture fades after a stage.
- Shots reach further than in the original, also at 4:3 (see above).
- The console draws at most 16 sprites in a line, and a wide view does not change that. Where many stand side by side, as the dogs of the estate do, lines of some of them are missing for a moment.
- For the one image above only. Other releases are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
