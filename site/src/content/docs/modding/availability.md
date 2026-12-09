---
title: "Availability: releases and main"
description: Which modding features are in which tagged segarecomp release, and what the pinned revision is.
---

segarecomp's modding support is a **developer preview**. Check this page before you tell users to install your mod.

## What this site documents

The pages, imported references and generated references describe the product at the revision recorded in [`docs/product-docs.pin.json`](https://github.com/marinocg/segarecomp-patches/blob/main/docs/product-docs.pin.json). CI builds the command-line tool at [`scripts/PRODUCT_REF`](https://github.com/marinocg/segarecomp-patches/blob/main/scripts/PRODUCT_REF), which is the same revision, and runs the examples and the tutorial against it.

## Tagged releases

The newest tagged release is **v0.12.0** (its tag points at product revision `de311e8`). These pages are still pinned to the v0.11.0 tag commit `5403e4e`: everything they describe is in v0.11.0 and later, and the v0.12.0 column below lists what v0.12.0 adds. The table compares the source trees of the tags. It records which features' sources a tag contains. The release workflow's packaging jobs ran the package smoke test on each host before publishing v0.11.0 ([release notes](https://github.com/marinocg/segarecomp/releases/tag/v0.11.0)). The earlier v0.10.0 archives (published 2026-12-02) matched `SHA256SUMS.txt`, and by hand only their **Linux** archive was re-run.

| Feature | v0.9.1 and earlier | v0.10.0 | v0.11.0 | v0.12.0 and later |
| --- | --- | --- | --- | --- |
| BPS and native patch packages, schema 1 and 2 | yes | yes | yes | yes |
| `segarecomp mod` for Genesis schema 3 packages: `init`, `check`, `build`, `pack`, `install`, `test`, `diff-run` | yes | yes | yes | yes |
| Genesis Luau scripting and the Genesis C11 (ABI 2) SDK | yes | yes | yes | yes |
| Master System mods (command line, supported with limitations) | no | yes | yes | yes |
| Sega CD mods (command line, experimental) | no | yes | yes | yes |
| Audio API and the audio mod guides | no | yes | yes | yes |
| Ordered mod sets | no | yes | yes | yes |
| Official catalog browsing in the launcher | no | yes (off by default) | yes (on by default; the opt-out makes no request) | yes (on by default; the opt-out makes no request) |
| SDK stability policy and the schema 2 to 3 migration guide | no | yes | yes | yes |
| Pad input applied at the guest frame boundary, independent of host time slicing (SEG-153-T056) | no | no | yes | yes |
| Genesis VDP shadow/highlight rendering, register 12 bit 3 (SEG-153-T057) | no | no | yes | yes |
| Library and game-page marks for an installable official mod (SEG-153-T059) | no | no | yes | yes |
| Catalog format 3: `minimum_product_version` is enforced (an entry needing a newer release shows as needing an update and is never downloaded), and data-only packages are listed and install with no code approval (SEG-153-T065) | no | no | no | yes |
| The Add game review offers a Genesis game's compatible official mod before the game is added (ADR 0352; storing its download on Windows fixed by SEG-153-T071) | no | no | no | yes |

**Mods that need v0.11.0.** `beyond-oasis-enhanced` and `shinobi-iii-enhanced` (patches release v0.6.0) depend on frame-aligned input, and Beyond Oasis also on shadow/highlight. They **require v0.11.0 or later**. A v0.10.0 launcher still lists and installs them, because the catalog has no minimum-version field, but they do not run as documented there. Their catalog entries say so first among their limitations.

**Mods that need v0.12.0 to be found.** `comix-zone-scheduler-compat` (patches release v0.7.0) needs v0.11.0 or later to build and run, but it declares that minimum in the catalog, so it is listed only in the format-3 catalog: the launcher offers it from **v0.12.0**. In v0.11.0 it can only be installed by hand, which does not check the minimum.

A feature added after v0.12.0 will appear in the table only once a tag contains it. Check the release notes of the build you use. Some imported product pages carry their own availability notes written for older releases; where they differ from this table, this table reflects the comparison above.

## Build the tool from source

A release archive (v0.11.0 or later) is enough to follow these pages. To follow them exactly, or to use the C11 headers and examples, build the pinned revision. From a clone of this repository, on Linux:

```sh
scripts/build_product_cli.sh "$(cat scripts/PRODUCT_REF)" /tmp/pc
```

It prints the path of the built tool. The C11 headers and examples are under `/tmp/pc/src/platforms`.

## The launcher

The launcher installs **Genesis** mods, including schema 3 packages. It does **not** install Master System or Sega CD mods; use the command line for those. It cannot yet select or play a mod set.

## Hosts

What public CI runs on Linux, macOS and Windows, and the recorded gaps, is in [CI platform coverage](/product/mod-ci-platforms/). The published examples and the tutorial here are validated on **Linux only**.
