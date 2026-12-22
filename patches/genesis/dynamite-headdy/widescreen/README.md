# Dynamite Headdy (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every scrolling stage**, theatre curtains where there is nothing to see beside the picture, the spotlights in the corners of the screen, a pause menu that hands out heads, and the game's own stage select one button away. One native provider: no ROM edit and no guest code, and with the default options no guest memory is written.

**Status: internal source project (version 0.1.0), not published.** [`publication.json`](../../../../publication.json) lists it as `internal` until a maintainer accepts it.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, Europe). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`) that uses `scenery_column_scroll`: it builds with a product that has it, not with v0.12.0 or older. Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11), nothing else |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the game mode, the pause flag, the room, the camera, the lives, the head, Headdy's health and position. **Writes only for what the player chooses**: the health (INVINCIBLE, REFILL HEALTH), the lives (INFINITE LIVES) and one free object slot (HEAD BOX) |
| Geometry claim | `aspect_max = 2:1`; 27 scenes (`stage-1-1` .. `stage-9-2`, `opening`, `ending`, `credits`), each `scenery` + `hud` + `actors` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Comfort, Dither Blending `checkerboard` |
| Product dependencies | native ABI 2 minor 7. **The three SEG-153-T051 corrections, with or without this package: a product without them stops with `c4_lowering_gap` in stage 1-1 (a multiply by a word in memory), may stop with `unsupported_device_region_vdp` while a stage loads (a data-port write under a read command), and plays no sound (`degraded`, `structural_code_mismatch`; ADR 0376).** On a host without `suppress_sprites` the spotlights stay where the game draws them and one-frame ghosts are not left out |

| Original image | SHA-256 |
|---|---|
| Dynamite Headdy (USA, Europe) | `697af64f489935f9d2ca5f1b89b2467c042a0113edfbe913e354f4765ce221e0` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly, traces or screenshots.

```sh
segarecomp mod check patches/genesis/dynamite-headdy/widescreen
segarecomp mod build patches/genesis/dynamite-headdy/widescreen --out dynamite-headdy-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install dynamite-headdy-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The stage beside the picture.** The game already keeps its level valid in both 512-pixel name tables for 88 pixels on each side of the 320-pixel picture, and draws its sprites up to 64 pixels beside it. So nothing is streamed, reconstructed or invented: both planes are answered with the VDP's own words, and the package decides only *how much* of them may be seen.

**A view that never shows a wrong column.** Three rules make the borders steady:

