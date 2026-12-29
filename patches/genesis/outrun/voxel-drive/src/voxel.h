/* A small voxel kit for the render.canvas of the segarecomp native SDK: fill a grid, get a mesh with baked corner shading. Nothing in it
 * knows the game. */
#ifndef VOXEL_DRIVE_VOXEL_H
#define VOXEL_DRIVE_VOXEL_H
#include <segarecomp_mod_genesis.h>

/* maths: a package has no C library */
float vx_abs(float a);
float vx_max(float a, float b);
float vx_min(float a, float b);
float vx_clamp(float a, float lo, float hi);
float vx_mix(float a, float b, float t);
float vx_smooth(float lo, float hi, float a);
int vx_floor(float a);
float vx_sin(float a);
float vx_cos(float a);
float vx_exp(float a);
float vx_log(float a); /* of what is above 0 */
float vx_sqrt(float a);
float vx_atan(float a);
uint32_t vx_hash(int a, int b);
float vx_rnd(int a, int b);                      /* 0..1 */
float vx_noise(float x, float y);                /* 0..1 */
float vx_noise_wrap(float x, float y, int wrap); /* repeats in y */

/* colours of the grid; 0 is air. What a colour is made of decides which part of the model it goes to. */
enum {
  K_NONE,
  K_PAINT,
  K_PAINT2,
  K_BLACK,
  K_DGREY,
  K_GREY,
  K_SILVER,
  K_WHITE,
  K_GLASS,
  K_SKIN,
  K_HAIR,
  K_BLOND,
  K_NAVY,
  K_TRUNK,
  K_TRUNK2,
  K_LEAF,
  K_LEAF2,
  K_LEAF3,
  K_COCO,
  K_YELLOW,
  K_ORANGE,
  K_PINK,
  K_BLUE,
  K_CYAN,
  K_RED,
  K_DRED,
  K_WOOD,
  K_WOOD2,
  K_ROOF,
  K_ROOF2,
  K_SAND,
  K_PURPLE,
  K_CREAM,
  K_ROCK,
  K_ROCK2,
  K_ROCK3,
  K_STONE,
  K_STONE2,
  K_STONE3,
  K_BARK,
  K_BARK2,
  K_LEATHER,
  K_LEATHER2,
  K_GREEN,
  K_TAIL,
  K_HEAD,
  K_WINDOW,
  K_SCREEN,
  K_PANE,
  K_DRED2, /* a gap between two panels, painted */
  K_ICE,
  K_MIST,
  K_LEMON,
  K_TOTEM,
  K_MAGENTA,
  K_LILAC,
  K_LILAC2,
  K_LILAC3,
  K_EDGE,
  K_ROSE,
  K_ROSE2,
  K_ROSE3,
  K_ROSE4,
  K_DUNE,
  K_SEA1,
  K_SEA2,
  K_FOAM,
  K_BRUSH0,
  K_BRUSH1,
  K_BRUSH2,
  K_BRUSH3,
  K_BRUSH4,
  K_LEAFY,
  K_SKIN2,
  K_COUNT
};
enum { PART_PLAIN, PART_PAINT, PART_TAIL, PART_HEAD, PART_GLASS, PARTS };
#define LODS 3
#define VX_W 128
#define VX_H 136
#define VX_L 224
extern int vx_sleek; /* set after vx_new: light it as the smooth body that the blocks stand for, without a line at each step */
extern uint8_t vx_grid[VX_L][VX_H][VX_W]; /* [z away][y up][x right] */
extern int vx_w, vx_h, vx_l;
void vx_new(int w, int h, int l);
void vx_put(int x, int y, int z, int c);
int vx_at(int x, int y, int z);
void vx_box(int x0, int y0, int z0, int x1, int y1, int z1, int c);
void vx_limb(float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1, int c); /* round, from joint to joint */
void vx_sign(int x, int y, int z, const char *s, int c);            /* as vx_text, with letters of 16 x 18 */
void vx_text(int x, int y, int z, const char *s, int scale, int c); /* faces the viewer; y = its top row */
void vx_refine(void);                                               /* twice as fine, edges rounded; for grids up to half the size */

/* meshes */
extern SegaModCanvasVertex vx_vertex[];
extern uint32_t vx_index[], vx_vertices, vx_indices;
void vx_begin(void);
void vx_face(const float p[4][3], const float n[3], const float rgb[3], const float shade[4]); /* counter-clockwise from its front */
void vx_block(float x0, float y0, float z0, float x1, float y1, float z1, const float rgb[3],
              unsigned sides);                       /* 1 near, 2 top, 4 left, 8 right, 16 far; near is +z */
int vx_give(const SegaModCanvasApi *c, uint32_t id); /* 1 = the mesh has something in it */
uint32_t vx_emit(const SegaModCanvasApi *c, uint32_t first_id, float unit, int levels,
                 int apart); /* first_id + level * apart + part, of so many parts; bit (level * PARTS + part) set where there is a mesh */
#endif
