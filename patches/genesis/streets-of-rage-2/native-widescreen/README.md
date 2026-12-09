# Streets of Rage 2 Native Widescreen

> Native widescreen for Streets of Rage 2 (Genesis, USA), up to 2:1. The game itself keeps a wider band of both background planes current, its sprite builders submit enemies and objects beside the picture, and a small native provider places the picture in the wider view.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | USA |
| Package schema | 3 (`mod.toml`), native ABI 2 |
| Package | `streets-of-rage-2-native-widescreen` 0.1.0 |
| Supported target | 16:9 to 2:1 (`aspect_max = "2:1"`) |
| Suggested presentation | Enhanced Gameplay, side style Raw, ratio 16:9 or 2:1 |
| Publication | internal (unpublished source project, see `publication.json`) |

The package applies only to the image with SHA-256 `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1`; anything else is refused by digest. It contains no game data: the edits name sites and their original values, and the build reads every byte from your own image.

## How it works

The Genesis planes are 512 pixels wide, wider than the 320-pixel picture, but the original game only keeps the columns it is about to show current. The package changes what the game streams, so that the planes the host presents beside the picture already hold the right world:

* **Column streamer** (`edits/stream.edits`): the column it writes when a plane scrolls lies 0x1A0 pixels right of the plane's scroll, not 0x150. Each plane then holds the world from about 95 pixels left of the picture to 96 pixels right of it.
* **Row streamer** (`src/stream.asm`, `row_origin_a`/`row_origin_b`): vertical scrolling writes its 512-pixel row from 88 pixels left of the camera, not from the camera, matching the same band. The start is never moved left of the area's world x 0.
* **Chunk guard** (`chunk_d1`/`chunk_d2`/`chunk_d3`): every chunk number the two streamers read from the layout is bounded to the level's 21-entry chunk table. The wider lookahead can read a layout byte past an area's grid, and without the guard a number past the table makes the game read a pointer from unmapped memory (a stop measured in stage 3).
* **Sprite clip**: the horizontal clip of the three sprite-piece builders becomes the hardware's usable range `[0x20, 0x200)` instead of `[0x60, 0x1C0)`, so the game submits the sprites beside the picture. The Genesis sprite x is 9 bits, so sprites reach at most 64 pixels right of the picture (and 96 on the left).
* **Provider** (`src/provider.c`): reads the game mode, stage, area and the planes' scrolls (read-only), declares a scene per stage and places the picture. The camera is plane A's scroll, or plane B's in areas where plane A stays fixed and plane B carries the world. The picture is centred where both sides fit the streamed band and the sprite range, and never placed left of the area's world x 0: at an area start the view stays at x 0 until the camera has moved by the margin. At 2:1 the centred view puts exactly 64 pixels on each side, the sprite limit. Fixed arenas whose surroundings the game draws on both sides stay centred: stage 2 areas 5 and 6, stage 3 area 6, stage 4 areas 2 and 6-10, stage 6 area 2, stage 7 areas 3 and 4.
* **Boss sky** (stage 6 area 5): plane A holds this arena's night sky as a band exactly 320 pixels wide with nothing beside it. Without help the margins would show the jungle of plane B instead. The provider reads the game's own work-RAM copy of the band and submits two scenery windows that continue it on both sides: the band's end words for the plain rows, and the 4-cell period of its two cloud rows.

* **HUD**: the status bar is the VDP window plane over the top five cell rows. With a segarecomp build that includes ADR 0353, the host keeps it at the centre of the view whatever the placement, while the scenery behind it follows the picture. Older hosts show it at the placed picture's top edge.

`header_repair = "genesis-checksum" keeps the header checksum consistent with the edited image.

## Coverage

Every stage was played through the private explore tool (stage select, area skip, no fights). The composed widescreen output of the SDL viewer was then inspected at 2:1 and at 16:9, every 50 frames from each stage's start to its clear tally. Each area was labelled from work-RAM dumps of the same runs. Areas that last only a few frames (the stage 4 elevator shaft, areas 6-9, about 5 frames each; the stage 7 escalator start, areas 4-7; the stage 8 elevator doors, areas 3 and 4) were sampled densely.

| Stage | Areas | Result |
|---|---|---|
| 1 | 0-6 | all correct |
| 2 | 0-6 | all correct |
| 3 | 0-8 | all correct. Area 1 (staircase) is anchored at world x 0, so its margin is on the right |
| 4 | 0-11 | all correct. The elevator shaft (areas 5-10) is a 320-pixel room: the game draws black on both sides, as in the original. Area 8 lasts under 5 frames and fell between samples; areas 7 and 9 on both sides of it are correct |
| 5 | 0-5 | all correct |
| 6 | 0-5 | all correct. Area 5 uses the boss sky windows |
| 7 | 0-9 | all correct |
| 8 | 0-5 | all correct |

Every area declares its stage's scene.

## Gameplay

Unchanged. No guest memory is written by the provider. The edits change only which background columns and rows the game streams and which sprite pieces it submits. Enemy creation, timing and collision are the game's own: enemies that the original game creates off-screen can now be seen walking in from the margins.

## Known limitations

* Only the exact USA image is covered.
* Sprites reach at most 64 pixels right of the picture (9-bit sprite x). Above 2:1 the right margin would lose sprites, so 2:1 is the declared maximum.
* At the start of an area whose camera begins at world x 0 the view is aligned left, and the right margin is wider than the sprite range until the camera has moved by the margin.
* An area's first frame or two, during the game's fade, can show the plane's previous contents in a margin.
* The camera moving back left by more than about 30 pixels (rare in this game) shows columns streamed for the earlier position.
* Stage-clear tallies slide in from beyond the picture; their text becomes visible earlier than in the original.
* The final boss arena was visited, but no fight was played in it. Two-player play and the ending were not covered.

## Build

```sh
segarecomp mod check patches/genesis/streets-of-rage-2/native-widescreen
segarecomp mod build patches/genesis/streets-of-rage-2/native-widescreen --out streets-of-rage-2-native-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
```

Native code is host code: the launcher asks you to approve the exact package identity before it builds the patched program.
