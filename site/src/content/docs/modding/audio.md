---
title: "Audio modding"
description: Change a game's own sound data and driver, replace Sega CD CD-DA tracks, and trigger the game's sounds from Luau or C11 on Genesis, Master System and Sega CD, with synthetic examples.
---

Every method here uses the game's **own** sound hardware and driver. The product knows no game's sound format, sound ids or driver protocol: you find and verify your own sites and declare your own interface. All of it is demonstrated on **synthetic, project-authored programs only**. See [availability](/modding/availability/): the audio guides and the audio API are on `main`, not in the v0.9.1 source tree.

**Enhanced host audio** (your own digital audio played by the computer, outside the console's sound hardware) is **not delivered** on any platform.

## What each platform supports

| Change | Genesis | Master System | Sega CD (experimental) |
| --- | --- | --- | --- |
| Music, effect data and command tables | typed edits or BPS | typed edits or BPS | disc edits of sound data the program loads |
| PSG / FM parameters | PSG and FM data edits | PSG data edits (**no** YM2413 FM) | edits of loaded tables; FM and PSG output is not reference-checked |
| Sound driver code | edits or `guest-asm`, if the Z80 driver still compiles statically | admitted `guest-asm` (no port I/O or indirect jumps) | Z80 driver code edits **not** supported |
| Samples | DAC sample data | no sample channel | RF5C164 sample banks as disc edits |
| CD-DA track | - | - | `disc-track-replace` |
| Trigger the game's sounds from Luau or C11 | audio API | audio API | audio API |

### Support level from the support matrix

| Platform | Guest-native audio | Enhanced audio (not delivered) |
| --- | --- | --- |
| Genesis | supported with limitations | unsupported |
| Master System | supported with limitations | unsupported |
| Sega CD | experimental | unsupported |

The capability names `audio.command.send` and `audio.event.read` are reported as **experimental** on every platform ([capability reference](/modding/reference/capabilities/)). The [support matrix](/product/mod-support-matrix/) is authoritative.

## Change data or the driver

Use [typed edits](/modding/data-mods/): they assert the original bytes, so a wrong image builds nothing.

On **Genesis**, a changed Z80 driver must still be compiled ahead of time. An ordinary build does **not** refuse a driver it cannot compile: it keeps the program running with the sound CPU isolated. Run the **sound gate** before you publish:

```text
segarecomp mod diff-run <project> --rom <original> --cc <cc> --sdk-dir <platforms> --frames 64 --first <frame> \
  --budget <instructions> --timeout <seconds> --input <pad-script> --audio
```

It compares the audio of Vanilla and Modded runs, runs the modded program twice, and refuses a degraded, faulting or non-deterministic result (`E_AUDIO_*`). It judges only the paths the compared runs execute, so choose input and frames that **play every sound you changed**, and use one run per scenario. Details: [Genesis sound mods](/product/genesis-sound-mods/).

On the **Master System**, use `expect_pcm` in `tests.toml`, or compare the headless program's `audio.sha256`.

## Sega CD: replace a CD-DA track

Your replacement must be exactly the track's length (`sector_count` x 588 stereo frames at 44.1 kHz, 16-bit stereo). Nothing is resampled, padded or trimmed:

```text
segarecomp sega-cd inspect --cue disc.cue
segarecomp mod convert-audio my-song.wav --out audio/track02.cdda --format cdda
```

Declare a `disc-track-replace` source with the track's original digest and a license in `[mod]` ([manifest](/product/mod-projects/#sega-cd-sound)). **Only package audio you have the right to distribute.** A full track is large (about 10 MB per minute). PCM sample banks and sound tables are ordinary disc extent edits in the format the program expects.

## Trigger the game's sounds: the audio API

If a program takes sound commands through a **work-RAM mailbox**, a mod can write them. Declare where, and what each value means:

```toml
[capabilities]
required = ["audio.command.send", "audio.event.read", "state.mod"]

[[audio.mapping]]
id = "sfx"                 # the effect channel; "music" is the music channel
kind = "command"
space = "m68k.work_ram"    # Master System: z80.work_ram; Sega CD: main.work_ram
offset = 32
width = 1

[[audio.mapping.value]]
name = "drum"
value = 4

[[audio.mapping]]
id = "accepted"            # a location your program updates, to observe
kind = "event"
space = "m68k.work_ram"
offset = 34
width = 1

[[audio.mapping.value]]
name = "drum"
value = 4
```

This is a fragment. A complete mod also needs `[mod]`, `[target]`, a `[[source]]` and, for `state.mod`, `[state] schema = 1` with code that saves its state.

| Luau | C11 (`features->audio`) | Effect |
| --- | --- | --- |
| `sega.audio.play_sfx(name)` | `audio->play_sfx(name)` | writes that value to mapping `sfx` |
| `sega.audio.play_music(name)` | `audio->play_music(name)` | writes that value to mapping `music` |
| `sega.audio.stop_music()` | `audio->stop_music()` | writes the value named `stop` of `music` |
| `sega.audio.event(mapping)` | `audio->read_event(mapping, out)` | the declared name the location holds now, or empty |

C11 needs `abi.minor = 4` on Genesis and `6` on the Master System and Sega CD.

How it behaves:

* Commands run in `frame_begin`, `post_input` and `frame_end` (Genesis C11 hooks too); events in `frame_end` and `render`.
* A command is an ordinary staged write. The mailbox holds **one value**: there is no queue or acknowledgement, and when it is consumed is up to the program's driver.
* There is **no** volume call.
* **No verified interface, no sound command.** If you cannot show where the program takes commands, declare nothing. A required audio capability without a servable mapping is refused (`E_AUDIO_TARGET`). A program that takes commands only through its sound CPU, chip registers or the Sega CD sub processor has no interface this API can serve.
* One mod per Master System or Sega CD audio program; **mod sets cannot use the audio API** (`E_SET_AUDIO_UNSUPPORTED`).

## Synthetic examples

Each runs on a project-generated program with an invented driver. This repository's CI runs the product's own test suites for them against the pinned tool.

| Platform | Example | Shows | Suite run in CI |
| --- | --- | --- | --- |
| Genesis | [`examples/sound`](https://github.com/marinocg/segarecomp/tree/main/platforms/genesis/sdk/examples/sound) | data edits, and Luau and C11 audio API twins | `mod_sound_workflow_test`, `mod_audio_api_test`, `mod_audio_platforms_test` |
| Master System | [`examples/sound`](https://github.com/marinocg/segarecomp/tree/main/platforms/master-system/sdk/examples/sound) | PSG data edits and an injected driver routine | `mod_sms_sound_test` |
| Master System | [`examples/audio-api`](https://github.com/marinocg/segarecomp/tree/main/platforms/master-system/sdk/examples/audio-api) | audio API twins | `mod_audio_platforms_test` |
| Sega CD | [`examples/audio-api`](https://github.com/marinocg/segarecomp/tree/main/platforms/sega-cd/sdk/examples/audio-api) | audio API twins | `mod_audio_platforms_test` |

How to run them: [audio examples](/modding/examples-audio/). The product's reference page is [audio mods](/product/audio-mods/); the architecture is [audio modding architecture](/product/modding-audio-architecture/).

## Licensing, trust and distribution

* A package that carries audio must state its license. **Distribute only audio you have the right to distribute.** No tool here checks copyright.
* Never package or publish a commercial ROM, BIOS or disc image, an extracted sound bank, original music, or anything they can be reconstructed from. This repository hosts no soundtrack.
* Builds made from your own images are derived from them: keep them private.
* Luau is restricted but **not a security boundary**; native C11 is unrestricted trusted code ([distributing](/modding/distributing/), [security](/security/)).
