---
title: "Sega CD example (experimental)"
description: "Create, test, install and build the synthetic Sega CD gameplay mod with a generated fixture, with its exact digests, capabilities and support level."
---

**Support level:** **Experimental.** Validated only with the project-authored test BIOS. Source: [`patches/sega-cd/synthetic-fixture/gameplay-example`](https://github.com/marinocg/segarecomp-patches/tree/main/patches/sega-cd/synthetic-fixture/gameplay-example). See [availability](/modding/availability/).

While **C** is held the fixture sees Right instead of C, and the mod writes speed 3 into the one declared byte. This published form is **runtime-only**: the product's own example also has a binary disc edit, which this text-only repository does not publish.

| | |
| --- | --- |
| Package | `synthetic-gameplay-sega-cd` 1.0.0, schema 3, native ABI 2 |
| Trust | trusted native source, **not sandboxed**; license MIT |
| Exact image digest | `ec3e0826db0524bd91a033c6945eb3af77dea3f17fe55ef41522421760a701e2` |
| Package SHA-256 | `546f35babbd655a6d45c97bf7d82af63cc292e902a473547c58423c0bc7f5c04` (4818 bytes) |
| Package identity | `46cbd45ffc466b44d245a202743d94ea6a782775a0d84f17db55f0794d70f673` |
| Capabilities | `frame.work_ram`, `host.log`, `input.intercept`, `input.read`, `memory.write.main.work_ram`, `state.mod` |

In the commands, `$PRODUCT` is a product checkout at the pinned revision, `segarecomp` the tool built from it and `$EXAMPLE` the source folder above.

**Compiler:** validated with GCC 13. With a product build before `7bac208`, GCC 15 makes the `mod test` step fail to link; later builds fix it ([details](/modding/platform-sega-cd/)).

## 1. Generate the fixture

```sh
python3 "$PRODUCT/tools/sega_cd_bios_loader_fixture.py" build --case mod_game --out fx
```

## 2. Create your own copy, or start fresh

Copy the source folder to experiment. To start an empty project of your own, use `segarecomp mod init` ([tutorial](/modding/first-mod/)). If you change a source byte, the package identity changes.

## 3. Check and test

```sh
segarecomp mod check "$EXAMPLE"
segarecomp mod test "$EXAMPLE" --cue fx/disc/disc.cue --bios fx/bios.bin --cc cc --sdk-dir "$PRODUCT/platforms"
```

## 4. Get the package

Download `synthetic-gameplay-sega-cd.segapatch` from the [catalog](/catalog/) (release `v0.4.0`; [recorded hosted validation](/modding/hosted-validation/)), or pack it from source. Either way the digest must match the table.

```sh
segarecomp mod pack "$EXAMPLE" --out synthetic-gameplay-sega-cd.segapatch
sha256sum synthetic-gameplay-sega-cd.segapatch
```

## 5. Install

```sh
ID=46cbd45ffc466b44d245a202743d94ea6a782775a0d84f17db55f0794d70f673
segarecomp mod install synthetic-gameplay-sega-cd.segapatch --cue fx/disc/disc.cue --library ./mods --approve $ID
```

Command line only here; the launcher does **not** install Sega CD mods.

## 6. Build and run, bounded

```sh
segarecomp mod disc-build ./mods/mods/$ID.segapatch --cue fx/disc/disc.cue --bios fx/bios.bin --out out \
  --runtime-dir "$PRODUCT" --cc cc --budget 3000000
out/modded/program --disc-dir fx/disc --disc-overlay out/disc-overlay.bin --bios fx/bios.bin --instruction-budget 20000000 --report report.json \
  --mod-frames 45 --mod-pad 30:1:0x20,35:1:0x10
```

The program ends when it reaches its instruction budget: `report.json` says `"result":"deadline"` and the exit status is 11, the expected end of this bounded run.

Everything in the build folder is derived from the fixture or image you supplied. With your own images, keep it private.

## Learn from it

The product's source tree has the Luau form of the same rules in [`platforms/sega-cd/sdk/examples/gameplay`](https://github.com/marinocg/segarecomp/tree/main/platforms/sega-cd/sdk/examples/gameplay).
