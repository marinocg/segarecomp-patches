; Earthworm Jim 2 (USA): the columns of blocks beside the picture.
; The game draws 23 columns of 16-pixel blocks from the camera's own column on. A plane holds 32: these routines make every draw start four columns further left, so the plane holds the picture, 64 pixels left of it and 113 right of it.
; Each routine replaces one 6-byte load of a camera position (MOVE.W abs.l,Dn) by a JSR; it changes only that register (the condition codes are not read after any of the loads).
;   left_*  : the column drawn at the left of the camera: four columns further left (0 when there is none: the game's own test then draws nothing)
;   row_*   : the first column of a drawn row: four columns further left, kept inside the level (0 .. its width in blocks - 32)
; 0xFFA182 and 0xFFA18E are the block-aligned cameras of the planes A and B, 0xFFA16A is the level's width in blocks.
free usa 0x002fee00 0x00000700 0xff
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
; WAKING. What stands in a level sleeps in its map until the game loads the column or the row it stands in; the game then calls the thing's own waking routine, once.
; Many of these routines depend on that very moment. A thing may be put up to 320 pixels to the left of its place in the map, where the game's own removal of far things spares it only if it woke at the game's own column.
; It may refuse to wake beside another thing, or it may only note where the picture is. So EVERY thing wakes at the game's own columns and rows (from 16 pixels left of the picture to 16 right of it), as in the original.
; Only the simple kinds (1 in the table `kinds`), which depend on nothing but their place, also wake in the columns beside the wide picture, and only while there is plenty of room for the others.
; One that did not wake there gets its chance at the game's own column. And where a thing finds no room at the game's own column, the simple ones outside the picture go back to sleep and it tries once more.
; The game loads a level by a walk to the right and back. The walk is 32 columns long here (it was 23), but things wake only on the columns of the original walk. 0xFFFF04 is set during the walk, and 12(sp) is its counter.
; 0xFFFEF2 / 0xFFFEF4: the place of the loaded column / row beside the camera (0x1000 + pixels); 0xFFA1A8: its first block in the map; 0xFFA1AC / 0xFFA1AE: the block-aligned camera.
  bra.w wake_left
  bra.w wake_right
  bra.w wake_top
  bra.w wake_bottom

wake_left:
  tst.b 0xffff04
  beq.s wake_left_play
  cmpi.w #22,12(sp)
  bhi.s wake_done
  bsr.s game_left
  cmpi.w #3,12(sp)
  bls.s early_left
wake_done:
  rts
wake_left_play:
  bsr.s game_left
early_left:
  move.w 0xffa182,d0
  lsr.w #4,d0
  subq.w #4,d0
  ble.s wake_done
  move.w #0x0fb0,0xfffef2
  bra.w early_column
game_left:
  move.w 0xffa182,d0
  lsr.w #4,d0
  beq.s wake_done
  move.w #0x0ff0,0xfffef2
  bra.s game_column

wake_right:
  tst.b 0xffff04
  beq.s wake_right_play
  cmpi.w #9,12(sp)
  bcs.s wake_done
  bra.s game_right
wake_right_play:
  bsr.s game_right
  move.w 0xffa182,d0
  lsr.w #4,d0
  addi.w #27,d0
  cmp.w 0xffa16a,d0
  bcc.s wake_done
  move.w #0x11a0,0xfffef2
  bra.w early_column
game_right:
  move.w 0xffa182,d0
  lsr.w #4,d0
  addi.w #22,d0
  cmp.w 0xffa16a,d0
  bcc.s wake_done
  move.w #0x1150,0xfffef2
game_column:
  move.w 0xffa184,d1
  bsr.s place
  moveq #15,d7
  move.w 0xffa166,d5
  bsr.w make_room
  jsr @wake_column
  moveq #15,d7
  move.w 0xffa166,d5
  move.w 0xffa184,d6
  bra.w once_more

; a0 and 0xFFA1A8: the block in column d0 of the map, at the height d1 (pixels).
place:
  andi.l #0xfff0,d1
  lsr.w #3,d1
  addi.l #0x00ffb4e6,d1
  movea.l d1,a0
  move.l #0x00ff0000,d1
  move.w (a0),d1
  add.w d0,d1
  add.w d0,d1
  movea.l d1,a0
  move.l a0,0xffa1a8
  rts

wake_top:
  move.w #0x0ff0,0xfffef4
  move.w 0xffa184,d1
  bra.s wake_row
wake_bottom:
  move.w #0x10e0,0xfffef4
  move.w 0xffa184,d1
  addi.w #0xf0,d1
wake_row:
  move.w d1,-(sp)
  move.w 0xffa182,d0
  lsr.w #4,d0
  bsr.w place
  moveq #22,d7
  moveq #2,d5
  bsr.w make_room
  jsr @wake_row_game
  moveq #22,d7
  moveq #2,d5
  move.w 0xffa182,d6
  bsr.w once_more
  move.w 0xffa182,d0
  lsr.w #4,d0
  subq.w #4,d0
  moveq #3,d7
  move.w (sp),d1
  bsr.s early_row
  move.w 0xffa182,d0
  lsr.w #4,d0
  addi.w #23,d0
  moveq #4,d7
  move.w (sp)+,d1
; The d7 + 1 blocks from column d0 on, at the height d1; those outside the level are left out.
early_row:
  move.w d0,d6
  lsl.w #4,d6
  bsr.w place
  lea 0x273504,a1
  lea 0xffb809,a2
early_row_next:
  tst.w d6
  ble.s early_row_skip
  cmp.w 0xffa16c,d6
  bge.s early_row_skip
  bsr.w early_here
  beq.s early_row_skip
  clr.w d4
  jsr @wake_block_in_row
  bra.s early_row_step
early_row_skip:
  addq.l #2,a0
  addi.w #16,d6
early_row_step:
  dbra d7,early_row_next
  rts

; The 16 blocks of column d0.
early_column:
  move.w 0xffa184,d1
  bsr.w place
  move.w #0x0ff0,0xfffef4
  move.w 0xffa182,d0
  andi.w #0xfff0,d0
  move.w d0,0xffa1ac
  move.w 0xffa184,d6
  andi.w #0xfff0,d6
  move.w 0xffa166,d5
  lea 0x273504,a1
  lea 0xffb809,a2
  moveq #15,d7
early_column_next:
  bsr.s early_here
  beq.s early_column_skip
  clr.w d4
  jsr @wake_block_in_column
  bra.s early_column_step
early_column_skip:
  move.l a0,d0
  add.w d5,d0
  movea.l d0,a0
  addi.w #16,d6
early_column_step:
  dbra d7,early_column_next
  rts

; d1: the kind of the thing that sleeps in the block at a0, 0 = nothing or a kind that only its own column concerns.
kind_here:
  clr.l d0
  move.w (a0),d0
  lsr.w #1,d0
  addi.l #0x00ffb809,d0
  movea.l d0,a3
  clr.l d1
  move.b (a3),d1
  addi.l #0x002ff400,d1
  movea.l d1,a3
  move.b (a3),d1
  andi.w #3,d1
  rts

; d2: how many of the 20 places for things are free; d3: how many of the 128 units of sprite memory.
room:
  lea 0xffa4a2,a3
  moveq #19,d0
  clr.w d2
room_places:
  tst.b (a3)
  bne.s room_taken
  addq.w #1,d2
room_taken:
  lea 0x6e(a3),a3
  dbra d0,room_places
  lea 0xfffb02,a3
  moveq #127,d0
  clr.w d3
room_units:
  tst.b (a3)+
  bne.s room_used
  addq.w #1,d3
room_used:
  dbra d0,room_units
  rts

; Not zero: a thing of a simple kind sleeps in the block at a0 and there is plenty of room.
early_here:
  bsr.s kind_here
  cmpi.w #1,d1
  bne.s early_no
  bsr.s room
  cmpi.w #8,d2
  bcs.s early_no
  cmpi.w #48,d3
  bcs.s early_no
  moveq #1,d0
  rts
early_no:
  moveq #0,d0
  rts

; When room is short, the simple things that stand beside the game's own columns or rows go back to sleep, by the game's own removal of far things. d4: how many. a0 .. a2 and d5 .. d7 are kept.
put_back:
  clr.w d4
  bsr.s room
  cmpi.w #6,d2
  bcs.s put_back_now
  cmpi.w #80,d3
  bcc.s put_back_none
put_back_now:
  move.l a1,-(sp)
  move.l d7,-(sp)
  lea 0xffa2ea,a1
  moveq #35,d7
put_back_next:
  tst.b (a1)
  beq.s put_back_skip
  clr.l d1
  move.b 0x34(a1),d1
  beq.s put_back_skip
  addi.l #0x002ff400,d1
  movea.l d1,a3
  cmpi.b #1,(a3)
  bne.s put_back_skip
  move.l a1,d0
  cmp.l 0xfffc18,d0
  beq.s put_back_skip
  move.w 0xffa182,d0
  andi.w #0xfff0,d0
  neg.w d0
  add.w 2(a1),d0
  subi.w #0x0fe1,d0
  cmpi.w #0x017f,d0
  bcc.s put_back_one
  move.w 0xffa184,d0
  andi.w #0xfff0,d0
  neg.w d0
  add.w 4(a1),d0
  subi.w #0x0fe1,d0
  cmpi.w #0x010f,d0
  bcs.s put_back_skip
put_back_one:
  addq.w #1,d4
  jsr @put_away
put_back_skip:
  lea 0x6e(a1),a1
  dbra d7,put_back_next
  move.l (sp)+,d7
  movea.l (sp)+,a1
put_back_none:
  tst.w d4
  rts

; Things made of several parts (3 in the table) ask only once and may come out incomplete: room is made before the d7 + 1 blocks, d5 bytes apart, wake.
make_room:
  movea.l 0xffa1a8,a0
make_room_next:
  bsr.w kind_here
  cmpi.w #3,d1
  beq.w put_back
  move.l a0,d0
  add.w d5,d0
  movea.l d0,a0
  dbra d7,make_room_next
  rts

; What still sleeps in these blocks found no room (or refused): it tries again if room could be made. d6: the place of the first block.
once_more:
  movea.l 0xffa1a8,a0
  andi.w #0xfff0,d6
  lea 0x273504,a1
  lea 0xffb809,a2
once_more_next:
  bsr.w kind_here
  beq.s once_more_skip
  bsr.w put_back
  beq.s once_more_skip
  clr.w d4
  cmpi.w #2,d5
  beq.s once_more_row
  jsr @wake_block_in_column
  bra.s once_more_step
once_more_row:
  jsr @wake_block_in_row
  bra.s once_more_step
once_more_skip:
  move.l a0,d0
  add.w d5,d0
  movea.l d0,a0
  addi.w #16,d6
once_more_step:
  dbra d7,once_more_next
  rts

org usa 0x002ff400
; One byte for each kind of thing: 1 = simple, 2 = depends on more than its place, 3 = made of several parts, 0 = nothing that wakes (or a kind that acts on the picture or on Jim).
data
kinds:
  dc.b 0,0,0,0,1,0,0,0,1,1,0,0,0,0,0,0
  dc.b 1,0,1,1,1,1,1,0,1,0,0,0,2,2,2,0
  dc.b 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
  dc.b 0,1,0,0,1,1,1,0,0,0,0,0,3,0,0,0
  dc.b 0,0,0,0,0,1,0,2,3,1,1,2,0,0,0,0
  dc.b 2,2,2,0,0,3,0,1,0,0,0,0,0,0,0,0
  dc.b 2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
  dc.b 2,3,2,0,3,2,2,2,0,1,1,0,3,0,2,1
  dc.b 0,0,0,0,0,0,1,1,0,0,1,0,1,1,0,0
  dc.b 1,1,1,1,1,0,1,1,1,1,0,0,0,0,1,1
  dc.b 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
  dc.b 1,2,0,1,1,1,1,1,0,0,0,0,0,0,0,0
  dc.b 1,1,1,1,1,0,0,2,0,0,0,0,0,0,0,0
  dc.b 1,0,2,0,0,1,1,1,0,0,0,0,0,0,0,0
  dc.b 0,1,0,1,3,1,1,1,3,0,0,0,0,0,0,0
  dc.b 1,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0
