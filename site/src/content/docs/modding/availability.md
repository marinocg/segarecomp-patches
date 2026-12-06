---
title: "Availability: releases and main"
description: Which modding features are in which tagged segarecomp release, and what the pinned revision is.
---

segarecomp's modding support is a **developer preview**. Check this page before you tell users to install your mod.

## What this site documents

The pages, imported references and generated references describe the product at the revision recorded in [`docs/product-docs.pin.json`](https://github.com/marinocg/segarecomp-patches/blob/main/docs/product-docs.pin.json). CI builds the command-line tool at [`scripts/PRODUCT_REF`](https://github.com/marinocg/segarecomp-patches/blob/main/scripts/PRODUCT_REF), which is the same revision, and runs the examples and the tutorial against it.

## Tagged releases

The newest tagged release is **v0.10.0** (its tag points at product revision `cd2211d`). These pages are pinned to a later revision of product `main`, `96b53f1`, which no tagged release contains yet: everything in the table is in v0.10.0 and later, and the few changes after v0.10.0 that these pages describe are listed under [After v0.10.0](#after-v0100-product-main-only). The table compares the source trees of the two newest tags. It records which features' sources a tag contains. **The v0.10.0 archives were published on 2026-12-02. All three matched `SHA256SUMS.txt`, and the release workflow's packaging jobs ran the package smoke test on each host before publishing. By hand, only the **Linux** archive was re-run: the same smoke test, and the [first-mod tutorial](/modding/first-mod/) with the archive's own `segarecomp` (both passed). The Windows and macOS archives were **not** run by hand, and no commercial game was built from any archive for these pages ([release notes](https://github.com/marinocg/segarecomp/releases/tag/v0.10.0)).**

| Feature | v0.9.1 and earlier | v0.10.0 and later |
| --- | --- | --- |
| BPS and native patch packages, schema 1 and 2 | yes | yes |
| `segarecomp mod` for Genesis schema 3 packages: `init`, `check`, `build`, `pack`, `install`, `test`, `diff-run` | yes | yes |
| Genesis Luau scripting and the Genesis C11 (ABI 2) SDK | yes | yes |
| Master System mods (command line, supported with limitations) | no | yes |
| Sega CD mods (command line, experimental) | no | yes |
| Audio API and the audio mod guides | no | yes |
| Ordered mod sets | no | yes |
| Official catalog browsing in the launcher | no | yes |
| SDK stability policy and the schema 2 to 3 migration guide | no | yes |

### After v0.10.0 (product `main` only)

These are on product `main` at the pinned revision and in **no tagged release yet**. They move into the table once a tag contains them.

| Change | Product task |
| --- | --- |
| The viewer applies the pad at the guest frame boundary, so recorded and scripted input no longer depends on the host's time slicing | SEG-153-T056 |
| Genesis VDP shadow/highlight rendering (register 12 bit 3) | SEG-153-T057 |
| The official mod catalog is on by default (one automatic first retrieval; the opt-out makes no request) | SEG-153-T058 |
| Library and game-page marks for an installable official mod | SEG-153-T059 |

A feature added after v0.10.0 will appear in the table only once a tag contains it. Check the release notes of the build you use. Some imported product pages carry their own availability notes written for older releases; where they differ from this table, this table reflects the comparison above.

## Build the tool from source

A release archive (v0.10.0 or later) is enough to follow these pages. To follow them exactly, or to use the C11 headers and examples, build the pinned revision. From a clone of this repository, on Linux:

```sh
scripts/build_product_cli.sh "$(cat scripts/PRODUCT_REF)" /tmp/pc
```

It prints the path of the built tool. The C11 headers and examples are under `/tmp/pc/src/platforms`.

## The launcher

The launcher installs **Genesis** mods, including schema 3 packages. It does **not** install Master System or Sega CD mods; use the command line for those. It cannot yet select or play a mod set.

## Hosts

What public CI runs on Linux, macOS and Windows, and the recorded gaps, is in [CI platform coverage](/product/mod-ci-platforms/). The published examples and the tutorial here are validated on **Linux only**.
