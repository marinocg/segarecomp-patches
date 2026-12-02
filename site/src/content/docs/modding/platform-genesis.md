---
title: "Genesis / Mega Drive modding"
description: What a Genesis mod can do, the support level of each area, the SDK files, the product examples and the known limits.
---

Genesis is the reference platform. See [availability](/modding/availability/) and, for exact levels, the [support matrix](/product/mod-support-matrix/).

## Support level by area

| Area | Level (from the support matrix) |
| --- | --- |
| Package identity and build | supported with limitations |
| Guest data and code changes | supported with limitations |
| Luau lifecycle and gameplay | supported with limitations |
| Native C11 extensions | supported with limitations |
| Input and memory access | supported with limitations |
| Function hooks | supported with limitations |
| Graphics, HUD and widescreen | supported with limitations |
| Guest-native audio | supported with limitations |
| Asset authoring | experimental |
| Mod sets | supported with limitations |
| Save states and rewind with mods | supported with limitations |
| Developer tooling | supported with limitations |
| Enhanced audio | unsupported |

## Where things are

| | |
| --- | --- |
| C11 headers | `platforms/genesis/sdk/segarecomp_mod_genesis.h`, `segarecomp_genesis_vsprite.h` |
| `--runtime-dir` | `<product>/platforms/genesis` |
| `--sdk-dir` | `<product>/platforms` |
| Run bound | `--instruction-budget` |
| Launcher | installs, builds and plays Genesis mods |

## Product examples

All are synthetic, under [`platforms/genesis/sdk/examples`](https://github.com/marinocg/segarecomp/tree/main/platforms/genesis/sdk/examples): `gameplay` and `gameplay-native` (Luau and C11 twins), `luau-hud`, `widescreen-native` and `sound`. The published form of the native gameplay example is in [examples](/modding/examples-genesis/).

Guides: [gameplay example](/product/gameplay-example/), [Luau](/product/luau-scripting/), [Genesis sound mods](/product/genesis-sound-mods/), [widescreen](/product/widescreen-and-patches/), [ABI 2](/product/native-sdk-abi-2/).

## Limits to know

* Support is shown on synthetic programs. Which games the engine has been tried on is only in the [compatibility ledger](/support/).
* Function hooks are 68000 and C11 only; the sound Z80 has no mod phases of its own.
* Generic widescreen cannot reveal objects a game never creates.
* The played-viewer tests of modded programs run on Linux only.
