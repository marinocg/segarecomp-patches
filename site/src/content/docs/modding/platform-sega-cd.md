---
title: "Sega CD modding (experimental)"
description: What an experimental Sega CD mod can do, its disc and BIOS requirements, the SDK files, the product examples and the known limits.
---

**Support level: experimental.** It is demonstrated only with a project-authored synthetic disc and **test** BIOS. No console BIOS or commercial disc has been used, and none is claimed to work. The launcher installs, builds and plays Sega CD mods on `main` (experimental). These features are on `main` and not in the v0.9.1 source tree ([availability](/modding/availability/)).

## What you can do

* **Disc edits** that keep the layout: data extents, and main-CPU code the build proved comes from the disc.
* **CD-DA track replacement** and PCM sample bank or sound-table edits ([audio](/modding/audio/)).
* **One runtime mod** in Luau or C11: phases once per video frame, pads, main work RAM read and write, several read-only spaces, saved state and the audio API.

There is **no overlay, HUD or graphics output**, no function hooks, no sub-CPU or Z80 patching and no mod sets of more than one mod.

:::caution[GCC 15]
In product builds **before** `7bac208` (including `3daa429`, which the published `v0.4.0` packages were validated with, and release v0.9.1), Sega CD `mod test` **fails to link with GCC 15** (observed on Ubuntu 26.04): `undefined reference to std::__glibcxx_assert_fail`. `mod test` builds without optimization, and the C++ sound core is then linked by the C compiler without the C++ library. **The product fixed this in `7bac208`**, which this site's pin now follows: its CI links the sound core with the official GCC 15 image, and a whole Sega CD `mod test` passed with GCC 15.3 locally. This site's own CI and the published examples are still validated with **GCC 13** (Ubuntu 24.04), and the limitation recorded in the published package metadata and release notes is unchanged. With an older product build, use GCC 13. Other commands have not been tested with GCC 15.
:::

## Disc and BIOS

A package names the exact disc identity and the BIOS it needs. **Neither is ever packaged.** `disc-build` builds your original disc, patches a **copy** and builds that copy with the mod. Everything in the output folder is derived from your disc and BIOS: keep it private.

```text
segarecomp sega-cd inspect --cue disc.cue
segarecomp mod install mod.segapatch --cue disc.cue --library lib --approve <identity>
segarecomp mod test <dir> --cue disc.cue --bios bios.bin --cc cc --sdk-dir <platforms>
segarecomp mod disc-build <dir> --cue disc.cue --bios bios.bin --out build --runtime-dir <product> --cc cc --budget <instructions>
```

`build/modded/program` runs from your original disc plus the change overlay in `build/disc-overlay.bin` (`--disc-dir <original> --disc-overlay build/disc-overlay.bin`); no patched disc copy is kept. Always give it `--instruction-budget`.

## Support level by area

| Area | Level (from the support matrix) |
| --- | --- |
| Package identity, data and code changes, Luau, C11, input, memory | experimental |
| Guest-native audio, asset authoring, save states, widescreen | experimental |
| Graphics and HUD, function hooks, mod sets, developer tooling, enhanced audio | unsupported |

The [support matrix](/product/mod-support-matrix/) is authoritative.

## Where things are

C11 header: `platforms/sega-cd/sdk/segarecomp_mod_scd.h`. Examples under [`platforms/sega-cd/sdk/examples`](https://github.com/marinocg/segarecomp/tree/main/platforms/sega-cd/sdk/examples): `gameplay`, `gameplay-native` (both with a disc edit) and `audio-api`. The published, runtime-only form is in [examples](/modding/examples-sega-cd/). Reference: [Sega CD mods](/product/sega-cd-mods/).
