# Comix Zone (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 on all six pages of the comic**, the inventory at the end of the view, printer's dots where a page ends, a pause menu, a page choice on the title and gamepad rumble. It also makes the game **run** and brings its **music and sound effects** back.

**Status: version 0.1.1, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11), `edits/comix-zone.edits` (typed edits) and `src/page.asm` (guest-asm, in the image's unused bytes) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the page and its panel, the camera, the energy, the tries, the pause flag and the columns the guest routine keeps. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL), the tries (INFINITE LIVES), a request for items (ENDLESS ITEMS, REFILL), the page (GO TO PAGE, the chooser) |
| Geometry claim | `aspect_max = 2:1`; 6 scenes (`page-1` .. `page-6`), each `scenery` + `actors` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Comix Zone (USA) | `6b0b00905ee519bf5ad04d6ab598190a7c9c140fffbffb8ae0ed54eca2d1cdf0` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes beyond the few values the typed edits check, no maps, graphics, disassembly or traces.

```sh
segarecomp mod check patches/genesis/comix-zone/widescreen
segarecomp mod build patches/genesis/comix-zone/widescreen --out comix-zone-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install comix-zone-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

**Use this package alone.** It contains the edits of [Comix Zone Scheduler Compatibility](../scheduler-compat/README.md), without which the image stops at frame 7. Both together are refused, because they edit the same places.

## How it works

**The page beside the picture.** The game keeps the 41 columns of its picture in one plane, and counts what each cell uses in a cache of 1000 tiles. A guest routine adds eight columns at each side, or sixteen at one side near an end of the page. It asks for the tiles through the game's own request. New columns and rows are drawn as the picture moves, and one column in four frames is looked over again, so that a broken wall or a changed door is right beside the picture too.

**Figures beside the picture.** The game does not draw a figure that lies outside the television picture. Three edits widen that window. Where and when the game creates its enemies is unchanged.

**The ends of a page.** The view stays inside the page: near an end the picture moves sideways in the view.

**Printer's dots.** Seven panels nearly fill the tile cache by themselves. There, beside the title, the story and the cards, and while a new page is being drawn, a wall of coloured dots stands, as in a printed comic. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette: it fades in and out with the picture.

**The inventory and the energy** stand at the right end of the view. CLASSIC keeps the game's own place.

**The sound.** The game's sound program switches its sample pump on and off by writing over its own instructions. A build isolates a sound processor that does so, and the game was silent. The edits turn these four switches into jumps, and only where they lead is written over. The game's own program plays its own music, effects and voices.

**The interrupt of the picture's lines.** The game's vector leads into work RAM, where the game copies one of three short routines. A build cannot follow it there, so it was never served: the page did not roll out over the title, the logo did not turn, and the hero meter of the score stayed empty. The vector now leads to a routine that does the same from the image's own memory.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO PAGE | the six pages | A leaves for that page: it begins as after a lost try, and that try is given back. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit (the harder, the stronger), a lost life, a new life, energy found and the leap into the next panel |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. **Changes gameplay** |
| ENDLESS ITEMS | OFF (default), ON | an item that was used comes back into its box. Not the rat: it comes back by itself. **Changes gameplay** |
| REFILL ENERGY AND ITEMS | | full energy, and an explosive, a knife and a fist for empty boxes; never revives. **Changes gameplay** |

**Choose a page.** On the title, **C** opens a chooser: Left and Right change the page, A takes it, B leaves it. The next game starts there. A small line at the top of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Changes

- **0.1.1**: the interrupt of the picture's lines is served: the rolling page, the turning logo and the hero meter at the end of a page work.
- **0.1.0**: first version.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, because the game shades with checkerboards; a change in the menu wins and is saved for this package. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/comix-zone/README.md).

| Check | Result |
|---|---|
| Every panel of every page entered at 2:1 and looked at | 66 panels: no stop, no fault. A few have little or no scenery beside the picture |
| Every page played by a script with random input, 11,000 frames, with the guest code of 0.1.1 | 6 runs at 2:1 and 6 at 16:9: no stop, no fault |
| The sound program with the edits against the game's own, in an independent Z80 emulator: the same commands, every write to the two sound chips compared | 128 sequences, 40,000 passes of the pump each: the same writes in the same order |
| The opening and the score at the end of a page, 0.1.0 and 0.1.1 side by side | in 0.1.1 the logo turns, the page rolls out over the title, the meter fills with the percentage; no interrupt is lost any more (hundreds of thousands were) |
| Every option of the menu, the page chooser, 16:9 and the original aspect | used in the running game |
| The provider's own tests, in [`tests/`](../../../../tests) | the options, the menu, the chooser, the walls, the status bar, the rumble and the edges of the view |

**This is not a natural-play claim**: the player had full energy and a page was entered directly, and nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- A few panels have little or no room for a page beside the picture: the printer's dots stand there.
- During the leap into the next panel some cells of the old one flicker at the left end of the view for a quarter of a second.
- A sprite can reach 383 pixels from the left of the picture at most. Near the left end of a page, where the margin is at the right, a figure further out appears when it comes nearer.
- Enemies are still created by the game's own rules, so some appear inside a margin of a wide view.
- For the USA image only. Other releases are other programs.
