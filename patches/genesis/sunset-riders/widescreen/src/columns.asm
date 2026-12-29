; Sunset Riders (Genesis, USA) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
free usa 0x000248f8 0x00000700 0xff
; A column of a plane is drawn 352 pixels right of the camera, no longer 320: the plane is a ring of 512 pixels, and a view of 2:1 finds its 96 pixels at both sides. Behind the last column of a stage nothing is drawn: there
; the view stands left of the camera, and the ring still holds what is left of the picture.
org usa 0x00024900
ahead:
  addi.w #0x0160,d7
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
