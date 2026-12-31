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
  cmp.w d0,d7
  bcs list_end
  move.w 6(a6),d1
  andi.w #0x3000,d1
  cmpi.w #0x3000,d1
  beq list_skip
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
; an entry whose moment has come: people and things have been made already
org usa 0x00024a80
entry:
  move.w 6(a0),d0
  tst.l 0xffb120
  beq entry_go
  andi.w #0x3000,d0
  cmpi.w #0x3000,d0
  bne entry_none
  move.w 6(a0),d0
entry_go:
  lsr.w #8,d0
  jmp @run_entry
entry_none:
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
