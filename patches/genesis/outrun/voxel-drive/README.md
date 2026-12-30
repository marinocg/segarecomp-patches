# OutRun (Genesis): Voxel Drive

> One schema 3 / native ABI 2 mod. **The race drawn anew as a voxel world on the graphics processor**, at the window's own resolution: every car, tree, sign and stretch of road is a model, with sun, shadows,
> reflections, weather and night. One key switches to the original picture and back at any time. The game underneath is unchanged.

**Status: version 0.1.0, not released yet. It needs a segarecomp newer than v0.14.0 with `render.canvas` (native ABI 2 minor 9) and a graphics processor with Vulkan or Metal.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 9). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (the race, the cameras, the light, the display), `src/course.c` (the way ahead, read from the game's own lists), `src/world.c` (road, land, hills, water), `src/models.c` (the models), `src/voxel.c` (from blocks to meshes), and `edits/raster.edits` (the [road fix](../road-fix/README.md) for the original picture) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `memory.read.m68k.rom` (10,496 bytes: the stage lists), `render.canvas`. Optional: `output.rumble` |
| Guest memory | read only, work RAM and the declared range of the cartridge. The mod writes nothing |
| Licence | MIT |

| Original image | SHA-256 |
|---|---|
| OutRun (World) | `231f528443989b5a3792c9ff70465a5bcec69267f9ef6e722f3188aafc51941a` |

You must supply the original image yourself. No game data is in this repository. All models are made by the package's own code when the game starts; none is taken from the game.

```sh
segarecomp mod check patches/genesis/outrun/voxel-drive
segarecomp mod pack patches/genesis/outrun/voxel-drive --out outrun-voxel-drive.segapatch
```

## Keys

| Key | Gamepad | |
|---|---|---|
| **F2** | right stick click | the voxel world or the original picture |
| **Shift+F2** | | both, side by side |
| **F4** | left stick click | the next camera |
| **F6** | | photo mode: the race stands still; turn, move, zoom and take a picture |

## Options

In **Video & Display → Mod Picture Options**, saved for the game:

| Option | Values |
|---|---|
| Camera | Chase, Original (where the game's own stands), Low, Driver, Aerial, Film |
| Time of Day | By stage, Day, Sunset, Night (headlamps, street lamps, stars) |
| Weather | Clear, After rain (the wet road mirrors the world), Rain, Snow |
| Paint | seven colours for the car |
| Display | Full, Small, Off |
| Original in a Corner | Off, On: the game's own picture, live |

The same page has what the program offers every such mod: a preset, resolution, anti-aliasing, shadows, reflections, detail, glow, field of view, colours and Smooth Motion.

## How it works

The mod reads the state of the race from the game's memory for each frame: the road's bends and hills, the place of the car, the traffic and what stands at the roadside. It builds the same place from
its own models. What the game decides stays the game's: where a car is, when you crash, what the time is. Each of the fifteen stages has its own land, with its own trees, rocks and light, under a sky painted for it:
the night over the last line of dawn, the savanna's orange, the storm above the rocks. The road wears each stage's own lines and kerbs, or none in the dunes. Another time of day or weather brings the plain sky of the canvas back.

The game does not keep a world: for each picture it bends and lifts the lines of the road on the screen, and a thing exists only from the moment it is seen. But the lists it lays its stages out from are in the
cartridge: bends, hills, second roads, forks, bays, and what stands beside the road. The mod reads the same lists from your cartridge while the game runs, and lays the way out once, far
beyond what is in view. So the road and all that stands beside it are there from the horizon on, a stretch of road or a tree keeps its shape and place while the car comes to it, and a bay is one sea at one level. Hills are lower near the
sea, so that the road stays at the shore. After a fork, the way that was taken goes on. Only the traffic, and the little that is not in the lists, comes from the game's memory as it appears.

The game moves 15 to 20 times a second, and not evenly. The mod keeps the last steps and draws between them, so the drive is even; the road is about two steps of the game late for it (roughly a tenth of a second), the car's own
place on the road about one.

The car's nose goes with the wheel and the bend. Its tyres smoke, and it raises dust, when the game's own do. In an accident it rolls as it does there, and both people are thrown out and sit up on the road. After a knock it spins round as many times as there.

The title and the choice of the music are drawn too. On the title the badge stands over the road and the car leaps out of it, with the game's own menu below. At the radio you sit in the car: the hand turns the knob, the figures run to the next
station and the name of the tune comes round letter by letter.

The start, the checkpoints and the goal follow the original too. The car slides in sideways under the START cloth, between the crowd, the photographers and the boards; the lamps and the starter's flag go with the game's. CHECK hangs out over
the road from a tower at each edge. At the GOAL the car stops across the road before the stands, and people with joints play the ending. Which of the two endings it is depends on the way taken, as in the game: friends throw the driver up and catch him, until once they do not, or the car falls to pieces.

The game has a second road, at the left or at the right of the first, and moves its origin when roads part or join. The mod follows both.

Rocks, houses, signs and bare trees that would come between a camera behind the car and the car sink out of the way.

The display shows the gear, H or L, beside the speed. The small map of the fifteen stages shows the way taken in red. The score is at the top left, the time in the middle and the lap at the right; the speed, the gear and the bar of the engine's turns are at the bottom right. What the game says in the middle of its picture is there as well: at a checkpoint EXTENDED PLAY! and the time of the stage that is done, past the last stage the seconds that are left as they become bonus points. The options, the big map and the score table are the original pictures. The world fades in when the race begins.

The mod sees nearly three times as far down the course as the original draws, so a row of boats, huts or windmills would stand there as a wall. It thins those rows out: boats lie farther apart and farther out, and bushes or flowers take the place of two huts or windmills in three.

Extras: a live picture of the original on the big screens by the road, lit from as far as they can be seen, smoke, dust and sparks, confetti at a checkpoint, balloons and gulls, and gamepad rumble for the roadside and a crash.

## Limits

* Tested with a software Vulkan and scripted input only. No graphics card, no Metal device and no full play-through by hand yet.
* The models are made in small steps before the title appears. A screen that comes before they are ready shows the original picture for a moment.
* If the mod cannot tell where on the course the game is, the road is drawn straight, with what the game shows beside it, until it can.
* Before a fork the mod takes the side of the road the car is on for the way you mean, while the fork is still out of view. Change sides late, and the far part of the other way is exchanged for the right one.
* What the game does not place, such as lamps, houses far away and litter, is decoration. It never stands on the road.
* The package holds the road fix, so do not install it together with OutRun Road Fix.
