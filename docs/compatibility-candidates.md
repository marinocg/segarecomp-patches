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
| Package identity (as tested) | `6f475c9344c4e83a1d24cecd7cddd298031b70cdd86beaea3933dc58068f47e8`; the published package will have another one ([below](#what-publication-still-needs)) |
| Minimum runtime product version | **0.11.0** (the oldest release tested). Segarecomp 0.10.0 cannot translate the game |
| Release needed to find it in the launcher | a **later** release than 0.11.0: the first one that reads catalog format 3. See below |
| Supported build policies | Compatibility; Optimized with the gen2 model (M3+B35), both with no fallback |
| Not supported | Optimized with the v1 model |
| Status | unpublished candidate awaiting maintainer source review; its sources are not in this repository |

**Running it and finding it are two requirements.** The package needs a Segarecomp of version 0.11.0 or newer to build the game. Its catalog entry will declare `minimum_product_version` `0.11.0`, so it is listed only in `catalog/index-3.json` ([catalog-format.md](catalog-format.md#catalog_format-3)), and v0.11.0 reads only `catalog/index.json`: v0.11.0 does not offer it in its catalog. Discovery in the launcher needs the later product release that reads format 3. The website lists it from publication on, with its requirement.

What it does and does not cover:

* **Modified-image compatibility only.** The package makes the modified image run; the original image without it still stops at frame 7.
* **Timing.** Small timing differences remain compared with the original game: on a reference emulator, one effect sprite's animation runs in a different phase.
* **Audio is silent or degraded**, because of a pre-existing Z80 structural code mismatch.
* **Bounded gameplay coverage.** Tested: the title screen, episode 1, movement and combat in the first panel, for about 9,950 frames.
* **Untested:** later panels and completing the game. No claim is made for them.

### What publication still needs

The repository's ordinary steps ([releases.md](releases.md)), none of which has been done:

1. **Make the sources fit the repository, in one pull request** under `patches/genesis/comix-zone/<patch>/`: `README.md`, `mod.toml`, the typed edit set under `edits/` and the guest assembly under `asm/` (or `src/`) with the `.asm` extension. The tested candidate uses another extension for its assembly file, so rename it and its `[[source]]` path.
2. **Declare `license = "MIT"` or `"MPL-2.0"`** and the `author` in `mod.toml`. A schema 3 catalog entry accepts only those two identifiers (the package schema and the launcher enforce it), and the tested candidate declares another one.
3. **Retest.** Steps 1 and 2 change the manifest, so the package identity differs from the one above. Repeat the build-policy and gameplay checks with the new package and update this page with the new identity.
4. **Record the version** with the product CLI built at `scripts/PRODUCT_REF`:
   `python3 scripts/prepare_release.py pin patches/genesis/comix-zone/<patch> --segarecomp "$CLI" --game "Comix Zone" --gameplay "..." --scope "..." --limitation "..." [--limitation "..."] --evidence-tier maintainer-attested --minimum-product-version 0.11.0`.
   The limitations above go into `--limitation`: a recorded version is never rewritten, and `minimum_product_version` cannot be added later.
5. **Source review and eligibility:** set the patch `eligible` in `publication.json` with its `review` text, run `python3 scripts/check_source_review.py --write`, and read each record ([source-review.md](source-review.md)): `mod.toml`, the edit set and the assembly. The edit set may hold only sites, asserted values and replacements; no file may carry reconstructable cartridge data or disassembly. The automatic scan does not recognise every way of writing data in an edit set or in assembly, so this reading is the check.
6. **Release:** `prepare_release.py begin`, the **release** workflow, publication of the draft by the maintainer, then `prepare_release.py publish` and `build_catalog.py`.
