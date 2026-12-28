# Streets of Rage 3 (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every round**, the last round's two courses among them, the status bar at the two ends of the view, steel walls where there is no street, a pause menu, a round choice on the title and gamepad rumble. One native provider and four typed 16-bit edits; with the default options no guest memory is written.

**Status: version 0.1.0, published in patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11) and `edits/sprites.edits` (a typed edit set of four 16-bit values) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the round and its section, the maps of both planes and their cameras, the pause flag, the energy, lives and power gauges of the fighters, and the energy of the foes. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL ENERGY), the lives (INFINITE LIVES), the power gauge (SPECIAL READY), the round and the state that loads it (GO TO ROUND, the chooser) |
| Geometry claim | `aspect_max = 2:1`; 8 scenes (`round-1` .. `round-8`), each `scenery` + `actors` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard`. Raw, because the package draws every row beside the picture itself; Comfort would darken the rows behind the status bar |

| Original image | SHA-256 |
|---|---|
| Streets of Rage 3 (USA) | `c29f54a1f4aa65e5d2494b9e0b7da66a298fdc35e09e604acac315b5e9aaed7b` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/streets-of-rage-3/widescreen
segarecomp mod build patches/genesis/streets-of-rage-3/widescreen --out streets-of-rage-3-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install streets-of-rage-3-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The street beside the picture.** The game keeps only a few columns loaded beyond the television picture. But every section is a map of blocks of 256 x 256 pixels, and the map and the cells of all its blocks stay in the game's work RAM. The package reads the cells beside the picture from there. Nothing of the game's own streaming is changed. A row of cells is taken from the map only when the picture's own cells of that row agree with it, and a map that a section leaves behind unused is not taken at all.

**The ends of a street.** The view stays inside the section: near an end the picture moves sideways in the view. A section ends where nothing more is drawn in its map, not where its last block does.

**The harbour of Round 1.** The water's edge is painted below the television picture alone, and a boat waits in the other plane, which repeats every 512 pixels. The package carries the water on to both sides and shows the boat once.

**Talks.** Where the game frames a room in black for a talk, the frame stands in the middle between two walls.

**Fighters beside the picture.** The game drops every sprite piece that lies outside the television picture. Four typed edits widen that window to what the VDP can hold. Where and when the game creates its enemies is unchanged.

**The status bar.** Player 1 stands at the left end of the view, player 2 at the right end, and the bar shakes with the screen as in the original game. CLASSIC keeps the game's own place.

**Steel walls.** The title, the menus, the story and rooms of one screen have nothing beside the picture. A wall of riveted steel plates stands there. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette: it fades in and out with the picture.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1: a pause by player 2 is the game's own plain pause.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO ROUND | Rounds 1 to 7, and 7 B: the last round's other course | A leaves for that round through the game's own setup. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a blow that lands, a special attack, a lost life, a new life and a meal |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. **Changes gameplay** |
| SPECIAL READY | OFF (default), ON | the power gauge is full, so a special attack costs no energy. **Changes gameplay** |
| REFILL ENERGY | | full energy; never revives. **Changes gameplay** |

**Choose a round.** On the title, **C** opens a chooser: Left and Right change the round, A takes it, B leaves it. The next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game the lights of the dance floor in Round 2 and the spotlights become translucent. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/streets-of-rage-3/README.md).

| Check | Result |
|---|---|
| Every round played from its start by a script at 2:1, with other random input each time, 12,000 to 16,000 frames | 24 runs, no stop, no fault. Eight of them with two players |
| The same at 16:9, 9,000 to 14,000 frames | 16 runs, no stop, no fault. Eight of them with two players |
| Pictures of these runs, one in 640 frames | a sample from every round looked at: no gap, no repeated scenery, no cut fighter seen beside the picture. |
| The patched game against the unpatched one at 4:3 | all eight courses: 22,873 pictures, 365 differ by a few pixels where the VDP runs out of room for sprites; the camera and the state of the game were the same but for one frame |
| The provider's own tests, in [`tests/`](../../../../tests) | the options, the menu, the chooser, the walls, the status bar, the rumble and the edges of the rounds |

**This is not a natural-play claim**: the fighter had full energy, the foes were weak and were brought to the fighter, and nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- The view is moved by at most 78 pixels to one side, so at the two ends of a street a 2:1 view has 50 pixels of wall.
- With many fighters in one place, a sprite beside the picture can take the VDP's room for a piece of another one inside it, for a frame.
- Enemies are still created by the game's own rules, so some appear inside a margin of a wide view.
- Rooms of one screen have walls beside them, not scenery: the game has none there.
- For the USA image only. Other releases are other programs.