1. The view reaches at most 64 pixels past the picture on either side, at any aspect. That is inside the columns the game keeps valid, and it is the limit of the VDP's sprite positions.
2. The view stays inside the stage. Near an end of the map the picture moves sideways in the view (from the camera and plane A's own scroll in the same frame), so a stage's end is the screen's edge.
3. What is then still beyond the end (14 pixels at 16:9, up to 64 at 2:1) is covered by a curtain that slides with the stage.

**No one-frame ghosts.** The game creates some objects just outside its own picture and shows them there for a single frame before it puts them in their place: invisible on a television, a flash in a wide border. A sprite that lies wholly beside the picture is left out until some sprite was near that spot in one of the last three frames, so a real arrival starts one frame (1/60 s) later and a ghost is never seen. Nothing inside the original picture is touched.

**The towers of stage 4-1.** The ground of this stage is a row of towers that rise and sink on their own. The console keeps the height of the columns of the original picture only, and the game hides the broken column at the left edge of the screen behind a black strip. In a wide view that strip would stand inside the picture. The package leaves it out, shows the scenery behind it and gives every column beside the picture the height of its own tower.

**Curtains.** Screens with nothing beside the picture (one-screen boss rooms, the title, logos and stage cards) have red theatre curtains with a gold trim over the whole margin. They open when a scrolling stage appears and close again in the five frames before the game starts to load the next one, so no half-loaded name table, left-over cell or parked actor is ever shown. The curtain is drawn by the package from constant colours: it does not change with the game's palette, fades or flashes.

**Spotlights.** Headdy's health and a boss's health are spotlights hanging into the picture. The package finds their sprites in the frame's sprite table, draws them with the frame's own tiles and palette in the corners of the whole view and asks the host to leave the originals out. At 4:3 and in one-screen rooms they stay where the game draws them.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| HEAD BOX | HAMMER, SPEED, TIME STOP, SPIKES, STARS, GHOST, TINY, BOMB, VACUUM, PIG SHOT, TRIPLE, ORBIT | A puts a real head box beside Headdy, on the side Headdy faces: hit it with the head to wear it. The game's own code opens it, times it and ends it. Not in the flying stages, where Headdy wears a suit (NOT HERE). **Changes gameplay** |
| HUD | WIDE (default), CLASSIC, OFF | the spotlights in the corners of the screen, in their original place, or hidden |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost life, a new life and a new head |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the health is written back. Falls and crushes still count. **Changes gameplay** |
| REFILL HEALTH | | full health; never revives. **Changes gameplay** |
| AUTO ATTACK | OFF (default), ON | holding B repeats the attack |

**Stage select.** On the title's START GAME / OPTIONS menu, **A** opens the game's own hidden STAGE SELECT. The provider presses the game's own button sequence on the pad, following the game's counter; it writes nothing. A player who types the sequence by hand is not disturbed.

The options and the curtain are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display (they belong to the player and need a build that has them). The package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`; the others start off. A change in the menu wins and is saved for this package. With this game:

| Enhancement | Suggested | What it does here |
|---|---|---|
| 3D Volume | Strong | the theatre becomes a stage: bridges, puppets and bosses get sides and rounded light and throw shadows on the painted backdrops, in the widescreen columns too |
| Smooth Motion (FPS) | your display's rate | scrolling and sprites between two game frames, up to and including the stage ends and the curtains |
| Processor Speed | 140 % | the slowdown of the busiest stages is gone: 46 late frames in 1,623 became none |
| Dither Blending | Checkerboard (on by default) | the dotted clouds of the tower become translucent and the dotted skies smooth; *lines* would also smear the striped scenery of some stages |
| Stereo 3D | off | needs coloured glasses |

## Measured results

Compatibility mode, the real SDL3 viewer. Rows 1 to 3 were measured with identity `14d1d8b387dade533ff070ad7005aa3148b1a5f10f9e2780bc06a5f537d24497`; the later identity `a0499210614661a25598b6dba2041ca762d13f26d12d8e83ea2282821260c06b` differs from it only in stage 4-1 (the towers, below), was measured again in all 30 entries (row 4), and in stage 4-1 also at 2:1. The package now also states Dither Blending, which gives it a new identity; its code is unchanged and the numbers were not taken again. A private explorer opened each of the game's 30 stage-select entries three times, moved Headdy through it and compared **every presented frame** with the frame before and after it. A *flash* is a pixel that differs from both neighbours in time while those agree with each other, after the camera's movement is taken out. The flash rate of the picture strips next to the margins is the baseline: it is the game's own animation and backdrop scrolling.

| Run | Frames in play | Measured | Flash rate in the margins | Flash rate in the picture beside them | Typed stops, provider faults |
|---|---|---|---|---|---|
| 16:9, random walk | 85,019 | 83,485 | 1.98 % | 3.22 % | 0 |
| 16:9, camera led to both sides | 85,712 | 84,400 | 1.73 % | 2.58 % | 0 |
| 2:1, camera led to both sides | 67,712 | 66,400 | 1.67 % | 2.69 % | 0 |
| 16:9, camera led to both sides, shorter runs | 49,840 | 48,591 | 1.70 % | 2.41 % | 0 |

- **The margins are steadier than the picture they frame.** Where one room's margin measured higher than its strip (stages 5-1 and 5-4, by up to 1.2 points), the pictures show the game's distant backdrop scrolling by one pixel beside a foreground object that covers the strip.
- **A shut curtain never changed**: no differing pixel in any frame of any run.
- With the sound correction, the game's music and samples play (`genesis_audio` is `supported`).

**This is not a natural-play claim**: the explorer enters stages directly and holds the health. Not tested: a play-through from start to end, a physical display, gamepad or rumble motor, Windows and macOS.

## Limitations

- Objects are still activated by the game's own rules. Most appear at or outside the edge of a 16:9 view; in stages 3-1 and 8-3 some appear up to about 31 pixels inside the right margin, mostly while the picture is at the stage's left end.
- One-screen rooms have curtains, not scenery: the game has no scenery there.
- Measured in Compatibility mode. A build from the game's [recompilation map](../../../../maps/genesis/dynamite-headdy/README.md) draws the same pictures in all 30 stage starts and is about six times smaller and faster to prepare. Optimized without the map stops during the opening (`unresolved_indirect_target`).
