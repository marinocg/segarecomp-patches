; Kid Chameleon (Genesis, Japan/USA/Europe) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The level's plane is 64 cells wide, but the game keeps only the 41 columns of its own picture current. Its step (once per level frame, and row by row when a level is set up) is replaced by hook_stream, which keeps
; the WHOLE plane current: the 64 columns from `first` on, where first = the picture's first cell - 12, on a block's first cell, and never outside the level. So the plane holds the level at least 96 pixels left and 80
; pixels right of the picture, and at an end of a level only the level's own columns. The cells are written by the game's own two routines (a row of blocks, a column of cells).
; hook_seen, hook_seen_swapped, hook_bullets, hook_debris and hook_platform widen what the game calls visible in the same way: a block that changes, a bullet, a broken block's pieces and a platform beside the picture.
; hook_park runs over the finished sprite list: a sprite outside VDP x 1..511 (never visible in a view up to 2:1) is parked above the picture, so that it neither comes around to the other side nor masks a line.
free world 0x0001158e 0x000003a6 0xff
org world 0x0001158e
hook_stream:
  bsr hook_park
  move.w #0x00ff,d4
  move.w 0xfff81c,d0
  bsr first
  move.w d0,d7
  move.w 0xfff820,d5
  asr.w #3,d5
  move.w 0xfff82e,d0
  asr.w #3,d0
  move.w d5,d6
  cmp.w d0,d5
  beq columns
  blt row
  addi.w #0x001c,d6
  cmp.w 0xfff8a2,d6
  bcc columns
row:
  movea.l 0xfff8ae,a1
  lea 0xff503a,a2
  move.w d6,d0
  lsr.w #1,d0
  bcc row_even
  addq.w #4,a1
  addq.w #4,a2
row_even:
  add.w d0,d0
  andi.l #0x0000ffff,d0
  addi.l #0x00ff4a04,d0
  movea.l d0,a3
  move.w (a3),d0
  add.w d7,d0
  movea.w d0,a3
  move.w d7,d0
  lsr.w #1,d0
  andi.w #0x001f,d0
  moveq #31,d1
  sub.w d0,d1
  move.w d0,d2
  subq.w #1,d2
  move.w 0xfff89e,d3
  subq.w #1,d3
  cmp.w d3,d1
  ble row_fits
  move.w d3,d1
row_fits:
  move.w d6,d3
  andi.w #0x001f,d3
  lsl.w #7,d3
  add.w d0,d0
  add.w d0,d0
  add.w d3,d0
  ori.w #0x4000,d0
  swap d0
  clr.w d0
  move.w d7,-(sp)
  move.l d0,4(a6)
  move.l d0,-(sp)
  swap d2
  jsr @write_row
  swap d2
  move.l (sp)+,d0
  move.w d2,d1
  bmi row_done
  andi.l #0xff80ffff,d0
  move.l d0,4(a6)
  jsr @write_row
row_done:
  move.w (sp)+,d7
columns:
  move.w 0xfff82c,d0
  bsr first
next_column:
  cmp.w d7,d0
  beq streamed
  blt to_the_right
  subq.w #2,d0
  move.w d0,d6
  bra two_columns
to_the_right:
  addq.w #2,d0
  move.w d0,d6
  addi.w #62,d6
two_columns:
  bsr column
  addq.w #1,d6
  bsr column
  bra next_column
streamed:
  move.w 0xfff81c,0xfff82c
  move.w 0xfff820,0xfff82e
  rts
; the cells of column d6 of the level, from row d5 on
column:
  move.w d0,-(sp)
  move.w d7,-(sp)
  movea.l 0xfff8ae,a1
  lea 0xff503a,a2
  move.w d6,d0
  lsr.w #1,d0
  bcc column_even
  addq.w #2,a1
  addq.w #2,a2
column_even:
  move.w d5,d1
  andi.w #0xfffe,d1
  andi.l #0x0000ffff,d1
  addi.l #0x00ff4a04,d1
  movea.l d1,a3
  move.w (a3),d1
  add.w d0,d1
  add.w d0,d1
  movea.w d1,a3
  move.w d5,d0
  lsr.w #1,d0
  andi.w #0x000f,d0
  cmpi.w #2,d0
  bcc column_wraps
  moveq #14,d1
  moveq #-1,d2
  bra column_at
column_wraps:
  moveq #15,d1
  sub.w d0,d1
  moveq #13,d2
  sub.w d1,d2
column_at:
  move.w d5,d3
  andi.w #0x001e,d3
  lsl.w #7,d3
  move.w d6,d0
  andi.w #0x003f,d0
  add.w d0,d0
  add.w d3,d0
  ori.w #0x4000,d0
  swap d0
  clr.w d0
  move.w #0x8f80,4(a6)
  move.l d0,4(a6)
  movea.w 0xfff89c,a4
  move.l d0,-(sp)
  swap d2
  jsr @write_column
  swap d2
  move.l (sp)+,d0
  move.w d2,d1
  bmi column_done
  andi.l #0xf07effff,d0
  move.l d0,4(a6)
  jsr @write_column
column_done:
  move.w #0x8f02,4(a6)
  move.w (sp)+,d7
  move.w (sp)+,d0
  rts
; d0 = a camera's x: the first column that the plane holds then
first:
  move.w d1,-(sp)
  lsr.w #3,d0
  subi.w #12,d0
  bpl first_from
  moveq #0,d0
first_from:
  move.w 0xfff89c,d1
  subi.w #64,d1
  bpl first_to
  moveq #0,d1
first_to:
  cmp.w d1,d0
  ble first_even
  move.w d1,d0
first_even:
  andi.w #0xfffe,d0
  move.w (sp)+,d1
  rts
; d4, d6 = the first and the last block that the plane holds
org world 0x000117c0
hook_seen:
  move.w d0,-(sp)
  move.w 0xfff81c,d0
  bsr first
  lsr.w #1,d0
  move.w d0,d4
  move.w d0,d6
  addi.w #31,d6
  move.w (sp)+,d0
  rts
org world 0x000117f0
hook_seen_swapped:
  swap d6
  bsr hook_seen
  swap d6
  rts
org world 0x00011800
hook_bullets:
  move.w 0xfff81c,d4
  move.w d4,d6
  subi.w #72,d4
  addi.w #0x0180,d6
  rts
org world 0x00011820
hook_debris:
  move.w 0xfff820,d1
  subi.w #0x0040,d1
  move.w 0xfff81c,d2
  subi.w #0x0040,d2
  move.w #0x0040,d3
  rts
org world 0x00011840
hook_platform:
  move.w d7,d6
  move.w 26(a2),d0
  add.w d0,d6
  addi.w #0x0040,d6
  rts
org world 0x00011858
hook_park:
  move.l a0,-(sp)
  move.l d0,-(sp)
  move.l d1,-(sp)
  lea 0xff0000,a0
  move.l 0xfff832,d0
  sub.l a0,d0
  lsr.w #3,d0
  bra park_next
park_one:
  move.w 6(a0),d1
  subq.w #1,d1
  cmpi.w #511,d1
  bcs park_keep
  clr.w (a0)
  move.w #1,6(a0)
park_keep:
  addq.l #8,a0
park_next:
  dbf d0,park_one
  move.l (sp)+,d1
  move.l (sp)+,d0
  movea.l (sp)+,a0
  rts
