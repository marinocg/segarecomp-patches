; Thunder Force II (Genesis, USA): the guest code of the widescreen package, in the image's own free space.
;
; Work RAM that the game never uses (0xFFA000..0xFFA17F) holds:
;   A000 go to a stage, A002 which one, A004 paused, A006 the title runs, A008 a stage runs
;   A020 32 bytes: the script's next entries that were called early already
;   A040 8 bytes an enemy: its type and 1 while it waits for its step, that step, its own place, how far right of it it is shown
free usa 0x0000d700 0x00001000 0xff

; ---- what the game did in work RAM
org usa 0x0000d700
start_title:
  move.w 0xffb462,(a6)
  rts
org usa 0x0000d710
after_text:
  move.l a0,16(sp)
  move.l (sp)+,d0
  move.l (sp)+,d1
  movea.l (sp)+,a0
  movea.l (sp)+,a1
  move.l (sp),(sp)
  rts

; ---- the title, the choice of a stage, the pause
org usa 0x0000d730
title:
  move.w #1,0xffa006
  clr.w 0xffa008
  jsr @title_part
  clr.w 0xffa006
  cmpi.w #1,d0
  beq title_left
  clr.w 0xffa000
title_left:
  rts
org usa 0x0000d760
enter:
  clr.w 0xffa008
  tst.w 0xffa000
  beq enter_stage
  clr.w 0xffa000
  move.w 0xffa002,d0
  move.w d0,d1
  lsr.w #1,d0
  addq.w #1,d0
  move.w d0,0xff981a
  andi.w #1,d1
  move.w d1,0xff9a38
enter_stage:
  tst.w 0xff9a38
  bne enter_side
  jmp @over_start
enter_side:
  jmp @side_start
org usa 0x0000d7b0
over_run:
  jsr @over_loop
  clr.w 0xffa008
  jsr @quiet
  tst.w 0xffa000
  bne go_on
  jmp @over_left
org usa 0x0000d7e0
side_run:
  lea 0xffa020,a0
  moveq #87,d0
side_clear:
  clr.l (a0)+
  dbra d0,side_clear
  bsr last_columns
  jsr @side_loop
  clr.w 0xffa008
  jsr @quiet
  tst.w 0xffa000
  bne go_on
  jmp @side_left
org usa 0x0000de80
; GO TO: the words that a new game starts with, while the stage is loaded
go_on:
  jsr @no_sprites
  jsr @no_scroll
  jsr @scroll_out
  jsr @fade_out
  jsr @letters
  jsr @clear_planes
  moveq #0,d0
  jsr @good_luck
  moveq #14,d0
  jsr @colours_get
  jsr @colours_put
  jmp enter
org usa 0x0000d830
over_frame:
  tst.w 0xffa000
  bne over_go
  move.w #1,0xffa008
  move.l 0xff9808,0xff980c
  jmp @over_goes_on
over_go:
  rts
org usa 0x0000d858
side_frame:
  tst.w 0xffa000
  bne side_go
  move.w #1,0xffa008
  move.l 0xff9808,0xff980c
  jsr @side_rank
  jmp @side_goes_on
side_go:
  rts
org usa 0x0000d890
paused:
  move.w #1,0xffa004
  jsr @pause_bar
  jsr @sound_hold
  jsr @pause_loop
  clr.w 0xffa004
  rts

; ---- the maps are drawn as far as the wide view reaches: 64 pixels on both sides
org usa 0x0000d8c0
left_a:
  tst.w d2
  bne left_a_right
  subq.w #2,d0
left_a_right:
  add.w d2,d0
  andi.w #0x7f,d0
  rts
org usa 0x0000d8d0
left_b:
  tst.w d2
  bne left_b_right
  subq.w #2,d0
left_b_right:
  add.w d2,d0
  andi.w #0x3f,d0
  rts
org usa 0x0000d8e0
row_a:
  move.w 0xff99c6,d1
  subq.w #2,d1
  andi.w #0x7f,d1
  add.w d1,d0
  rts
org usa 0x0000d8f0
row_b:
  move.w 0xff99ca,d1
  subq.w #2,d1
  andi.w #0x3f,d1
  add.w d1,d0
  rts
