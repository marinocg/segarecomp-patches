/* Fifteen skies, one for each stage: a painted panorama around the viewer, one square of colour every sixth of a degree. */
#ifndef VOXEL_DRIVE_SKY_H
#define VOXEL_DRIVE_SKY_H
#include "src/voxel.h"
#define SKY_W 2048
#define SKY_H 384
#define SKY_FOOT 48 /* so many rows lie below the horizon */
#define SKY_STAGES 15
#define SKY_MESH 1024U
#define SKY_TEXTURE 32U                                       /* + the stage's number */
int sky_ready(const SegaModCanvasApi *c, int stage);          /* the panorama is there; otherwise ask sky_step for it */
int sky_step(const SegaModCanvasApi *c, int stage, int rows); /* paints so many rows more; 1 = done */
void sky_forget(void);
uint32_t sky_haze(int stage);                         /* 0xRRGGBB just above the horizon: what the distance fades to */
int sky_dome(const SegaModCanvasApi *c, uint32_t id); /* the mesh it is on, of radius 1 */
#endif
