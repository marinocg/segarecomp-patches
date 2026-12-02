---
title: "Master System modding"
description: What a Master System mod can do, the support level of each area, the SDK files, the product examples and the known limits.
---

Master System mods are **command line only**: the launcher does not install them. They are in v0.10.0 and later, and not in v0.9.1 or earlier ([availability](/modding/availability/)).

## Support level by area

| Area | Level (from the support matrix) |
| --- | --- |
| Package identity and build | supported with limitations |
| Guest data and code changes | supported with limitations |
| Luau lifecycle and gameplay | supported with limitations |
| Native C11 extensions | supported with limitations |
| Input and memory access | supported with limitations |
| Graphics and HUD | supported with limitations |
| Guest-native audio | supported with limitations |
| Asset authoring | supported with limitations |
| Mod sets | supported with limitations |
| Save states and rewind with mods | supported with limitations |
| Function hooks | unsupported |
| Widescreen presentation | experimental, not a public-beta target |
| Developer tooling | unsupported in the matrix (`mod test` exists; `mod diff-run` does not) |
| Enhanced audio | unsupported |

The [support matrix](/product/mod-support-matrix/) is authoritative.

## Where things are

| | |
| --- | --- |
| C11 header | `platforms/master-system/sdk/segarecomp_mod_sms.h` |
| `--runtime-dir` | `<product>/platforms/master-system`, with `--platform master-system` |
| `--sdk-dir` | `<product>/platforms` |
| Mapper | declare `sega` or `rom_only` per revision; it is never inferred |
| Run bound | `--frames` and/or `--cycle-budget` |

## Product examples

Under [`platforms/master-system/sdk/examples`](https://github.com/marinocg/segarecomp/tree/main/platforms/master-system/sdk/examples): `gameplay` and `gameplay-native`, `sound`, `audio-api` and `asset-replace`. The published form of the native gameplay example is in [examples](/modding/examples-master-system/).

## Not supported

Function hooks, video-chip writes, raw ports or sound-chip writes, the YM2413 FM unit, Game Gear, launcher installation and `mod diff-run`. Reference: [Master System mods](/product/master-system-mods/).