org usa 0x0000d900
edge_a:
  move.w 0xff999e,d1
  tst.w d2
  bne edge_a_right
  subi.w #64,d1
edge_a_right:
  rts
org usa 0x0000d920
edge_b:
  move.w 0xff99a2,d1
  tst.w d2
  bne edge_b_right
  subi.w #64,d1
edge_b_right:
  rts

; ---- seen from above: who lives, where they come from, who fires
org usa 0x0000d940
window:
  move.w 0xff99a2,d1
  lsr.w #3,d1
  subi.b #14,d1
  move.w 0xff99a4,d2
  lsr.w #3,d2
  subq.b #6,d2
  rts
org usa 0x0000d960
place:
  subi.w #0x40,d0
  cmpi.w #0x140,d0
  beq place_right
  cmpi.w #0xffc0,d0
  bne place_put
  subi.w #0x80,d0
place_right:
  addi.w #0x40,d0
place_put:
  move.w d0,0x10(a0)
  rts
; who fires stands in the picture: beside it the enemies are seen and hold their fire
org usa 0x0000d990
fire:
  move.w 0x10(a2),d0
  addi.w #0x20,d0
  cmpi.w #0x170,d0
  bcc fire_not
  movea.l #0xff8600,a0
  jsr @free_place
  jmp @fires
fire_not:
  moveq #0,d0
  rts
org usa 0x0000d9c0
shot_seen:
  move.w 0x10(a0),d0
  addi.w #0x50,d0
  cmpi.w #0x1d0,d0
  rts

; ---- seen from the side: enemies come in from the end of the wide view
; The script calls an enemy at the right end of the picture when the stage has reached a step. An enemy whose way in is known is called a little earlier, sleeps until its step has come, and is shown on its way in
; meanwhile: from its own frame on everything is as it was.
org usa 0x0000d9e0
enemies:
  lea 0xffa040,a0
  movea.l #0xff8a00,a1
  moveq #39,d7
hold:
  move.w (a0),d0
  beq hold_next
  bsr same
  bne hold_next
  ori.b #0x20,(a1)
hold_next:
  addq.l #8,a0
  lea 0x40(a1),a1
  dbra d7,hold
  jsr @enemies_move
  bsr script
  bsr early
  lea 0xffa040,a0
  movea.l #0xff8a00,a1
  moveq #39,d7
show:
  move.w (a0),d0
  beq show_next
  bsr same
  bne show_next
  andi.b #0xdf,(a1)
  moveq #0,d2
  move.w 2(a0),d0
  lsl.w #3,d0
  sub.w 0xff999e,d0
  bgt show_waits
  clr.w (a0)
  move.w 4(a0),0x10(a1)
  bra show_next
show_waits:
  move.w 6(a0),d2
  tst.w 0xff99ce
  ble show_far
  move.w (a0),d4
  lsr.w #8,d4
  bsr class
  bsr reach
show_far:
  move.w #0x0188,d4
  sub.w 4(a0),d4
  cmp.w d4,d2
  ble show_set
  move.w d4,d2
show_set:
  move.w d2,6(a0)
  add.w 4(a0),d2
  move.b (a1),d4
  bmi show_put
  move.w 0xff99ba,d4
  add.w d4,d2
  lsl.w #5,d4
  add.w d4,0x14(a1)
show_put:
  move.w d2,0x10(a1)
  subq.w #1,8(a1)
  subq.w #1,10(a1)
show_next:
  addq.l #8,a0
  lea 0x40(a1),a1
  dbra d7,show
  jmp @enemies_done
; not zero: the enemy a1 is no longer the one that was called early (state d0 of a0); its state is taken away
same:
  tst.b (a1)
  beq same_not
  lsr.w #8,d0
  cmp.w 2(a1),d0
  beq same_done
same_not:
  andi.b #0xdf,(a1)
  clr.w (a0)
  moveq #1,d0
  rts
same_done:
  moveq #0,d0
  rts
; a2 = the mark of the script entry a3
mark:
  move.l a3,d1
  lsr.l #3,d1
  andi.l #31,d1
  addi.l #0xffa020,d1
  movea.l d1,a2
  rts
; d5 = the class of type d4: 0 not known, 0xff goes with the stage, else its speed in pixels a frame
class:
  moveq #0,d5
  cmpi.w #64,d4
  bcc class_done
  andi.l #0xff,d4
  addi.l #classes,d4
  movea.l d4,a2
  move.b (a2),d5
