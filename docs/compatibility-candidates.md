# Compatibility candidates

A **compatibility candidate** is a package that makes a game run under segarecomp at all, as opposed to an Enhanced package that adds features to a game that already runs. A candidate listed here is **not published**: it has no patch directory in this repository, no package bytes, no `publication.json` entry, no release record and no catalog entry. This page records only its metadata, so the facts are reviewable before any source is proposed for publication.

A candidate becomes a normal patch only through the ordinary path ([releases.md](releases.md)): its sources are added under `patches/<platform>/<game>/<patch>/`, reviewed per file ([source-review.md](source-review.md)), marked `eligible` in `publication.json`, recorded with `prepare_release.py pin` and selected by a release. Until then nothing on this page can be installed from the catalog.

## Comix Zone (USA): `comix-zone-scheduler-compat`

| Fact | Value |
|---|---|
| Game | Comix Zone (USA) |
| Supported image (exact SHA-256) | `6b0b00905ee519bf5ad04d6ab598190a7c9c140fffbffb8ae0ed54eca2d1cdf0`; no other image or revision |
| Package id | `comix-zone-scheduler-compat` |
| Kind | compatibility candidate, not an Enhanced package |
| Package schema and trust | schema 3, trust class data-only: no native code, no executable provider |
| Package identity | `6f475c9344c4e83a1d24cecd7cddd298031b70cdd86beaea3933dc58068f47e8` |
| Minimum tested product version | **0.11.0**. Segarecomp 0.10.0 cannot translate the game. When the package is published its catalog entry declares `minimum_product_version` `0.11.0`, so it is listed only in `catalog/index-3.json` ([catalog-format.md](catalog-format.md#catalog_format-3)) |
| Verified build policies | Compatibility; Optimized with the gen2 model (M3+B35, no fallback) |
| Not working | Optimized with the v1 model |
| Status | unpublished candidate awaiting maintainer source review and publication authorization; its sources are not in this repository |

What it does and does not cover:

* **Modified-image compatibility only.** The package makes the modified image run; the original image without it still stops at frame 7.
* **Timing.** Small timing differences remain compared with the original game: on a reference emulator, one effect sprite's animation runs in a different phase.
* **Audio is silent or degraded**, because of a pre-existing Z80 structural code mismatch.
* **Bounded gameplay coverage.** Tested: the title screen, episode 1, movement and combat in the first panel, for about 9,950 frames.
* **Untested:** later panels and completing the game. No claim is made for them.
