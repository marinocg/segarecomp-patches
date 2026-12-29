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

/* the course as the game holds it, smoothed; everything in the game's units, D = distance ahead of the original eye */
typedef struct {
  float bend[64], rise[64], tilt;
  int fresh;
} Track; /* knots SLAB apart, 0 = nearest */
void track_read(Track *t, const uint8_t *ram);
void track_blend(Track *t, const Track *a, const Track *b, float part);
float track_distance(float z);          /* the game's depth 0 (far) .. 262 (near), and on behind the eye */
float track_x(const Track *t, float z); /* the road's middle, before the camera */
float track_y(const Track *t, float z);
#endif