class_done:
  rts
; d2 = the pixels an enemy of class d5 still has to go when d0 pixels of the stage are left
reach:
  moveq #0,d2
  cmpi.w #0xff,d5
  bne reach_frame
  move.w d0,d2
  rts
reach_frame:
  add.w d5,d2
  cmpi.w #96,d2
  bcc reach_done
  sub.w 0xff99ce,d0
  bgt reach_frame
reach_done:
  rts
; calls the enemy of the script entry a3
call:
  moveq #0,d0
  move.b 4(a3),d0
  add.w d0,d0
  addi.l #0x8000,d0
  movea.l d0,a2
  move.w (a2),d0
  movea.l d0,a2
  movea.l #0xff8a00,a0
  moveq #39,d1
  move.l a2,-(sp)
  jsr @free_enemy
  movea.l (sp)+,a2
  move.l (a1),-(sp)
  jsr (a2)
  move.l (sp)+,d1
  rts
; the script, as the game reads it, without what was called early
org usa 0x0000dbe0
script:
  movea.l 0xff9a20,a3
script_entry:
  move.w 0xff999e,d0
  lsr.w #3,d0
  addq.w #1,d0
  cmp.w (a3),d0
  bls script_done
  tst.b 4(a3)
  beq script_done
  bsr mark
  tst.b (a2)
  beq script_call
  clr.b (a2)
  bra script_next
script_call:
  move.l a3,-(sp)
  bsr call
  movea.l (sp)+,a3
script_next:
  addq.l #8,a3
  bra script_entry
script_done:
  move.l a3,0xff9a20
  rts
; calls the enemies of the script's next entries whose way in begins now
early:
  tst.w 0xff99ce
  ble early_none
  moveq #15,d7
early_entry:
  moveq #0,d4
  move.b 4(a3),d4
  beq early_none
  move.w (a3),d0
  lsl.w #3,d0
  sub.w 0xff999e,d0
  ble early_next
  cmpi.w #160,d0
  bgt early_none
  bsr class
  tst.w d5
  beq early_next
  moveq #0,d3
  move.b 2(a3),d3
  subi.w #0x38,d3
  bcs early_next
  lsl.w #3,d3
  subi.w #72,d3
  neg.w d3
  cmpi.w #16,d3
  blt early_next
  bsr mark
  tst.b (a2)
  bne early_next
  bsr reach
  cmp.w d3,d2
  bgt early_next
  move.l d7,-(sp)
  move.l a3,-(sp)
  bsr call
  movea.l (sp)+,a3
  move.l (sp)+,d7
  tst.l d1
  beq early_none
  movea.l d1,a1
  tst.b (a1)
  beq early_next
  bsr mark
  move.b #1,(a2)
  move.l a1,d1
  subi.l #0xff8a00,d1
  lsr.l #3,d1
  addi.l #0xffa040,d1
  movea.l d1,a0
  move.w 2(a1),d1
  lsl.w #8,d1
  addq.w #1,d1
  move.w d1,(a0)+
  move.w (a3),(a0)+
  move.w 0x10(a1),(a0)+
  clr.w (a0)
early_next:
  addq.l #8,a3
  dbra d7,early_entry
early_none:
  rts
; where a stage stops its background ends with the picture: two more columns of the same pattern behind it (the last part of area 4 has none)
last_columns:
  move.w 0xff981a,d0
  cmpi.w #4,d0
  beq last_done
  movea.l #0xff33d8,a0
  andi.w #1,d0
  bne last_copy
  movea.l #0xff37b8,a0
last_copy:
  move.l (a0),72(a0)
  move.l 4(a0),76(a0)
  move.l 8(a0),80(a0)
  move.l 12(a0),84(a0)
last_done:
  rts
data
classes:
  dc.b 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0xff,0xff,0x02,0x07,0xff,0x02,0x04,0x02,0x02,0x00,0x00,0x02,0xff,0x02,0x03,0x00
  dc.b 0x00,0xff,0x00,0x02,0xff,0x00,0x00,0xff,0x00,0xff,0xff,0xff,0x02,0x00,0xff,0xff
  dc.b 0x00,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00
code
