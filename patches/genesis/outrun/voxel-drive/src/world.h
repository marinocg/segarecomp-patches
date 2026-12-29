/* The road and the land, as slabs: a slab is one stretch of track, and an instance bends it into place, so nothing is uploaded while
 * driving. */
#ifndef VOXEL_DRIVE_WORLD_H
#define VOXEL_DRIVE_WORLD_H
#include "src/voxel.h"
#define ROAD_HALF 208.0f
#define KERB 26.0f
#define SLAB 6        /* its length in the game's units of track */
#define LAND_SLABS 16 /* the relief repeats after so many */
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

/* The course. The game keeps the road ahead as it looks on its screen, line by line; what a player needs to feel is one land that stands
 * still while the car goes through it. So the bend and the slope of every stretch are worked out from the game's tables, kept by the place
 * they belong to, and the road is laid out from them at one scale: 13 of the game's units of width for each of its units of track, at which
 * the speed on the dashboard is the speed of the picture. D = distance ahead of the original eye; the car stands at 371. */
#define AHEAD 62  /* slabs drawn from the near edge on, to the horizon */
#define BEHIND 46 /* and behind it */
#define KNOTS (AHEAD + BEHIND + 4)
typedef struct {
  float x[KNOTS], y[KNOTS], pos, slope, turn; /* one for each end of a slab; the slope and the bend at the car */
  int first, fresh;
} Track;
void course_read(const uint8_t *ram, int pos, int fresh);  /* a step of the game: what its tables say about the road ahead */
float track_make(Track *t, float pos);                     /* the road as it lies from there; returns how far the course has turned */
float track_distance(float z);                             /* the game's depth 0 (far) .. 262 (near), and on behind the eye */
float track_x(const Track *t, float z);                    /* the road's middle, before the camera */
float track_y(const Track *t, float z);
#endif
