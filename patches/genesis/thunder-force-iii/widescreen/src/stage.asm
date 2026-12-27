; Thunder Force III (Genesis, USA): the guest code of the widescreen package, in the image's own free space.
;
; Work RAM that the game never uses (0xFFF366..0xFFF3FF) holds:
;   F376 the class of the enemies that were called early in this frame, F378 their step
;   F380 go to a stage, F382 which one, F384 the stages that then count as done
;   F386 paused, F388 the title runs, F38A a stage runs, F38C all weapons
;   F390 32 bytes: the script's next entries that were called early already
;   F3B0 40 words, one an enemy: bit 15 it waits for its step, bit 14 its step has come, bits 8-13 how far right of its place it is shown, low byte its step
free usa 0x00044600 0x00000a00 0xff

; ---- what the game did in work RAM
org usa 0x00044600
vertical:
  cmpi.w #0x5f56,0xfff1e0
  beq vertical_text
  cmpi.w #0x0240,0xfff1e0
  beq vertical_title
  jmp @no_frame
vertical_text:
  jmp @text_frame
vertical_title:
  jmp @title_frame
org usa 0x00044640
dma_stage:
  move.w 0xfff1fa,(a1)
  rts
org usa 0x00044650
dma_title:
  move.w 0xff8b02,(a6)
  rts
org usa 0x00044670
after_text:
  move.l a0,16(sp)
  move.l (sp)+,d0
  move.l (sp)+,d1
  movea.l (sp)+,a0
  movea.l (sp)+,a1
  move.l (sp),(sp)
  rts
org usa 0x00044690
after_place:
  move.l a0,4(sp)
  movea.l (sp)+,a0
  move.l (sp),(sp)
  rts
org usa 0x000446a0
after_colour:
  move.l a0,8(sp)
  move.l (sp)+,d0
  movea.l (sp)+,a0
  move.l (sp),(sp)
  rts

; ---- the title, the choice of a stage, the pause
org usa 0x000446b0
title:
  move.w #1,0xfff388
  clr.w 0xfff38a
  jsr @title_part
  tst.l d0
  bne title_left
  clr.w 0xfff380
title_left:
  clr.w 0xfff388
  rts
org usa 0x000446e0
select:
  clr.w 0xfff2a0
  tst.w 0xfff380
  bne select_none
  jmp @stage_select
select_none:
  jmp @new_game
org usa 0x00044700
enter_stage:
  clr.w 0xfff35e
  clr.w 0xfff38a
  tst.w 0xfff380
  beq enter_forget
  move.w 0xfff382,0xfff2a0
  move.w 0xfff384,0xfff2a2
  clr.w 0xfff380
enter_forget:
  lea 0xfff390,a0
  moveq #27,d0
enter_clear:
  clr.l (a0)+
  dbra d0,enter_clear
  jmp @play_stage
org usa 0x00044750
left_stage:
  clr.w 0xfff38a
  tst.w 0xfff380
  bne left_go
  move.l 0xfff2a4,0xfff2b0
  jmp @left_next
left_go:
  jmp @next_stage
org usa 0x00044780
frame:
  jsr @wait_frame
  tst.w 0xfff380
  beq frame_plays
  moveq #0,d0
  moveq #1,d2
  rts
frame_plays:
  move.w #1,0xfff38a
  tst.w 0xfff38c
  beq frame_done
  cmpi.w #2,0xffa802
  beq frame_done
  move.w 0xfff2bc,d0
  andi.w #0x001f,d0
  cmpi.w #0x001f,d0
  beq frame_done
  ori.w #0x001f,0xfff2bc
  move.l d2,-(sp)
  jsr @draw_weapons
  move.l (sp)+,d2
frame_done:
  tst.w d2
  rts
org usa 0x000447e0
paused:
  move.w #1,0xfff386
  jsr @pause_loop
  clr.w 0xfff386
  jmp @sound_on

; ---- enemies come in from the end of the wide view
; The script calls an enemy at the right end of the picture (x 448) when the stage has reached a step. An enemy whose way in is known is called a little earlier, does its first frame, sleeps (the game's own bit 6)
; until its step has come, and is shown on its way in meanwhile: from its own frame on everything is as it was.
org usa 0x00044800
due:
  move.l d2,-(sp)
  move.l a0,-(sp)
  bsr mark
  tst.b (a3)
  beq due_now
  clr.b (a3)
  bra due_done
due_now:
  jsr @spawn
due_done:
  movea.l (sp)+,a0
  move.l (sp)+,d2
  rts
; a3 = the mark of the script entry a0
mark:
  move.l a0,d0
  lsr.l #3,d0
  andi.l #31,d0
  addi.l #0xfff390,d0
  movea.l d0,a3
  rts
; d5 = the class byte of class d4: 0 not known, 0xff goes with the stage, else bit 6 a formation, low bits its speed in half pixels a frame
class:
  moveq #0,d5
  subq.w #7,d4
  bcs class_done
  cmpi.w #147,d4
  bcc class_done
  andi.l #0xff,d4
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
  move.w 0xfff16e,d6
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

org usa 0x00044910
enemies:
  lea 0xfff3b0,a0
  movea.l #0xffb100,a1
  moveq #39,d7
back:
  move.w (a0),d1
  beq back_next
  tst.w (a1)
  beq back_free
  cmpi.w #8,2(a1)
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
  move.w 0xfff16a,d2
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
  movea.l #0xffb100,a1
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
  sub.b 0xfff16b,d0
  ble show_follows
  ext.w d0
  lsl.w #5,d0
  move.w 0xfff176,d2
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
  jsr @bullets_move
  rts

; calls the enemies of the script's next entries whose way in begins now
org usa 0x00044ab0
early:
  clr.w 0xfff376
  tst.w 0xfff170
  bne early_none
  tst.w 0xfff16e
  ble early_none
  movea.l 0xfff10a,a0
  moveq #15,d7
early_entry:
  move.w (a0),d1
  sub.w 0xfff16a,d1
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
  move.w 0xfff176,d2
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
  move.l #0xffffb100,d2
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
  dc.b 0xff,0x00,0xff,0xff,0x00,0x44,0xff,0x00,0x07,0x00,0x00,0xff,0xff,0x00,0x00,0xff
  dc.b 0x00,0x00,0x00,0xff,0x00,0x08,0x07,0x00,0xff,0x04,0x00,0xff,0xff,0x00,0x00,0x00
  dc.b 0xff,0x00,0x00,0x00,0xff,0x00,0x00,0x04,0xff,0x00,0x00,0xff,0xff,0x00,0xff,0xff
  dc.b 0x03,0xff,0xff,0x00,0x00,0xff,0x00,0x00,0xff,0x00,0x03,0xff,0x00,0x00,0x00,0x00
  dc.b 0x03,0xff,0xff,0x00,0x00,0x00,0x00,0xff,0x00,0xff,0x44,0x00,0xff,0x04,0x00,0xff
  dc.b 0x44,0xff,0xff,0xff,0x00,0xff,0x00,0xff,0x00,0x00,0x00,0x0c,0x00,0xff,0x00,0x0c
  dc.b 0x44,0x07,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
  dc.b 0x00,0x00,0x00,0x00
