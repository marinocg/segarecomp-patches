; Two cameras in the game's one-player mode, both with room for a widescreen picture. The provider keeps `coop`, `rings`, `sleep_x` and `sleep_width` (src/coop.h); while `coop` is 0 the game does what it always did: the hooks
; cost a few tests per frame, none per object.
;   0xffe7f0 coop      the second player has their own camera (at 0xffee20 / 0xffee24, where the split screen has it)
;   0xffe7f2 width     how far right of the loader's left edge (0xfff7da) an object may be; 0x280 in the game
;   0xffe7f4 width80   the same plus 0x80, for the objects that are given more room
;   0xffe7f6 rings     the second player's rings are kept: in the split screen and while `coop`
;   0xffe7f8 view_x, 0xffe7fa view_y   the camera of the second sprite table
;   0xffe7ee shown     what the sprite builder keeps of an object's first word, its flags: 0x7f clears "on the screen", 0xff (second pass) leaves it from the first
;   0xffe7fc sleep_x, 0xffe7fe sleep_width   objects of the level in here stand still: loaded, but far from both cameras (width 0: none)
;   0xffdd00 the second sprite table (as in the split screen)
;   0xffdf80 beside, 0xffdf82 reach, 0xffdf84 places   sprites are built up to `beside` pixels beside the picture (`reach`: its width and twice that) and keep the bits `places` of their column: 64 and the console's nine bits for
;       what the console shows, 128 and eleven bits for the second table, which only the provider reads
;   0xffdf86 surface   how far the water's surface was moved for the second pass
free world-rev00 0x000ebd66 0x0000029a 0x00
free world-rev00 0x000e66e0 0x00000118 0x00
org world-rev00 0x000ebd68
hook_sprites:
  move.l #0x004001c0,0xffdf80
  move.w #0x1ff,0xffdf84
  tst.w 0xffffd8
  bne.s sprites_split
  tst.w 0xffe7f0
  bne.s sprites_two
  move.w #0x7f,0xffe7ee
  jmp @sprites_one
sprites_split:
  jmp @sprites_split_screen
sprites_two:
  lea 0xffac00,a0
  moveq #7,d0
save_lists:
  move.w (a0),-(sp)
  lea 128(a0),a0
  dbra d0,save_lists
  lea 0xffee00,a1
  lea 0xfff712,a2
  jsr pass_two
  move.w (a1),-(sp)
  move.w 4(a1),-(sp)
  move.w 0xf0(a1),-(sp)
  move.w 0xf4(a1),-(sp)
  move.l (a2),-(sp)
  move.w 0x20(a1),d0
  move.w d0,(a1)
  move.w d0,0xf0(a1)
  move.w d0,-0x608(a1)
  move.w 0x24(a1),d0
  move.w d0,4(a1)
  move.w d0,0xf4(a1)
  move.w d0,-0x606(a1)
  move.l 4(a2),(a2)
  move.w #0x7f,0xffe7ee
  jsr @sprites_one
  jsr pass_one
  lea 0xfff800,a0
  lea 0xffdd00,a1
copy_table:
  move.l (a0)+,(a1)+
  move.l (a0)+,(a1)+
  dbra d5,copy_table
  lea 0xffee00,a1
  move.l (sp)+,0xfff712
  move.w (sp)+,0xf4(a1)
  move.w (sp)+,0xf0(a1)
  move.w (sp)+,4(a1)
  move.w (sp)+,(a1)
  lea 0xffaf80,a0
  moveq #7,d0
restore_lists:
  move.w (sp)+,(a0)
  lea -128(a0),a0
  dbra d0,restore_lists
  jmp @sprites_one
org world-rev00 0x000ebe4e
hook_loop:                        ; a0: the first object, d7: how many, less one
  tst.w 0xffffd8
  bne.s loop_all
  tst.w 0xffe7f0
  bne.s loop_two
  jmp @loop_go_on
loop_all:
  jmp @loop_objects
loop_two:
  cmpi.b #6,0xffb024              ; the first player is lost: the game lets only a few objects go on
  bcc.s loop_lost
loop_next:
  move.b (a0),d0
  beq.s loop_step
  move.b 1(a0),d1
  lsl.b #5,d1
  bpl.s loop_run
  move.w 8(a0),d1
  lea 0xffe7fc,a1
  sub.w (a1)+,d1
  cmp.w (a1),d1
  bcs.s loop_step
loop_run:                         ; one object, by the game's own loop
  move.w d7,-(sp)
  moveq #0,d7
  jsr @loop_objects
  move.w (sp)+,d7
  dbra d7,loop_next
  rts
loop_step:
  lea 64(a0),a0
  dbra d7,loop_next
  rts
loop_lost:
  jmp @loop_player_lost
