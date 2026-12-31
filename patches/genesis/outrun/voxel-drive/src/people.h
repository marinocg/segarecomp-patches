/* People with joints: a few parts made once, tinted and turned for each of them, so that they walk, cheer and fly. They look away from the
 * viewer unless turned. Angles in radians. */
#ifndef VOXEL_DRIVE_PEOPLE_H
#define VOXEL_DRIVE_PEOPLE_H
#include "src/voxel.h"
enum {
  LIMB_THIGH,
  LIMB_SHIN,
  LIMB_FOOT,
  LIMB_PELVIS,
  LIMB_TORSO,
  LIMB_TORSO_W,
  LIMB_ARM,
  LIMB_FOREARM,
  LIMB_HAND,
  LIMB_HEAD,
  LIMB_HAIR,
  LIMB_HAIR_W,
  LIMB_CAP,
  LIMB_STRAW,
  LIMB_GLASSES,
  LIMB_SKIRT,
  LIMB_SWIM_TOP, /* what a bikini covers of the two parts under it */
  LIMB_SWIM_LOW,
  LIMB_HAIR_LONG,
  LIMBS
};
#define PERSON_UNIT 0.82f /* about 66 from the ground to the top of the head */
typedef struct {
  float lean, side, nod, look; /* the body forward and to its right, the head forward and to its right */
  float arm[2][4];             /* left, right: forward, out, the elbow forward and inward */
  float leg[2][3];             /* forward, out, the knee */
} Pose;
enum { SLEEVES_NONE, SLEEVES_SHORT, SLEEVES_LONG };
enum { LEGS_LONG, LEGS_SHORTS, LEGS_SKIRT, LEGS_BARE, LEGS_SWIM };
enum { HEAD_BARE, HEAD_CAP, HEAD_STRAW };
typedef struct {
  uint8_t woman, sleeves, legs, hat, glasses, dark; /* dark: the skin */
  uint32_t shirt, trousers, shoes, hair, cap;       /* 0xRRGGBB */
} Look;
typedef void (*PersonPart)(int limb, const SegaModCanvasInstance *in);
void person_make(int limb); /* into the grid */
void person_draw(SegaModCanvasInstance base, const Look *look, const Pose *pose, int stands, uint32_t id,
                 PersonPart part); /* stands: the lower foot is at the base; otherwise the hips are. 16 ids from id on */
void person_reach(SegaModCanvasInstance base, const Look *look, const Pose *pose, int stands, uint32_t id, PersonPart part,
                  float goal[2][3],
                  float how); /* the same, with the hands on their way (0 to 1) to two places in the scene, as far as the arms go */
Pose pose_mix(const Pose *a, const Pose *b, float t);
Pose pose_walk(float turns); /* a pace with each foot is one turn */
/* frames of reference */
void frame_shift(SegaModCanvasInstance *in, float right, float up, float back);
void frame_nod(SegaModCanvasInstance *in, float a);  /* what hangs down swings forward */
void frame_tip(SegaModCanvasInstance *in, float a);  /* what hangs down swings to the right */
void frame_turn(SegaModCanvasInstance *in, float a); /* the front to the left */
#endif
