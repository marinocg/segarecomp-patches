; Sunset Riders (Genesis, USA) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
free usa 0x000248f8 0x00000700 0xff
; A column of a plane, and of the floor the game keeps with it, is drawn 384 pixels right of the camera, no longer 320: the plane is a ring of 512 pixels, and a view of 2:1 finds its 96 pixels at both sides, and who is
; made beside it finds the floor. Behind the last column of a stage nothing is drawn: there
; the view stands left of the camera, and the ring still holds what is left of the picture.
org usa 0x00024900
ahead:
  addi.w #0x0180,d7
  move.w 0xffb088,d6
  cmpi.w #0x0002,d6
  beq ahead_ride
  cmpi.w #0x0005,d6
  beq ahead_ride
  cmpi.w #0x0008,d6
  beq ahead_ride
  cmpi.w #0x0003,d6
  beq ahead_train
  cmpi.w #0x0004,d6
  beq ahead_train
  cmpi.w #0x0c00,d7
  bcs ahead_draw
  rts
ahead_train:
  cmpi.w #0x0800,d7
  bcs ahead_draw
  rts
ahead_ride:
  cmpi.w #0x1400,d7
  bcs ahead_draw
  rts
ahead_draw:
  move.w d7,d6
  jmp @draw_column
; The list of a stage makes people and things when the picture's right edge, camera + 256, has come to them: they stood 16 pixels beside the picture, where a wide view sees them come from nothing. Now they are made 96 pixels
; earlier, at the same place of the stage. The other entries of the list (music, scrolling, the boss) keep their moment. 0xffb120: the next entry to look at for people and things, 0 before a stage's first frame (the game
; only clears this memory).
org usa 0x00024980
new_list:
  clr.l 0xffb120
  jmp @load_list
org usa 0x000249a0
read_list:
  jsr @run_list
  move.w 0xffb184,d7
  addi.w #0x0160,d7
  moveq #0,d4
  movea.l 0xffb120,a6
  tst.l 0xffb120
  bne list_next
  movea.l 0xffb09c,a6
  moveq #1,d4
list_next:
  move.w (a6),d0
  cmpi.w #0xffff,d0
  beq list_end
  andi.w #0x3fff,d0
  move.l a6,d6
  jsr moment
  tst.w d1
  bmi list_skip
  move.w d7,d2
  sub.w d1,d2
  cmp.w d0,d2
  bcs list_end
  move.w d0,d5
  sub.w d7,d0
  addi.w #0x01f0,d0
  tst.w d4
  bne list_place
  cmpi.w #0x01e0,d0
  bcc list_place
  move.w #0x01f0,d0
list_place:
  move.w d0,0xffbb40
  move.l a6,-(sp)
  move.w d4,-(sp)
  move.w d5,-(sp)
  move.w d7,-(sp)
  movea.l a6,a0
  move.w 6(a0),d0
  lsr.w #8,d0
  jsr @run_entry
  move.w (sp)+,d7
  move.w (sp)+,d5
  move.w (sp)+,d4
  movea.l (sp)+,a6
  tst.w d0
  beq list_skip
  move.w 6(a6),d1
  andi.w #0x3000,d1
  cmpi.w #0x3000,d1
  beq list_skip
  subi.w #0x0060,d7
  cmp.w d5,d7
  bcs list_end
  addi.w #0x0060,d7
list_skip:
  addq.l #8,a6
  bra list_next
list_end:
  move.l a6,0xffb120
  rts
; Who is made beside the view falls to the floor at once, and the game looks for it in one column without an end. A rider from the left now begins at another place of the stage, which may be the gap between two waggons: after
; the 512 pixels of a column the next one, 8 pixels nearer to the picture, is looked at. a1 = who falls.
org usa 0x00024ac0
find_floor:
  move.l d5,-(sp)
floor_column:
  moveq #0x7f,d5
floor_step:
  jsr @floor_here
  beq floor_found
  dbra d5,floor_step
  subi.w #0x0200,0x0a(a1)
  cmpi.w #0x0100,6(a1)
  bcs floor_right
  subq.w #8,6(a1)
  bra floor_column
floor_right:
  addq.w #8,6(a1)
  bra floor_column
floor_found:
  move.l (sp)+,d5
  jmp @floor_done
