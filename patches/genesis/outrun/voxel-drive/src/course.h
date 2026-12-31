/* The course, known before it is seen. The game reads each stage from lists in its cartridge: where the road bends and climbs, where a second
 * road joins, where it forks, and what stands beside it. This module reads the same lists from the player's cartridge while the game runs, and
 * lays the way out once, in one place: so nothing has to be guessed from the picture, nothing appears late and nothing moves but the car.
 * A place on it is counted in the game's units of track from where the drive began; a slab is SLAB of them. */
#ifndef VOXEL_DRIVE_COURSE_H
#define VOXEL_DRIVE_COURSE_H
#include "src/voxel.h"
#include "src/world.h"
#define COURSE_FROM 0xD000U /* the lists in the cartridge */
#define COURSE_BYTES 0x2900U
#define COURSE_AHEAD 5600 /* so far ahead it is laid out: a stretch of sea is known to its end before it comes into view */
typedef struct {
  double x, turned, y, wide, apart_by; /* the way of the drive: sideways and which way it points; its height; and to the other road */
  float slope, calm;    /* calm: 1 = hills as they come, less near the sea */
  float open[2];        /* the land where another road has gone away: 0 = there still, 1 = long gone */
  float rise[2];        /* the land beside it: 0 = flat, as the shore is, 1 = as high as it gets */
  int at;               /* which slab this is */
  int8_t side, two;     /* the drive is on the left (0) or the right (1) of two roads */
  uint8_t wet[2], fork; /* the sea at the left, at the right */
  uint8_t stage, stage_before, since; /* as the game numbers them; and for how many slabs it has been this one */
} CourseSlab;
typedef struct {
  int at;       /* its place */
  int16_t off;  /* from the edge of the road, as the game counts it */
  uint16_t def; /* what: the row of the game's table of pictures */
  uint16_t fl;  /* as the game's own things have it: 0x2000 left, 0x1000 right */
  uint16_t nth; /* of a row of the same kind at that side: 0 = its first */
  uint32_t id;
} CourseThing;
int course_load(const SegaModHost *host);                    /* a part a frame; 1 = all is there */
int course_goal(const uint8_t *ram, int at, int raw); /* whether the car is past the last fork, on the way to the goal */
int course_follow(const uint8_t *ram, int at, int raw);      /* a step of the game; 0 = lost, begin with course_find */
int course_find(const uint8_t *ram, int raw, int must);      /* where on the course the game is: the place; < 0 = nowhere, then the road is straight */
const CourseSlab *course_slab(int slab);                     /* NULL = not laid out */
const CourseThing *course_thing(int from, int to, int *at);  /* the next one between two places; *at begins at 0 */
float course_sea(int at, float fallback);                    /* the height of the sea that is near */
#endif
