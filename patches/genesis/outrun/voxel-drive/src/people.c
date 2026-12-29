#include "src/people.h"

/* ---- frames of reference ---- */
void frame_shift(SegaModCanvasInstance *in, float right, float up, float back) {
  float *m = in->transform;
  int i;
  for (i = 0; i < 3; ++i) m[4 * i + 3] += m[4 * i] * right + m[4 * i + 1] * up + m[4 * i + 2] * back;
}
static void mix_axes(float *m, int a, int b, float angle) { /* a = a cos + b sin, b = b cos - a sin */
  const float c = vx_cos(angle), s = vx_sin(angle);
  int i;
  for (i = 0; i < 3; ++i) {
    const float p = m[4 * i + a], q = m[4 * i + b];
    m[4 * i + a] = p * c + q * s;
    m[4 * i + b] = q * c - p * s;
  }
}
void frame_nod(SegaModCanvasInstance *in, float a) { mix_axes(in->transform, 1, 2, a); }
void frame_tip(SegaModCanvasInstance *in, float a) { mix_axes(in->transform, 0, 1, a); }
void frame_turn(SegaModCanvasInstance *in, float a) { mix_axes(in->transform, 2, 0, a); }

/* ---- the parts ---- */
typedef struct {
  uint8_t w, h, l;
  float x, y, z; /* where it is joined to the part before */
} Joint;
#define THIGH 17.0f
#define SHIN 16.0f
#define ANKLE 4.0f
#define ARM 11.0f
#define FOREARM 10.0f
static const Joint JOINT[LIMBS] = {
    {12, 25, 12, 6.0f, 20.0f, 6.0f}, {10, 23, 10, 5.0f, 19.0f, 5.0f},  {8, 7, 15, 4.0f, 4.0f, 4.0f},   {20, 12, 14, 10.0f, 6.0f, 7.0f},
    {28, 26, 16, 14.0f, 2.0f, 7.0f}, {24, 26, 18, 12.0f, 2.0f, 7.0f},  {8, 19, 8, 4.0f, 15.0f, 4.0f},  {8, 17, 8, 4.0f, 13.0f, 4.0f},
    {6, 9, 6, 3.0f, 6.5f, 3.0f},     {18, 24, 18, 9.0f, 1.0f, 8.0f},   {18, 24, 18, 9.0f, 1.0f, 8.0f}, {18, 28, 18, 9.0f, 7.0f, 8.0f},
    {18, 24, 24, 9.0f, 1.0f, 8.0f},  {24, 26, 24, 12.0f, 1.0f, 11.0f}, {18, 24, 18, 9.0f, 1.0f, 8.0f}, {24, 18, 22, 12.0f, 14.0f, 11.0f}};
