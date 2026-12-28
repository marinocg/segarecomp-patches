# Comix Zone (Genesis, USA): Scheduler Compatibility

> **Replaced** by [`comix-zone-widescreen`](../widescreen/README.md) in patches release v0.9.0, which contains these corrections. Do not install both. This package stays published and unchanged.

> One schema 3, **data-only** package that makes Comix Zone (USA) run under segarecomp. **It is a compatibility package, not an Enhanced package:** it changes no gameplay, presentation or option. Without it, the original image stops at frame 7. With it, the **modified image** runs in Compatibility mode and in Optimized mode with the gen2 model.

> **Requires segarecomp v0.11.0 or later to build and run.** Segarecomp v0.10.0 accepts the package but cannot translate the game. **To find it in the launcher's catalog you need the first release that reads catalog format 3.** v0.11.0 reads only the format-2 catalog, so there it can only be installed by hand.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / trust | schema 3, trust class **data-only**: no native code, no Luau, no capability, nothing to approve as code |
| Contents | five typed ROM edits (sites, asserted original values and replacements) in `edits/main.edits`; one 16-byte guest-asm routine in `asm/task.asm`, placed in verified `0xFF` fill; the Genesis header checksum repair. 34 bytes of the effective image differ from the original |
| Build policies | **Supported:** Compatibility (`--aot-policy compatibility`) and Optimized with the gen2 model (`--aot-policy optimized --aot-model gen2`), both with no fallback. **Not supported:** Optimized with the v1 model (it stops at frame 7) |
| Licence | MPL-2.0 for this package's own files |

| Original image | SHA-256 |
|---|---|
| Comix Zone (USA) | `6b0b00905ee519bf5ad04d6ab598190a7c9c140fffbffb8ae0ed54eca2d1cdf0` |

You must supply the original image yourself. No game data (ROM bytes, graphics, tables, disassembly, traces, save files) is in this repository. The package holds only the edit sites, the asserted original values it checks before changing anything, and the replacement values.

```sh
segarecomp mod check patches/genesis/comix-zone/scheduler-compat
segarecomp mod pack patches/genesis/comix-zone/scheduler-compat --out comix-zone-scheduler-compat.segapatch --rom "<Comix Zone (USA) image>"
```

## What it changes

The game runs its objects as cooperative tasks that switch stacks. The edits redirect the scheduler's task resume to a small routine that drops the stacked return address, calls the task through its entry pointer and exits through the game's own task-exit routine. The static translation can follow that control flow; the original form needs return authority across a stack switch, which segarecomp does not provide. Nothing else in the game is changed.

## Coverage and limitations

* **Modified-image compatibility only.** Every claim is about the modified image this package produces. The original image is not qualified and still stops at frame 7 without the package.
* **Timing.** Small timing differences remain compared with the original game: on a reference emulator, one effect sprite's animation runs in a different phase.
* **Audio is silent.** The build reports degraded audio (`structural_code_mismatch`): a pre-existing Z80 sound-driver issue that this package does not touch.
* **Bounded gameplay coverage.** Tested: the title screen, episode 1, movement and combat in the first panel, on a 9,952-frame scripted route, with identical replay and a no-input control. Quick save/load and rewind in the viewer were exercised. **Untested:** later panels and completing the game. No claim is made for them.