; When an entry of the list is made (d6 = its address): d1 = 0, early; 0x60, when the picture's edge comes to it, but beside the view all the same; -1, by the game itself. The list also loads the pictures of the next people, over those of
; people who have been left behind: where the next come soon after, the pictures come early as well, or they would be shown with the wrong ones. Where the scroll stops for the cattle of the first stage, and once on the train, the old pictures
; are needed until the moment of the list, and the next people wait for it.
org usa 0x00024b60
moment:
  move.l d0,-(sp)
  move.l a0,-(sp)
  movea.l d6,a0
  move.w 6(a0),d1
  andi.w #0x3000,d1
  cmpi.w #0x3000,d1
  beq moment_picture
  lea late_table,a0
  move.w #0x0060,d1
  bsr in_table
  beq moment_done
  moveq #0,d1
  bra moment_done
moment_picture:
  lea early_table,a0
  moveq #0,d1
  bsr in_table
  beq moment_done
  moveq #-1,d1
moment_done:
  movea.l (sp)+,a0
  move.l (sp)+,d0
  rts
; Z set: d6 is in a range of the table
in_table:
  move.l (a0)+,d0
  beq table_none
  cmp.l d0,d6
  bcs table_next
  cmp.l (a0),d6
  bcs table_found
table_next:
  addq.l #4,a0
  bra in_table
table_none:
  moveq #1,d0
  rts
table_found:
  moveq #0,d0
  rts
data
early_table:
  dc.l 0x0001f5e6,0x0001f5ee
  dc.l 0x0001f5f6,0x0001f62e
  dc.l 0x0001fac8,0x0001fad8
  dc.l 0x000200ae,0x000200ce
  dc.l 0x000203aa,0x000203ba
  dc.l 0x00020584,0x0002058c
  dc.l 0x000207d0,0x000207d8
  dc.l 0x00020800,0x00020828
  dc.l 0x000208f8,0x00020900
  dc.l 0x00020908,0x00020930
  dc.l 0
late_table:
  dc.l 0x0001f6f6,0x0001f74e
  dc.l 0x0001f826,0x0001f8a6
  dc.l 0x0001fe34,0x0001fe3c
  dc.l 0
; The game itself loads new pictures (0x3d, and 0x3f before the cattle): who has been left behind and is more than 32 pixels left of the picture would have been gone in the original by now, and would be shown with the new ones.
org usa 0x00024c80
left_behind:
  move.l a0,-(sp)
  move.l a1,-(sp)
  lea 0xffd100,a1
left_next:
  tst.w (a1)
  beq left_step
  cmpi.w #0x0060,6(a1)
  bcc left_step
  move.l a1,-(sp)
  jsr @remove
  movea.l (sp)+,a1
left_step:
  lea 0x80(a1),a1
  move.l a1,d1
  cmpi.l #0xffdb00,d1
  bcs left_next
  movea.l (sp)+,a1
  movea.l (sp)+,a0
  rts
; an entry whose moment has come: people, things and the pictures that come early have been made already
org usa 0x00024d00
entry:
  move.w 6(a0),d0
  tst.l 0xffb120
  beq entry_go
  move.l d1,-(sp)
  move.l d6,-(sp)
  move.l a0,d6
  jsr moment
  move.l (sp)+,d6
  tst.w d1
  bpl entry_none
  move.l (sp)+,d1
  move.w d0,-(sp)
  andi.w #0x3d00,d0
  cmpi.w #0x3d00,d0
  bne entry_run
  jsr left_behind
entry_run:
  move.w (sp)+,d0
entry_go:
  lsr.w #8,d0
  jmp @run_entry
entry_none:
  move.l (sp)+,d1
  rts
; who has been hit (the mark in 0x2a). Nobody is, further than 12 pixels beside a view of 16:9: the shots fly on in a wider view, and people would die there before they are seen. The game's own limit is 12 pixels beside
; its picture as well, where its shots end. a1 = who; what the game does after d0 is its own.
org usa 0x00024d80
hit_mark:
  move.w 6(a1),d0
  subi.w #0x002d,d0
  cmpi.w #0x01a6,d0
  bcc hit_none
  move.b 0x2a(a1),d1
  moveq #3,d0
  jmp @hit_who
hit_none:
  jmp @hit_nobody
