; Sonic Spinball (Genesis, USA) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The two planes of a table are 64 cells wide, but the game keeps only the 41 columns of its own picture current. hook_old and hook_new give its streaming step the first column of the WHOLE plane in place of the picture's
; own first column: the picture's first cell - 12, even, and never outside the table; the typed edits make a row 64 cells long and put the column that enters on the right 63 cells further. So both planes hold the table at least
; 96 pixels left and 80 pixels right of the picture. hook_left, hook_seen and hook_sectors widen what the game calls visible (a sprite, an object, a sector of the table whose objects are awake) in the same way.
free usa 0x000ffad0 0x00000530 0xff
org usa 0x000ffad0
; a step from the camera of the last frame (d4, kept at -2(a6)) ...
hook_old:
  move.w d4,-2(a6)
  bsr first
  rts
; ... to the camera of this one ((a4) -> d5)
org usa 0x000ffae0
hook_new:
  move.w d4,-(sp)
  move.w (a4),d4
  bsr first
  move.l d4,d5
  move.w (sp)+,d4
  ext.l d4
  rts
; a sprite's left end d0 (long): drawn from VDP x 2 on, and never at x 0, which would mask the line
org usa 0x000ffb00
hook_left:
  addi.l #126,d0
  rts
; an object's middle d1 and half width d0: "greater or equal" = out of the wide view
org usa 0x000ffb10
hook_seen:
  sub.w d0,d1
  cmpi.w #0x01c0,d1
  bge seen_out
  add.w d0,d1
  add.w d0,d1
  addi.w #128,d1
  bmi seen_out
  move.w #0,d1
  cmpi.w #1,d1
  rts
seen_out:
  move.w #1,d1
  cmpi.w #1,d1
  rts
; the left end of the sectors that are awake
org usa 0x000ffb40
hook_awake:
  move.w 0xff5754,d4
  subi.w #96,d4
  rts
; The sectors (360 x 264 pixels) under the wide view: up to 3 x 2 where the game looks at the picture's 4 corners. Writes 6 offsets at -28(a6) and 6 counts at -16(a6) and marks the objects of these sectors as not done yet,
; like the code that it replaces. a4 = the table's sectors, d2 / d3 = top and bottom, d4 / d5 = left and right.
org usa 0x000ffb50
hook_sectors:
  lea -16(a6),a5
  moveq #5,d0
no_count:
  clr.w (a5)+
  dbf d0,no_count
  lea -28(a6),a3
  lea -16(a6),a5
  moveq #0,d6
find_row:
  cmpi.w #264,d2
  blt row_found
  subi.w #264,d2
  subi.w #264,d3
  addq.w #6,d6
  bra find_row
row_found:
  moveq #0,d7
find_column:
  cmpi.w #360,d4
  blt next_row
  subi.w #360,d4
  subi.w #360,d5
  addq.w #1,d7
  bra find_column
next_row:
  move.w d5,d4
  move.w d7,d2
next_sector:
  move.w d6,d0
  add.w d2,d0
  ext.l d0
  add.l a4,d0
  movea.l d0,a0
  moveq #0,d0
  move.b (a0),d0
  move.w d0,(a3)+
  add.l a4,d0
  movea.l d0,a0
  moveq #0,d1
  move.b (a0)+,d1
  move.w d1,(a5)+
  bra next_object
mark_object:
  moveq #0,d0
  move.b (a0)+,d0
  add.w d0,d0
  move.w d0,-(sp)
  lsl.w #4,d0
  add.w (sp)+,d0
  addi.l #0x00ff784c,d0
  movea.l d0,a1
  move.l (a1),d0
  beq next_object
  movea.l d0,a1
  andi.w #0xbfff,36(a1)
next_object:
  dbf d1,mark_object
  addq.w #1,d2
  subi.w #360,d4
  bge next_sector
  addq.w #6,d6
  subi.w #264,d3
  bge next_row
  jmp @wake_objects
; d4 = a camera's x -> the first column that the planes hold then (0xff5748 = the camera's last x: the table's width - 320)
org usa 0x000ffc40
first:
  move.w d0,-(sp)
  asr.w #3,d4
  subi.w #12,d4
  bpl first_from
  moveq #0,d4
first_from:
  move.w 0xff5748,d0
  asr.w #3,d0
  subi.w #24,d0
  bpl first_to
  moveq #0,d0
first_to:
  cmp.w d0,d4
  ble first_even
  move.w d0,d4
first_even:
  andi.w #0xfffe,d4
  ext.l d4
  move.w (sp)+,d0
  rts
; A table asked for by the pause menu: 0xa550 + its number at 0xfff900 (work memory that the game never touches). As soon as the game runs again it goes there the way it goes to the next table after the tally.
; a2 = the game's pad word, whose Start bit this place was about to look at.
org usa 0x000ffc80
hook_go:
  move.w 0xfff900,d0
  subi.w #0xa550,d0
  cmpi.w #3,d0
  bhi stay
  tst.b 0xff7838
  bne stay
  clr.w 0xfff900
  move.l a2,-(sp)
  move.w d0,-(sp)
  jsr @clear_sprites
  jsr @clear_objects
  move.w 0xff5736,d1
  lsl.w #2,d1
  move.w d1,d0
  lsl.w #4,d1
  add.w d0,d1
  add.w d0,d1
  add.w d0,d1
  ext.l d1
  addi.l #0x00ff5758,d1
  movea.l d1,a2
  move.w (sp)+,d0
  move.w d0,48(a2)
  clr.b 71(a2)
  clr.l 50(a2)
  clr.l 54(a2)
  clr.w 58(a2)
  jsr @enter_table
  movea.l (sp)+,a2
  moveq #0,d0
  rts
stay:
  move.w (a2),d0
  andi.w #0x8000,d0
  rts
; The table that a new game starts on: the choice made on the title (0xa550 + its number at 0xfff902), never in the demonstration (0xff0006).
org usa 0x000ffd00
hook_start:
  clr.w d3
  tst.b 0xff0006
  bne no_choice
  move.w 0xfff902,d3
  subi.w #0xa550,d3
  cmpi.w #3,d3
  bls no_choice
  clr.w d3
no_choice:
  tst.b 0xfff8f8
  rts
