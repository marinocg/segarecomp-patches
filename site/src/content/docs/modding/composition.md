---
title: "Mod sets: combining mods"
description: Ordered mod sets on Genesis and Master System, with composition rules, requirements, presentation and hook ownership, saves and refusals.
---

A **mod set** is an ordered list of up to 16 schema 3 mods for one platform and one exact image. The tool checks it, composes it and builds **one** program. Genesis and Master System are served; Sega CD sets of more than one mod are refused. The **launcher cannot select or play a set**. Reference: [mod sets](/product/mod-sets/). See [availability](/modding/availability/).

```text
segarecomp mod set check <mod>... [--rom <original>]       # relations; with --rom also composition
segarecomp mod set apply <mod>... --rom <original> --out <composed-image>
segarecomp mod set build <mod>... --rom <original> --out <dir> --cc <cc> --sdk-dir <platforms> [--approve <identity>]...
```

Each native member needs `--approve` with its own package identity.

## Order

Each phase runs for **all** mods in set order before the next phase. A mod sees the memory earlier mods committed. Input is sampled once and passed along the chain. A mod that faults is disabled **alone**.

## Rules the build enforces

| Rule | Refusal |
| --- | --- |
| At most one member **draws** | `E_SET_PRESENTATION_CONFLICT` |
| No member uses the audio API | `E_SET_AUDIO_UNSUPPORTED` |
| Two mods may not write the same image byte, even with the same value | `E_SET_EDIT_OVERLAP` |
| A replaced function has one hook owner | `E_SET_HOOK_OWNER` |
| No two native members define the same external symbol | `E_SET_NATIVE_LINK` |
| A data-only member declares no geometry | `E_SET_GEOMETRY_UNSUPPORTED` |
| A BPS-image mod cannot join other image-changing or hooking mods | `E_SET_BPS_CONFLICT` |

To make your data mod composable, express changes as **typed edits**, not as a BPS: a BPS does not say which bytes it owns.

## Requirements between mods

```toml
[[dependency]]
id = "base-lib"
version = ">=1.2.0 <2.0.0"

[[incompatibility]]
id = "old-hud"
```

Nothing is resolved or downloaded: you choose the set, and it is checked.

## What composition does not prove

It proves the **writes do not collide**. It does not prove the mods work together: two mods with disjoint bytes can still break each other, and two mods can write the same guest memory at run time, where the later one wins.

## Saves

A state restores only into the same set. A played set keeps its battery memory and state slots in its own folder, and each mod's saved values are its own.
