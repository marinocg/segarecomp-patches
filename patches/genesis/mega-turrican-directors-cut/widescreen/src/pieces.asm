; Mega Turrican - Director's Cut (World) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding. The cartridge holds the game twice: `_a` is the copy of the two first choices of its
; menu, `_b` the one of SCORE ATTACK.
free world-directors-cut 0x0010f700 0x00000300 0xff

; After a stage, and as soon as GO TO asks for it: bits 4 to 6 of the byte of the cheats are the stage to go to, + 1.
org world-directors-cut 0x0010f700
next_stage_a:
  tst.b 0xffbc70
  bne next_none_a
  moveq #0x00,d0
  move.b 0xffbc6c,d0
  andi.b #0x70,d0
  beq next_own_a
  andi.b #0x0f,0xffbc6c
  lsr.w #4,d0
  subq.w #1,d0
  move.w d0,0xffbf1e
  jmp @stage_begins_a
next_own_a:
  jmp @stage_over_a
next_none_a:
  jmp @demo_over_a

; A new game: the first stage, or the one chosen on the title.
org world-directors-cut 0x0010f750
new_game_a:
  tst.b 0xffbc70
  bne new_done_a
  moveq #0x00,d0
  move.b 0xffbc6c,d0
  andi.b #0x70,d0
  beq new_first_a
  andi.b #0x0f,0xffbc6c
  lsr.w #4,d0
  subq.w #1,d0
new_first_a:
  move.w d0,0xffbf1e
new_done_a:
  rts

; The game's pause begins and ends: bit 7 of the same byte says so.
org world-directors-cut 0x0010f780
pause_begins_a:
  ori.b #0x80,0xffbc6c
  move.w #0x0001,d0
  jmp @sound_effect
org world-directors-cut 0x0010f7a0
pause_ends_a:
  andi.b #0x7f,0xffbc6c
  move.w #0x0001,d0
  jmp @sound_effect
org world-directors-cut 0x0010f7c0
pause_waits_a:
  tst.b 0xffbcfe
  bne pause_cut_a
  jmp @pause_goes_on_a
pause_cut_a:
  andi.b #0x7f,0xffbc6c
  jmp @pause_is_over_a

; A piece of a sprite: d5 and d6 are its column and line, 0x80 at the picture's left and top edges. The view of 2:1 stands up to 128 pixels beside the picture on one side: a piece is kept from there on. The VDP's word holds
; nine bits: what lies 384 pixels and more right of the picture's left edge is drawn by the provider, and no word may be 0x200, for a sprite at 0 would hide others of its line.
org world-directors-cut 0x0010f800
piece_beside_a:
  cmpi.w #0x0001,d5
  blt piece_gone_a
  cmpi.w #0x023f,d5
  bgt piece_gone_a
  cmp.w a5,d6
  blt piece_gone_a
  cmp.w d3,d6
  bgt piece_gone_a
  cmpi.w #0x0200,d5
  bne piece_stays_a
  addq.w #1,d5
piece_stays_a:
  jmp @piece_kept_a
piece_gone_a:
  jmp @piece_left_out_a

; After a stage, and as soon as GO TO asks for it: bits 4 to 6 of the byte of the cheats are the stage to go to, + 1.
org world-directors-cut 0x0010f880
next_stage_b:
  tst.b 0xffbc70
  bne next_none_b
  moveq #0x00,d0
  move.b 0xffbc6c,d0
  andi.b #0x70,d0
  beq next_own_b
  andi.b #0x0f,0xffbc6c
  lsr.w #4,d0
  subq.w #1,d0
  move.w d0,0xffbf1e
  jmp @stage_begins_b
next_own_b:
  jmp @stage_over_b
next_none_b:
  jmp @demo_over_b

; A new game: the first stage, or the one chosen on the title.
org world-directors-cut 0x0010f8d0
new_game_b:
  tst.b 0xffbc70
  bne new_done_b
  moveq #0x00,d0
  move.b 0xffbc6c,d0
  andi.b #0x70,d0
  beq new_first_b
  andi.b #0x0f,0xffbc6c
  lsr.w #4,d0
  subq.w #1,d0
new_first_b:
  move.w d0,0xffbf1e
new_done_b:
  rts

; The game's pause begins and ends: bit 7 of the same byte says so.
org world-directors-cut 0x0010f900
pause_begins_b:
  ori.b #0x80,0xffbc6c
  move.w #0x0001,d0
  jmp @sound_effect
org world-directors-cut 0x0010f920
pause_ends_b:
  andi.b #0x7f,0xffbc6c
  move.w #0x0001,d0
  jmp @sound_effect
org world-directors-cut 0x0010f940
pause_waits_b:
  tst.b 0xffbcfe
  bne pause_cut_b
  jmp @pause_goes_on_b
pause_cut_b:
  andi.b #0x7f,0xffbc6c
  jmp @pause_is_over_b

; A piece of a sprite: d5 and d6 are its column and line, 0x80 at the picture's left and top edges. The view of 2:1 stands up to 128 pixels beside the picture on one side: a piece is kept from there on. The VDP's word holds
; nine bits: what lies 384 pixels and more right of the picture's left edge is drawn by the provider, and no word may be 0x200, for a sprite at 0 would hide others of its line.
org world-directors-cut 0x0010f980
piece_beside_b:
  cmpi.w #0x0001,d5
  blt piece_gone_b
  cmpi.w #0x023f,d5
  bgt piece_gone_b
  cmp.w a5,d6
  blt piece_gone_b
  cmp.w d3,d6
  bgt piece_gone_b
  cmpi.w #0x0200,d5
  bne piece_stays_b
  addq.w #1,d5
piece_stays_b:
  jmp @piece_kept_b
piece_gone_b:
  jmp @piece_left_out_b
