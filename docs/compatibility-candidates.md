# Compatibility candidates

A **compatibility candidate** is a package that makes a game run under segarecomp at all, as opposed to an Enhanced package that adds features to a game that already runs. A candidate listed here is **not published**: it has no patch directory in this repository, no package bytes, no `publication.json` entry, no release record and no catalog entry. This page records only its metadata, so the facts are reviewable before any source is proposed for publication.

A candidate becomes a normal patch only through the ordinary path ([releases.md](releases.md)): its sources are added under `patches/<platform>/<game>/<patch>/`, reviewed per file ([source-review.md](source-review.md)), marked `eligible` in `publication.json`, recorded with `prepare_release.py pin` and selected by a release. Until then nothing on this page can be installed from the catalog.

## Comix Zone (USA): `comix-zone-scheduler-compat` (moved to the ordinary path)

The Comix Zone candidate is now an ordinary patch: [`patches/genesis/comix-zone/scheduler-compat/`](../patches/genesis/comix-zone/scheduler-compat/README.md) (SEG-153-T067). Its sources follow the repository layout (`asm/task.asm`, `edits/main.edits`), `mod.toml` declares `license = "MPL-2.0"` and the `author`, and the patch is `eligible` in `publication.json` with a per-file source review. It was published in patches release [v0.7.0](https://github.com/marinocg/segarecomp-patches/releases/tag/v0.7.0) (2026-12-09) and is listed in `catalog/index-3.json` only (it declares `minimum_product_version` 0.11.0), so the launcher offers it from segarecomp v0.12.0.

| Fact | Value |
|---|---|
| Package | `comix-zone-scheduler-compat@0.1.0`, schema 3, data-only |
| Package identity (recorded) | `2cf972856b57b18ad41d9469e2507b715c17e97bd1628b13201ffd8f44f0452e` (file SHA-256 `d24e2f87...`, 1,708 bytes). The tested pre-layout candidate `6f475c93...` was never recorded or published |
| Effective modified image | SHA-256 `2b434ad7855c910bdfdef957c90b5c22a297155b27708518ad45316855624e0b`: byte-identical before and after the layout change (34 bytes differ from the original) |
| Minimum product version | `0.11.0` to run. Discovery in the launcher needs the first release that reads catalog format 3 |
| Retest with the recorded package | v0.11.0 and current product `main`: Compatibility and gen2 Optimized (genuine B35 admission, validator accepted, no fallback) run the 9,952-frame route with identical sampled frames and audio; identical replay; the no-input control differs; viewer quick save/load and rewind pass; the original image without the package still stops at frame 7 |

The limitations (modified-image compatibility only, timing differences, silent audio, first-panel coverage, v1 Optimized not supported) are recorded in the package entry and README.
