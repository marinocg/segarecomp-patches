; Earthworm Jim 2 (USA): the columns of blocks beside the picture.
; The game draws 23 columns of 16-pixel blocks from the camera's own column on. A plane holds 32: these routines make every draw start four columns further left, so the plane holds the picture, 64 pixels left of it and 113 right of it.
; Each routine replaces one 6-byte load of a camera position (MOVE.W abs.l,Dn) by a JSR; it changes only that register (the condition codes are not read after any of the loads).
;   left_*  : the column drawn at the left of the camera: four columns further left (0 when there is none: the game's own test then draws nothing)
;   row_*   : the first column of a drawn row: four columns further left, kept inside the level (0 .. its width in blocks - 32)
; 0xFFA182 and 0xFFA18E are the block-aligned cameras of the planes A and B, 0xFFA16A is the level's width in blocks.
free usa 0x002fee00 0x00000400 0xff
org usa 0x002fee00
left_a_d1:
  move.w 0xffa182,d1
  subi.w #0x40,d1
  rts
org usa 0x002fee40
left_a_d7:
  move.w 0xffa182,d7
  subi.w #0x40,d7
  bpl.s left_a_d7_ok
  clr.w d7
left_a_d7_ok:
  rts
org usa 0x002fee80
row_a_d1:
  move.w 0xffa182,d1
  subi.w #0x40,d1
  bpl.s row_a_d1_in
  clr.w d1
row_a_d1_in:
  move.l d0,-(sp)
  move.w 0xffa16a,d0
  subi.w #32,d0
  bpl.s row_a_d1_wide
  clr.w d0
row_a_d1_wide:
  lsl.w #4,d0
  cmp.w d0,d1
  bls.s row_a_d1_ok
  move.w d0,d1
row_a_d1_ok:
  move.l (sp)+,d0
  rts
org usa 0x002feec0
row_a_d7:
  move.w 0xffa182,d7
  subi.w #0x40,d7
  bpl.s row_a_d7_in
  clr.w d7
row_a_d7_in:
  move.l d0,-(sp)
  move.w 0xffa16a,d0
  subi.w #32,d0
  bpl.s row_a_d7_wide
  clr.w d0
row_a_d7_wide:
  lsl.w #4,d0
  cmp.w d0,d7
  bls.s row_a_d7_ok
  move.w d0,d7
row_a_d7_ok:
  move.l (sp)+,d0
  rts
org usa 0x002fef00
left_b_d1:
  move.w 0xffa18e,d1
  subi.w #0x40,d1
  rts
org usa 0x002fef40
left_b_d7:
  move.w 0xffa18e,d7
  subi.w #0x40,d7
  bpl.s left_b_d7_ok
  clr.w d7
left_b_d7_ok:
  rts
org usa 0x002fef80
row_b_d1:
  move.w 0xffa18e,d1
  subi.w #0x40,d1
  bpl.s row_b_d1_in
  clr.w d1
row_b_d1_in:
  move.l d0,-(sp)
  move.w 0xffa16a,d0
  subi.w #32,d0
  bpl.s row_b_d1_wide
  clr.w d0
row_b_d1_wide:
  lsl.w #4,d0
  cmp.w d0,d1
  bls.s row_b_d1_ok
  move.w d0,d1
row_b_d1_ok:
  move.l (sp)+,d0
  rts
org usa 0x002fefc0
row_b_d7:
  move.w 0xffa18e,d7
  subi.w #0x40,d7
  bpl.s row_b_d7_in
  clr.w d7
row_b_d7_in:
  move.l d0,-(sp)
  move.w 0xffa16a,d0
  subi.w #32,d0
  bpl.s row_b_d7_wide
  clr.w d0
row_b_d7_wide:
  lsl.w #4,d0
  cmp.w d0,d7
  bls.s row_b_d7_ok
  move.w d0,d7
row_b_d7_ok:
  move.l (sp)+,d0
  rts
org usa 0x002ff000
row_a_d6:
  move.w 0xffa182,d6
  subi.w #0x40,d6
  bpl.s row_a_d6_in
  clr.w d6
row_a_d6_in:
  move.l d0,-(sp)
  move.w 0xffa16a,d0
  subi.w #32,d0
  bpl.s row_a_d6_wide
  clr.w d0
row_a_d6_wide:
  lsl.w #4,d0
  cmp.w d0,d6
  bls.s row_a_d6_ok
  move.w d0,d6
row_a_d6_ok:
  move.l (sp)+,d0
  rts
