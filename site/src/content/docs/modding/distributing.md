---
title: "Distributing a mod"
description: Packaging, versioning, identity and approval, licensing, what must never be published, how users install, and how to publish through this repository's catalog.
---

See [availability](/modding/availability/): say clearly which segarecomp build your users need.

## Package

```text
segarecomp mod build <dir> --out my-mod.segapatch --cc <cc> --sdk-dir <platforms>
sha256sum my-mod.segapatch
segarecomp mod inspect --json my-mod.segapatch
```

Publish the package with its **SHA-256**, **package identity**, the exact image SHA-256 (or disc identity and BIOS requirement) of every supported revision, the capabilities, the license, the source, and honest limitations. State whether gameplay changes.

Packages are deterministic: publish your sources so others can rebuild the same bytes with the same tool revision.

## Versioning

Use `MAJOR.MINOR.PATCH`. Never replace a published version with different bytes: publish a new one. Every version is a separate identity with its own approval and **its own saves**; nothing migrates saves between versions.

## What you must never distribute

* ROMs, firmware, BIOS or disc images, or patched images.
* Extracted or reconstructable assets: graphics, level data, sound banks, music, disassembly, traces or memory dumps.
* **Built programs.** A build is derived from the user's image and must stay private.
* Audio or art you do not have the right to distribute.

An edit file carries bytes of the original image as its expected values: check that you may publish them. A checksum or digest is not copyright clearance, and no tool here gives any.

## Trust, stated to your users

* A data-only package runs no host code, but it is still untrusted input.
* Luau is restricted and **not a security boundary**.
* **Native code is not sandboxed.** It can do anything the user's account can.
* A digest proves integrity, **not** who published the package. There are no signatures.

## How users install

```text
sha256sum my-mod.segapatch                      # compare with the published digest
segarecomp mod inspect --json my-mod.segapatch  # read what it is
segarecomp mod install my-mod.segapatch --rom <their image> --library <dir> --approve <identity>
```

Sega CD takes `--cue` in place of `--rom`. Without `--approve` the package is stored **unapproved**, and a package with native code cannot be turned into a variant until its exact identity is approved. The launcher installs Genesis packages (and, on `main`, Sega CD packages) from the game's page and shows the approval sheet; it does not install Master System mods. A build then needs the identity the user approved.

The optional official **catalog browser** in the launcher (on `main`, off by default) reads only this site's catalog and only downloads release assets of this repository. It verifies size and digest before the normal approval flow, installs nothing by itself, and refuses a catalog with any field it does not know.

## Stability and migrating older packages

What you can rely on across versions, per interface and per platform, and what only a review rule protects, is in the [SDK stability policy](/product/sdk-stability/). To move a legacy package to schema 3, follow the [schema 1/2 to 3 migration guide](/product/migration-schema-2-to-3/) (its steps run on synthetic images in the product's CI); new migration documents start from the [template](/product/migration-guide-template/).

## Publishing in this catalog

This repository accepts reviewed schema 1, 2, native schema 3 and data-only schema 3 packages. A schema 3 entry is under MIT or MPL-2.0 and is either **trusted native source** or **data-only** (typed edits, guest assembly or a delta: no provider, no script; listed only in the format 3 catalog, which needs a launcher that reads it). **Luau-only schema 3 packages are not catalogued today** (so the [Luau tutorial](/modding/first-mod/)'s mod cannot be published here; distribute it yourself). Sources must be text.

**What you do, as a contributor** (fork the repository and open a pull request):

1. Add `patches/<platform>/<game>/<patch>/` with `README.md` (required), `mod.toml` and its sources. Before recording it, set in `mod.toml`: `license` to `MIT` or `MPL-2.0` (the `init` templates write `CC0-1.0`), `author` to yourself (the C11 template writes `you`), and, for a native mod, a `[capabilities]` table whose `required` list names at least one capability your provider uses (a data-only mod has none).
2. Record the version with `scripts/prepare_release.py pin`. It refuses, and records nothing, if the repository would reject the record. A recorded version is never rewritten.

**What maintainers do:**

3. Review the sources, mark the patch eligible in `publication.json` (`candidate` to `eligible`, with the review) and write the per-file review record.
4. Select exact `id@version` entries for a release, run the release workflow, and publish the draft.
5. Record the publication; the catalog lists the package after that change is merged.

Details: [creating a patch](https://github.com/marinocg/segarecomp-patches/blob/main/docs/creating-patches.md), [releases](https://github.com/marinocg/segarecomp-patches/blob/main/docs/releases.md), [publication restrictions](https://github.com/marinocg/segarecomp-patches/blob/main/docs/publication-restrictions.md). You can also distribute your package anywhere else yourself.
