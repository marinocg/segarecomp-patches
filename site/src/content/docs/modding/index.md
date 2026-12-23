---
title: "Modding with segarecomp"
description: What you can change in a recompiled Genesis, Master System or Sega CD program, which tool does it, and where to start.
---

segarecomp translates a supported program ahead of time into portable C and builds a native program from it. A **mod** is a separate, opt-in change to **one exact image**. It is built into a separate **variant**; the original image, the Vanilla program and its saves are not modified.

Read [availability](/modding/availability/) before you start: these pages describe the product at v0.13.0. Several features (Master System and Sega CD mods, the audio API, mod sets, catalog browsing in the launcher) are not in v0.9.1 or earlier, frame-aligned input and shadow/highlight are new in v0.11.0, and catalog format 3 (minimum product versions, data-only mods) is new in v0.12.0, and Master System and Sega CD mods in the launcher and native ABI 2 minor 7 are new in v0.13.0.

## Choose your approach

| You want to | Use | Runs code on your machine? | Guide |
| --- | --- | --- | --- |
| Change data in the image: tables, text, art, sound data | typed ROM edits, assets or a BPS | No | [Data and code edits](/modding/data-mods/) |
| Add or replace guest routines | `guest-asm` in declared free space | No host code | [Data and code edits](/modding/data-mods/#guest-code) |
| Change gameplay or draw a HUD with a script | Luau | A restricted script, **not** a security boundary | [Luau scripting](/modding/luau/) |
| The same in C, or use the widescreen render API | C11, native ABI 2 | **Yes, unrestricted** | [Native C11 mods](/modding/native/) |
| Run code around a game function | function hooks (Genesis, native) | Yes | [Function hooks](/modding/hooks/) |
| Add widescreen scenery, sprites or overlays | presentation APIs | as the language you use | [Graphics, HUD and widescreen](/modding/graphics/) |
| Change or trigger sound | data edits and the audio API | depends on the method | [Audio modding](/modding/audio/) |
| Combine several mods | mod sets (Genesis, Master System) | as their members | [Mod sets](/modding/composition/) |

## Platforms

| Platform | In short | Page |
| --- | --- | --- |
| Genesis / Mega Drive | the reference platform: data mods, Luau, C11, hooks, widescreen, audio, mod sets | [Genesis](/modding/platform-genesis/) |
| Master System | data mods, Z80 injection, Luau, C11, presentation changes, PSG sound, mod sets; command line only | [Master System](/modding/platform-master-system/) |
| Sega CD | **experimental**: disc data edits, main-CPU patches, CD-DA replacement, Luau or C11 runtime mods; command line, and the launcher on `main` | [Sega CD](/modding/platform-sega-cd/) |

The exact level of each area on each platform is the product's [support matrix](/product/mod-support-matrix/). Game Gear has no mod adapter.

## Learning path

1. [Concepts](/modding/concepts/): the words every other page uses.
2. [Tutorial: your first gameplay mod](/modding/first-mod/): from nothing to an installed package, with no game.
3. [Examples](/modding/examples/): one published synthetic mod for each platform.
4. [Testing and debugging](/modding/testing/), then [distributing](/modding/distributing/).
5. When something is refused: [troubleshooting](/modding/troubleshooting/).

## What these pages do not promise

Everything described here is demonstrated on **synthetic, project-authored programs**. It says nothing about whether a particular game works, or whether a mod you write for it will behave. The product knows no game's memory layout, sound format or functions: you find and verify your own sites. What was tried with real games is recorded only in the [compatibility ledger](/support/).
