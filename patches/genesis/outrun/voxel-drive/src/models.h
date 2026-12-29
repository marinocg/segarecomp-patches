/* Every model of the drive, made of blocks by code. Units are the game's: a lane is about 137 wide, the player's car 84. */
#ifndef VOXEL_DRIVE_MODELS_H
#define VOXEL_DRIVE_MODELS_H
#include "src/voxel.h"
enum {
  M_CAR,
  M_WHEEL,
  M_HAIR0,
  M_HAIR1,
  M_COUPE,
  M_ROADSTER,
  M_BEETLE,
  M_FLATSIX,
  M_TRUCK,
  M_PALM,
  M_PALM2,
  M_PALM3,
  M_BUSH,
  M_FLOWER,
  M_SIGNL,
  M_SIGNR,
  M_BOARD1,
  M_BOARD2,
  M_BOARD3,
  M_SCREEN,
  M_SHACK,
  M_BOAT,
  M_STAND,
  M_START,
  M_CHECK,
  M_FORK,
  M_FAN0,
  M_FAN1,
  M_FAN2,
  M_FAN3,
  M_FLAG,
  M_FLAG2,
  M_CACTUS,
  M_DEAD,
  M_DEAD2,
  M_ROCK,
  M_ROCK2,
  M_STONE,
  M_PILLAR,
  M_BEAM,
  M_MILL,
  M_SAILS,
  M_LAMPPOST,
  M_TENT,
  M_PINE,
  M_GULL0,
  M_GULL1,
  M_BALLOON,
  M_OAK,
  M_BLOSSOM,
  M_BARE,
  M_SCRUB,
  M_DUNE,
  M_CLIFF,
  M_BLUFF,
  M_VINE,
  M_GOAL,
  M_CREW,
  M_MAN,
  M_MAN_SITS,
  M_WOMAN,
  M_WOMAN_SITS,
  M_COUNT
};
#define MODEL_ID 1U
#define WORLD_ID 800U /* the first mesh of world.c */
uint32_t model_id(int m, int level, int part);
int model_has(int m, int level, int part);
int models_step(const SegaModCanvasApi *c);      /* makes the next model; 0 when all are there */
float model_reach(int m, float yaw, float side); /* how far it comes to the right (1) or the left (-1) of its place, turned by so much */
int models_total(void);
void models_forget(void);
#endif
