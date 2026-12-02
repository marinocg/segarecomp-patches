---
title: "Troubleshooting"
description: What common segarecomp mod refusal classes and faults mean, and what to do about each.
---

A refusal prints `{"ok":false,"class":"E_...","error":"..."}`. Search for the **class**: it is stable, the text may change. A refused build produces no program. Which features your build has: [availability](/modding/availability/).

## Project and package

| Class | Meaning | Try |
| --- | --- | --- |
| `E_FIELD_UNKNOWN`, `E_FIELD_VALUE`, `E_FIELD_MISSING` | the manifest has an unknown key, a bad value or lacks a required one | compare with [mod projects](/product/mod-projects/); a newer key needs a newer tool |
| `E_PLATFORM_UNKNOWN` | unknown platform, or a template that does not exist there | |
| `E_ARCHIVE_ENTRY` | the package archive is damaged | download again and compare the SHA-256 |
| `E_IMAGE_MISMATCH` | your image is not a declared revision | compare `sha256sum`; a title is never enough |
| `E_DISC_IDENTITY` | a different disc | `segarecomp sega-cd inspect --cue <cue>` |
| `E_APPROVAL_MISMATCH`, `E_NOT_APPROVED` | approval is for another identity, or missing | approve the identity `mod inspect` shows |
| `NATIVE_IDENTITY_CHANGED` (in the build's `status.json`) | the package is not the one approved | review the new package, then approve it |
| `E_CAPABILITY_UNSUPPORTED` | the platform or build path cannot serve a required capability | see the [capability reference](/modding/reference/capabilities/); make it optional only if your code copes without it |
| `E_RANGE_DECLARATION` | a memory capability without a range for this image | add `[[memory]]` for that revision |
| `E_OUTPUT_IS_INPUT` | an output would overwrite an input | write somewhere else |

## Edits and guest code

| Class | Meaning |
| --- | --- |
| `E_EDIT_EXPECTED_MISMATCH` | the original bytes are not what the edit asserts |
| `E_GUEST_COLLISION` | blocks, free ranges and edits overlap |
| `E_GUEST_NOT_ADMITTED`, `E_GUEST_BANK_REFERENCE`, `E_GUEST_BRANCH_TARGET` | the injected code cannot be compiled safely |
| `E_MAPPER_UNSUPPORTED` | the mapper does not fit, or is not supported for this change |
| `E_DISC_METADATA` | a disc edit touches layout metadata |

## Luau and C11

| Class | Meaning |
| --- | --- |
| `E_LUAU_SYNTAX` | a syntax error, or a refused compile option |
| `E_LUAU_API`, `E_LUAU_CAPABILITY`, `E_LUAU_TYPE` | an unknown name, an undeclared capability or a bad argument, with file and line |
| `E_LUAU_BYTECODE` | a package may carry source only |
| `E_LIVE_CAPABILITY`, `E_LIVE_ABI` | this build path does not serve what the package needs |
| `E_COMPILE_FAILED` | the native unit did not compile under the strict flags |
| `E_ABI_PLATFORM`, `E_ABI_MINOR_TOO_NEW`, `E_ABI_MINOR_UNDECLARED` | wrong platform header, or an ABI minor that is too new or undeclared |

## Run time

| Symptom | Meaning |
| --- | --- |
| `E_MOD_FAULT cause=range` or `phase` | an access outside a declared range, or in the wrong phase |
| `E_MOD_FAULT cause=budget` / `watchdog` / `memory` | a resource limit; the last two depend on host timing |
| The mod stops doing anything | after a fault the mod stays disabled; read the first diagnostic |
| Save and load are unavailable | the mod changes the game and does not declare `state.mod`, or the session is recording |
| `E_STATE_MOD_MISMATCH` | the state was made by another mod, build or image |
| A headless program never ends | you did not pass a bound; stop it and add one |

## Compiler

| Symptom | Meaning | Try |
| --- | --- | --- |
| Sega CD `mod test` fails with `E_DISC_BUILD`; the link log shows `undefined reference to std::__glibcxx_assert_fail` | a product limitation with GCC 15 in builds before `7bac208` ([details](/modding/platform-sega-cd/)) | build the product from `7bac208` or later, or use GCC 13 |

## Hooks, sets and audio

Hook refusals start with `E_HOOK_` ([function hooks](/modding/hooks/)), set refusals with `E_SET_` ([mod sets](/modding/composition/)) and sound-gate refusals with `E_AUDIO_` ([audio](/modding/audio/)).

## Reporting a problem

Report product problems in the [product repository](https://github.com/marinocg/segarecomp/issues). **Never attach a ROM, BIOS, disc image, save, trace or built program.** Reproduce with a synthetic fixture where you can, and include the refusal class and tool revision.