static void scalp(int woman) { /* all of the head but the face */
  const Joint *j = &JOINT[woman ? LIMB_HAIR_W : LIMB_HAIR];
  const float up = j->y - 1.0f;
  int x, y, z;
  if (woman) {
    vx_limb(9.0f, up + 13.0f, 5.5f, 9.0f, up + 5.0f, 3.8f, 5.6f, 5.0f, K_WHITE);
    vx_limb(9.0f, up + 5.0f, 3.8f, 9.0f, up - 2.0f, 3.6f, 5.0f, 3.4f, K_WHITE);
  }
  for (z = 0; z < j->l; ++z)
    for (y = 0; y < j->h; ++y)
      for (x = 0; x < j->w; ++x) {
        const float a = (float)x + 0.5f - 9.0f, b = (float)y + 0.5f - up - 13.3f, c = (float)z + 0.5f - 8.7f, d = a * a + b * b + c * c,
                    edge = woman ? 1.2f : 2.4f;
        if (c > 2.0f && b < edge + 0.25f * (woman ? vx_abs(a) : 0.0f)) vx_put(x, y, z, 0); /* the face */
        else if (d < 7.0f * 7.0f && (c < -0.5f || b > edge || (woman && c < 3.0f && vx_abs(a) > 4.0f)) && b > (woman ? -9.0f : -4.0f))
          vx_put(x, y, z, K_WHITE);
      }
}
void person_make(int limb) { /* the front at the far side of the grid; white takes the tint */
  const Joint *j = &JOINT[limb];
  int x, z;
  vx_new(j->w, j->h, j->l);
  vx_sleek = 1;
  switch (limb) {
  case LIMB_THIGH:
    vx_limb(6, 20, 6, 6, 3, 6, 4.5f, 3.5f, K_WHITE);
    break;
  case LIMB_SHIN:
    vx_limb(5, 19, 5, 5, 13, 4.6f, 3.4f, 3.2f, K_WHITE);
    vx_limb(5, 13, 4.6f, 5, 3, 5, 3.2f, 2.3f, K_WHITE);
    break;
  case LIMB_FOOT:
    vx_limb(4, 2.7f, 3.4f, 4, 2.3f, 11, 2.7f, 2.4f, K_WHITE);
    break;
  case LIMB_PELVIS:
    vx_limb(6.6f, 6, 7, 13.4f, 6, 7, 4.9f, 4.9f, K_WHITE);
    break;
  case LIMB_TORSO:
    vx_limb(12, 3, 7, 11, 9, 7.2f, 5.0f, 5.2f, K_WHITE);
    vx_limb(16, 3, 7, 17, 9, 7.2f, 5.0f, 5.2f, K_WHITE);
    vx_limb(11, 9, 7.2f, 9.4f, 16, 7.4f, 5.2f, 5.0f, K_WHITE);
    vx_limb(17, 9, 7.2f, 18.6f, 16, 7.4f, 5.2f, 5.0f, K_WHITE);
    vx_limb(7, 19, 7, 21, 19, 7, 3.3f, 3.3f, K_WHITE);
    vx_limb(14, 20, 7, 14, 22, 7, 3.6f, 3.0f, K_WHITE);
    break;
  case LIMB_TORSO_W:
    vx_limb(10.6f, 2, 7, 10.8f, 8, 7, 4.2f, 3.6f, K_WHITE);
    vx_limb(13.4f, 2, 7, 13.2f, 8, 7, 4.2f, 3.6f, K_WHITE);
    vx_limb(10.8f, 8, 7, 9, 16, 7, 3.6f, 4.2f, K_WHITE);
    vx_limb(13.2f, 8, 7, 15, 16, 7, 3.6f, 4.2f, K_WHITE);
    vx_limb(9, 14, 9.6f, 15, 14, 9.6f, 3.0f, 3.0f, K_WHITE);
    vx_limb(6.5f, 19, 7, 17.5f, 19, 7, 2.6f, 2.6f, K_WHITE);
    break;
  case LIMB_ARM:
    vx_limb(4, 15, 4, 4, 4, 4, 3.0f, 2.4f, K_WHITE);
    break;
  case LIMB_FOREARM:
    vx_limb(4, 13, 4, 4, 3, 4, 2.4f, 1.9f, K_WHITE);
    break;
  case LIMB_HAND:
    vx_limb(3, 6, 3, 3, 3, 3, 1.9f, 2.4f, K_WHITE);
    break;
  case LIMB_HEAD:
    vx_limb(9, 0, 7.5f, 9, 7, 8, 2.6f, 2.6f, K_WHITE);
    vx_limb(9, 11.5f, 8.7f, 9, 13.5f, 8.7f, 5.3f, 5.5f, K_WHITE);
    vx_limb(9, 8.6f, 9.8f, 9, 10, 9.4f, 3.6f, 4.4f, K_WHITE);
    vx_box(8, 10, 14, 9, 11, 14, K_WHITE);
    vx_box(6, 12, 13, 6, 13, 14, K_BLACK);
    vx_box(11, 12, 13, 11, 13, 14, K_BLACK);
    break;
  case LIMB_HAIR:
  case LIMB_HAIR_W:
    scalp(limb == LIMB_HAIR_W);
    break;
  case LIMB_CAP:
    vx_limb(9, 14.2f, 8.6f, 9, 15.0f, 8.6f, 7.5f, 7.3f, K_WHITE);
    vx_box(0, 0, 0, 17, 13, 23, 0);
    vx_box(4, 14, 13, 13, 14, 19, K_WHITE);
    vx_box(5, 14, 20, 12, 14, 20, K_WHITE);
    break;
  case LIMB_STRAW:
    for (z = 0; z < 24; ++z)
      for (x = 0; x < 24; ++x) {
        const float a = (float)x - 11.5f, b = (float)z - 11.5f, d = a * a + b * b;
        if (d < 126.0f) vx_box(x, 15, z, x, 15, z, K_WHITE);
        if (d < 46.0f) vx_box(x, 15, z, x, 20, z, K_WHITE);
        if (d < 50.0f) vx_box(x, 16, z, x, 17, z, K_BLACK);
      }
    break;
  case LIMB_GLASSES:
    vx_box(4, 12, 13, 7, 13, 14, K_WHITE);
    vx_box(10, 12, 13, 13, 13, 14, K_WHITE);
    vx_box(8, 13, 14, 9, 13, 14, K_WHITE);
    vx_box(3, 13, 10, 3, 13, 12, K_WHITE);
    vx_box(14, 13, 10, 14, 13, 12, K_WHITE);
    break;
  default:
    vx_limb(12, 13, 11, 12, 3, 11, 6.0f, 9.0f, K_WHITE);
    vx_box(0, 0, 0, 23, 1, 21, 0);
    break;
  }
}

