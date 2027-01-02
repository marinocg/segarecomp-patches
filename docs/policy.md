# Trust classes and licensing

## Trust classes

Trust is decided by what a package can *execute*, not by who published it. The classes follow the product's trust policy (`docs/architecture/luau-trust-policy.md` and ADR 0284 in the segarecomp repository, which is authoritative). Every class, including data-only, is **untrusted input** to the importer and the build: archives are parsed with bounds and digest checks, and a digest proves integrity, never authorship.

| Class | `package.json` `trust` | Executes code? | Status in this repository | User consent in the launcher |
|---|---|---|---|---|
| BPS-only (data-only) | `data-only` | No. A verified BPS delta produces a patched image that is then recompiled. | Published today (schema 1). | Install; no native-code approval. |
| Data-only mod (schema 3) | `data-only` | No host code: typed ROM edits, guest assembly or a delta are applied to the image, which is then recompiled. | Accepted (listed only in `catalog/index-3.json`); none published yet. | Install; no native-code approval. |
| Native (trusted native source) | `trusted-native-source` | **Yes.** `provider.c` is compiled into the Patched program and runs with its operating-system permissions. **Not sandboxed.** | Published today (schema 2). | Explicit approval of the exact package identity (author, licence, source digest, capabilities, "contains executable source, not sandboxed"). |
| Luau-only | `trusted-luau-source` | **Yes.** Scripts run while the game is played, in the product's restricted Luau runtime. **Not a security boundary.** | Accepted (listed only in `catalog/index-4.json`); none published yet. | Install, with a sheet that names the scripts and the capabilities; no native-code approval. |
| Mixed (native + Luau) | _reserved_ | Inherits the **native** class: a mixed package is exactly as trusted as native. | **Not available.** | Native approval. |

Rules that follow:

1. A package that contains any native source is native, whatever else it contains. A BPS delta next to a provider does not lower the class.
2. Safety is a property of host bindings, configuration and adversarial tests, never of "it is only a script" or of the language alone. This repository makes no sandbox claim for any class.
3. `check_repo.py` accepts only the classes marked "Published today" or "Accepted"; adding a class is a policy change that must update this table, the CI check and the product's launcher together.
4. There are no signatures. Do not describe a digest or a catalog entry as a trust endorsement.

## Licensing

| Path | Licence | Notes |
|---|---|---|
| Repository default (tooling in `scripts/`, `tests/`, `.github/`, catalog, `site/`) | MPL-2.0 (`LICENSE`) | |
| `docs/` and `site/src/content/docs/` prose | MPL-2.0 (the repository default) | A separate documentation licence (for example CC-BY-4.0) is **not** adopted; adopting one is a maintainer decision recorded here first. |
| `patches/<platform>/<game>/<patch>/source/provider.c` (schema 2) and `.../src/*` (schema 3) | The licence the package declares (`package.json` / `mod.toml`) (`MIT` or `MPL-2.0`); text in `LICENSES/MIT.txt` or `LICENSE` | Never relicense a provider because the repository is MPL-2.0 (CONTRIBUTING rule 5). |
| `patches/<platform>/<game>/<patch>/source/*.bps` | Covered by the package licence; contains no game content | See [publication restrictions](publication-restrictions.md). |
| `patches/<platform>/<game>/<patch>/artwork/` and `.../assets/` (retained artwork and runtime assets) | The licence the package declares, for the rights its authors hold; see Artwork above and the patch's `artwork/provenance.json` | Third-party rights in original-game elements and generating-service terms are not licensed by this repository |
| `site/public/fonts/Silkscreen-*.ttf` | SIL Open Font License 1.1 (`LICENSES/Silkscreen-OFL.txt`) | Used for headings and labels of the documentation site; copied unmodified from the product launcher assets. |
| Imported product documentation under `site/src/content/docs/product/` | MPL-2.0 per the product repository | The product repository stays authoritative; see [docs/product-docs.md](product-docs.md). |

Commercial games, firmware and assets are never covered by any licence here because they are never committed.

## Artwork

Enhanced patches may carry artwork made for them (for example painted margins for a widescreen view). The maintainer approves retaining such artwork in this
repository, under these rules:

| Category | Retained? |
|---|---|
| Original game images, ROMs, BIOS, firmware, frame captures, VRAM or tile dumps, and bulk extracted game assets (backdrops, sprite sheets, palettes, audio) | **Never.** Converting them into another format (re-encoding, palette indices, compression) does not change this. |
| **Authored** artwork: drawn or painted for the patch without copying game pixels | Yes, with a provenance record. |
| **AI-generated** artwork created for the patch, including from references to the original game | Yes, with a provenance record that names the generation method and the references that informed it. |
| **Adapted** artwork that references, extends or incorporates limited elements of the original game's presentation (for example seams blended with a few mirrored edge pixels, or samples of a wall texture) | Yes, with a provenance record that states exactly which original-game elements it contains and how they were used. |
| **Runtime-ready representations** of the above (for example run-length coded palette-index strips in a data asset) | Yes, listed in the same record with the transformations that produced them. |

A project that retains artwork or ships data assets keeps them in two places: `artwork/` (retained authoring artwork, PNG, never packaged) with the record
`artwork/provenance.json`, and `assets/` (the runtime assets declared in `mod.toml`, packaged). The record lists every file of both with its SHA-256, the
category of each source, how it was generated, which original-game references informed it, every transformation applied, which material contains adapted
original-game elements, what was deliberately not retained, and a rights statement. `scripts/lint_layout.py` fails when a file is missing from the record or
its digest differs. Transformations are reproducible from versioned scripts in `scripts/`; inputs that are original-game material (reference renders,
palettes) are supplied locally by the maintainer and never committed, and neither is a reference kit handed to a generator.

Retention follows a review of the applicable rights and distribution requirements by the maintainer. The record documents provenance: it does **not**
establish permission, and it never describes adapted material as free of game-derived content. The package licence covers the patch's own code, scripts and
artwork to the extent the authors hold rights in them, not third-party rights in elements of the original game or terms attached to a generating service.

## Secret scan and forbidden files

`scripts/check_repo.py` (run by the `check` workflow on every pull request and push to `main`) fails on:

- forbidden file types (ROM, disc, archive, dump and save extensions), any file over 512 KiB (2 MiB for a recompilation map) and any `.bps` outside `patches/<platform>/<game>/<patch>/source/`;
- private-harness markers in text files;
- credential-shaped strings in any tracked text file (private key blocks, GitHub, npm, Slack, AWS, Google and Cloudflare-style tokens, and `password =`/`secret =`/`token =` assignments with a long literal value).

Negative fixtures for each rule are in `tests/test_check_repo.py`. The scan is a tripwire, not a guarantee: a leaked credential must still be revoked, not merely removed.

## Schema 3 projects (unpublished source)

A schema 3 / native ABI 2 project is **trusted native source** exactly like a schema 2 native provider: executable C code compiled into the user's program, approved by exact package identity, not sandboxed. Committing the source here is not publication: no release, catalog entry or asset exists until a separate, human-reviewed release step supports schema 3. Commercial-derived data (ROM bytes, assets, disassembly, dumps, traces) is never committed.
