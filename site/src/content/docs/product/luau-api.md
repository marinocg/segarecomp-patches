---
title: "Luau API reference"
description: "Imported copy of the product document docs/product/luau/api.json at revision 801b095d195e."
editUrl: false
---

:::note[Imported product documentation]
This page is generated from [`docs/product/luau/api.json`](https://github.com/marinocg/segarecomp/blob/801b095d195e962fd272441fed4852d78a667f7c/docs/product/luau/api.json) at segarecomp revision `801b095d195e`, with links rewritten. The product repository is authoritative: where they differ, the product document wins. What is supported is recorded only in the [compatibility ledger](/support/).
:::

Every binding a script can use, with the capability it needs and the phases it may be called in. Declare each capability in `mod.toml`.
Which of them a build path serves is stated in [Luau scripting](/product/luau-scripting/) and the [support matrix](/product/mod-support-matrix/); the type declarations are [`segarecomp.d.luau`](https://github.com/marinocg/segarecomp/blob/801b095d195e962fd272441fed4852d78a667f7c/docs/product/luau/segarecomp.d.luau).

## sega

### `sega.log`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(message: string) -> ()` | `host.log` | all |

Appends one line to the host log (at most 256 bytes, 16 lines per callback; printable ASCII).

### `sega.scene`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(id: string) -> ()` | `overlay.rgba` | render |

Names the scene this frame belongs to (a token [a-z0-9_-], at most 32 characters; the last call wins). The host uses it only to count what was delivered per scene against the package's declared geometry; it is a claim, never inferred, and grants nothing.

## sega.frame

### `sega.frame.value`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(name: string) -> number?` | `frame.work_ram` | render |

Reads one named integer the host published for this frame (a read-only copy; nil when the host publishes no such value).

### `sega.frame.work_ram`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(offset: number, width: number) -> number` | `frame.work_ram` | render |

Master System and Sega CD. Reads the work-RAM copy taken after frame-end: Master System 1 or 2 bytes (little-endian) of the 8 KiB RAM; Sega CD 1, 2 or 4 bytes (big-endian) of main work RAM.

### `sega.frame.sms_vdp`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(region: string, index: number) -> number` | `frame.sms_vdp` | render |

Master System only. One byte of the VDP copy of this frame: region "vram" (0-16383), "cram" (0-31), "register" (0-15), or "sprite_y", "sprite_x", "sprite_pattern" (sprite 0-63 of the attribute table).

## sega.overlay

### `sega.overlay.width`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| value | `number` | `overlay.rgba` | render |

Width of the HUD overlay in pixels (128).

### `sega.overlay.height`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| value | `number` | `overlay.rgba` | render |

Height of the HUD overlay in pixels (256).

### `sega.overlay.rect`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(x: number, y: number, w: number, h: number, rgba: number) -> ()` | `overlay.rgba` | render |

Requests a filled rectangle; integers only, clamped to the overlay, rgba is 0xRRGGBBAA, at most 64 requests per callback.

### `sega.overlay.text`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(x: number, y: number, text: string, rgba: number) -> ()` | `overlay.rgba` | render |

Requests text in the host's bitmap font (printable ASCII, at most 64 bytes); the origin is clamped to the overlay.

### `sega.overlay.layer`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number, anchor: string, reference: string, dx: number, dy: number, w: number, h: number, z: number) -> ()` | `overlay.rgba` | render |

Declares positioned overlay layer 1-4 (at most 128 x 128): anchor is top_left, top_center, top_right, middle_left, center, middle_right, bottom_left, bottom_center or bottom_right; reference is picture or presentation (the picture plus the visible widescreen side); dx, dy are added to the anchored position; z 0-3 orders the layers. The host rejects a layer that does not lie wholly inside its reference or exceeds the overlay budget, with a diagnostic; it never moves or clips it.

### `sega.overlay.target`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number) -> ()` | `overlay.rgba` | render |

Selects the layer the following sega.overlay.rect and sega.overlay.text draw into: 0 is the fixed HUD overlay (the default at the start of every callback), 1-4 a layer declared earlier in the same callback.

## sega.sprite

### `sega.sprite.budget`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(mode: string) -> ()` | `overlay.rgba` | render |

Selects the original per-line sprite budget for this frame's virtual sprites ("limit", the default) or an explicit "extended" budget with no per-line limit; over-budget lines are still reported. Presentation only: the game's own sprites and the VDP status are never touched.

### `sega.sprite.space`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(mode: string) -> ()` | `overlay.rgba` | render |

Selects the coordinate space of this frame's virtual sprites. Both have the same origin, the top-left pixel of the native picture. "picture" (the default) draws inside the native picture only; "presentation" may also draw into the widescreen columns the viewer actually presents for the current aspect and side style, at x &lt; 0 (left) and x >= 320 (right). A pixel in a column that is not presented is never drawn or counted; a behind_planes or between sprite that reaches a column rejects the whole set (no native priority exists there).

### `sega.sprite.tile`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number, patterns: string) -> ()` | `overlay.rgba` | render |

Writes your OWN pattern pool for mod-authored sprites: 64 hexadecimal digits per 8x8 pattern (4 bits per pixel, the VDP layout), consecutive patterns from `index` (0-2047). The pool is yours and one frame long; it never touches VRAM.

### `sega.sprite.palette`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(line: number, colours: string) -> ()` | `overlay.rgba` | render |

Writes your OWN palette line 0-3 for mod-authored sprites: 4 hexadecimal digits per colour (the VDP 0BGR word), at most 16 colours.

### `sega.sprite.add`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(provenance: string, layer: string, x: number, y: number, width_cells: number, height_cells: number, tile: number, palette: number, flags: number) -> ()` | `overlay.rgba` | render |

Adds one virtual sprite for this frame: provenance "authored" (your own pool) or "verified" (the game's art in the frame's VRAM/CRAM; the host rejects the whole set unless it established a verified, exactly current snapshot); layer "behind_planes", "between" or "above_all" against the native priority classes; x, y are the top-left picture pixel; 1-4 cells wide and high; flags bit 0 horizontal flip, bit 1 vertical flip. At most 64 per frame; a larger set, or any invalid command, is rejected as a whole with a stable reason and nothing is drawn.

### `sega.sprite.clip`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(x: number, y: number, width: number, height: number) -> ()` | `overlay.rgba` | render |

Clips the most recently added sprite to a rectangle of picture pixels.

## sega.mem

### `sega.mem.read`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(space: string, offset: number, width: number) -> number` | `memory.read.m68k.work_ram` | reset,frame-begin,input,post-input,frame-end |

Reads 1, 2 or 4 bytes (big-endian) of a declared work-RAM range; the space is named ("m68k.work_ram"; Master System, Sega CD and Saturn name their own spaces and capabilities, Sega CD: SegaCdSpace, Saturn: SaturnSpace); sees this callback's own staged writes; a violation is a fault.

### `sega.mem.write`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(space: string, offset: number, width: number, value: number) -> ()` | `memory.write.m68k.work_ram` | frame-begin,post-input,frame-end |

Stages a 1, 2 or 4 byte big-endian write to a declared work-RAM range (Sega CD: main.work_ram only); committed atomically when the callback returns without a fault (at most 1024 writes, 16384 bytes); a violation is a fault.

## sega.input

### `sega.input.get`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(port: number) -> number` | `input.read` | frame-begin,input,post-input |

Reads the pad (button bits) of port 1 or 2: the previous frame's final input in frame-begin, the sample (with your staged change) in input, the final input in post-input.

### `sega.input.set`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(port: number, buttons: number) -> ()` | `input.intercept` | input |

Replaces the pad (button bits: 0-255, on the Saturn the 13 bits of segarecomp_mod_saturn.h) the guest will read this frame; only in input; a violation is a fault.

## sega.audio

### `sega.audio.play_sfx`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(name: string) -> ()` | `audio.command.send` | frame-begin,post-input,frame-end |

Sends the effect `name` of the package's declared command mapping "sfx": stages the declared value into the declared work-RAM mailbox (committed with the callback). An undeclared mapping or name is a fault.

### `sega.audio.play_music`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(name: string) -> ()` | `audio.command.send` | frame-begin,post-input,frame-end |

Sends the music `name` of the package's declared command mapping "music", as sega.audio.play_sfx does for "sfx".

### `sega.audio.stop_music`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `() -> ()` | `audio.command.send` | frame-begin,post-input,frame-end |

Sends the value named "stop" of the declared command mapping "music" (a fault when the mapping declares none).

### `sega.audio.event`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(mapping: string) -> string?` | `audio.event.read` | frame-end,render |

Reads which declared event of the event mapping `mapping` the observed location holds now (nil when none matches); a level, not a queue. Read-only; render sees the copy taken after frame-end.

## sega.present

### `sega.present.color`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(cram: number, rgb: number) -> ()` | `present.transform` | render |

Master System only. Presents every pixel whose guest colour is `cram` (0-63, --BBGGRR) as `rgb` (0xRRGGBB). Presentation only: the guest CRAM is never written.

### `sega.present.scroll`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(dx: number, dy: number) -> ()` | `present.transform` | render |

Master System only. Moves the presented picture by (dx, dy) pixels, each -255..255; vacated pixels are black and the picture size does not change. The guest scroll registers are never written.

### `sega.present.pattern`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number, rows: string) -> ()` | `overlay.rgba` | render |

Master System only. Writes one 8x8 pattern (0-255) of your OWN authored sprite pool: 64 hexadecimal digits, 4 bits per pixel, colour 0 transparent. The pool is one frame long and never reads or writes VRAM.

### `sega.present.colors`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(colours: string) -> ()` | `overlay.rgba` | render |

Master System only. Sets the 16 colours of your authored sprites: 32 hexadecimal digits, one --BBGGRR byte (00-3f) per colour.

### `sega.present.sprite`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(x: number, y: number, width_cells: number, height_cells: number, tile: number, flags: number) -> ()` | `overlay.rgba` | render |

Master System only. Draws one authored sprite over the presented picture (below the overlay): 1-4 cells wide and high, patterns row-major from `tile`; flags bit 0 horizontal flip, bit 1 vertical flip. At most 64 per frame.

## sega.drawing

### `sega.drawing.count`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `() -> number` | `drawing.read` | render |

Saturn only. How many sprites and polygons the picture's drawing list holds, in the order they are drawn; 0 while the game shows the list of the field before again (the edits of that one stay).

### `sega.drawing.get`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number, field: string) -> number` | `drawing.read` | render |

Saturn only. One number of the sprite `index` (0 to count - 1). field: x0, y0 ... x3, y3 (its corners in dots of the picture, round from the texture's top left), left, top, right, bottom (the box around them), source (the texture's place in VDP1 memory), width, height (of the texture), color, mode, address (of the command) or flags (1 textured, 16 shaded, 32 line, 64 free corners).

### `sega.drawing.find`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(from: number, field: string, low: number, high: number) -> number?` | `drawing.read` | render |

Saturn only. The first sprite at or after `from` whose `field` lies between `low` and `high`, both included; nil when there is none.

### `sega.drawing.hide`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number) -> ()` | `drawing.edit` | render |

Saturn only. Does not show this sprite. Presentation only: the game is not changed, and the software renderer shows the list as it is.

### `sega.drawing.move`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number, dx: number, dy: number) -> ()` | `drawing.edit` | render |

Saturn only. Moves this sprite by whole dots, each -4096 to 4096. Presentation only.

### `sega.drawing.pin`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number, side: string) -> ()` | `drawing.edit` | render |

Saturn only. side "left" or "right": in widescreen the sprite keeps its distance to that edge of the window instead of the original picture's; "none" undoes it. Without widescreen nothing moves. Presentation only.

### `sega.drawing.image`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(index: number, path: string) -> ()` | `drawing.edit` | render |

Saturn only. Draws an image asset of the package instead of the sprite's texture, stretched over its corners; dots with an alpha below 128 are left out. Presentation only.

## sega.disc

### `sega.disc.number`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `() -> number` | `disc.change` | all |

Saturn only. Which disc of the game is in the drive, from 1.

### `sega.disc.count`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `() -> number` | `disc.change` | all |

Saturn only. How many discs of the game the program was built with.

### `sega.disc.change`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| function | `(number: number) -> ()` | `disc.change` | frame-begin,post-input,frame-end |

Saturn only. After this callback the console is switched off, this disc of the game is put in and it is switched on again. Backup RAM, the console's settings and the script's variables stay, and reset is called again.

## Callbacks you define

### `reset`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| callback | `() -> ()` | none | reset |

Optional. Called once before the first frame.

### `frame_begin`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| callback | `(frame: number) -> ()` | none | frame-begin |

Optional. Called at the start of each guest frame, before its input sample.

### `input`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| callback | `(frame: number) -> ()` | none | input |

Optional. Called after the pad was sampled for the frame and before the guest can read it.

### `post_input`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| callback | `(frame: number) -> ()` | none | post-input |

Optional. Called after the input phase, before the guest runs the frame.

### `frame_end`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| callback | `(frame: number) -> ()` | none | frame-end |

Optional. Called when the guest finished the frame, before its render snapshot.

### `render`

| Kind | Signature | Capability | Phases |
| --- | --- | --- | --- |
| callback | `(frame: number) -> ()` | none | render |

Optional. Called once per frame after its snapshot; `frame` is the frame counter.
