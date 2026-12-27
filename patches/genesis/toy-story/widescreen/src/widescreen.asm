; Toy Story (Genesis, USA) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; hook_line is the horizontal interrupt. The game's own first instructions push an address from work memory and return to it; hook_line reads the same word and goes to the routine by name.
; hook_awake says whether a thing of the level is awake. The game compares the camera with the thing's own limits; here they are 64 pixels wider on each side, and 128 behind the camera at the right end of a level, where
; the picture stands at the right end of the view. Things far from each other share a place in video memory for their patterns: a thing is awake early only while no other thing that is awake has the same place.
; hook_build, hook_reach_large and hook_reach_small widen the window of the sprite list in the same way; it stays inside VDP x 1..511, so that no sprite comes around or masks a line.
; hook_player keeps the player's own sprites where they were, because they count from the narrow window.
; hook_sides_small and hook_sides_large load the patterns of the side faces that posts, shelves and boxes show in perspective. Two lists (8 bytes a face: the x in the level, the place in video memory, the patterns) name
; the faces whose left and whose right side is seen. The faces are loaded further out than the game does, as far as the view shows; many of them share a place in video memory, and there one inside the game's own window goes first.
; A step is kept with 4 added to it: the game's list starts with zeros, which would tell that step 0 is loaded.
; hook_dog and hook_bite: the dog of ROLLER BOB is drawn only from its shoulders on, and the game keeps the flat end at the left edge of its picture. The provider writes how far the wide view reaches beyond that edge to
; the word at 30(a4), which the level's own block does not use; the dog runs that much further left, and so does the line at which it bites.
; hook_done lets GO TO leave a level without the count of its stars.
free usa 0x003fd010 0x00000800 0xff
org usa 0x003fd010
hook_line:
  cmpi.w #0x23a4,0xff0406
  beq line_scroll
  cmpi.w #0x23ae,0xff0406
  beq line_none
  cmpi.w #0x51a8,0xff0406
  beq line_story_b
  cmpi.w #0x51ac,0xff0406
  beq line_story_c
  cmpi.w #0x51b4,0xff0406
  beq line_story_d
  cmpi.w #0x518e,0xff0406
  beq line_story_a
  cmpi.w #0xa964,0xff0406
  beq line_maze
  cmpi.w #0xd958,0xff0406
  beq line_road
line_none:
  jmp @line_end
line_scroll:
  jmp @line_scroll_body
line_story_a:
  jmp @line_story_a_body
line_story_b:
  jmp @line_story_b_body
line_story_c:
  jmp @line_story_c_body
line_story_d:
  jmp @line_story_d_body
line_maze:
  jmp @line_maze_body
line_road:
  jmp @line_road_body
; a0 = a thing (48 of 0x30 bytes from 0xff24f2): 0x10/0x12 the camera's x limits, 0x14/0x16 its y limits, bit 6 of byte 4 = asleep, the low 11 bits of word 6 = its patterns; returns d0 = 0 when it is awake
org usa 0x003fd0c0
hook_awake:
  move.w 0xff05b6,d1
  cmp.w 20(a0),d1
  blt asleep
  cmp.w 22(a0),d1
  bgt asleep
  move.w 0xff05b4,d0
  move.w 18(a0),d2
  cmp.w d2,d0
  bgt beyond
  move.w 16(a0),d2
  cmp.w d2,d0
  blt before
  moveq #0,d0
  rts
beyond:
  subi.w #64,d0
  cmp.w d2,d0
  ble alone
  move.w 0xff05f0,d1
  sub.w 0xff05b4,d1
  cmpi.w #64,d1
  bgt asleep
  subi.w #64,d0
  cmp.w d2,d0
  ble alone
asleep:
  moveq #1,d0
  rts
before:
  addi.w #64,d0
  cmp.w d2,d0
  blt asleep
alone:
  move.w 6(a0),d0
  andi.w #0x07ff,d0
  beq awake
  move.l a1,-(sp)
  move.l d3,-(sp)
  move.l a0,d3
  lea 0xff24f2,a1
  moveq #47,d2
alone_next:
  move.l a1,d1
  cmp.w d3,d1
  beq alone_skip
  move.w (a1),d1
  beq alone_skip
  move.w 4(a1),d1
  andi.w #0x4000,d1
  bne alone_skip
  move.w 6(a1),d1
  andi.w #0x07ff,d1
  cmp.w d0,d1
  beq shared
alone_skip:
  lea 48(a1),a1
  dbra d2,alone_next
  move.l (sp)+,d3
  move.l (sp)+,a1
awake:
  moveq #0,d0
  rts
shared:
  move.l (sp)+,d3
  move.l (sp)+,a1
  moveq #1,d0
  rts
org usa 0x003fd1a0
hook_build:
  move.l a2,-(sp)
  jsr @build
  move.l (sp)+,a2
  rts
; d4 = the camera less the reach on the left, a4 = the width of the window, d6 = what makes a VDP x of the rest; d5, a5 and a2 the same for y
org usa 0x003fd1b0
hook_reach_large:
  move.w 0xff05b6,d5
  subi.w #32,d5
  lea 0x00000100,a5
  lea 0x00000060,a2
  bra reach
org usa 0x003fd1d0
hook_reach_small:
  move.w 0xff05b6,d5
  subi.w #24,d5
  lea 0x000000f8,a5
  lea 0x00000068,a2
reach:
  move.w 0xff05b4,d4
  move.w 0xff05f0,d6
  sub.w d4,d6
  cmpi.w #64,d6
  ble reach_end
  subi.w #96,d4
  lea 0x000001df,a4
  moveq #32,d6
  rts
