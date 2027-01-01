/* The title and the choice of the music: their models, made of blocks by code. */
#ifndef VOXEL_DRIVE_FRONT_H
#define VOXEL_DRIVE_FRONT_H
enum {
  FRONT_BADGE_L,
  FRONT_BADGE_R,
  FRONT_OUT,
  FRONT_RUN,
  FRONT_DIALS,
  FRONT_RADIO,
  FRONT_GLOVES,
  FRONT_PANEL,
  FRONT_WHEEL,
  FRONT_HAND,
  FRONT_KNOB,
  FRONT_LETTERS
};
#define FRONT_GLYPHS 23
#define FRONT_MODELS (FRONT_LETTERS + FRONT_GLYPHS)
#define LETTER_STEP 18.0f /* from letter to letter, in blocks */
float front_make(int k);  /* into the grid; how large a block is */
int front_letter(char c); /* its model, or -1: '~' is a note, '>' an arrow */
#endif
