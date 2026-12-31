# OutRun (Genesis): Road Fix

> One schema 3, **data-only** package. Under segarecomp the original road of OutRun stays flat and jumps, because the game rewrites its raster interrupt routine in work RAM while it runs, and a
> static recompilation knows only the instructions that the cartridge holds. This package puts a routine that never changes in the cartridge. The hills are back.

**Status: version 0.1.0, not released yet.** The OutRun Voxel Drive package holds the same correction; do not install both.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World). A title, region or file name is never an identity |
| Package schema / trust | schema 3, trust class **data-only**: no native code, no Luau, no capability, nothing to approve as code |
| Contents | `edits/raster.edits`: the interrupt vector (two words) and a routine of 62 words in unused `0xFF` space, with its source as comments |
| Licence | MIT |

| Original image | SHA-256 |
|---|---|
| OutRun (World) | `231f528443989b5a3792c9ff70465a5bcec69267f9ef6e722f3188aafc51941a` |

You must supply the original image yourself. No game data is in this repository.

```sh
segarecomp mod check patches/genesis/outrun/road-fix
segarecomp mod pack patches/genesis/outrun/road-fix --out outrun-road-fix.segapatch
```

## What it changes

The road is one flat picture, and a new vertical scroll on every line bends it into hills. The interrupt for each line runs a routine in work RAM; the game changes that routine twice a frame, between the
strip at the top of the picture and the road. The package's routine does the same two jobs and reads which one is due from the word that the game leaves behind. The game's own code is not touched otherwise:
no gameplay, no timing table, no option.

## Limits

* Measured against an independent emulator that runs the unchanged cartridge, with the same scripted input, on the first stage: of 243 race pictures, 208 are the same pixel for pixel and the others differ
  in fewer than 1 % of their pixels. Without the package none of the 243 comes that close; the median picture differs in 44 % of its pixels. The two may be a few frames apart. The measurements are local and aggregate; later stages were looked at, not compared.
* One interrupt takes a few processor cycles more or less than the game's own.
* The sky that turns dark green for a moment after the start is the game's own; the emulator shows it too.
* The header checksum is not repaired. The game does not check it.
