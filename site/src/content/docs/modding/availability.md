---
title: "Availability: releases and main"
description: Which modding features are in a tagged segarecomp release and which exist only on the product main branch.
---

segarecomp's modding support is a **developer preview**. Check this page before you tell users to install your mod.

## What this site documents

The pages, imported references and generated references describe the product at the revision recorded in [`docs/product-docs.pin.json`](https://github.com/marinocg/segarecomp-patches/blob/main/docs/product-docs.pin.json). CI builds the command-line tool at [`scripts/PRODUCT_REF`](https://github.com/marinocg/segarecomp-patches/blob/main/scripts/PRODUCT_REF), which is the same revision, and runs the examples and the tutorial against it.

## Tagged releases

The newest tagged release when these pages were written is **v0.9.1**. This table compares the source tree of that tag with the pinned revision. It records which features' sources the tag contains; **the release archives were not re-tested for these pages**, except that on 2026-12-01 the published v0.9.1 **Linux** archive passed its tag's package smoke test and a Genesis example (check, build, pack, test, install); the Windows and macOS archives were not re-tested ([release readiness](https://github.com/marinocg/segarecomp/blob/7bac208ab4d62ea188e7ee4894cb24d2d9a4a258/docs/product/release-readiness.md)).

| Feature | In the v0.9.1 source tree | On `main` at the pinned revision |
| --- | --- | --- |
| BPS and native patch packages, schema 1 and 2 | yes | yes |
| `segarecomp mod` for Genesis schema 3 packages: `init`, `check`, `build`, `pack`, `install`, `test`, `diff-run` | yes | yes |
| Genesis Luau scripting and the Genesis C11 (ABI 2) SDK | yes | yes |
| Master System mods | no | yes |
| Sega CD mods | no | yes |
| Audio API and the audio mod guides | no | yes |
| Ordered mod sets | no | yes |
| Official catalog browsing in the launcher | no | yes |

Later releases may move rows into the first column. Check the release notes of the build you use. Some imported product pages carry their own availability notes written for older releases; where they differ from this table, this table reflects the comparison above.

## Build the tool from `main`

To follow these pages exactly, build the pinned revision. From a clone of this repository, on Linux:

```sh
scripts/build_product_cli.sh "$(cat scripts/PRODUCT_REF)" /tmp/pc
```

It prints the path of the built tool. The C11 headers and examples are under `/tmp/pc/src/platforms`.

## The launcher

The launcher installs **Genesis** mods, including schema 3 packages. It does **not** install Master System or Sega CD mods; use the command line for those. It cannot yet select or play a mod set.

## Hosts

What public CI runs on Linux, macOS and Windows, and the recorded gaps, is in [CI platform coverage](/product/mod-ci-platforms/). The published examples and the tutorial here are validated on **Linux only**.
