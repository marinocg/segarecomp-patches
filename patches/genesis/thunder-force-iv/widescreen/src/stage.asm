; Thunder Force IV (Mega Drive, Japan): the guest code of the widescreen package, in the image's own free space.
;
; Work RAM that the game never uses (0xFFF33C..0xFFF7FF) holds:
;   F376 the class of the enemies that were called early in this frame, F378 their step, F37A the step the stage has reached
;   F380 go to a stage, F382 which one, F384 the stages of the first part that then count as done, F386 the order of the first part (4 bytes)
;   F38A a stage runs, F38C the title runs
;   F390 32 bytes: the script's next entries that were called early already
;   F3B0 40 words, one an enemy: bit 15 it waits for its step, bit 14 its step has come, bits 8-13 how far right of its place it is shown, low byte its step
free japan 0x00065fc0 0x00000420 0xff
free japan 0x00068d00 0x00000600 0xff

; ---- the title and the choice of a stage
org japan 0x00065fc0
title:
  clr.w 0xfff38a
  move.w #1,0xfff38c
  jsr @module
  tst.b d0
  bmi title_left
  clr.w 0xfff380
title_left:
  clr.w 0xfff38c
  tst.l d0
  rts
org japan 0x00065ff0
choose:
  tst.w 0xfff380
  bne choose_none
  jmp @module
choose_none:
  move.l 0xfff386,d0
  rts
org japan 0x00066010
new_game:
  jsr @new_ships
  tst.w 0xfff380
  beq new_plain
  move.w 0xfff382,0xfff0b8
  move.w 0xfff384,0xfff0bc
  clr.w 0xfff380
new_plain:
  jmp @new_things

; ---- d2 words d1 from VRAM d0 on: the game makes two fills of bytes, which depend on the order in which the video chip takes them. Plain writes do not.
org japan 0x00069200
fill_words:
  move.w #0x8104,(a0)
  move.w #0x8f02,(a0)
  move.w d0,d3
  andi.w #0x3fff,d3
  ori.w #0x4000,d3
  move.w d3,(a0)
  rol.w #2,d0
  andi.w #3,d0
  move.w d0,(a0)
  subq.w #1,d2
fill_word:
  move.w d1,-4(a0)
  dbra d2,fill_word
  jmp @fill_ends

; ---- a stage begins, runs, is left
org japan 0x00066040
enter:
  tst.w 0xfff38a
  beq enter_first
  move.w #2,0xfff38a
enter_first:
  clr.w 0xfff334
  move.w #0xffff,0xfff31e
  lea 0xfff390,a0
  moveq #27,d0
enter_clear:
  clr.l (a0)+
  dbra d0,enter_clear
  rts
org japan 0x00066080
frame:
  addq.l #1,0xfff152
  tst.w 0xfff380
  bne frame_go
  move.w #1,0xfff38a
  tst.w 0xfff2fa
  jmp @frame_goes_on
frame_go:
  clr.w 0xfff38a
  moveq #0,d0
  jsr @music_ends
  jsr @fade_out
  jsr @screen_off
  jsr @letters
  move.w 0xfff382,0xfff0b8
  move.w 0xfff384,0xfff0bc
  move.l 0xfff386,0xfff05c
  clr.w 0xfff0ba
  clr.w 0xfff380
  jsr @things
  jsr @screen_on
  jmp @play_stage

