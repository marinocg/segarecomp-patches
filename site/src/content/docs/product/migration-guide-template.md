---
title: "Migrating <interface> from <old> to <new>"
description: "Imported copy of the product document docs/product/migration-guide-template.md at revision 06bd8fa1afa3."
editUrl: false
---

:::note[Imported product documentation]
This page is an unmodified copy of [`docs/product/migration-guide-template.md`](https://github.com/marinocg/segarecomp/blob/06bd8fa1afa3f8034545fb9887c6947bbee06f13/docs/product/migration-guide-template.md) at segarecomp revision `06bd8fa1afa3`, with links rewritten. The product repository is authoritative: where they differ, the product document wins. What is supported is recorded only in the [compatibility ledger](/support/).
:::

> Template for a migration document ([stability policy](/product/sdk-stability/)). Copy it, fill every section, delete the quoted notes. A `breaking` entry of the API version log names the finished document.

## Who must act

> Which packages, mods or scripts are affected, and who can ignore this.

## What stays working, and until when

> What the old form still does, in which releases, and what would end it. State a date or release only if it has been decided.

## What changes

> One row per removed or changed item: old form, new form, what differs in behaviour.

## Steps

> Numbered commands that run as written on a project-authored example. Say how the reader proves the result equals the old one.

## What the steps do not prove

> Behaviour the comparison above cannot see.

## Example and test

> The synthetic example the steps run on, and the test that runs them. A guide whose steps no test runs says so.
