# Imported product documentation

The documentation site republishes the product's modding guides and contracts and a Luau API page generated from the product's `api.json` (the list is `files` in [`product-docs.pin.json`](product-docs.pin.json)). The **product repository stays authoritative**; this repository only carries mechanical copies.

## The pinned-revision rule

[`product-docs.pin.json`](product-docs.pin.json) records:

- `pinned_commit`: the exact product commit the pages were imported from, and the commit the compatibility-ledger links point at;
- `minimum_commit`: the oldest product revision whose documentation this site is allowed to describe;
- the list of imported files and the page each becomes.

`scripts/import_product_docs.py` has three modes:

| Mode | What it does | Fails when |
|---|---|---|
| `--write` | Regenerates `site/src/content/docs/product/*.md` from the pin (links to other imported documents become site routes; every other relative link points at the pinned product revision) | the source file is missing at the pin |
| `--check` | Regenerates in memory and compares with the committed pages | a page was edited by hand or the pin moved without re-importing |
| `--drift` | Asks Git (or the GitHub compare API) whether `pinned_commit` is at or after `minimum_commit` | the pin is **behind** the declared minimum |

Never edit an imported page by hand. To change wording, change it in the product repository, move `pinned_commit` forward, run `--write` and review the diff. To require newer documentation, raise `minimum_commit`: the drift check then fails until the pin catches up.

## Executable samples

Every code block in `site/src/content/docs/getting-started.md` carries a marker line above it: `<!-- sample: exec -->` (run by `scripts/run_guide_samples.py` in CI against the product tools at `scripts/SEGAPATCH_REF` and the shipped CLI release recorded in the pin), `<!-- sample: exec-cli -->` (the same, needing the shipped `segarecomp` binary), `<!-- sample: exec-main -->` (needing a product checkout and CLI at `scripts/PRODUCT_REF`) or `<!-- sample: non-executable: <reason> -->`. An unmarked block fails the check.

## Generated reference pages

`scripts/gen_reference.py` writes `site/src/content/docs/modding/reference/{capabilities,cli}.md` from the output of the CLI built at `scripts/PRODUCT_REF` (`--write`); the site workflow's `examples` job runs `--check`, so a stale or hand-edited page fails.

The same job runs every `exec-main` sample of [the first-mod tutorial](../site/src/content/docs/modding/first-mod.md). `pinned_commit` and `scripts/PRODUCT_REF` are the same revision (a test requires it): move them together.

## Support claims

Site pages written here make no support claim of their own. `scripts/check_site_content.py` rejects blanket-support wording in authored pages, rejects WebAssembly, JIT and enhanced-audio mentions that are not clearly negated, requires a page that mentions schema 3, ABI 2 or Luau to link the availability page, and requires the support page to point at the product compatibility ledger. Imported pages are exempt because they are verbatim product text; generated pages must carry their notice.
