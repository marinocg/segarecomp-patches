/* The road and the land, as slabs: a slab is one stretch of track, and an instance bends it into place, so nothing is uploaded while
 * driving. */
#ifndef VOXEL_DRIVE_WORLD_H
#define VOXEL_DRIVE_WORLD_H
#include "src/voxel.h"
#define ROAD_HALF 208.0f
#define KERB 26.0f
#define SLAB 6        /* its length in the game's units of track */
#define LAND_SLABS 16 /* the relief repeats after so many */
#define FAR_SLABS 4
#define ROAD_SLABS 6
#define LITTER_SLABS 8
#define CROP_SLABS 4
enum { LITTER_BEACH, LITTER_DESERT, LITTER_GRASS, LITTERS };
enum { HILLS_LOW, HILLS_ALPS, HILLS_MESA, HILLS_DUNES, HILLS };
/* kerbs: 0 both, 1 none at the right, 2 none at the left. The marks on the road come in two bands in turn, as the game's do. */
uint32_t road_mesh(int slab, int kerbs);
enum { MARK_LANES, MARK_LINE_A, MARK_LINE_B, MARK_SIDE_A, MARK_SIDE_B, MARKS }; /* white: they take their colour from the instance */
uint32_t mark_mesh(int mark, int slab, int kerbs);
int mark_there(int mark, int slab); /* whether that slab has any of that band */
uint32_t land_mesh(int slab, int left, int shore);
uint32_t far_land_mesh(int slab, int left, int shore);
uint32_t litter_mesh(int kind, int slab, int left);
uint32_t crop_mesh(int slab, int left, int blossom);
uint32_t hills_mesh(int kind);
uint32_t water_mesh(void);                       /* 1 x 1, flat, centred */
uint32_t cube_mesh(void);                        /* 1 x 1 x 1, centred */
uint32_t card_mesh(void);                        /* 1 x 1, faces +z, centred: billboards and screens */
float land_height(float off, int row, int left); /* off: distance from the kerb; a row is half a slab */
int world_step(const SegaModCanvasApi *c);
int world_total(void);
void world_forget(void);

/* The way ahead lies as course.h has laid it, at one scale: 13 of the game's units of width for each of its units of track, at which the
 * speed on the dashboard is the speed of the picture. Nothing on it moves but the car. D = distance ahead of the original eye; the car
 * stands at 371. */
#define AHEAD 72   /* slabs drawn one by one, from the near edge on */
#define BEYOND 176 /* and from there on in fours */
#define BEHIND 46  /* and behind it */
typedef struct {
  float pos, slope, turn, heading; /* the slope and the bend at the car, and which way it points */
} Track;
void track_make(Track *t, float pos); /* the road as it is seen from there */
float track_distance(float z);        /* the game's depth 0 (far) .. 262 (near), and on behind the eye */
float track_x(float z);               /* the middle of the road of the drive, from where that is at the car */
float road_x(float z, int right);     /* of the left or the right one, where there are two */
float track_y(float z);
float track_level(double y); /* a height on the course, as seen from the car */
#endif
