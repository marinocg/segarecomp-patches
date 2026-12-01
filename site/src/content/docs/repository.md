---
title: This repository
description: Layout, versioning, trust policy, publication restrictions and repository settings for marinocg/segarecomp-patches.
---

The rules for contributing and publishing live in the repository and are enforced by CI:

* [Contributing](https://github.com/marinocg/segarecomp-patches/blob/main/CONTRIBUTING.md) and the [code of conduct](https://github.com/marinocg/segarecomp-patches/blob/main/CODE_OF_CONDUCT.md)
* [Layout and versioning](https://github.com/marinocg/segarecomp-patches/blob/main/docs/layout-and-versioning.md): the project layout `scripts/lint_layout.py` enforces, SemVer, schema and ABI rules
* [Publication restrictions](https://github.com/marinocg/segarecomp-patches/blob/main/docs/publication-restrictions.md): what may and may never be committed
* [Trust classes and licensing](https://github.com/marinocg/segarecomp-patches/blob/main/docs/policy.md)
* [Repository settings](https://github.com/marinocg/segarecomp-patches/blob/main/docs/repository-settings.md): branch protection and required checks
* [Catalog format](https://github.com/marinocg/segarecomp-patches/blob/main/docs/catalog-format.md): the JSON Schemas, immutability and supersession rules behind the [catalog](/catalog/)
* [Artifact hosting](https://github.com/marinocg/segarecomp-patches/blob/main/docs/artifact-hosting.md): where release artifacts live (GitHub Releases; the site is on GitHub Pages), reproducible builds and provenance
* [Examples validation](https://github.com/marinocg/segarecomp-patches/blob/main/docs/examples-validation.md): how the synthetic examples are checked, before and after publication
* [Imported product documentation](https://github.com/marinocg/segarecomp-patches/blob/main/docs/product-docs.md): the pinned-revision import rule

Nothing in this repository is a commercial game, firmware, extracted asset or disassembly. Packages are built from source in CI and attached to releases, never committed.
