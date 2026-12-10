; Streets of Rage 2 widened streaming: guest routines called from 6-byte JSRs patched over original instructions (edits/stream.edits). Each routine performs the replaced
; instructions' work and returns to the next original instruction.
;
; row_origin_a / row_origin_b replace MOVE.W <plane scroll>,0xFC46 (plane A: 0xFC1A, plane B: 0xFC22) in front of the row streamer (0x3CCA). The row streamer writes 44 cells
; (352 pixels) of one plane row from the cell under -0xFC46. The original covers the picture from the camera x; the widened view also needs the band left of it.
; Each routine runs the row streamer once more itself (the LEFT pass, from max(0, camera - 88)) with the same inputs the original call gets (plane A: a0 and d4 as
; the caller set them, d5 = 0xFC78; plane B: a0 = the layout of 0x3DE4 + 0xFC42 as at 0x38FC, d5 = 0xFC7C, d4 = 0xF0), then stores the RIGHT pass start,
; min(camera + 32, the chunk's x + 0xF8), and returns: the original instructions after the replaced MOVE make the original call with it. Together the two passes
; write [camera - 88, camera + 384) (472 pixels, inside the 512-pixel plane, so neither overwrites the other) and every cell the original wrote, with the same
; word. Both starts stay in the chunk column of the camera or the one left of it, so every layout byte read is one the original row streamer reads at this camera
; or at an earlier one in the same row (never left of the area's first column). A camera left of world x 0 (a positive scroll) keeps the original single call.
; Registers: the row streamer saves SR and clobbers d0-d7, a0, a2, a4-a6, which are dead at both sites after the original call (plane A tail-branches into it;
; plane B reloads a0-a2 and d0 after it); a1 and a3 are untouched. a0 and d4 of plane A are saved around the left pass. Flags: the instructions after the
; replaced MOVE set every flag they read.
;
; column_a / column_b replace MOVE.L <name-table command>,D5 + BSR <column streamer> (0x3BE0), which writes one 32-cell plane column 0x150 pixels right of -0xFC46
; (inputs a0 and d5 only; it saves and restores SR and clobbers d0-d2, d5, d6, a0, a2, a5, a6). Each routine first streams the LOOKAHEAD column, 0x1A0 pixels right of
; the scroll (-0xFC46 moved 80 pixels right, then restored), with a0 saved around the call, then makes the ORIGINAL call with the original inputs, last: every column the
; original writes is written at the same time from the same layout, the registers and flags the caller sees are those of the original call, and the lookahead column lands
; 96 pixels left of the picture (its plane column), never inside it. An earlier version moved the original column instead; at an area change without a redraw (each area
; has its own layout) the columns it had already streamed from the previous area then reached the picture.
free usa 0x0003ab30 0x00000180 0xff
org usa 0x0003ab30
row_origin_a:
  move.w 0xfffc1a,d0
  bgt.s ra_orig
  move.l d4,-(sp)
  move.l a0,-(sp)
  addi.w #88,d0
  ble.s ra_left
  moveq #0,d0
ra_left:
  move.w d0,0xfffc46
  move.l 0xfffc78,d5
  jsr @row_streamer
  move.l (sp)+,a0
  move.l (sp)+,d4
  bsr.s right_start_a
  rts
ra_orig:
  move.w d0,0xfffc46
  rts
right_start_a:
  move.w 0xfffc1a,d0
  neg.w d0
  move.w d0,d1
  andi.w #0xff00,d1
  addi.w #0xf8,d1
  addi.w #32,d0
  cmp.w d1,d0
  ble.s rs_a
  move.w d1,d0
rs_a:
  neg.w d0
  move.w d0,0xfffc46
  rts
org usa 0x0003ab90
chunk_d1:
  andi.w #0x3f,d1
  cmpi.w #20,d1
  bls.s c1_ok
  moveq #20,d1
c1_ok:
  lsl.w #2,d1
  rts
org usa 0x0003aba0
chunk_d2:
  andi.w #0x3f,d2
  cmpi.w #20,d2
  bls.s c2_ok
  moveq #20,d2
c2_ok:
  lsl.w #2,d2
  rts
org usa 0x0003abb0
chunk_d3:
  andi.w #0x3f,d3
  cmpi.w #20,d3
  bls.s c3_ok
  moveq #20,d3
c3_ok:
  lsl.w #2,d3
  rts
org usa 0x0003abc0
row_origin_b:
  move.w 0xfffc22,d0
  bgt.s rb_orig
  addi.w #88,d0
  ble.s rb_left
  moveq #0,d0
rb_left:
  move.w d0,0xfffc46
  moveq #0,d0
  move.w 0xfffc42,d0
  addi.l #0x00003de4,d0
  movea.l d0,a0
  move.w (a0),d1
  ext.l d1
  add.l d1,d0
  movea.l d0,a0
  move.l 0xfffc7c,d5
  move.w #0xf0,d4
  jsr @row_streamer
  move.w 0xfffc22,d0
  neg.w d0
  move.w d0,d1
  andi.w #0xff00,d1
  addi.w #0xf8,d1
  addi.w #32,d0
  cmp.w d1,d0
  ble.s rs_b
  move.w d1,d0
rs_b:
  neg.w d0
rb_orig:
  move.w d0,0xfffc46
  rts
org usa 0x0003ac30
column_a:
  move.l a0,-(sp)
  move.w 0xfffc46,d0
  subi.w #80,d0
  move.w d0,0xfffc46
  move.l 0xfffc78,d5
  jsr @column_streamer
  move.w 0xfffc46,d0
  addi.w #80,d0
  move.w d0,0xfffc46
  movea.l (sp)+,a0
  move.l 0xfffc78,d5
  jsr @column_streamer
  rts
org usa 0x0003ac70
column_b:
  move.l a0,-(sp)
  move.w 0xfffc46,d0
  subi.w #80,d0
  move.w d0,0xfffc46
  move.l 0xfffc7c,d5
  jsr @column_streamer
  move.w 0xfffc46,d0
  addi.w #80,d0
  move.w d0,0xfffc46
  movea.l (sp)+,a0
  move.l 0xfffc7c,d5
  jsr @column_streamer
  rts