; ---- enemies come in from the end of the wide view
; The script calls an enemy at the right end of the picture (x 448) when the stage has reached a step. An enemy whose way in is known is called a little earlier, does its first frame, sleeps (the game's own bit 6)
; until its step has come, and is shown on its way in meanwhile: from its own frame on everything is as it was.
org japan 0x00066130
due:
  movea.l a6,a0
  bsr mark
  tst.b (a3)
  beq due_now
  clr.b (a3)
  rts
due_now:
  jmp @spawn
; a3 = the mark of the script entry a0
mark:
  move.l a0,d0
  lsr.l #3,d0
  andi.l #31,d0
  addi.l #0xfff390,d0
  movea.l d0,a3
  rts
; d5 = the class byte of class d4 in this stage (the numbers mean another enemy in every stage): 0 not known, 0xff goes with the stage, else bit 6 a formation, low bits its speed in half pixels a frame
class:
  moveq #0,d5
  subi.w #12,d4
  bcs class_done
  cmpi.w #36,d4
  bcc class_done
  move.w 0xfff0b8,d5
  lsl.w #2,d5
  add.w d5,d4
  lsl.w #3,d5
  add.w d5,d4
  moveq #0,d5
  andi.l #0x1ff,d4
  lea classes,a2
  add.l a2,d4
  movea.l d4,a2
  move.b (a2),d5
class_done:
  rts
; d2 = the pixels an enemy of class d5 still has to go when d0 quarter pixels of the stage are left (at most 80)
reach:
  moveq #0,d2
  tst.w d0
  ble reach_done
  cmpi.w #0xff,d5
  bne reach_flies
  move.w d0,d2
  lsr.w #2,d2
  rts
reach_flies:
  move.w 0xfff226,d6
  ble reach_done
  move.w d5,d3
  andi.w #0x3f,d3
reach_frame:
  cmp.w d6,d0
  blt reach_half
  sub.w d6,d0
  add.w d3,d2
  cmpi.w #160,d2
  blt reach_frame
reach_half:
  lsr.w #1,d2
reach_done:
  rts
; moves every piece of the enemy a1 by d2 pixels
shift:
  movea.l a1,a2
shift_piece:
  add.w d2,0x26(a2)
  move.w 0x2e(a2),d3
  beq shift_done
  movea.w d3,a2
  bra shift_piece
shift_done:
  rts

org japan 0x00068d00
enemies:
  move.l 0xfff27a,d0
  lsr.l #5,d0
  move.w d0,0xfff37a
  lea 0xfff3b0,a0
  movea.l #0xff8818,a1
  moveq #39,d7
back:
  move.w (a0),d1
  beq back_next
  tst.w (a1)
  beq back_free
  cmpi.w #15,2(a1)
  beq back_free
  move.w d1,d2
  lsr.w #8,d2
  andi.w #0x3f,d2
  neg.w d2
  bsr shift
  andi.w #0xc0ff,d1
  bpl back_free
  move.w d1,d2
  andi.w #0x4000,d2
  bne back_free
  ori.w #0x40,(a1)
  move.w 0xfff37a,d2
  sub.b d1,d2
  bmi back_keep
  ori.w #0x4000,d1
back_keep:
  move.w d1,(a0)
  bra back_next
back_free:
  clr.w (a0)
back_next:
  addq.l #2,a0
  lea 0x60(a1),a1
  dbra d7,back
  bsr early
  jsr @enemies_move
  lea 0xfff3b0,a0
  movea.l #0xff8818,a1
  moveq #39,d7
show:
  move.w (a1),d3
  beq show_next
  move.w (a0),d1
  bne show_held
  tst.w 0xfff376
  beq show_follows
  andi.w #0x60,d3
  cmpi.w #0x60,d3
  bne show_follows
  move.w 2(a1),d3
  cmp.w 0xfff376,d3
  bne show_follows
  move.w 0xfff378,d1
  andi.w #0xff,d1
  ori.w #0x8000,d1
show_held:
  moveq #0,d0
  move.b d1,d0
  sub.b 0xfff37b,d0
  ble show_follows
  ext.w d0
  lsl.w #5,d0
  move.w 0xfff27c,d2
  andi.w #31,d2
  sub.w d2,d0
  bra show_class
show_follows:
  moveq #0,d0
show_class:
  moveq #0,d4
  move.w 2(a1),d4
  bsr class
  tst.w d5
  beq show_put
  bsr reach
  move.w d5,d4
  andi.w #0xc0,d4
  cmpi.w #0x40,d4
  bne show_limit
  move.w (a1),d4
  andi.w #2,d4
  beq show_limit
  move.w 0x5a(a1),d4
  ble show_limit
  cmpi.w #0x01b8,0x26(a1)
  blt show_limit
  cmpi.w #60,d4
  ble show_wait
  moveq #60,d4
show_wait:
  move.w d5,d3
  andi.w #0x3f,d3
  lsr.w #1,d3
show_add:
  add.w d3,d2
  subq.w #1,d4
  bne show_add
show_limit:
  move.w #0x01f8,d4
  sub.w 0x26(a1),d4
  bpl show_room
  moveq #0,d4
show_room:
  cmpi.w #56,d4
  ble show_least
  moveq #56,d4
show_least:
  cmp.w d4,d2
  ble show_set
  move.w d4,d2
show_set:
  move.w d2,d4
  lsl.w #8,d4
  or.w d4,d1
  bsr shift
show_put:
  move.w d1,(a0)
show_next:
  addq.l #2,a0
  lea 0x60(a1),a1
  dbra d7,show
  rts

; calls the enemies of the script's next entries whose way in begins now
org japan 0x00068ec0
early:
  clr.w 0xfff376
  tst.w 0xfff228
  bne early_none
  tst.w 0xfff226
  ble early_none
  movea.l 0xfff276,a0
  moveq #15,d7
early_entry:
  move.w (a0),d1
  sub.w 0xfff37a,d1
  ble early_next
  cmpi.w #16,d1
  bgt early_none
  moveq #0,d4
  move.b 5(a0),d4
  bsr class
  tst.w d5
  beq early_next
  move.b 2(a0),d3
  cmpi.b #56,d3
  bcs early_next
  bsr mark
  tst.b (a3)
  bne early_next
  move.w 0xfff376,d4
  beq early_first
  cmp.b 5(a0),d4
  bne early_none
  move.w 0xfff378,d4
  cmp.w (a0),d4
  bne early_none
early_first:
  move.w d1,d0
  lsl.w #5,d0
  move.w 0xfff27c,d2
  andi.w #31,d2
  sub.w d2,d0
  bsr reach
  moveq #0,d3
  move.b 2(a0),d3
  lsl.w #3,d3
  subi.w #0x01f8,d3
  neg.w d3
  cmpi.w #16,d3
  blt early_next
  cmp.w d3,d2
  bgt early_next
  move.l d7,-(sp)
  move.l a0,-(sp)
  move.l a3,-(sp)
  movea.l a0,a6
  movea.l #0,a3
  jsr @spawn
  move.l a3,d1
  movea.l (sp)+,a3
  movea.l (sp)+,a0
  move.l (sp)+,d7
  tst.l d1
  beq early_next
  move.b #1,(a3)
  move.b 5(a0),0xfff377
  move.w (a0),0xfff378
  movea.l d1,a1
  movea.w 0x2a(a1),a1
  lea 0xfff3b0,a2
  move.l #0xffff8818,d2
early_find:
  cmp.l a1,d2
  beq early_found
  addi.l #0x60,d2
  addq.l #2,a2
  bra early_find
early_found:
  move.w (a0),d2
  andi.w #0xff,d2
  ori.w #0x8000,d2
  move.w d2,(a2)
early_next:
  addq.l #8,a0
  dbra d7,early_entry
early_none:
  rts
data
classes:
  dc.b 0x04,0x00,0x00,0x00,0x02,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x00,0x00,0x00,0x00,0x07,0x00,0x02,0x00,0x00,0xff,0x00,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0xff,0x00,0x00,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x06,0x00,0x00,0x00,0x00,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x06,0xff,0xff,0x00,0x03,0x02,0x03,0x00,0x04,0x00,0x04,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x02,0xff,0x00,0x00,0xff,0x04,0xff,0x00,0xff,0x00,0x03,0x00,0x00,0xff,0x00,0x02,0x02,0x00,0x00,0x00,0x00,0x10,0x04,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x02,0x00,0xff,0x00,0x07,0x00,0xff,0xff,0x03,0xff,0xff,0x00,0x00,0x00,0x00,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x00,0xff,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
