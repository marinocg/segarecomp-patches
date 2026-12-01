---
title: "Testing and debugging"
description: Bounded mod tests, Vanilla-versus-Modded comparison, pad scripts, expectations, diagnostics, playing in a window, save states and session recordings.
---

Test on a program you are allowed to use, keep outputs private, and always bound every run. See [availability](/modding/availability/).

## The ladder

1. `mod check`: manifest, declared files, capabilities and static script checks.
2. `mod build`: also compiles native units and Luau.
3. `mod test`: your scenarios against a real generated-native program.
4. `mod diff-run`: what changed compared with Vanilla.
5. Build the program and play it.

## `tests.toml`

A `[[scenario]]` needs `name`, `frames`, `budget` and `timeout`. It can set `input`, `ram = ["<offset>:<length>"]`, `checkpoint` (a save and restore round trip that must be lossless) and expectations: `expect_ram_frames` (one hex string per frame), `expect_frames`, `expect_frame`, `expect_state` and `expect_pcm`. A failure reports the first divergence with expected and actual values, and exits 1 (`E_TEST_FAILED`).

```toml
[[scenario]]
name = "bonus-while-c-held"
frames = 24
budget = 4000000
timeout = 60
input = "10:1:0x20,20:1:0x00"
ram = ["16:4"]
```

Pad entries are `<frame>:<player>:<mask>` ([button masks](/modding/memory-input-state/#input)). On Genesis, offsets are from the start of work RAM. On the Master System the budget counts Z80 cycles; on Sega CD, `ram` offsets are main work RAM and the commands take `--cue` and `--bios`.

**Derive expectations from your rules, not from a run.** The report also prints the observed values; copying them proves only that the program does today what it did before.

## `diff-run`

```text
segarecomp mod diff-run <project> --rom <original> --cc <cc> --sdk-dir <platforms> --frames 30 \
  --budget 4000000 --timeout 120 --input "10:1:0x20" --ram 16:4
```

It reports the first differing frame, the changed guest bytes and your mod's summary. It compares at most 64 frames; `--first` moves the window. Use `--aggregate` to keep byte values out of a report you will share. It is not available for Master System projects; Sega CD has `mod disc-diff-run` on a `disc-build` folder.

## Run bounds

A headless program **runs until the guest stops** unless you bound it. Always pass `--instruction-budget` (Genesis, Sega CD) or `--frames` and/or `--cycle-budget` (Master System), and use a wall-clock timeout in scripts.

## Reading diagnostics

| Line | Meaning |
| --- | --- |
| `MOD_LOADED` | which package and capabilities the program verified |
| `MOD_LOG` | your `sega.log` / `host->log` lines |
| `MOD_SUMMARY` | fault state and cause, callbacks, committed writes and a digest of them |
| `MOD_REFUSED` | the mod could not attach; the `class` says why |
| `E_MOD_FAULT cause=... frame=...` | a callback faulted; its effects were discarded and the mod is disabled |

Common causes: `capability`, `range`, `phase`, `budget`, `memory`, `watchdog`, `state`, `error`. A `memory` or `watchdog` fault depends on host timing: do not treat such a run as replay-verified, and do not take a **missing** non-deterministic marker as proof of determinism ([trust policy](/product/luau-trust-policy/)).

## Playing in a window

Add `--sdl3-include <SDL3>/include --sdl3-lib <SDL3>/lib` to the build. This repository's CI does not build played programs; which hosts the product tests is in [CI platform coverage](/product/mod-ci-platforms/).

## Save states, rewind and recordings

* Check that a state saved mid-run restores into a **new** process (`checkpoint` does the round trip), and that rewinding keeps your state. See [save states](/product/save-states/).
* Genesis play sessions can be **recorded and replayed**, including against a modded variant ([session recording](/product/session-recording/)). While recording, save states and rewind are off.

## `mod session`

A diagnostic that runs a Luau-only package over a synthetic picture. It is not the Genesis machine and proves nothing about game behaviour.