org world-rev00 0x000ebeb2
hook_objects:
  move.w 0xffee00,d1
  tst.w 0xffe7f0
  bne.s objects_two
  cmpi.w #0x280,0xffe7f2          ; the second player has gone: once more as with two cameras, both in one place
  bne.s objects_again
  subi.w #0x80,d1
  jmp @objects_go_on
objects_again:
  move.w d1,d3
  bra.s objects_both
objects_two:
  move.w 0xffee20,d3
objects_both:
  lea 0xfffc00,a2
  andi.w #0xff80,d1
  andi.w #0xff80,d3
  cmp.w d1,d3
  bhs.s ordered
  move.w d1,d4
  move.w d3,d1
  move.w d4,d3
ordered:
  move.w d3,d4
  sub.w d1,d4
  addi.w #0x280,d4
  move.w d4,-0x140e(a2)
  addi.w #0x80,d4
  move.w d4,-0x140c(a2)
  move.w d1,-0x492(a2)
  move.w d1,d5
  subi.w #0x80,d5
  move.w d5,-0x426(a2)
  moveq #0,d2
  move.l -0x490(a2),a0
  move.w d3,d6
  addi.w #0x280,d6
right_on:
  cmp.w (a0),d6
  bls.s right_back
  tst.b 2(a0)
  bpl.s right_plain
  move.b (a2),d2
  addq.b #1,(a2)
right_plain:
  move.l a0,-(sp)
  jsr @load_object
  beq.s right_loaded
  move.l (sp)+,a0
  tst.b 2(a0)
  bpl.s right_done
  subq.b #1,(a2)
  bra.s right_done
right_loaded:
  lea 4(sp),sp
  bra.s right_on
right_back:
  cmp.w -6(a0),d6
  bgt.s right_done
  tst.b -4(a0)
  bpl.s right_step
  subq.b #1,(a2)
right_step:
  subq.w #6,a0
  bra.s right_back
right_done:
  move.l a0,-0x490(a2)
  move.l -0x48c(a2),a0
  move.w d5,d6
  bpl.s left_on
  moveq #0,d6
left_on:
  cmp.w (a0),d6
  bls.s left_back
  tst.b 2(a0)
  bpl.s left_step
  addq.b #1,1(a2)
left_step:
  addq.w #6,a0
  bra.s left_on
left_back:
  cmp.w -6(a0),d6
  bge.s left_done
  subq.w #6,a0
  tst.b 2(a0)
  bpl.s left_plain
  subq.b #1,1(a2)
  move.b 1(a2),d2
left_plain:
  move.l a0,-(sp)
  jsr @load_object
  bne.s left_full
  move.l (sp)+,a0
  bra.s left_back
left_full:
  move.l (sp)+,a0
  tst.b 2(a0)
  bpl.s left_again
  addq.b #1,1(a2)
left_again:
  addq.w #6,a0
left_done:
  move.l a0,-0x48c(a2)
  rts
org world-rev00 0x000e66e0
hook_start:
  lea 0xffe7f2,a1
  move.w #0x280,(a1)+
  move.w #0x300,(a1)+
  move.w 0xffffd8,(a1)
  bne.s start_split
  jmp @objects_one
start_split:
  jmp @objects_start_split
hook_rings_from:                  ; d4: where the second ring window begins, and the flags for it; 128 pixels earlier for a widescreen picture, the split screen's as it was
  move.w 0xffee20,d4
  subq.w #8,d4
  tst.w 0xffe7f0
  beq.s from_done
  subi.w #128,d4
from_done:
  tst.w d4
  rts
hook_rings_to:
  move.w a1,0xfff716
  addi.w #0x150,d4
  tst.w 0xffe7f0
  beq.s to_done
  addi.w #0x100,d4
to_done:
  rts
pass_two:                         ; the second camera's sprites: wider, and the water's surface where that camera looks (it stands 32 pixels apart; a1: the cameras)
  move.l #0x00800240,0xffdf80
  move.w #0x7ff,0xffdf84
  move.w 0x20(a1),d0
  andi.w #0xffe0,d0
  move.w (a1),d1
  andi.w #0xffe0,d1
  sub.w d1,d0
  bra.s surface_by
pass_one:
  move.w #0xff,0xffe7ee
  move.l #0x004001c0,0xffdf80
  move.w #0x1ff,0xffdf84
  move.w 0xffdf86,d0
  neg.w d0
surface_by:
  move.w d0,0xffdf86
  lea 0xffb380,a0
  moveq #1,d1
surface_next:
  cmpi.b #4,(a0)
  bne.s surface_step
  add.w d0,8(a0)
surface_step:
  lea 64(a0),a0
  dbra d1,surface_next
  rts
hook_number:                      ; the number over a player who drowns: on the screen; with two cameras it stays in the level, where both see it in its place
  tst.w 0xffe7f0
  bne.s number_two
  move.b #0x80,1(a0)
  jmp @number_screen
number_two:
  move.b #0x84,1(a0)
  jmp @number_level
