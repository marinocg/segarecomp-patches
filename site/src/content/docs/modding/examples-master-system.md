---
title: "Master System example"
description: "Create, test, install and build the synthetic Master System gameplay mod with a generated fixture, with its exact digests, capabilities and support level."
---

**Support level:** Supported with limitations (native C11 extension support on Master System). Source: [`patches/master-system/synthetic-fixture/gameplay-example`](https://github.com/marinocg/segarecomp-patches/tree/main/patches/master-system/synthetic-fixture/gameplay-example). See [availability](/modding/availability/).

While **button 2** is held the mod holds Right for you (input interception) and raises the fixture's speed byte through the one declared byte. The HUD, sky tint, picture offset and arrow marker are presentation only, and its run counter is saved.

| | |
| --- | --- |
| Package | `synthetic-gameplay-master-system` 1.0.0, schema 3, native ABI 2 |
| Trust | trusted native source, **not sandboxed**; license MIT |
| Exact image digest | `f5a52a6d439868bc80a5b49d39b75811d1dbaa03b60c5e6b4e0e748c2c522a4a` |
| Package SHA-256 | `3e4144cafbfeb4b5c40aef745d8c6fb7cc753181610149d65cf50667e00e074c` (6041 bytes) |
| Package identity | `1befa2e45188bb4622c9d9a85d2543c76e470e52702d6c036718d836b90df33b` |
| Capabilities | `frame.work_ram`, `host.log`, `input.intercept`, `input.read`, `memory.write.z80.work_ram`, `overlay.rgba`, `present.transform`, `state.mod` |

In the commands, `$PRODUCT` is a product checkout at the pinned revision, `segarecomp` the tool built from it and `$EXAMPLE` the source folder above.

## 1. Generate the fixture

```sh
python3 "$PRODUCT/platforms/master-system/sdk/examples/gameplay/fixture_rom.py" fixture.sms
```

## 2. Create your own copy, or start fresh

Copy the source folder to experiment. To start an empty project of your own, use `segarecomp mod init` ([tutorial](/modding/first-mod/)). If you change a source byte, the package identity changes.

## 3. Check and test

```sh
segarecomp mod check "$EXAMPLE"
segarecomp mod test "$EXAMPLE" --rom fixture.sms --cc cc --sdk-dir "$PRODUCT/platforms"
```

## 4. Get the package

Download `synthetic-gameplay-master-system.segapatch` from the [catalog](/catalog/) (release `v0.4.0`; [recorded hosted validation](/modding/hosted-validation/)), or pack it from source. Either way the digest must match the table.

```sh
segarecomp mod pack "$EXAMPLE" --out synthetic-gameplay-master-system.segapatch
sha256sum synthetic-gameplay-master-system.segapatch
```

## 5. Install

```sh
ID=1befa2e45188bb4622c9d9a85d2543c76e470e52702d6c036718d836b90df33b
segarecomp mod install synthetic-gameplay-master-system.segapatch --rom fixture.sms --library ./mods --approve $ID
```

Command line only here; the launcher does **not** install Master System mods.

## 6. Build and run, bounded

```sh
segarecomp build --platform master-system --rom fixture.sms --output out --cc cc --runtime-dir "$PRODUCT/platforms/master-system" \
  --native-package ./mods/mods/$ID.segapatch --native-identity $ID
out/game --frames 60 --cycle-budget 4000000
```

Everything in the build folder is derived from the fixture or image you supplied. With your own images, keep it private.

## Learn from it

The product's source tree has the Luau form of the same rules in [`platforms/master-system/sdk/examples/gameplay`](https://github.com/marinocg/segarecomp/tree/main/platforms/master-system/sdk/examples/gameplay).