/* ---- a person ---- */
static void colour(SegaModCanvasInstance *in, uint32_t rgb) {
  int i;
  for (i = 0; i < 3; ++i) {
    const float v = (float)((rgb >> (unsigned)(16 - 8 * i)) & 255U) / 255.0f;
    in->color[i] = v * v; /* as light, not as it is written */
  }
}
static void put(SegaModCanvasInstance at, int limb, uint32_t rgb, uint32_t id, PersonPart part) {
  const Joint *j = &JOINT[limb];
  frame_shift(&at, -(j->x - 0.5f * (float)j->w) * PERSON_UNIT, -j->y * PERSON_UNIT, j->z * PERSON_UNIT);
  colour(&at, rgb);
  at.gloss = 0.06f;
  at.id = id;
  part(limb, &at);
}
void person_draw(SegaModCanvasInstance base, const Look *look, const Pose *pose, int stands, uint32_t id, PersonPart part) {
  const uint32_t skin = look->dark ? 0xA86C44U : 0xEFB48AU;
  const float u = PERSON_UNIT, wide = look->woman ? 6.4f : 8.6f;
  SegaModCanvasInstance hips = base, waist, at;
  int k;
  if (stands) { /* as high as the longer leg reaches */
    float high = 0.0f;
    for (k = 0; k < 2; ++k) {
      const float *l = pose->leg[k], reach = (THIGH * vx_cos(l[0]) + SHIN * vx_cos(l[0] - l[2])) * vx_cos(l[1]);
      high = vx_max(high, reach);
    }
    frame_shift(&hips, 0.0f, (high + ANKLE + 2.0f) * u, 0.0f);
  }
  put(hips, LIMB_PELVIS, look->trousers, id, part);
  if (look->legs == LEGS_SKIRT) put(hips, LIMB_SKIRT, look->trousers, id + 1U, part);
  waist = hips;
  frame_shift(&waist, 0.0f, 3.0f * u, 0.0f);
  frame_nod(&waist, -pose->lean);
  frame_tip(&waist, -pose->side);
  put(waist, look->woman ? LIMB_TORSO_W : LIMB_TORSO, look->shirt, id + 2U, part);
  for (k = 0; k < 2; ++k) {
    const float s = k ? 1.0f : -1.0f, *l = pose->leg[k], *a = pose->arm[k];
    const uint32_t up = look->sleeves == SLEEVES_NONE ? skin : look->shirt, low = look->sleeves == SLEEVES_LONG ? look->shirt : skin;
    at = hips;
    frame_shift(&at, s * 4.0f * u, -2.0f * u, 0.0f);
    frame_tip(&at, s * l[1]);
    frame_nod(&at, l[0]);
    put(at, LIMB_THIGH, look->legs >= LEGS_SKIRT ? skin : look->trousers, id + 3U + (uint32_t)k, part);
    frame_shift(&at, 0.0f, -THIGH * u, 0.0f);
    frame_nod(&at, -l[2]);
    put(at, LIMB_SHIN, look->legs != LEGS_LONG ? skin : look->trousers, id + 5U + (uint32_t)k, part);
    frame_shift(&at, 0.0f, -SHIN * u, 0.0f);
    if (stands) frame_nod(&at, l[2] - l[0]); /* flat on the ground */
    put(at, LIMB_FOOT, look->shoes, id + 7U + (uint32_t)k, part);
    at = waist;
    frame_shift(&at, s * wide * u, 17.0f * u, 0.0f);
    frame_tip(&at, s * a[1]);
    frame_nod(&at, a[0]);
    put(at, LIMB_ARM, up, id + 9U + (uint32_t)k, part);
    frame_shift(&at, 0.0f, -ARM * u, 0.0f);
    frame_tip(&at, -s * a[3]);
    frame_nod(&at, a[2]);
    put(at, LIMB_FOREARM, low, id + 11U + (uint32_t)k, part);
    frame_shift(&at, 0.0f, -FOREARM * u, 0.0f);
    put(at, LIMB_HAND, skin, 0U, part);
  }
  at = waist;
  frame_shift(&at, 0.0f, 20.5f * u, 0.0f);
  frame_turn(&at, -pose->look);
  frame_nod(&at, -pose->nod);
  put(at, LIMB_HEAD, skin, id + 13U, part);
  put(at, look->woman ? LIMB_HAIR_W : LIMB_HAIR, look->hair, id + 14U, part);
  if (look->hat) put(at, look->hat == HEAD_CAP ? LIMB_CAP : LIMB_STRAW, look->cap, id + 15U, part);
  if (look->glasses) put(at, LIMB_GLASSES, 0x18181CU, 0U, part);
}
Pose pose_mix(const Pose *a, const Pose *b, float t) {
  Pose o = *a;
  int i, k;
  o.lean = vx_mix(a->lean, b->lean, t);
  o.side = vx_mix(a->side, b->side, t);
  o.nod = vx_mix(a->nod, b->nod, t);
  o.look = vx_mix(a->look, b->look, t);
  for (i = 0; i < 2; ++i) {
    for (k = 0; k < 4; ++k) o.arm[i][k] = vx_mix(a->arm[i][k], b->arm[i][k], t);
    for (k = 0; k < 3; ++k) o.leg[i][k] = vx_mix(a->leg[i][k], b->leg[i][k], t);
  }
  return o;
}
Pose pose_walk(float turns) {
  Pose p = {0.05f, 0.0f, 0.0f, 0.0f, {{0.0f, 0.10f, 0.35f, 0.0f}, {0.0f, 0.10f, 0.35f, 0.0f}}, {{0.0f, 0.02f, 0.0f}, {0.0f, 0.02f, 0.0f}}};
  int k;
  for (k = 0; k < 2; ++k) {
    const float a = (turns + 0.5f * (float)k) * 6.2831853f, s = vx_sin(a), c = vx_cos(a);
    p.leg[k][0] = 0.46f * s + 0.08f * vx_max(0.0f, c);
    p.leg[k][2] = 0.10f + 0.75f * vx_max(0.0f, c); /* the knee bends while the leg swings forward */
    p.arm[k][0] = -0.42f * s;
    p.arm[k][2] = 0.35f - 0.20f * s;
  }
  return p;
}