reach_end:
  subi.w #127,d4
  lea 0x000001fe,a4
  moveq #1,d6
  rts
org usa 0x003fd220
hook_player:
  move.w 0xff0686,d0
  sub.w 0xff05b4,d0
  addi.w #32,d0
  move.w 0xff068a,d1
  sub.w 0xff05b6,d1
  addi.w #32,d1
  rts
org usa 0x003fd250
hook_done:
  move.w 0xff049a,d0
  andi.w #0xff00,d0
  cmpi.w #0x4000,d0
  bne count
  clr.b 0xff049a
  rts
count:
  jmp @count_stars
; a0 = the step each face shows now, a1 and a2 = the two lists, d6 = the size of a large face
org usa 0x003fd280
hook_sides_small:
  move.l a4,-(sp)
  move.l a5,-(sp)
  movea.w #0,a5
  bra sides
org usa 0x003fd290
hook_sides_large:
  move.l a4,-(sp)
  move.l a5,-(sp)
  movea.w #1,a5
sides:
  move.l d4,-(sp)
  bsr side_shift
  movea.l a1,a4
  moveq #0,d5
  bsr side_list
  movea.l a2,a1
  moveq #1,d5
  bsr side_list
  move.l (sp)+,d4
  movea.l (sp)+,a5
  movea.l (sp)+,a4
  rts
; d4 = how far the view stands from the middle: the picture has up to 128 columns on its right at the left end of a level, and on its left at the right end
side_shift:
  move.w 0xff05ec,d4
  sub.w 0xff05b4,d4
  addi.w #64,d4
  bgt side_shifted
  move.w 0xff05b4,d4
  sub.w 0xff05f0,d4
  addi.w #64,d4
  bgt side_shift_left
  moveq #0,d4
side_shifted:
  rts
side_shift_left:
  neg.w d4
  rts
side_list:
  move.w (a1)+,d7
side_next:
  move.w (a1),d1
  sub.w 0xff05b4,d1
  cmpi.w #-40,d1
  blt side_left
  cmpi.w #0x0158,d1
  blt side_show
  sub.w d4,d1
  cmpi.w #0x01a8,d1
  bge side_out
  bra side_early
side_left:
  sub.w d4,d1
  cmpi.w #-104,d1
  blt side_out
side_early:
  bsr side_taken
  tst.w d0
  beq side_show
side_out:
  move.w #1,(a0)+
  bra side_done
side_show:
  move.w (a1),d1
  sub.w 0xff05b4,d1
  move.w a5,d0
  bne side_show_large
  tst.w d5
  bne side_right_small
  neg.w d1
  addi.w #0x0140,d1
side_right_small:
  addi.w #0x0020,d1
  bpl side_small_from
  moveq #0,d1
side_small_from:
  cmpi.w #0x00c0,d1
  ble side_small_to
  move.w #0x00c0,d1
side_small_to:
  andi.w #0xfff0,d1
  addq.w #4,d1
  cmp.w (a0),d1
  beq side_same
  move.w d1,(a0)
  subq.w #4,d1
  ext.l d1
  lsl.w #3,d1
  move.w #0x0040,d0
  bra side_load
side_show_large:
  tst.w d5
  bne side_right_large
  neg.w d1
  addi.w #0x0140,d1
side_right_large:
  addi.w #0x0018,d1
  bpl side_large_from
  moveq #0,d1
side_large_from:
  cmpi.w #0x00b0,d1
  ble side_large_to
  move.w #0x00b0,d1
side_large_to:
  andi.w #0xfff8,d1
  addq.w #4,d1
  cmp.w (a0),d1
  beq side_same
  move.w d1,(a0)
  subq.w #4,d1
  ext.l d1
  lsl.w #5,d1
  move.w d6,d0
side_load:
  add.l 4(a1),d1
  move.w 2(a1),d2
  moveq #0,d3
  move.l d4,-(sp)
  move.l d6,-(sp)
  jsr @send_patterns
  move.l (sp)+,d6
  move.l (sp)+,d4
side_same:
  addq.l #2,a0
side_done:
  addq.l #8,a1
  dbra d7,side_next
  rts
; d0 = 1 when another face wants the place of the face at a1 and goes first
side_taken:
  move.w 2(a1),d2
  movea.l a4,a3
  bsr side_scan
  tst.w d0
  bne side_told
  movea.l a2,a3
  bsr side_scan
side_told:
  rts
side_scan:
  move.w (a3)+,d3
side_scan_next:
  move.w 2(a3),d0
  cmp.w d0,d2
  bne side_scan_skip
  move.w (a3),d1
  sub.w 0xff05b4,d1
  move.w d1,d0
  sub.w d4,d0
  cmpi.w #0x01a8,d0
  bge side_free
  cmpi.w #-104,d0
  blt side_scan_skip
  cmpi.w #-40,d1
  blt side_scan_early
  cmpi.w #0x0158,d1
  blt side_wanted
side_scan_early:
  move.l a3,d0
  move.l a1,d1
  cmp.l d1,d0
  bcs side_wanted
side_scan_skip:
  addq.l #8,a3
  dbra d3,side_scan_next
side_free:
  moveq #0,d0
  rts
side_wanted:
  moveq #1,d0
  rts
; a4 = the block of the level: 6 = how far the dog's nose is in the picture, 30 = the reach of the view on the left
org usa 0x003fd7a0
hook_dog:
  move.w 0xff05b4,d5
  add.w 6(a4),d5
  sub.w 30(a4),d5
  rts
org usa 0x003fd7c0
hook_bite:
  move.w 0xff0686,d0
  sub.w 0xff05b4,d0
  add.w 30(a4),d0
  rts
