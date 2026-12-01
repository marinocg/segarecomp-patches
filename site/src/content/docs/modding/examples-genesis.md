---
title: "Genesis example"
description: "Create, test, install and build the synthetic Genesis gameplay mod with a generated fixture, with its exact digests, capabilities and support level."
---

**Support level:** Supported with limitations (native C11 extension support on Genesis). Source: [`patches/genesis/synthetic-fixture/gameplay-example`](https://github.com/marinocg/segarecomp-patches/tree/main/patches/genesis/synthetic-fixture/gameplay-example). See [availability](/modding/availability/).

The fixture adds 1 per frame to a score word while **B** is held. While **C** is held the mod adds 10 per frame through the one declared two-byte range, and draws a HUD panel with the number of bonuses, which it also saves.

| | |
| --- | --- |
| Package | `synthetic-gameplay-genesis` 1.0.0, schema 3, native ABI 2 |
| Trust | trusted native source, **not sandboxed**; license MIT |
| Exact image digest | `fc7126ee2497cfbc7e1e3337c230a967d21c4c98e44493a4dfd01ae3ff6a5a34` |
| Package SHA-256 | `3f38cd2ebb38145269657be5f18bfadefb0f45fb99b571d1f36a658e855d14d6` (4551 bytes) |
| Package identity | `d5965053d0c0018b5e2c244400210ebd8606a25c86515b019db19cda18f64100` |
| Capabilities | `host.log`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `state.mod` |

In the commands, `$PRODUCT` is a product checkout at the pinned revision, `segarecomp` the tool built from it and `$EXAMPLE` the source folder above.

## 1. Generate the fixture

```sh
python3 "$PRODUCT/platforms/genesis/sdk/examples/gameplay/fixture_rom.py" fixture.rom
```

## 2. Create your own copy, or start fresh

Copy the source folder to experiment. To start an empty project of your own, use `segarecomp mod init` ([tutorial](/modding/first-mod/)). If you change a source byte, the package identity changes.

## 3. Check and test

```sh
segarecomp mod check "$EXAMPLE"
segarecomp mod test "$EXAMPLE" --rom fixture.rom --cc cc --sdk-dir "$PRODUCT/platforms"
```

## 4. Get the package

Download `synthetic-gameplay-genesis.segapatch` from the [catalog](/catalog/) (release `v0.4.0`; [recorded hosted validation](/modding/hosted-validation/)), or pack it from source. Either way the digest must match the table.

```sh
segarecomp mod pack "$EXAMPLE" --out synthetic-gameplay-genesis.segapatch
sha256sum synthetic-gameplay-genesis.segapatch
```

## 5. Install

```sh
ID=d5965053d0c0018b5e2c244400210ebd8606a25c86515b019db19cda18f64100
segarecomp mod install synthetic-gameplay-genesis.segapatch --rom fixture.rom --library ./mods --approve $ID
```

Command line only here; the launcher can install schema 3 Genesis packages from a game's page.

## 6. Build and run, bounded

```sh
segarecomp build --rom fixture.rom --output out --cc cc --runtime-dir "$PRODUCT/platforms/genesis" \
  --native-package ./mods/mods/$ID.segapatch --native-identity $ID
mkdir capture
SEGARECOMP_CAPTURE_DIR="$PWD/capture" SEGARECOMP_CAPTURE_FIRST=1 SEGARECOMP_CAPTURE_COUNT=24 SEGARECOMP_CAPTURE_SLICE=16 SEGARECOMP_PAD_SCRIPT="10:1:0x20,20:1:0x00" \
  timeout 120 out/game --instruction-budget 4000000
```

A headless Genesis program starts its mod **only during a frame capture**: without these variables it runs without the mod. Look for `MOD_SUMMARY` with `"faulted":false`. The command exits 1 when the capture completes, which is normal.

Everything in the build folder is derived from the fixture or image you supplied. With your own images, keep it private.

## Learn from it

The product's source tree has the Luau form of the same rules in [`platforms/genesis/sdk/examples/gameplay`](https://github.com/marinocg/segarecomp/tree/main/platforms/genesis/sdk/examples/gameplay).
