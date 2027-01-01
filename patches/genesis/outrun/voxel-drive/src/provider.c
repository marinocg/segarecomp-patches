/* OutRun Voxel Drive: the race drawn anew as a voxel world on the graphics processor, through the native SDK's render.canvas.
 * The game runs unchanged. After every frame the provider reads the state of the race from the frame's copy of work RAM, and the way ahead from
 * the stage lists in the cartridge (course.c), and describes its own scene from them. Models, colours and pictures are made by the code in this package; nothing is taken from the
 * game's art. Every other screen (title, music, course, ending) stays the game's own. */
#include "src/models.h"
#include "src/cars.h"
#include "src/world.h"
#include "src/course.h"
#include "src/sky.h"
#include <stddef.h>

#define U 0.025f /* a unit of the game in the canvas's units */
#define PI 3.1415927f
#define CAR_D 371.0f /* the player's car: its middle */
#define CAR_Z 240.0f
#define CAR_TAIL_Z 246.0f
#define SKID 0x0001DD16U /* the picture of smoking tyres, in the car's record */

/* ---- options ---- */
enum { OPT_CAMERA = 1, OPT_TIME, OPT_WEATHER, OPT_PAINT, OPT_DISPLAY, OPT_WINDOW };
enum { CAM_CHASE, CAM_ORIGINAL, CAM_LOW, CAM_DRIVER, CAM_AIR, CAM_FILM, CAMERAS };
enum { TIME_STAGE, TIME_DAY, TIME_SUNSET, TIME_NIGHT, TIMES };
enum { SKY_CLEAR, SKY_WET, SKY_RAIN, SKY_SNOW, SKIES };
#define BIT(k) (1U << (unsigned)(k))
#define WET (BIT(SKY_WET) | BIT(SKY_RAIN))
typedef struct {
  uint8_t camera, time, sky, paint, display, detail;
} When; /* choices, 0 = all */
static const When ALWAYS = {0U, 0U, 0U, 0U, 0U, 0U};

/* ---- lands ---- */
enum {
  LAND_COAST,
  LAND_DESERT,
  LAND_ALPS,
  LAND_DUSK,
  LAND_STONE,
  LAND_FIELDS,
  LAND_SNOW,
  LAND_DUNES,
  LAND_SCRUB,
  LAND_FARM,
  LAND_CLIFF,
  LAND_SHORE,
  LAND_VINES,
  LAND_EVENING,
  LAND_SAVANNA,
  LANDS
};
typedef struct {
  float sun[3], light[3], top[3], low[3], under[3], ambient, fog, disc, stars, clouds, exposure, bloom;
} Light;
typedef struct {
  float ground[3], shore[3], road[3], leaf[3];
  int litter, hills;
  Light light;
} Land;
static const Land LAND[LANDS] = {{{0.93f, 0.80f, 0.57f},
                                  {0.90f, 0.78f, 0.57f},
                                  {1.0f, 1.0f, 1.0f},
                                  {0.42f, 0.66f, 0.28f},
                                  LITTER_BEACH,
                                  HILLS_LOW,
                                  {{-0.55f, 0.66f, 0.42f},
                                   {2.35f, 2.15f, 1.80f},
                                   {0.10f, 0.36f, 0.86f},
                                   {0.66f, 0.85f, 0.97f},
                                   {0.74f, 0.66f, 0.52f},
                                   0.95f,
                                   0.0011f,
                                   1.6f,
                                   0.0f,
                                   0.42f,
                                   1.0f,
                                   0.45f}},
                                 {{0.80f, 0.42f, 0.22f},
                                  {0.80f, 0.46f, 0.26f},
                                  {0.95f, 0.88f, 0.84f},
                                  {0.72f, 0.46f, 0.24f},
                                  LITTER_DESERT,
                                  HILLS_MESA,
                                  {{0.62f, 0.34f, -0.55f},
                                   {2.6f, 2.0f, 1.35f},
                                   {0.55f, 0.42f, 0.34f},
                                   {1.0f, 0.76f, 0.44f},
                                   {0.62f, 0.42f, 0.32f},
                                   1.0f,
                                   0.0016f,
                                   3.0f,
                                   0.0f,
                                   0.55f,
                                   1.0f,
                                   0.65f}},
                                 {{0.48f, 0.72f, 0.32f},
                                  {0.62f, 0.62f, 0.46f},
                                  {1.0f, 1.0f, 1.02f},
                                  {0.34f, 0.60f, 0.24f},
                                  LITTER_GRASS,
                                  HILLS_ALPS,
                                  {{-0.60f, 0.58f, 0.40f},
                                   {2.4f, 2.25f, 2.0f},
                                   {0.07f, 0.27f, 0.82f},
                                   {0.56f, 0.78f, 0.98f},
                                   {0.45f, 0.55f, 0.32f},
                                   0.95f,
                                   0.0007f,
                                   1.6f,
                                   0.0f,
                                   0.30f,
                                   1.0f,
                                   0.4f}},
                                 {{0.50f, 0.27f, 0.21f},
                                  {0.46f, 0.30f, 0.26f},
                                  {0.72f, 0.68f, 0.74f},
                                  {0.42f, 0.30f, 0.20f},
                                  LITTER_DESERT,
                                  HILLS_LOW,
                                  {{0.40f, 0.13f, -0.80f},
                                   {1.30f, 0.62f, 0.42f},
                                   {0.16f, 0.09f, 0.42f},
                                   {0.98f, 0.50f, 0.30f},
                                   {0.24f, 0.13f, 0.16f},
                                   0.72f,
                                   0.0012f,
                                   3.4f,
                                   0.45f,
                                   0.35f,
                                   1.0f,
                                   0.8f}},
                                 {{0.90f, 0.75f, 0.55f},
                                  {0.88f, 0.75f, 0.58f},
                                  {1.0f, 0.98f, 0.95f},
                                  {0.55f, 0.52f, 0.28f},
                                  LITTER_DESERT,
                                  HILLS_DUNES,
                                  {{-0.45f, 0.62f, 0.50f},
                                   {1.75f, 1.65f, 1.50f},
                                   {0.52f, 0.60f, 0.72f},
                                   {0.88f, 0.87f, 0.84f},
                                   {0.68f, 0.60f, 0.50f},
                                   1.10f,
                                   0.0022f,
                                   1.8f,
                                   0.0f,
                                   0.85f,
                                   1.0f,
                                   0.4f}},
                                 {{0.50f, 0.68f, 0.26f},
                                  {0.60f, 0.60f, 0.42f},
                                  {1.0f, 1.0f, 1.0f},
                                  {0.16f, 0.46f, 0.28f},
                                  LITTER_GRASS,
                                  HILLS_LOW,
                                  {{0.55f, 0.52f, 0.46f},
                                   {2.25f, 2.05f, 1.70f},
                                   {0.24f, 0.58f, 0.90f},
                                   {0.94f, 0.84f, 0.94f},
                                   {0.46f, 0.54f, 0.30f},
                                   0.98f,
                                   0.0012f,
                                   1.8f,
                                   0.0f,
                                   0.45f,
                                   1.0f,
                                   0.45f}},
                                 {{0.92f, 0.94f, 0.98f},
                                  {0.80f, 0.84f, 0.90f},
                                  {0.95f, 0.97f, 1.05f},
                                  {0.30f, 0.50f, 0.36f},
                                  LITTERS,
                                  HILLS_ALPS,
                                  {{-0.55f, 0.50f, 0.45f},
                                   {1.9f, 1.9f, 2.0f},
                                   {0.30f, 0.48f, 0.80f},
                                   {0.84f, 0.90f, 0.98f},
                                   {0.74f, 0.80f, 0.90f},
                                   0.95f,
                                   0.0018f,
                                   1.6f,
                                   0.0f,
                                   0.60f,
                                   0.95f,
                                   0.45f}},
                                 {{0.94f, 0.80f, 0.62f},
                                  {0.92f, 0.78f, 0.60f},
                                  {1.55f, 1.26f, 1.08f},
                                  {0.60f, 0.56f, 0.32f},
                                  LITTERS,
                                  HILLS_DUNES,
                                  {{-0.50f, 0.60f, 0.45f},
                                   {2.45f, 2.20f, 1.80f},
                                   {0.20f, 0.46f, 0.92f},
                                   {0.78f, 0.88f, 0.98f},
                                   {0.76f, 0.64f, 0.50f},
                                   0.98f,
                                   0.0013f,
                                   1.8f,
                                   0.0f,
                                   0.25f,
                                   1.0f,
                                   0.5f}},
                                 {{0.74f, 0.58f, 0.42f},
                                  {0.72f, 0.58f, 0.42f},
                                  {1.60f, 1.30f, 0.98f},
                                  {0.52f, 0.46f, 0.24f},
                                  LITTER_DESERT,
                                  HILLS_LOW,
                                  {{0.60f, 0.42f, 0.48f},
                                   {2.5f, 2.05f, 1.45f},
                                   {0.82f, 0.68f, 0.46f},
                                   {1.0f, 0.88f, 0.64f},
                                   {0.62f, 0.48f, 0.34f},
                                   1.0f,
                                   0.0015f,
                                   2.4f,
                                   0.0f,
                                   0.35f,
                                   1.0f,
                                   0.55f}},
                                 {{0.66f, 0.34f, 0.22f},
                                  {0.66f, 0.40f, 0.26f},
                                  {0.95f, 0.92f, 0.92f},
                                  {0.36f, 0.48f, 0.20f},
                                  LITTER_DESERT,
                                  HILLS_LOW,
                                  {{-0.55f, 0.62f, 0.42f},
                                   {2.4f, 2.2f, 1.85f},
                                   {0.10f, 0.30f, 0.84f},
                                   {0.64f, 0.82f, 0.98f},
                                   {0.56f, 0.42f, 0.34f},
                                   0.95f,
                                   0.0011f,
                                   1.6f,
                                   0.0f,
                                   0.60f,
                                   1.0f,
                                   0.45f}},
                                 {{0.60f, 0.76f, 0.40f},
                                  {0.66f, 0.66f, 0.48f},
                                  {1.22f, 1.12f, 0.92f},
                                  {0.30f, 0.62f, 0.24f},
                                  LITTER_GRASS,
                                  HILLS_LOW,
                                  {{-0.50f, 0.60f, 0.45f},
                                   {2.35f, 2.2f, 1.85f},
                                   {0.26f, 0.58f, 0.86f},
                                   {0.72f, 0.90f, 0.98f},
                                   {0.50f, 0.54f, 0.36f},
                                   0.98f,
                                   0.0009f,
                                   1.6f,
                                   0.0f,
                                   0.35f,
                                   1.0f,
                                   0.45f}},
                                 {{0.96f, 0.72f, 0.46f},
                                  {0.94f, 0.72f, 0.48f},
                                  {1.0f, 1.0f, 1.0f},
                                  {0.36f, 0.58f, 0.26f},
                                  LITTER_BEACH,
                                  HILLS_LOW,
                                  {{0.50f, 0.62f, 0.45f},
                                   {2.5f, 2.2f, 1.75f},
                                   {0.03f, 0.24f, 0.70f},
                                   {0.36f, 0.68f, 0.94f},
                                   {0.74f, 0.60f, 0.44f},
                                   0.98f,
                                   0.0009f,
                                   1.6f,
                                   0.0f,
                                   0.25f,
                                   1.0f,
                                   0.45f}},
                                 {{0.54f, 0.76f, 0.30f},
                                  {0.64f, 0.64f, 0.44f},
                                  {1.06f, 1.06f, 1.06f},
                                  {0.46f, 0.52f, 0.20f},
                                  LITTER_GRASS,
                                  HILLS_ALPS,
                                  {{0.55f, 0.55f, 0.42f},
                                   {2.4f, 2.25f, 1.95f},
                                   {0.12f, 0.42f, 0.90f},
                                   {0.62f, 0.84f, 0.98f},
                                   {0.48f, 0.56f, 0.32f},
                                   0.95f,
                                   0.0008f,
                                   1.6f,
                                   0.0f,
                                   0.40f,
                                   1.0f,
                                   0.45f}},
                                 {{0.58f, 0.80f, 0.36f},
                                  {0.66f, 0.66f, 0.46f},
                                  {1.02f, 1.08f, 1.06f},
                                  {0.34f, 0.62f, 0.26f},
                                  LITTER_GRASS,
                                  HILLS_LOW,
                                  {{0.48f, 0.34f, -0.62f},
                                   {2.6f, 2.0f, 1.55f},
                                   {0.36f, 0.20f, 0.66f},
                                   {0.96f, 0.56f, 0.80f},
                                   {0.44f, 0.46f, 0.38f},
                                   1.08f,
                                   0.0009f,
                                   2.6f,
                                   0.05f,
                                   0.45f,
                                   1.0f,
                                   0.55f}},
                                 {{1.0f, 0.86f, 0.68f},
                                  {0.98f, 0.84f, 0.66f},
                                  {1.06f, 1.02f, 0.98f},
                                  {0.60f, 0.56f, 0.24f},
                                  LITTER_DESERT,
                                  HILLS_MESA,
                                  {{-0.45f, 0.30f, -0.68f},
                                   {2.6f, 1.95f, 1.35f},
                                   {0.80f, 0.42f, 0.22f},
                                   {1.0f, 0.70f, 0.28f},
                                   {0.62f, 0.50f, 0.38f},
                                   1.04f,
                                   0.0011f,
                                   3.0f,
                                   0.03f,
                                   0.35f,
                                   1.0f,
                                   0.6f}}};
static const Light DAY = {{-0.55f, 0.66f, 0.42f},
                          {2.4f, 2.2f, 1.85f},
                          {0.10f, 0.36f, 0.86f},
                          {0.66f, 0.85f, 0.97f},
                          {0.60f, 0.60f, 0.50f},
                          0.95f,
                          0.0010f,
                          1.6f,
                          0.0f,
                          0.42f,
                          1.0f,
                          0.45f};
static const Light SUNSET = {{0.42f, 0.20f, -0.86f},
                             {2.9f, 1.75f, 1.02f},
                             {0.20f, 0.26f, 0.60f},
                             {1.0f, 0.60f, 0.38f},
                             {0.46f, 0.38f, 0.42f},
                             0.95f,
                             0.0014f,
                             3.6f,
                             0.08f,
                             0.55f,
                             1.0f,
                             0.8f};
static const Light NIGHT = {{-0.42f, 0.58f, -0.52f},
                            {0.26f, 0.32f, 0.50f},
                            {0.015f, 0.025f, 0.085f},
                            {0.085f, 0.11f, 0.24f},
                            {0.10f, 0.11f, 0.17f},
                            0.62f,
                            0.0013f,
                            1.7f,
                            1.0f,
                            0.22f,
                            1.12f,
                            0.9f};

/* ---- state: all of it only shapes the picture ---- */
typedef struct {
  int model, def, first, road; /* first: the frame it was first seen, -1 = it was always there */
  float x, z, yaw, run;        /* x: from the middle of its road; z: its depth, or where it stands on the course; run: how far it drives in a step */
  uint32_t id, fl, tick;
} Thing;
typedef struct {
  float x, y, z, vx, vy, size, grow;
  int age, life, kind, side; /* side: the road x counts from, as car_side */
  uint32_t id;
} Puff;
typedef struct {
  int live, made, def, kind, road;
  uint32_t fl;
  float x, z, yaw, run;
  uint32_t id;
  int since; /* the frame it came, -1 = it was there */
} Slot;
/* The game moves its world 15 to 20 times a second. Each of its steps is kept, and a frame is drawn between two of them, one step late:
 * so the drive is as smooth as the screen, whatever the pace of the game. */
typedef struct {
  float pos, cam, left, right; /* the course driven, the car, and the middle of the left and of the right road */
  int two, joined, side;       /* two roads; the car may cross to the other; which one it is on: 0 the left */
  Thing thing[64];
  int things;
} Step;
#define STEPS 4U
static Step steps[STEPS];
static uint32_t step_n, step_at;
static float road_l, road_r; /* where the game has its two roads now */
static int roads_two, roads_joined, car_side, course_there;
static int step_age, step_moved, pos_raw, pos_add, pos_step;
static float car_off, car_fix, fix_v, off_from, off_to, off_now, off_age, turns_off; /* the car across its road; how far the road turns aside before it */
static float play, pace, rate, last_off, last_pos_f, wheel, slide, in_bend, lean;
static Track track;
static float view_slope; /* the camera follows the slope of the road softly */
static Slot slots[64];
static Thing gone[48];
#define PUFFS 256
static Puff puffs[PUFFS];
static int gone_next, puff_next, land, seen, made_all, start_line, start_pos, last_time, crash_t, last_speed, brake,
    confetti;
static uint32_t next_id = 1U, last_frame;
static float cam, heading, ground_c[3], shore_c[3], road_c[3], mark_c[MARKS][3], side_up, leaf_c[3], hill_up[HILLS], sea_y, lag,
    roll_wheel;
static Light own;
static int rumble_low, rumble_high;

/* ---- instances, gathered by what one draw needs ---- */
#define ROOM 24000
#define BUCKETS 1500
static SegaModCanvasInstance pool[ROOM], line_up[ROOM];
static int follow[ROOM], pool_n, bucket_n;
static struct {
  uint32_t mesh, texture, flags;
  When when;
  int first, last, count;
} bucket[BUCKETS];
static const SegaModCanvasApi *canvas;
static int same_when(When a, When b) {
  return a.camera == b.camera && a.time == b.time && a.sky == b.sky && a.paint == b.paint && a.display == b.display && a.detail == b.detail;
}
static void add(uint32_t mesh, uint32_t texture, uint32_t flags, When when, const SegaModCanvasInstance *in) {
  int k;
  if (pool_n >= ROOM) return;
  for (k = bucket_n - 1; k >= 0; --k)
    if (bucket[k].mesh == mesh && bucket[k].texture == texture && bucket[k].flags == flags && same_when(bucket[k].when, when)) break;
  if (k < 0) {
    if (bucket_n >= BUCKETS) return;
    k = bucket_n++;
    bucket[k].mesh = mesh;
    bucket[k].texture = texture;
    bucket[k].flags = flags;
    bucket[k].when = when;
    bucket[k].first = -1;
    bucket[k].count = 0;
  }
  pool[pool_n] = *in;
  follow[pool_n] = -1;
  if (bucket[k].first < 0) bucket[k].first = pool_n;
  else follow[bucket[k].last] = pool_n;
  bucket[k].last = pool_n++;
  ++bucket[k].count;
}
static When now_when;
static void when(When w) {
  if (same_when(w, now_when)) return;
  if (w.camera != now_when.camera) (void)canvas->when(OPT_CAMERA, w.camera);
  if (w.time != now_when.time) (void)canvas->when(OPT_TIME, w.time);
  if (w.sky != now_when.sky) (void)canvas->when(OPT_WEATHER, w.sky);
  if (w.paint != now_when.paint) (void)canvas->when(OPT_PAINT, w.paint);
  if (w.display != now_when.display) (void)canvas->when(OPT_DISPLAY, w.display);
  if (w.detail != now_when.detail) (void)canvas->when(SEGA_MOD_CANVAS_DETAIL, w.detail);
  now_when = w;
}
static void flush(void) {
  int k;
  for (k = 0; k < bucket_n; ++k) {
    int n = 0, i;
    for (i = bucket[k].first; i >= 0; i = follow[i]) line_up[n++] = pool[i];
    when(bucket[k].when);
    (void)canvas->draw(bucket[k].mesh, bucket[k].texture, bucket[k].flags, line_up, (uint32_t)n);
  }
  pool_n = bucket_n = 0;
}

/* ---- placing: x to the right, y up, d ahead of the original eye ---- */
static SegaModCanvasInstance pose(float x, float y, float d, float yaw, float pitch, float roll,
                                  float scale) { /* yaw to the right, nose up, roll clockwise seen from behind */
  const float sy = vx_sin(yaw), cy = vx_cos(yaw), sp = vx_sin(pitch), cp = vx_cos(pitch), sr = vx_sin(roll), cr = vx_cos(roll),
              k = scale * U;
  SegaModCanvasInstance in;
  const float f[3] = {sy * cp, sp, -cy * cp}, r0[3] = {cy, 0.0f, sy}, u0[3] = {-sy * sp, cp, cy * sp};
  int i;
  for (i = 0; i < 3; ++i) {
    const float right = r0[i] * cr - u0[i] * sr, up = u0[i] * cr + r0[i] * sr;
    in.transform[4 * i] = right * k;
    in.transform[4 * i + 1] = up * k;
    in.transform[4 * i + 2] = -f[i] * k;
  }
  in.transform[3] = x * U;
  in.transform[7] = y * U;
  in.transform[11] = -d * U;
  in.color[0] = in.color[1] = in.color[2] = in.color[3] = 1.0f;
  in.glow = in.gloss = in.reserved = 0.0f;
  in.id = 0U;
  return in;
}
static void shift(SegaModCanvasInstance *in, float x, float y, float back) {
  int i;
  for (i = 0; i < 3; ++i)
    in->transform[4 * i + 3] += in->transform[4 * i] * x + in->transform[4 * i + 1] * y + in->transform[4 * i + 2] * back;
} /* along its own axes, before the scale */
static void tint(SegaModCanvasInstance *in, float r, float g, float b) {
  in->color[0] = r;
  in->color[1] = g;
  in->color[2] = b;
}

static uint8_t dark_times(void) { return (uint8_t)(BIT(TIME_NIGHT) | (land == LAND_DUSK ? BIT(TIME_STAGE) : 0U)); }
static uint8_t lit_times(void) { return (uint8_t)(BIT(TIMES) - 1U) & (uint8_t)~dark_times(); }
#define VOXEL_TEXTURE 1U
#define SOFT_TEXTURE 2U
#define GLOW_TEXTURE 3U
static void model(int m, SegaModCanvasInstance in, const float paint[3], float tail, When w, int level) {
  int part;
  for (part = 0; part < PARTS; ++part) {
    int l = level;
    SegaModCanvasInstance q = in;
    uint32_t flags = 0U;
    while (l > 0 && !model_has(m, l, part)) --l;
    if (!model_has(m, l, part)) continue;
    if (part == PART_PAINT) {
      if (paint != NULL) tint(&q, in.color[0] * paint[0], in.color[1] * paint[1], in.color[2] * paint[2]);
      q.gloss = 0.55f;
    } else if (part == PART_GLASS) {
      q.gloss = 0.95f;
      q.color[3] = 0.28f;
      flags = SEGA_MOD_CANVAS_BLEND | SEGA_MOD_CANVAS_NO_SHADOW | SEGA_MOD_CANVAS_DOUBLE_SIDED;
    } else if (part >= PART_TAIL) {
      When d = w;
      const float bright = part == PART_TAIL ? tail : 1.0f;
      const uint8_t allowed = w.time != 0U ? w.time : 255U;
      d.time = lit_times() & allowed;
      q.glow = part == PART_TAIL ? (tail > 1.0f ? 3.2f : 0.25f) : 0.35f;
      if (d.time != 0U) add(model_id(m, l, part), 0U, 0U, d, &q);
      d.time = dark_times() & allowed;
      q.glow = part == PART_TAIL ? 1.6f * bright : 3.2f;
      if (d.time != 0U) add(model_id(m, l, part), 0U, 0U, d, &q);
      continue;
    } else if (m == M_TRUCK || (m >= M_COUPE && m <= M_FLATSIX)) q.gloss = 0.25f;
    add(model_id(m, l, part), VOXEL_TEXTURE, flags, w, &q);
  }
}
static int level_of(float d) { return d < 950.0f ? 0 : d < 3200.0f ? 1 : 2; }

/* ---- the game's data ---- */
static uint32_t u16(const uint8_t *r, uint32_t a) { return ((uint32_t)r[a & 0xFFFFU] << 8U) | r[(a + 1U) & 0xFFFFU]; }
static int s16(const uint8_t *r, uint32_t a) {
  const uint32_t v = u16(r, a);
  return v >= 0x8000U ? (int)v - 0x10000 : (int)v;
}
static float side_to_x(int left, float off) { return left ? -(ROAD_HALF + KERB) - off : ROAD_HALF + KERB + off; }
static const int8_t LAND_OF[15] = {
    LAND_COAST,  LAND_DESERT, LAND_FIELDS, LAND_DUNES, LAND_ALPS,  LAND_CLIFF,   LAND_SCRUB,  LAND_DUSK,
    LAND_FIELDS, LAND_SHORE,  LAND_VINES,  LAND_FARM,  LAND_STONE, LAND_EVENING, LAND_SAVANNA}; /* by the stage's number, first to last row
                                                                                                   of the map */
static float relief_of(const CourseSlab *q, int side) { /* a beach is flatter than the country behind it */
  const int in = LAND_OF[q->stage < SKY_STAGES ? q->stage : 0], from = LAND_OF[q->stage_before < SKY_STAGES ? q->stage_before : 0];
  const float now = in == LAND_COAST ? 0.30f : in == LAND_SHORE ? 0.55f : 1.0f, was = from == LAND_COAST ? 0.30f : from == LAND_SHORE ? 0.55f : 1.0f;
  return q->rise[side] * vx_mix(was, now, vx_smooth(0.0f, 60.0f, (float)q->since));
}
enum { ROAD_LEFT, ROAD_RIGHT, ROAD_BOTH, ROAD_GAME }; /* where a thing's x counts from: ROAD_GAME = as the game has it */
static float height_at(float x, int s, int left) { /* the ground under a thing beside the road */
  const float off = (left ? -x : x) - ROAD_HALF - KERB;
  const CourseSlab *q = course_slab(vx_floor((float)s / (float)SLAB));
  const int row = ((vx_floor((float)s / 3.0f) % (LAND_SLABS * 2)) + LAND_SLABS * 2) % (LAND_SLABS * 2);
  return off > 0.0f ? land_height(off, row, left) * (q != NULL ? relief_of(q, left ? 0 : 1) : 1.0f) : 0.0f;
}
enum { KIND_NONE = -1, KIND_FIELD = -2, KIND_WATER = -3, KIND_WATER_R = -4 };
static int model_of(uint32_t def, uint32_t kind, uint32_t fl, int salt) {
  if ((fl & 0x3900U) == 0x0100U && kind != 0U) { /* neither left nor right: the low bits say what it is, whatever its picture */
    if ((fl & 7U) == 1U) return KIND_NONE;       /* leaves above the road; the trees bring their own */
    if ((fl & 7U) == 2U) return M_BEAM;
    return KIND_FIELD;
  }
  switch (def) {
  case 0x08D29EU: {
    static const int8_t P[3] = {M_PALM, M_PALM2, M_PALM3};
    return P[vx_hash(salt, 3) % 3U];
  }
  case 0x0903B0U:
    return M_STAND;
  case 0x087690U:
  case 0x09D6ECU:
    return M_SIGNL;
  case 0x08B50CU:
    return (vx_hash(salt, 8) % 3U) ? M_BUSH : M_FLOWER;
  case 0x096EB0U:
    return M_BOAT;
  case 0x092EB4U:
    return KIND_WATER;
  case 0x092FB4U:
    return KIND_WATER_R;
  case 0x09A334U:
    return M_BOARD1;
  case 0x0AE5FEU:
    return M_BOARD2;
  case 0x0B0CB8U:
    return M_BOARD3;
  case 0x0B371AU:
    return M_SCREEN;
  case 0x0A0B44U:
  case 0x03C808U:
    return (vx_hash(salt, 5) & 1U) ? M_DEAD : M_DEAD2;
  case 0x02ADD4U:
    return M_CHECK;
  case 0x02E220U:
    return M_FORK;
  case 0x0980BAU:
    return M_FLOWER;
  case 0x0A6A62U:
    return M_OAK;
  case 0x0AB184U:
    return M_BLOSSOM;
  case 0x0A26FEU:
    return (vx_hash(salt, 8) & 1U) ? M_FLOWER : M_BUSH;
  case 0x050738U:
  case 0x049516U:
    return M_SCRUB;
  case 0x04A868U:
  case 0x04F746U:
    return M_BARE;
  case 0x035E4EU:
  case 0x035F4EU:
    return M_DUNE;
  case 0x0940AEU:
  case 0x07CAC8U:
    return M_SHACK;
  case 0x04DAE4U:
    return M_ROCK;
  case 0x0475FCU:
  case 0x047724U:
    return M_ROCK2;
  case 0x0C92D0U:
    return M_CLIFF;
  case 0x07488EU:
    return M_BLUFF;
  case 0x0CF64CU:
    return M_VINE;
  case 0x05851EU:
    return M_GOAL;
  case 0x0C600EU:
    return (fl & 0x3000U) ? M_PILLAR : KIND_FIELD;
  case 0x032CAAU:
    return (fl & 0x3000U) ? M_MILL : M_BEAM;
  case 0x0D002EU:
  case 0x0E1AFAU:
    return M_COUPE;
  case 0x0D1080U:
  case 0x015FEEU:
    return M_BEETLE;
  case 0x0D3F46U:
  case 0x014EECU:
  case 0x0D3064U:
  case 0x01400AU:
    return M_ROADSTER;
  case 0x0D1FF2U:
  case 0x016F60U:
    return M_FLATSIX;
  case 0x0D5048U:
  case 0x0E2B4CU:
    return M_TRUCK;
  default:
    break;
  }
  if ((fl & 0x800U) != 0U) return M_COUPE;
  if (kind == 0xF000U) return KIND_FIELD;
  if (kind == 0U || (fl & 0x3000U) == 0U) return KIND_NONE;
  if (kind == 0x8000U) return (fl & 0x2000U) ? KIND_WATER : KIND_WATER_R;
  return land == LAND_DESERT                      ? M_CACTUS
         : land == LAND_STONE                     ? M_ROCK2
         : land == LAND_DUNES                     ? M_DUNE
         : land == LAND_SCRUB                     ? M_SCRUB
         : land == LAND_ALPS || land == LAND_SNOW ? M_PINE
         : land == LAND_DUSK                      ? M_DEAD
                                                  : M_BUSH; /* scenery of a stage this version does not know by name */
}
static const float *paint_of(uint32_t def) {
  static const float pink[3] = {0.95f, 0.45f, 0.55f}, green[3] = {0.16f, 0.74f, 0.22f}, blue[3] = {0.08f, 0.24f, 0.80f},
                     sand[3] = {0.90f, 0.66f, 0.36f}, dark[3] = {0.12f, 0.13f, 0.17f}, orange[3] = {0.93f, 0.42f, 0.10f},
                     cream[3] = {0.92f, 0.86f, 0.74f};
  switch (def) {
  case 0x0D3F46U:
  case 0x014EECU:
    return pink;
  case 0x0D002EU:
  case 0x0E1AFAU:
    return dark;
  case 0x0D1080U:
  case 0x015FEEU:
    return land == LAND_DESERT ? blue : green;
  case 0x0D3064U:
  case 0x01400AU:
    return sand;
  case 0x0D1FF2U:
  case 0x016F60U:
    return orange;
  default:
    return cream;
  }
}
static void blend3(float *v, const float *to, float k) {
  int i;
  for (i = 0; i < 3; ++i) v[i] += (to[i] - v[i]) * k;
}
/* What is painted on each stage's road, and the strip at its side: 0 is bare road, 1 the ground beside it. Band A, band B. */
typedef struct {
  uint32_t mark[MARKS];
  int raised;
} Marks;
#define PLAIN_ROAD(c)                                                                                                                      \
  { {c, c, c, 0U, 0U}, 0 }
static const Marks MARK_OF[15] = {PLAIN_ROAD(0xF4F4F0),
                                  PLAIN_ROAD(0xF4F0E8),
                                  PLAIN_ROAD(0xF4F4F0),
                                  PLAIN_ROAD(0U),
                                  PLAIN_ROAD(0xF4F4F0),
                                  {{0xF4F4F0, 0U, 0xF4F4F0, 0x900404, 0U}, 1},
                                  {{0U, 0U, 0U, 0xDCD868, 1U}, 0},
                                  PLAIN_ROAD(0xB86C48),
                                  PLAIN_ROAD(0xF4F4F0),
                                  PLAIN_ROAD(0xF4F4F0),
                                  PLAIN_ROAD(0xF4F4F0),
                                  PLAIN_ROAD(0xF4F4F0),
                                  PLAIN_ROAD(0xF4F4F0),
                                  {{0xF4F4F0, 0U, 0xF4F4F0, 0xFA0808, 0U}, 1},
                                  PLAIN_ROAD(0xF4F4F0)};
/* How each stage looks: the colours of ground, shore, road and crops as they shall be on the screen, in the sun; and that sun. */
typedef struct {
  uint32_t ground, shore, road, leaf;
  float sun[3], light[3], top[3], under[3], ambient, fog;
} Tone;
static const Tone TONE[SKY_STAGES] = {{0xFEDAA0,
                                       0xFED8B5,
                                       0x828286,
                                       0x2F9A3A,
                                       {-0.55f, 0.66f, 0.42f},
                                       {2.30f, 2.20f, 2.00f},
                                       {0.46f, 0.55f, 0.90f},
                                       {0.74f, 0.66f, 0.52f},
                                       0.95f,
                                       0.00045f},
                                      {0xC4540A,
                                       0xC4540A,
                                       0x5A5858,
                                       0xE08A3C,
                                       {0.60f, 0.46f, 0.34f},
                                       {2.45f, 1.90f, 1.30f},
                                       {0.90f, 0.56f, 0.26f},
                                       {0.60f, 0.35f, 0.20f},
                                       0.90f,
                                       0.00055f},
                                      {0xA4DC80,
                                       0xA4DC80,
                                       0x828282,
                                       0x3FAE4A,
                                       {-0.50f, 0.62f, 0.44f},
                                       {2.25f, 2.20f, 2.05f},
                                       {0.62f, 0.58f, 0.88f},
                                       {0.45f, 0.55f, 0.35f},
                                       0.95f,
                                       0.00045f},
                                      {0xF2CCA2,
                                       0xF2CCA2,
                                       0xC8A4A2,
                                       0x9A8A4A,
                                       {0.50f, 0.60f, 0.45f},
                                       {2.35f, 2.20f, 1.95f},
                                       {0.50f, 0.60f, 0.95f},
                                       {0.76f, 0.64f, 0.50f},
                                       0.95f,
                                       0.00050f},
                                      {0x8CF26A,
                                       0x8CF26A,
                                       0x828282,
                                       0x62D040,
                                       {0.55f, 0.60f, 0.42f},
                                       {2.30f, 2.22f, 2.05f},
                                       {0.46f, 0.54f, 0.90f},
                                       {0.45f, 0.60f, 0.35f},
                                       0.95f,
                                       0.00040f},
                                      {0xAEDE88,
                                       0xAEDE88,
                                       0xA29E7C,
                                       0x1E7A1E,
                                       {-0.50f, 0.62f, 0.44f},
                                       {2.35f, 2.25f, 2.00f},
                                       {0.55f, 0.78f, 0.98f},
                                       {0.50f, 0.55f, 0.38f},
                                       0.95f,
                                       0.00045f},
                                      {0xD0A67A,
                                       0xD0A67A,
                                       0xC09C7A,
                                       0x7A7A3C,
                                       {0.50f, 0.55f, 0.45f},
                                       {2.45f, 2.20f, 1.75f},
                                       {0.98f, 0.84f, 0.58f},
                                       {0.70f, 0.54f, 0.36f},
                                       0.92f,
                                       0.00050f},
                                      {0x400E08,
                                       0x400E08,
                                       0x121116,
                                       0x54180E,
                                       {0.45f, 0.42f, -0.40f},
                                       {1.25f, 0.70f, 0.58f},
                                       {0.42f, 0.26f, 0.78f},
                                       {0.34f, 0.12f, 0.10f},
                                       0.95f,
                                       0.00030f},
                                      {0xA4CA50,
                                       0xA4CA50,
                                       0x828282,
                                       0x1E8460,
                                       {-0.50f, 0.62f, 0.44f},
                                       {2.30f, 2.22f, 2.05f},
                                       {0.55f, 0.88f, 0.95f},
                                       {0.45f, 0.55f, 0.32f},
                                       0.95f,
                                       0.00045f},
                                      {0xFEC684,
                                       0xFED090,
                                       0xA4A4A4,
                                       0x3C8A40,
                                       {-0.45f, 0.62f, 0.48f},
                                       {2.45f, 2.25f, 1.90f},
                                       {0.42f, 0.58f, 0.88f},
                                       {0.74f, 0.58f, 0.40f},
                                       0.95f,
                                       0.00040f},
                                      {0xA8EC5C,
                                       0xA8EC5C,
                                       0xA4A4A4,
                                       0x6E8A2C,
                                       {0.55f, 0.60f, 0.44f},
                                       {2.35f, 2.25f, 2.00f},
                                       {0.32f, 0.60f, 0.98f},
                                       {0.48f, 0.56f, 0.32f},
                                       0.95f,
                                       0.00040f},
                                      {0xAE603A,
                                       0xAE603A,
                                       0x626262,
                                       0x2C7A4A,
                                       {-0.50f, 0.62f, 0.44f},
                                       {2.30f, 2.20f, 2.00f},
                                       {0.46f, 0.52f, 0.90f},
                                       {0.55f, 0.38f, 0.28f},
                                       0.95f,
                                       0.00040f},
                                      {0xF0C698,
                                       0xF0C698,
                                       0x828282,
                                       0x8A7A4A,
                                       {-0.50f, 0.62f, 0.40f},
                                       {1.95f, 1.92f, 1.92f},
                                       {0.66f, 0.66f, 0.70f},
                                       {0.60f, 0.50f, 0.42f},
                                       1.00f,
                                       0.00030f},
                                      {0xA6CA5A,
                                       0xA6CA5A,
                                       0x6E6E86,
                                       0x4A9A50,
                                       {0.50f, 0.46f, 0.36f},
                                       {2.30f, 1.85f, 1.90f},
                                       {0.62f, 0.42f, 0.95f},
                                       {0.42f, 0.42f, 0.42f},
                                       0.95f,
                                       0.00040f},
                                      {0xF0C698,
                                       0xF0C698,
                                       0x807E6E,
                                       0x8A8A34,
                                       {-0.52f, 0.44f, 0.36f},
                                       {2.50f, 2.05f, 1.55f},
                                       {0.95f, 0.64f, 0.36f},
                                       {0.70f, 0.50f, 0.35f},
                                       0.95f,
                                       0.00050f}};
static uint8_t way_taken[5]; /* the stage driven in each column of the map, counted from the top, + 1 */
static void way(int stage) { /* the stages are numbered column by column */
  int column = 0, k;
  while (column < 4 && stage >= (column + 1) * (column + 2) / 2) ++column;
  way_taken[column] = (uint8_t)(stage - column * (column + 1) / 2 + 1);
  for (k = column + 1; k < 5; ++k) way_taken[k] = 0U;
  for (k = column - 1; k >= 0; --k) /* a course seen from its middle on: some way that leads here */
    if (way_taken[k] == 0U || way_taken[k] > way_taken[k + 1] || way_taken[k] + 1 < way_taken[k + 1])
      way_taken[k] = (uint8_t)(way_taken[k + 1] > k + 1 ? k + 1 : way_taken[k + 1]);
}
static int stage_no, sky_cut, sky_on = -1, sky_next = -1;
static float sky_fade;
static float linear(float v) { return v > 0.0f ? vx_exp(2.2f * vx_log(v)) : 0.0f; }
static float screen(float v) { return v > 0.0f ? vx_exp(vx_log(v) / 2.2f) : 0.0f; }
static float before_film(float y) { /* the light that the canvas shows as this (linear) brightness: its tone curve backwards */
  const float a = 2.51f - 2.43f * y, b = 0.03f - 0.59f * y;
  return (vx_sqrt(b * b + 0.56f * a * y) - b) / (2.0f * a) / 0.72f;
}
static float most_of(const float *c) { return vx_max(vx_max(c[0], c[1]), vx_max(c[2], 1.0f)); }
static void as_light(float *o, const float *c) { /* what the canvas makes of the colour of a light: a bright one keeps its hue */
  const float most = most_of(c);
  int k;
  for (k = 0; k < 3; ++k) o[k] = linear(c[k] / most) * most;
}
static void of_light(float *o, const float *c) {
  const float most = most_of(c);
  int k;
  for (k = 0; k < 3; ++k) o[k] = screen(c[k] / most) * most;
}
static void shown_as(float *o, uint32_t c, const float *lit) { /* the colour of a surface that looks like c in this light */
  int k;
  for (k = 0; k < 3; ++k)
    o[k] = screen(before_film(linear(vx_clamp((float)((c >> (unsigned)(16 - 8 * k)) & 255U) / 255.0f, 0.02f, 0.94f))) / lit[k]);
}
typedef struct {
  float ground[3], shore[3], road[3], mark[MARKS][3], leaf[3], side;
} Paint;
static Paint painted[SKY_STAGES];
static uint32_t painted_now; /* a bit for each stage whose colours are made for this frame */
static float lit_now[3];
static const Paint *paint_in(int stage) { /* the colours of a stage in the light there is now */
  Paint *p;
  const Tone *n;
  float want[3];
  int i, k;
  if (stage < 0 || stage >= SKY_STAGES) stage = 0;
  p = &painted[stage];
  if ((painted_now >> (unsigned)stage) & 1U) return p;
  painted_now |= 1U << (unsigned)stage;
  n = &TONE[stage];
  shown_as(p->ground, n->ground, lit_now);
  for (k = 0; k < 3; ++k) p->ground[k] *= 1.07f; /* the blocks are a little darker than their tint */
  shown_as(p->shore, n->shore, lit_now);
  shown_as(p->road, n->road, lit_now);
  if (stage == 7) blend3(p->road, (const float[3]){0.09f, 0.10f, 0.11f}, 0.75f); /* nearly grey, for the head lamps */
  for (k = 0; k < 3; ++k) p->road[k] /= 0.385f;
  for (k = 0; k < MARKS; ++k) {
    const uint32_t c = MARK_OF[stage].mark[k];
    if (stage == 7 && c > 1U) want[0] = 0.44f, want[1] = 0.25f, want[2] = 0.14f; /* the head lamps light it */
    else if (c > 1U) shown_as(want, c, lit_now);
    else
      for (i = 0; i < 3; ++i) want[i] = c == 1U ? p->ground[i] : p->road[i] * 0.385f;
    for (i = 0; i < 3; ++i) p->mark[k][i] = want[i];
  }
  p->side = MARK_OF[stage].raised ? 6.0f : 0.5f;
  shown_as(p->leaf, n->leaf, lit_now);
  for (k = 0; k < 3; ++k) p->leaf[k] *= 1.16f;
  return p;
}
static void paint_slab(const CourseSlab *q) { /* the colours at one place: where a stage ends the next one's come in over some slabs */
  const Paint *a = paint_in(q != NULL ? q->stage : stage_no), *b = a;
  const float t = q == NULL ? 1.0f : vx_smooth(0.0f, 18.0f, (float)q->since);
  int i, k;
  if (t < 1.0f) b = paint_in(q->stage_before);
  land = LAND_OF[q != NULL && q->stage < SKY_STAGES ? q->stage : stage_no];
  for (i = 0; i < 3; ++i) {
    ground_c[i] = vx_mix(b->ground[i], a->ground[i], t);
    shore_c[i] = vx_mix(b->shore[i], a->shore[i], t);
    road_c[i] = vx_mix(b->road[i], a->road[i], t);
    leaf_c[i] = vx_mix(b->leaf[i], a->leaf[i], t);
    for (k = 0; k < MARKS; ++k) mark_c[k][i] = vx_mix(b->mark[k][i], a->mark[k][i], t);
  }
  side_up = vx_mix(b->side, a->side, t);
}
static void read_land(const uint8_t *r, float pos, int fresh) { /* which country: the game numbers its fifteen stages */
  const float a = fresh ? 1.0f : 0.02f;
  const CourseSlab *here = course_slab(vx_floor((pos - 60.0f) / (float)SLAB));
  const Tone *n;
  float lit[3], len;
  Light l;
  int k;
  if (r[0xF031] < SKY_STAGES) way(r[0xF031]);
  if (here != NULL && here->stage < SKY_STAGES) stage_no = here->stage;
  else if (r[0xF031] < SKY_STAGES) stage_no = r[0xF031];
  land = LAND_OF[stage_no];
  l = LAND[land].light;
  n = &TONE[stage_no];
  l.ambient = n->ambient;
  l.fog = n->fog;
  l.stars = l.clouds = l.disc = 0.0f; /* the painted sky has its own */
  l.exposure = 1.0f;
  l.bloom = stage_no == 7 ? 0.7f : 0.40f;
  {
    const uint32_t haze = sky_haze(stage_no);
    len = vx_sqrt(n->sun[0] * n->sun[0] + n->sun[1] * n->sun[1] + n->sun[2] * n->sun[2]);
    float h[3], sunny[3], above[3];
    for (k = 0; k < 3; ++k) {
      h[k] = before_film(vx_clamp(linear((float)((haze >> (unsigned)(16 - 8 * k)) & 255U) / 255.0f), 0.0f, 0.80f));
      l.sun[k] = n->sun[k];
      l.light[k] = n->light[k];
      l.top[k] = n->top[k];
      l.under[k] = n->under[k];
    }
    of_light(l.low, h);
    as_light(sunny, n->light);
    as_light(above, n->top);
    for (k = 0; k < 3; ++k) lit[k] = sunny[k] * n->sun[1] / len + (h[k] * 0.4f + above[k] * 0.6f) * n->ambient;
  }
  for (k = 0; k < 3; ++k) lit_now[k] += (lit[k] - lit_now[k]) * a;
  painted_now = 0U;
  for (k = 0; k < HILLS; ++k) hill_up[k] += ((k == LAND[land].hills ? 1.0f : 0.0f) - hill_up[k]) * a;
  {
    float *o = own.sun;
    const float *t = l.sun;
    for (k = 0; k < (int)(sizeof own / sizeof(float)); ++k) o[k] += (t[k] - o[k]) * a;
  }
  if (fresh) sky_cut = 1;
}

/* ---- things ---- */
static int bulk(int m, float *side, float *deep) { /* what is wide enough to hide a car: half its width and depth */
  switch (m) {
  case M_BUSH:
  case M_FLOWER:
    *side = *deep = 105.0f;
    return 1;
  case M_OAK:
    *side = *deep = 120.0f;
    return 1;
  case M_BLOSSOM:
    *side = *deep = 95.0f;
    return 1;
  case M_BARE:
  case M_SCRUB:
    *side = *deep = 70.0f;
    return 1;
  case M_DUNE:
    *side = 230.0f;
    *deep = 130.0f;
    return 1;
  case M_CLIFF:
    *side = 125.0f;
    *deep = 75.0f;
    return 1;
  case M_BLUFF:
    *side = 150.0f;
    *deep = 75.0f;
    return 1;
  case M_VINE:
    *side = 170.0f;
    *deep = 20.0f;
    return 1;
  case M_ROCK:
    *side = 112.0f;
    *deep = 68.0f;
    return 1;
  case M_ROCK2:
    *side = 60.0f;
    *deep = 52.0f;
    return 1;
  case M_STONE:
    *side = 31.0f;
    *deep = 26.0f;
    return 1;
  case M_PINE:
  case M_SHACK:
    *side = *deep = 115.0f;
    return 1;
  case M_DEAD:
  case M_DEAD2:
    *side = *deep = 80.0f;
    return 1;
  case M_SIGNL:
  case M_SIGNR:
    *side = 80.0f;
    *deep = 12.0f;
    return 1;
  case M_BOARD1:
  case M_BOARD2:
  case M_BOARD3:
  case M_SCREEN:
  case M_FORK:
    *side = 180.0f;
    *deep = 20.0f;
    return 1;
  default:
    return 0;
  }
}
/* 1 = between a camera behind the car, at x = eye, and the car */
static float in_the_way(float x, float d, float side, float deep, float eye) {
  const float at = vx_clamp(d / CAR_D, 0.0f, 1.0f), gap = vx_abs(x - eye * (1.0f - at)) - side - 60.0f * at;
  return (1.0f - vx_smooth(0.0f, 45.0f, gap)) * (1.0f - vx_smooth(CAR_D - 30.0f, CAR_D + 130.0f, d - deep));
}
/* A vehicle that is overtaken goes by the camera, not through it: so far it keeps to the side. d: its tail; at: how far away the camera is. */
static float give_way(int m, float x, float yaw, float d, float eye, float at) {
  const float right = eye + 34.0f + model_reach(m, yaw, -1.0f) - x, left = x - (eye - 34.0f - model_reach(m, yaw, 1.0f));
  if (right <= 0.0f || left <= 0.0f) return 0.0f;
  return (x >= eye ? right : -left) * (1.0f - vx_smooth(at + 30.0f, at + 330.0f, d));
}
static float place(float x, float z) { /* where on the picture is what the game has there: x as it counts, z its depth */
  const float l = road_x(z, 0), r = road_x(z, 1), w = road_r - road_l, u = x - road_l;
  if (!roads_two) return track_x(z) + u;
  if (!roads_joined) return vx_abs(u) <= vx_abs(u - w) ? l + u : r + u - w;
  {
    const float lo = vx_min(230.0f, w * 0.45f), t = w < 1.0f ? 0.0f : vx_clamp((u - lo) / (w - 2.0f * lo), 0.0f, 1.0f);
    return l + u + (r - l - w) * t;
  }
}
static int gate(int m) {
  return m == M_CHECK || m == M_CHECK_L || m == M_GOAL || m == M_START || m == M_BEAM || (m >= M_CROWD0 && m <= M_MOUND);
}
static float beside(const Thing *t) { /* where it stands: never with any part of it on the road */
  const float edge = ROAD_HALF + KERB + 16.0f;
  if (t->road > ROAD_RIGHT || gate(t->model) || t->model == M_BOAT) return t->x;
  if (t->road == ROAD_LEFT) return -vx_max(-t->x, edge + model_reach(t->model, t->yaw, 1.0f));
  return vx_max(t->x, edge + model_reach(t->model, t->yaw, -1.0f));
}
static void thing(const Thing *t, float pos, uint32_t frame) {
  const float d = track_distance(t->z), at = beside(t);
  const int s = vx_floor(pos - t->z + 0.5f), l = level_of(vx_abs(d));
  float x = (t->road == ROAD_GAME ? place(at, t->z)
             : t->road == ROAD_BOTH ? 0.5f * (road_x(t->z, 0) + road_x(t->z, 1)) + at
                                    : road_x(t->z, t->road) + at) -
            cam,
        y = track_y(t->z), yaw = t->yaw, grow = 1.0f;
  int m = t->model;
  SegaModCanvasInstance in;
  When w = ALWAYS;
  if (d < -1400.0f || d > 13000.0f) return;
  if (t->road <= ROAD_RIGHT) grow = 1.0f - vx_smooth(10500.0f, 13000.0f, d); /* over the horizon */
  if (m == M_BEAM) y += 104.0f * 3.4f; /* it rests on the pillars */
  if (t->first >= 0) grow = 0.15f + 0.85f * vx_smooth(0.0f, 14.0f, (float)((int)frame - t->first));
  if (m == M_BOAT) {
    y = sea_y - 6.0f;
    in = pose(x, y, d, yaw + 0.5f, 0.03f * vx_sin((float)frame * 0.031f + (float)(t->id % 7U)),
              0.06f * vx_sin((float)frame * 0.05f + (float)t->id), 1.4f);
  } else {
    if (t->road <= ROAD_RIGHT && !gate(m)) y += height_at(at, s, t->road == ROAD_LEFT);
    if (t->fl & 0x800U) {
      const float z2 = t->z - 10.0f, d2 = track_distance(z2);
      yaw = vx_clamp((place(at, z2) - place(at, t->z)) / (d2 - d), -0.7f, 0.7f);
      in = pose(x, y + ((frame / 4U + t->id) & 1U ? 0.5f : 0.0f), d, yaw, vx_atan((track_y(z2) - track_y(t->z)) / (d2 - d)),
                0.0f, 1.0f);
    } else
      in = pose(x, y, d, yaw, 0.0f,
                m == M_PALM || m == M_PALM2 || m == M_PALM3 ? 0.012f * vx_sin((float)frame * 0.04f + (float)t->id) : 0.0f, 1.0f);
  }
  {
    int i;
    for (i = 0; i < 3; ++i) in.transform[4 * i + 1] *= grow;
  }
  in.id = t->id * 8U + 1U;
  if (m >= M_CROWD0 && m <= M_MOUND) shift(&in, 0.0f, 2.4f * vx_abs(vx_sin((float)frame * 0.16f + (float)t->id * 1.7f)) - 3.0f, 0.0f);
  {
    const uint32_t eyes[2] = {BIT(CAM_CHASE) | BIT(CAM_ORIGINAL), BIT(CAM_LOW)};
    float side = 0.0f, deep = 0.0f, way[2] = {0.0f, 0.0f};
    int k, i;
    if (bulk(m, &side, &deep)) {
      way[0] = in_the_way(x, d, side, deep, lag * 1.6f);
      way[1] = in_the_way(x, d, side, deep, lag - 74.0f);
    }
    if (crash_t > 0) { /* in an accident all there is to see is the car: trees with thin trunks go too, and what stands where it rolls */
      const float eyes_x[2] = {lag * 1.6f, lag - 74.0f};
      if (m == M_PALM || m == M_PALM2 || m == M_PALM3) side = deep = 135.0f;
      for (k = 0; k < 2 && side > 0.0f; ++k)
        if (in_the_way(x, d - 190.0f, side, deep, eyes_x[k]) > 0.2f) way[k] = 1.0f; /* at once: a crown that sinks would pass the eye */
    }
    if (way[0] > 0.0f || way[1] > 0.0f) { /* it sinks out of the view of the car, for the cameras it would block */
      for (k = 0; k < 2; ++k) {
        SegaModCanvasInstance q = in;
        if (way[k] > 0.97f) continue;
        w.camera = (uint8_t)eyes[k];
        for (i = 0; i < 3; ++i) q.transform[4 * i + 1] *= 1.0f - way[k];
        model(m, q, paint_of((uint32_t)t->def), 1.0f, w, l);
      }
      w.camera = (uint8_t)((BIT(CAMERAS) - 1U) & ~(eyes[0] | eyes[1]));
    }
    if (m == M_TRUCK) { /* the only one as high as the eyes */
      const float by[2] = {give_way(m, x, yaw, d, lag * 1.6f, 62.0f), give_way(m, x, yaw, d, lag - 74.0f, 158.0f)};
      if (by[0] != 0.0f || by[1] != 0.0f) {
        for (k = 0; k < 2; ++k) {
          SegaModCanvasInstance q = in;
          w.camera = (uint8_t)eyes[k];
          q.transform[3] += by[k] * U;
          model(m, q, paint_of((uint32_t)t->def), 1.0f, w, l);
        }
        w.camera = (uint8_t)((BIT(CAMERAS) - 1U) & ~(eyes[0] | eyes[1]));
      }
    }
    if (m == M_BEAM) w.camera = (uint8_t)((BIT(CAMERAS) - 1U) & ~BIT(CAM_AIR)); /* from the air it would be all there is to see */
    model(m, in, paint_of((uint32_t)t->def), 1.0f, w, l);
    w = ALWAYS;
  }
  if (m == M_SCREEN) { /* a board that shows the game's own picture, live, from as far as it can be seen */
    SegaModCanvasInstance q = in;
    const float k = 2.5f;
    int i;
    shift(&q, 0.0f, 40.0f * k, (l == 0 ? 0.2f : l == 1 ? 0.8f : 2.5f) * k); /* before the board: the hollow in it is gone in the coarse boards of the distance */
    for (i = 0; i < 3; ++i) {
      q.transform[4 * i] *= 71.0f * k;
      q.transform[4 * i + 1] *= 35.0f * k;
    }
    q.glow = 0.9f;
    q.id = t->id * 8U + 2U;
    add(card_mesh(), SEGA_MOD_CANVAS_GAME, SEGA_MOD_CANVAS_UNLIT | (l < 2 ? SEGA_MOD_CANVAS_NEAREST : 0U), w, &q);
  }
  if (m == M_MILL) {
    SegaModCanvasInstance q = in;
    const float a = (float)frame * 0.02f + (float)t->id, c = vx_cos(a), n = vx_sin(a);
    int i;
    shift(&q, 0.0f, 57.5f * 4.6f, 3.0f);
    for (i = 0; i < 3; ++i) {
      const float r = q.transform[4 * i], u = q.transform[4 * i + 1];
      q.transform[4 * i] = r * c + u * n;
      q.transform[4 * i + 1] = u * c - r * n;
    }
    shift(&q, 0.0f, -50.0f * 3.6f, 0.0f);
    q.id = t->id * 8U + 3U;
    model(M_SAILS, q, NULL, 0.0f, w, l);
  }
  if ((t->fl & 0x800U) && l < 2) { /* what a car throws on the road at night */
    SegaModCanvasInstance q = in;
    int i;
    w.time = dark_times();
    shift(&q, 0.0f, 1.2f, 4.0f);
    for (i = 0; i < 3; ++i) {
      const float r = q.transform[4 * i + 2];
      q.transform[4 * i] *= 110.0f;
      q.transform[4 * i + 2] = q.transform[4 * i + 1];
      q.transform[4 * i + 1] = -r * 90.0f;
    }
    tint(&q, 0.55f, 0.04f, 0.03f);
    q.id = 0U;
    add(card_mesh(), GLOW_TEXTURE, SEGA_MOD_CANVAS_ADD | SEGA_MOD_CANVAS_UNLIT | SEGA_MOD_CANVAS_NO_SHADOW | SEGA_MOD_CANVAS_DOUBLE_SIDED,
        w, &q);
  }
}
static void field(float z, int left, uint32_t def, float pos) {
  static const float yellow[3] = {1.0f, 0.84f, 0.16f}, pink[3] = {0.98f, 0.42f, 0.70f}, white[3] = {0.98f, 0.96f, 0.92f},
                     rust[3] = {0.90f, 0.42f, 0.34f};
  const float *flower = def == 0x03AA92U ? yellow : def == 0x03962EU ? pink : def == 0x03818AU ? rust : white;
  const float z1 = z + 1.0f, z0 = z - 9.0f, d1 = track_distance(z1), d0 = track_distance(z0);
  int b;
  const int at = vx_floor(pos - z + 0.5f), slab = ((at / 7) % CROP_SLABS + CROP_SLABS) % CROP_SLABS;
  const float base = left ? -(ROAD_HALF + KERB) : ROAD_HALF + KERB, x1 = road_x(z1, !left) + base - cam, x0 = road_x(z0, !left) + base - cam,
              y1 = track_y(z1), y0 = track_y(z0);
  for (b = 0; b < 2; ++b) {
    SegaModCanvasInstance in = pose(x1, y1, d1, 0.0f, 0.0f, 0.0f, 1.0f);
    When w = ALWAYS;
    if (b && (land == LAND_FIELDS || land == LAND_CLIFF || def == 0x03A060U || def == 0x0C600EU)) break;
    in.transform[2] = -(x0 - x1) * U;
    in.transform[6] = -(y0 - y1) * U;
    in.transform[10] = (d0 - d1) * U;
    if (b) {
      tint(&in, flower[0], flower[1], flower[2]);
      w.detail = 6U;
    } else tint(&in, leaf_c[0], leaf_c[1], leaf_c[2]);
    in.id = 0x40000000U + (uint32_t)((at + 65536) * 4 + left * 2 + b);
    add(crop_mesh(slab, left, b), 0U, d1 > 6000.0f ? SEGA_MOD_CANVAS_NO_SHADOW : 0U, w, &in);
  }
}
static void puff(float x, float y, float z, float vx, float vy, float size, float grow, int life, int kind) {
  Puff *p = &puffs[puff_next];
  puff_next = (puff_next + 1) % PUFFS;
  p->x = x; /* from the middle of the car's road */
  p->side = car_side;
  p->y = y;
  p->z = z;
  p->vx = vx;
  p->vy = vy;
  p->size = size;
  p->grow = grow;
  p->age = 0;
  p->life = life;
  p->kind = kind;
  p->id = next_id++;
}

/* ---- the land under everything ---- */
static int half_lane(float apart) { /* whether the lane that opens between two roads is wide enough for a line of its own */
  const float g = apart - 132.0f * (float)vx_floor(apart / 132.0f);
  return apart >= 72.0f && (g < 14.0f || g > 90.0f);
}
static void marks(SegaModCanvasInstance in, int slab, int kerbs, int narrow, uint32_t flags) { /* the paint on a slab of road, and its kerbs */
  int k;
  for (k = 0; k < MARKS; ++k) {
    const float *c = mark_c[k];
    const uint32_t mesh = mark_mesh(k, slab, k == MARK_LANES && narrow ? 0 : kerbs);
    SegaModCanvasInstance q = in;
    When w = ALWAYS;
    if (!mark_there(k, slab)) continue;
    if (vx_abs(c[0] - road_c[0] * 0.385f) + vx_abs(c[1] - road_c[1] * 0.385f) + vx_abs(c[2] - road_c[2] * 0.385f) < 0.012f) continue;
    if (k >= MARK_SIDE_A) q.transform[5] = side_up * U;
    q.id += (uint32_t)(k + 1) << 25U;
    q.gloss = 0.10f;
    tint(&q, c[0], c[1], c[2]);
    w.sky = BIT(SKY_CLEAR);
    add(mesh, 0U, flags, w, &q);
    q.gloss = 0.22f;
    tint(&q, c[0] * 0.72f, c[1] * 0.73f, c[2] * 0.75f);
    w.sky = WET;
    add(mesh, 0U, flags, w, &q);
    tint(&q, 0.55f + 0.4f * c[0], 0.57f + 0.4f * c[1], 0.60f + 0.4f * c[2]);
    w.sky = BIT(SKY_SNOW);
    add(mesh, 0U, flags, w, &q);
  }
}
static void lay(SegaModCanvasInstance *in, float x1, float y1, float d1, float x0, float y0, float d0, uint32_t id) { /* from its near end to its far one */
  *in = pose(x1, y1, d1, 0.0f, 0.0f, 0.0f, 1.0f);
  in->transform[2] = -(x0 - x1) * U;
  in->transform[6] = -(y0 - y1) * U;
  in->transform[10] = (d0 - d1) * U;
  in->id = id;
}
static void sea(int side, float edge, float y, float d1, float d0, int k) { /* always level, and the foam at its edge */
  const float mid = (d0 + d1) * 0.5f, len = d0 - d1, wide = 30000.0f, out = side ? 1.0f : -1.0f,
              drop = vx_clamp((y - sea_y) / 0.17f, 0.0f, 1500.0f) + 40.0f, wash = 16.0f * vx_sin((float)last_frame * 0.035f + (float)k * 0.7f);
  SegaModCanvasInstance q = pose(edge + out * (wide * 0.5f + 30.0f), sea_y, mid, 0.0f, 0.0f, 0.0f, 1.0f);
  q.transform[0] = wide * U;
  q.transform[10] = (len + 2.0f) * U;
  q.transform[5] = U;
  tint(&q, 0.03f, 0.30f, 0.44f);
  q.gloss = 0.90f;
  add(water_mesh(), 0U, SEGA_MOD_CANVAS_NO_SHADOW | SEGA_MOD_CANVAS_MIRROR, ALWAYS, &q);
  if (d1 > 6500.0f) return;
  q = pose(edge + out * (drop + 8.0f + wash), sea_y + 1.0f, mid, 0.0f, 0.0f, 0.0f, 1.0f);
  q.transform[0] = (34.0f + 10.0f * vx_rnd(k, 3)) * U;
  q.transform[10] = (len + 2.0f) * U;
  tint(&q, 0.96f, 0.99f, 1.0f);
  q.color[3] = 0.75f;
  add(water_mesh(), 0U, SEGA_MOD_CANVAS_BLEND | SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &q);
  q.transform[3] += out * (60.0f - 2.0f * wash) * U;
  q.color[3] = 0.28f;
  q.transform[0] *= 0.6f;
  add(water_mesh(), 0U, SEGA_MOD_CANVAS_BLEND | SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &q);
}
static void ground(float pos) {
  const int near_ = vx_floor((pos - 262.0f) / (float)SLAB), first = near_ - BEHIND,
            whole = vx_floor((float)(near_ + AHEAD) / (float)FAR_SLABS) * FAR_SLABS;
  int k, step;
  for (k = first; k < whole + BEYOND; k += step) { /* slab k lies between track positions k * SLAB and (k + 1) * SLAB */
    const CourseSlab *here = course_slab(k), *next;
    float z1, z0, d1, d0, l1, l0, r1, r0, y1, y0, gap;
    int k6 = ((k % ROAD_SLABS) + ROAD_SLABS) % ROAD_SLABS, k16 = ((k % LAND_SLABS) + LAND_SLABS) % LAND_SLABS, two, joined, part, i;
    uint32_t far_;
    step = k < whole ? 1 : FAR_SLABS;
    next = course_slab(k + step);
    if (here == NULL || next == NULL) continue;
    z1 = pos - (float)(k * SLAB);
    z0 = z1 - (float)(SLAB * step);
    d1 = track_distance(z1);
    d0 = track_distance(z0);
    if (d1 < -1500.0f) continue;
    y1 = track_y(z1);
    y0 = track_y(z0);
    l1 = road_x(z1, 0) - cam;
    l0 = road_x(z0, 0) - cam;
    r1 = road_x(z1, 1) - cam;
    r0 = road_x(z0, 1) - cam;
    two = here->two && next->two;
    if (!two) l1 = r1 = track_x(z1) - cam, l0 = r0 = track_x(z0) - cam;
    joined = two && r1 - l1 < 2.0f * (ROAD_HALF + KERB);
    gap = r1 - l1 - 2.0f * (ROAD_HALF + KERB);
    far_ = d1 > 5000.0f ? SEGA_MOD_CANVAS_NO_SHADOW : 0U;
    paint_slab(here);
    for (i = 0; i < step; ++i) /* the road */
      for (part = 0; part < 1 + two; ++part) {
        const float up = part ? 1.4f : 0.0f, za = z1 - (float)(SLAB * i), zb = za - (float)SLAB; /* always on the true curve */
        const int q6 = (k6 + i) % ROAD_SLABS;
        const int kerbs = !joined || (part && r1 - l1 < 12.0f) ? 0 : 1 + part; /* right on top of the other one it has both edges */
        const uint32_t mesh = road_mesh(q6, kerbs), flags = SEGA_MOD_CANVAS_NO_SHADOW;
        SegaModCanvasInstance in;
        When w = ALWAYS;
        lay(&in, (two ? road_x(za, part) : track_x(za)) - cam, track_y(za) + up, track_distance(za), (two ? road_x(zb, part) : track_x(zb)) - cam,
            track_y(zb) + up, track_distance(zb),
            0x20000000U + (uint32_t)((k + i + 65536) * 8 + part));
        tint(&in, road_c[0], road_c[1], road_c[2]); /* dry, wet, under snow */
        in.gloss = 0.10f;
        w.sky = BIT(SKY_CLEAR);
        add(mesh, VOXEL_TEXTURE + 3U, flags, w, &in);
        in.gloss = 0.22f;
        tint(&in, road_c[0] * 0.66f, road_c[1] * 0.68f, road_c[2] * 0.72f);
        w.sky = WET;
        add(mesh, VOXEL_TEXTURE + 3U, flags | SEGA_MOD_CANVAS_MIRROR, w, &in);
        in.gloss = 0.22f;
        tint(&in, road_c[0] * 0.55f + 0.95f, road_c[1] * 0.55f + 1.0f, road_c[2] * 0.55f + 1.02f);
        w.sky = BIT(SKY_SNOW);
        add(mesh, VOXEL_TEXTURE + 3U, flags, w, &in);
        if (d1 < 8000.0f) marks(in, q6, kerbs, !half_lane(r1 - l1), flags);
      }
    for (part = 0; part < 2; ++part) { /* the land at both sides */
      const int left = part == 0, wet = here->wet[part];
      const float edge = left ? -(ROAD_HALF + KERB) : ROAD_HALF + KERB, *c = wet ? shore_c : ground_c;
      SegaModCanvasInstance in;
      When w = ALWAYS;
      lay(&in, (left ? l1 : r1) + edge, y1, d1, (left ? l0 : r0) + edge, y0, d0, 0x20000000U + (uint32_t)((k + 65536) * 8 + 2 + part));
      if (d1 < 6000.0f && !wet && LAND[land].litter != LITTERS) {
        SegaModCanvasInstance q = in;
        w.detail = 6U;
        w.sky = (uint8_t)~BIT(SKY_SNOW) & 15U;
        q.id += 2U;
        add(litter_mesh(LAND[land].litter, k & (LITTER_SLABS - 1), left), 0U, far_ | SEGA_MOD_CANVAS_NO_SHADOW, w, &q);
        w = ALWAYS;
      }
      if (!wet) in.transform[5] = relief_of(here, part) * U;
      tint(&in, c[0], c[1], c[2]);
      w.sky = (uint8_t)~BIT(SKY_SNOW) & 15U;
      add(step > 1 ? far_land_mesh(k16, left, wet) : land_mesh(k16, left, wet), 0U, far_, w, &in);
      tint(&in, 0.90f + 0.08f * c[0], 0.93f + 0.05f * c[1], 0.99f);
      w.sky = BIT(SKY_SNOW);
      add(step > 1 ? far_land_mesh(k16, left, wet) : land_mesh(k16, left, wet), 0U, far_, w, &in);
      if (wet) sea(part, (left ? l1 : r1) + edge, y1, d1, d0, k);
    }
    if (two && gap > -60.0f) { /* the ground between the two roads */
      SegaModCanvasInstance q;
      lay(&q, (l1 + r1) * 0.5f, y1 - 1.5f, d1, (l0 + r0) * 0.5f, y0 - 1.5f, d0, 0x30000000U + (uint32_t)(k + 65536));
      q.transform[0] = (vx_max(gap, r0 - l0 - 2.0f * (ROAD_HALF + KERB)) + 60.0f) * U;
      shift(&q, 0.0f, 0.0f, -0.5f);
      tint(&q, ground_c[0], ground_c[1], ground_c[2]);
      add(water_mesh(), 0U, SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &q);
      if (gap > 160.0f && step == 1 && d1 < 6000.0f && LAND[land].litter != LITTERS)
        for (part = 0; part < 2; ++part) { /* what grows there, from both edges */
          When w = ALWAYS;
          lay(&q, part ? r1 - ROAD_HALF - KERB : l1 + ROAD_HALF + KERB, y1 - 1.5f, d1, part ? r0 - ROAD_HALF - KERB : l0 + ROAD_HALF + KERB, y0 - 1.5f, d0,
              0x20000000U + (uint32_t)((k + 65536) * 8 + 6 + part));
          q.transform[0] *= vx_min(1.0f, gap / 1700.0f);
          w.detail = 6U;
          w.sky = (uint8_t)~BIT(SKY_SNOW) & 15U;
          add(litter_mesh(LAND[land].litter, k & (LITTER_SLABS - 1), part), 0U, SEGA_MOD_CANVAS_NO_SHADOW, w, &q);
        }
    }
  }
}
static void dressing(float pos, uint32_t frame) { /* the package's own scenery, well away from the road so nobody takes it for something to hit */
  const int step = 9, first = vx_floor((pos - 262.0f) / (float)step) - 8;
  int k, i;
  for (k = first; k < first + 125; ++k) {
    const CourseSlab *q = course_slab(vx_floor((float)(k * step) / (float)SLAB));
    if (q == NULL) continue;
    land = LAND_OF[q->stage < SKY_STAGES ? q->stage : 0];
    for (i = 0; i < 6; ++i) {
      const uint32_t h = vx_hash(k * 8 + i, 77 + land);
      const int left = i & 1, wet = q->wet[left ? 0 : 1];
      const float off = 620.0f + (float)((h >> 4U) % 3000U) * (1.0f + (float)(i / 2)), z = pos - (float)(k * step),
                  x = side_to_x(left, off);
      Thing t;
      if (q->fork && left != q->side && off + 300.0f > (float)q->wide - 2.0f * (ROAD_HALF + KERB)) continue; /* between the two roads */
      if (h % 100U >= (land == LAND_COAST || land == LAND_SHORE                            ? 46U
                       : land == LAND_ALPS || land == LAND_SNOW                            ? 52U
                       : land == LAND_FIELDS || land == LAND_EVENING || land == LAND_CLIFF ? 34U
                                                                                           : 26U) ||
          (wet && off < 9000.0f))
        continue;
      t.model = land == LAND_COAST                            ? (off < 1500.0f && (h >> 20U) % 3U == 0U ? M_TENT
                                                                 : (h >> 20U) % 4U == 0U                ? M_BUSH
                                                                                                        : M_PALM + (int)((h >> 22U) % 3U))
                : land == LAND_ALPS || land == LAND_SNOW      ? M_PINE
                : land == LAND_SHORE                          ? ((h >> 20U) % 4U ? M_BUSH : M_ROCK)
                : land == LAND_VINES                          ? ((h >> 20U) % 3U ? M_VINE : M_OAK)
                : land == LAND_SAVANNA                        ? ((h >> 20U) % 3U ? M_FLOWER : M_BLOSSOM)
                : land == LAND_CLIFF                          ? ((h >> 20U) % 3U ? M_BUSH : M_CLIFF)
                : land == LAND_FIELDS || land == LAND_EVENING ? ((h >> 20U) % 3U ? M_BUSH : M_OAK)
                : land == LAND_DUNES                          ? M_DUNE
                : land == LAND_SCRUB                          ? ((h >> 20U) % 3U ? M_SCRUB : M_BARE)
                : land == LAND_FARM                           ? ((h >> 20U) % 3U ? M_BUSH : M_OAK)
                : land == LAND_DESERT                         ? ((h >> 20U) % 3U ? M_CACTUS : M_ROCK)
                : land == LAND_STONE                          ? M_ROCK
                                                              : M_DEAD2;
      t.z = z;
      t.x = x;
      t.yaw = t.model == M_VINE ? 0.0f : (float)(h >> 24U) * 0.0245f;
      t.first = -1;
      t.road = left ? ROAD_LEFT : ROAD_RIGHT;
      t.def = 0;
      t.fl = 0U;
      t.id = 0x1000000U + (uint32_t)((k + 65536) * 8 + i);
      thing(&t, pos, frame);
    }
  }
  for (k = vx_floor((pos - 262.0f) / 40.0f) - 1; k < vx_floor((pos - 262.0f) / 40.0f) + 14;
       ++k) { /* lamps along the road, only after dark */
    const int left = k & 1;
    const float z = pos - (float)(k * 40), d = track_distance(z),
                x = road_x(z, !left) + side_to_x(left, 24.0f) - cam,
                y = track_y(z);
    SegaModCanvasInstance in = pose(x, y, d, left ? 0.0f : PI, 0.0f, 0.0f, 1.0f);
    When w = ALWAYS;
    SegaModCanvasLamp lamp;
    if (d < -900.0f) continue;
    w.time = dark_times();
    in.id = 0x50000000U + (uint32_t)(k + 65536);
    model(M_LAMPPOST, in, NULL, 0.0f, w, d < 3000.0f ? 0 : 1);
    if (d < 4200.0f) {
      lamp.position[0] = (x + (left ? 28.0f : -28.0f)) * U;
      lamp.position[1] = (y + 255.0f) * U;
      lamp.position[2] = -d * U;
      lamp.range = 24.0f;
      lamp.color[0] = 2.8f;
      lamp.color[1] = 2.1f;
      lamp.color[2] = 1.25f;
      lamp.cone = 0.0f;
      lamp.direction[0] = 0.0f;
      lamp.direction[1] = -1.0f;
      lamp.direction[2] = 0.0f;
      lamp.reserved = 0.0f;
      when(w);
      (void)canvas->lamp(&lamp);
    }
  }
}

/* ---- the sky's inhabitants, the hills, the weather ---- */
static void sky_follow(void) {
  if (sky_cut && stage_no != sky_on) {
    sky_on = sky_step(canvas, stage_no, SKY_H) ? stage_no : -1;
    sky_next = -1;
  }
  if (!sky_cut && stage_no != sky_on) { /* the next sky is painted on the way, then comes up over the old one */
    if (sky_next != stage_no) sky_fade = 0.0f;
    sky_next = stage_no;
    if (sky_step(canvas, stage_no, 8) && (sky_fade += 0.015f) >= 1.0f) {
      sky_on = stage_no;
      sky_next = -1;
    }
  }
  sky_cut = 0;
}
static void far_away(uint32_t frame) {
  int k;
  sky_follow();
  for (k = 0; k < 2; ++k) { /* the painted sky, for the stage's own time and dry air */
    const int which = k ? sky_next : sky_on;
    SegaModCanvasInstance in = pose(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    const float c = vx_cos(heading), s = vx_sin(heading);
    When w = ALWAYS;
    if (which < 0 || !sky_ready(canvas, which) || (k && sky_fade <= 0.0f)) continue;
    in.transform[0] = in.transform[10] = c;
    in.transform[2] = s;
    in.transform[8] = -s;
    in.transform[5] = 1.0f;
    in.color[3] = k ? sky_fade : 1.0f;
    in.id = 0x60000100U + (uint32_t)k;
    w.time = BIT(TIME_STAGE);
    w.sky = BIT(SKY_CLEAR) | BIT(SKY_WET);
    add(SKY_MESH, SKY_TEXTURE + (uint32_t)which,
        SEGA_MOD_CANVAS_SKY | SEGA_MOD_CANVAS_NEAREST | SEGA_MOD_CANVAS_DOUBLE_SIDED | SEGA_MOD_CANVAS_NO_SHADOW |
            (k ? SEGA_MOD_CANVAS_BLEND : 0U),
        w, &in);
  }
  for (k = 0; k < HILLS; ++k)
    if (hill_up[k] > 0.02f) {
      const float r = 31000.0f;
      SegaModCanvasInstance in = pose(0.0f, 40.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
      const float a = heading, c = vx_cos(a), s = vx_sin(a);
      When w = ALWAYS;
      in.transform[0] = c * r * U;
      in.transform[2] = s * r * U;
      in.transform[8] = -s * r * U;
      in.transform[10] = c * r * U;
      in.transform[5] = r * U * (0.05f + 0.95f * hill_up[k]);
      in.id = 0x60000000U + (uint32_t)k;
      if (land == LAND_DUSK) tint(&in, 0.55f, 0.38f, 0.42f);
      if (land == LAND_EVENING) tint(&in, 0.80f, 0.62f, 0.95f);
      w.sky = (uint8_t)~BIT(SKY_SNOW) & 15U;
      w.time = (uint8_t)((BIT(TIMES) - 1U) & ~BIT(TIME_STAGE));
      add(hills_mesh(k), 0U, SEGA_MOD_CANVAS_NO_SHADOW, w, &in);
      w.time = BIT(TIME_STAGE);
      w.sky = BIT(SKY_RAIN);
      add(hills_mesh(k), 0U, SEGA_MOD_CANVAS_NO_SHADOW, w, &in);
      w.time = (uint8_t)(BIT(TIMES) - 1U);
      tint(&in, 1.5f, 1.4f, 1.5f);
      w.sky = BIT(SKY_SNOW);
      add(hills_mesh(k), 0U, SEGA_MOD_CANVAS_NO_SHADOW, w, &in);
    }
  if (land == LAND_COAST || land == LAND_SHORE)
    for (k = 0; k < 7; ++k) {
      const float a = (float)frame * 0.006f * (1.0f + 0.13f * (float)k) + (float)k * 1.7f, rad = 300.0f + 130.0f * (float)k;
      SegaModCanvasInstance in = pose(-700.0f + rad * vx_cos(a), 420.0f + 60.0f * (float)k + 30.0f * vx_sin(a * 2.3f),
                                      2600.0f + 500.0f * (float)k + rad * vx_sin(a), -a, 0.0f, 0.25f, 1.0f);
      When w = ALWAYS;
      w.sky = BIT(SKY_CLEAR) | BIT(SKY_WET);
      in.id = 0x61000000U + (uint32_t)k;
      model(((frame / 7U + (uint32_t)k * 3U) / 2U) & 1U ? M_GULL0 : M_GULL1, in, NULL, 0.0f, w, 0);
    }
  if (land == LAND_ALPS || land == LAND_FIELDS || land == LAND_COAST || land == LAND_SHORE || land == LAND_VINES)
    for (k = 0; k < 3; ++k) {
      const float a = -heading + (float)k * 2.1f - 0.7f, d = 9000.0f + 2600.0f * (float)k;
      SegaModCanvasInstance in = pose(vx_sin(a) * d, 1700.0f + 500.0f * (float)k + 60.0f * vx_sin((float)frame * 0.008f + (float)k),
                                      vx_cos(a) * d, (float)frame * 0.002f, 0.0f, 0.0f, 1.0f);
      When w = ALWAYS;
      w.sky = BIT(SKY_CLEAR) | BIT(SKY_WET);
      w.time = lit_times();
      in.id = 0x61000100U + (uint32_t)k;
      model(M_BALLOON, in, NULL, 0.0f, w, 1);
    }
}
static void weather(uint32_t frame, float speed) {
  int k;
  for (k = 0; k < 700; ++k) { /* drops: each falls through its own box again and again */
    const float fall = 46.0f + 10.0f * vx_rnd(k, 1), box = 900.0f, f = (float)(frame % 262144U), run = vx_rnd(k, 2) * box + f * fall;
    const int turn = vx_floor(run / box);
    const float y = box - (run - (float)turn * box) - 60.0f, d = vx_rnd(k * 3, turn) * 1500.0f - 60.0f,
                x = (vx_rnd(k * 3 + 1, turn) - 0.5f) * 1500.0f;
    SegaModCanvasInstance in = pose(x, y, d - speed * 0.04f * (box - y) * 0.1f, 0.0f, -speed * 0.0022f, 0.0f, 1.0f);
    When w = ALWAYS;
    int i;
    w.sky = BIT(SKY_RAIN);
    for (i = 0; i < 3; ++i) {
      in.transform[4 * i] *= 0.8f;
      in.transform[4 * i + 1] *= 34.0f;
      in.transform[4 * i + 2] *= 0.8f;
    }
    tint(&in, 0.55f, 0.62f, 0.72f);
    in.color[3] = 0.30f;
    in.id = 0x62000000U + (uint32_t)(k * 64 + (turn & 63));
    add(cube_mesh(), 0U, SEGA_MOD_CANVAS_BLEND | SEGA_MOD_CANVAS_UNLIT | SEGA_MOD_CANVAS_NO_SHADOW, w, &in);
  }
  for (k = 0; k < 900; ++k) {
    const float fall = 6.0f + 4.0f * vx_rnd(k, 11), box = 800.0f, f = (float)(frame % 262144U), run = vx_rnd(k, 12) * box + f * fall;
    const int turn = vx_floor(run / box);
    const float part = run - (float)turn * box, y = box - part - 40.0f, toward = part * speed * 0.055f,
                d = vx_rnd(k * 5, turn) * 3200.0f + 1500.0f - toward * 6.0f,
                x = (vx_rnd(k * 5 + 1, turn) - 0.5f) * 2200.0f + 26.0f * vx_sin(part * 0.03f + (float)k),
                size = 2.2f + 3.0f * vx_rnd(k, 13);
    SegaModCanvasInstance in;
    When w = ALWAYS;
    if (d < -100.0f) continue;
    in = pose(x, y, d, (float)k + part * 0.02f, part * 0.03f, 0.0f, size);
    w.sky = BIT(SKY_SNOW);
    tint(&in, 0.97f, 0.98f, 1.0f);
    in.glow = 0.25f;
    in.id = 0x63000000U + (uint32_t)(k * 64 + (turn & 63));
    add(cube_mesh(), 0U, SEGA_MOD_CANVAS_NO_SHADOW, w, &in);
  }
}
static void particles(float pos, float moved) {
  int k;
  for (k = 0; k < PUFFS; ++k) {
    Puff *p = &puffs[k];
    const float age = (float)p->age / (float)(p->life > 0 ? p->life : 1);
    float z, d;
    SegaModCanvasInstance in;
    if (p->life == 0 || p->age >= p->life) continue;
    ++p->age;
    p->z += moved * (p->kind == 2 ? 0.80f : 0.95f - 0.25f * age); /* the car's wake takes it along for a while */
    p->x += p->vx;
    p->y += p->vy;
    if (p->kind == 2) p->vy -= 0.45f;
    if (p->y < 1.0f) {
      p->y = 1.0f;
      p->vy = p->kind == 2 ? -p->vy * 0.4f : 0.0f;
    }
    p->vx *= 0.95f;
    z = pos - p->z;
    d = track_distance(z);
    if (d < -300.0f || d > 4000.0f) continue;
    in = pose(road_x(z, p->side) + p->x - cam, track_y(z) + p->y, d, 0.0f, 0.0f, 0.0f,
              p->size + p->grow * (float)p->age);
    in.id = 0x64000000U + p->id;
    if (p->kind == 2) {
      in.glow = 5.0f;
      tint(&in, 1.0f, 0.65f, 0.2f);
      add(cube_mesh(), 0U, SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &in);
    } else {
      const float *c = p->kind == 1 ? ground_c : LAND[LAND_SNOW].ground;
      tint(&in, c[0], c[1], c[2]);
      in.glow = p->kind == 1 ? 0.10f : 0.22f; /* the light goes through it */
      in.color[3] = (p->kind == 1 ? 0.55f : 0.62f) * (1.0f - age) * (age < 0.1f ? age * 10.0f : 1.0f);
      if (crash_t == 0) /* thin before the car's back: the driver must see it */
        in.color[3] *= 1.0f - 0.80f * (1.0f - vx_smooth(34.0f, 84.0f, vx_abs(road_x(CAR_Z, p->side) + p->x - cam))) * (1.0f - vx_smooth(CAR_D - 60.0f, CAR_D - 34.0f, d));
      add(card_mesh(), SOFT_TEXTURE, SEGA_MOD_CANVAS_BLEND | SEGA_MOD_CANVAS_BILLBOARD | SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &in);
    }
  }
  if (confetti > 0) {
    static const float C[5][3] = {{1, 0.2f, 0.25f}, {1, 0.8f, 0.15f}, {0.2f, 0.7f, 1}, {0.35f, 0.9f, 0.35f}, {1, 0.45f, 0.8f}};
    const float t = (float)(200 - confetti);
    --confetti;
    for (k = 0; k < 220; ++k) {
      const float y = 420.0f - t * (2.2f + 2.4f * vx_rnd(k, 31)) + 260.0f * vx_rnd(k, 32);
      SegaModCanvasInstance in;
      if (y < 0.0f) continue;
      in = pose((vx_rnd(k, 33) - 0.5f) * 1100.0f + 20.0f * vx_sin(t * 0.08f + (float)k), y, 260.0f + 900.0f * vx_rnd(k, 34),
                t * 0.1f + (float)k, t * 0.13f * (1.0f + vx_rnd(k, 35)), 0.0f, 1.0f);
      {
        int i;
        for (i = 0; i < 3; ++i) {
          in.transform[4 * i] *= 7.0f;
          in.transform[4 * i + 1] *= 0.8f;
          in.transform[4 * i + 2] *= 4.5f;
        }
      }
      tint(&in, C[k % 5][0], C[k % 5][1], C[k % 5][2]);
      in.glow = 0.35f;
      in.id = 0x65000000U + (uint32_t)k;
      add(cube_mesh(), 0U, SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &in);
    }
  }
}

/* ---- the player's car ---- */
#define PAINTS 7U
static const float PAINT[PAINTS][3] = {{0.84f, 0.02f, 0.03f}, {1.0f, 0.74f, 0.05f},  {0.05f, 0.25f, 0.80f}, {0.95f, 0.95f, 0.93f},
                                       {0.06f, 0.06f, 0.08f}, {0.02f, 0.55f, 0.42f}, {0.95f, 0.32f, 0.62f}};
/* The accident, as the game tells it: the car goes over in three hops that grow smaller, side on; the two are thrown out, tumble before it and end
 * up on the road, he on his hands, she on her knees. t counts pictures. */
typedef struct {
  float t0, t1, high;
} Hop;
static float hop(const Hop *h, int n, float t, float *turns) { /* how high; and how many hops are done */
  int k;
  for (k = 0; k < n; ++k)
    if (t < h[k].t1) {
      const float p = vx_clamp((t - h[k].t0) / (h[k].t1 - h[k].t0), 0.0f, 1.0f);
      *turns = (float)k + p;
      return 4.0f * h[k].high * p * (1.0f - p);
    }
  *turns = (float)n;
  return 0.0f;
}
#define WRECK_ROLLS 118.0f
static float wreck_car(float t, float *roll, float *away) {
  static const Hop H[3] = {{0.0f, 30.0f, 150.0f}, {30.0f, 78.0f, 118.0f}, {78.0f, WRECK_ROLLS, 74.0f}};
  float turns;
  const float y = hop(H, 3, t, &turns);
  *roll = -2.0f * PI * turns;
  *away = 135.0f * vx_smooth(0.0f, 66.0f, t);
  return y;
}
static void thrown(float t, float y) {
  static const Hop MAN[3] = {{0.0f, 26.0f, 92.0f}, {26.0f, 52.0f, 48.0f}, {52.0f, 62.0f, 7.0f}},
                   WOMAN[3] = {{0.0f, 16.0f, 78.0f}, {16.0f, 42.0f, 66.0f}, {42.0f, 54.0f, 9.0f}};
  static const float TUMBLE[2][4] = {{0.0f, 1.0f, 1.75f, 1.75f}, {0.0f, 0.75f, 2.25f, 2.25f}}; /* whole turns by the end of each hop */
  int who;
  for (who = 0; who < 2; ++who) {
    float turns;
    const float up = hop(who ? WOMAN : MAN, 3, t, &turns), out = vx_smooth(0.0f, 56.0f, t), rise = who ? 86.0f : 68.0f;
    const int sits = t >= rise, n = (int)turns < 3 ? (int)turns : 2;
    const float over = 2.0f * PI * vx_mix(TUMBLE[who][n], TUMBLE[who][n + 1], turns - (float)n),
                flat = vx_abs(vx_cos(over)) * 26.0f + 7.0f; /* the middle of the body above the ground */
    const float half = 0.5f * FIGURE_UNIT;
    SegaModCanvasInstance in = pose(who ? 16.0f + 26.0f * out : -16.0f - 34.0f * out, y + (sits ? 0.0f : up + flat), CAR_D - 30.0f * out,
                                    sits ? (who ? 2.3f : -1.15f) : (who ? 0.7f : -0.9f) * turns, sits ? 0.0f : who ? over : -over, 0.0f, 1.0f);
    if (sits) in.transform[7] += 3.0f * U * (1.0f - vx_smooth(rise, rise + 10.0f, t));
    shift(&in, 0.0f, sits ? 0.0f : -56.0f * half, 44.0f * half);
    in.gloss = 0.08f;
    in.id = 0x65000000U + (uint32_t)who;
    add(model_id((who ? M_WOMAN : M_MAN) + sits, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, ALWAYS, &in);
  }
}
/* The car that falls to pieces at some of the goals: frames since each thing happened to it, 0 = not yet. */
static struct {
  int on, door, off, lids;
} broken;
static float sprung(int age, float to) { /* flies open and swings until it rests */
  const float t = (float)age;
  return age <= 0 ? 0.0f : to * (1.0f - vx_cos(t * 0.28f) * (1.0f - vx_smooth(0.0f, 46.0f, t)));
}
static void lid(int k, SegaModCanvasInstance q) {
  When w = ALWAYS;
  int i;
  add(model_id(M_LIDS + 2 * k + 1, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, ALWAYS, &q);
  for (i = 0; i < (int)PAINTS; ++i) {
    SegaModCanvasInstance p = q;
    w.paint = (uint8_t)BIT(i);
    tint(&p, PAINT[i][0], PAINT[i][1], PAINT[i][2]);
    p.gloss = 0.26f;
    add(model_id(M_LIDS + 2 * k, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, w, &p);
  }
}
static void lids(SegaModCanvasInstance car_) { /* in the car's own frame: 0 at its tail, forward is away */
  SegaModCanvasInstance q = car_;
  const float drop = vx_smooth(0.0f, 26.0f, (float)broken.off), hop = vx_abs(vx_sin(drop * 9.4f)) * (1.0f - drop);
  shift(&q, 1.5f, 25.0f, -109.0f); /* the bonnet, by the windscreen; one hinge has given way */
  frame_turn(&q, sprung(broken.lids - 3, 0.62f));
  frame_nod(&q, -0.15f + sprung(broken.lids, 1.05f));
  lid(LID_BONNET, q);
  q = car_;
  shift(&q, 0.0f, 28.0f, -49.5f); /* the engine's, by the seats */
  frame_turn(&q, PI + sprung(broken.lids - 6, 0.30f));
  frame_nod(&q, sprung(broken.lids - 4, 1.10f));
  lid(LID_ENGINE, q);
  q = car_;
  shift(&q, -39.5f - 13.0f * drop, 18.0f - 15.5f * drop + 5.0f * hop, -101.0f); /* the door: at its front hinge, then on the road */
  frame_turn(&q, PI);
  frame_turn(&q, -sprung(broken.door, 0.95f) * (1.0f - 0.75f * drop));
  frame_tip(&q, vx_mix(0.5f * PI, 0.04f, drop) + 0.5f * hop);
  lid(LID_DOOR, q);
}
static void car(float x, float y, float d, float yaw, float pitch, float roll, float steer, uint32_t frame, int kmh, int crash, int crew) {
  SegaModCanvasInstance in = pose(x, y, d, yaw, pitch, roll, 1.0f);
  const int shell = broken.on ? M_WRECK : M_CAR;
  int k;
  When w = ALWAYS;
  const float sag = sprung(broken.lids - 2, 1.0f);
  if (crash) shift(&in, 0.0f, -20.0f, 0.0f); /* it tumbles about its middle */
  shift(&in, 0.0f, 0.0f, 75.0f);
  if (broken.lids > 0) shift(&in, 0.0f, -2.5f * sag, 0.0f);
  in.id = 1U;
  for (k = 0; k < (int)PAINTS; ++k) {
    SegaModCanvasInstance q = in;
    w.paint = (uint8_t)BIT(k);
    if (!model_has(shell, 0, PART_PAINT)) break;
    tint(&q, PAINT[k][0], PAINT[k][1], PAINT[k][2]);
    q.gloss = 0.26f;
    add(model_id(shell, 0, PART_PAINT), VOXEL_TEXTURE, 0U, w, &q);
  }
  if (broken.on) lids(in);
  w = ALWAYS;
  {
    SegaModCanvasInstance q = in;
    q.gloss = 0.12f;
    add(model_id(shell, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, w, &q);
    if (crew) add(model_id(M_CREW, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, w, &q);
    q = in;
    q.gloss = 0.95f;
    tint(&q, 0.75f, 0.90f, 1.0f);
    q.color[3] = 0.22f;
    w.camera = (uint8_t)((BIT(CAMERAS) - 1U) & ~BIT(CAM_DRIVER)); /* he looks through it */
    add(model_id(shell, 0, PART_GLASS), 0U, SEGA_MOD_CANVAS_BLEND | SEGA_MOD_CANVAS_NO_SHADOW | SEGA_MOD_CANVAS_DOUBLE_SIDED, w, &q);
    w.camera = ALWAYS.camera;
    for (k = 0; k < 2; ++k) {
      w.time = k ? dark_times() : lit_times();
      q = in;
      q.glow = brake ? 5.0f : k ? 1.7f : 0.30f;
      add(model_id(shell, 0, PART_TAIL), 0U, 0U, w, &q);
      q.glow = k ? 5.0f : 0.4f;
      add(model_id(shell, 0, PART_HEAD), 0U, 0U, w, &q);
    }
  }
  for (k = 0; k < 4; ++k) {
    const float side = (k & 1) ? 38.0f : -38.0f, back = (k < 2 ? (float)HERO_REAR : (float)HERO_FRONT) + 0.5f, a = roll_wheel;
    SegaModCanvasInstance q = in;
    const float c = vx_cos(a), s = vx_sin(a), e = k < 2 ? 0.0f : steer * 0.8f, ce = vx_cos(e), se = vx_sin(e);
    int i;
    shift(&q, side, 9.5f * 1.15f, -back * HERO_UNIT);
    if (broken.lids > 0) { /* the axles have given way */
      shift(&q, 0.0f, -3.0f * sag, 0.0f);
      frame_tip(&q, (side > 0.0f ? 0.34f : -0.34f) * sag);
    }
    for (i = 0; i < 3; ++i) {
      const float r = q.transform[4 * i], b = q.transform[4 * i + 2];
      q.transform[4 * i] = r * ce - b * se;
      q.transform[4 * i + 2] = b * ce + r * se;
    }
    for (i = 0; i < 3; ++i) {
      const float u = q.transform[4 * i + 1], b = q.transform[4 * i + 2];
      q.transform[4 * i + 1] = u * c + b * s;
      q.transform[4 * i + 2] = b * c - u * s;
    }
    shift(&q, 0.0f, -9.5f * 1.15f, 9.5f * 1.15f);
    q.id = kmh > 60 ? 0U : 2U + (uint32_t)k;
    q.gloss = 0.2f;
    add(model_id(M_WHEEL, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, ALWAYS, &q);
  }
  if (kmh > 25 && crew) {
    SegaModCanvasInstance q = in;
    shift(&q, 15.0f, 29.25f, -47.5f);
    q.id = 0U;
    add(model_id(((frame / 3U) & 1U) ? M_HAIR1 : M_HAIR0, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, ALWAYS, &q);
  }
  {
    SegaModCanvasLamp lamp;
    int i;
    w = ALWAYS;
    w.time = dark_times();
    when(w);
    for (i = 0; i < 3; ++i) {
      lamp.direction[i] = -in.transform[4 * i + 2] / U;
    }
    lamp.direction[1] -= 0.05f;
    lamp.reserved = 0.0f;
    for (k = 0; k < 2; ++k) {
      SegaModCanvasInstance q = in;
      shift(&q, k ? 26.0f : -26.0f, 14.0f, -170.0f);
      for (i = 0; i < 3; ++i) lamp.position[i] = q.transform[4 * i + 3];
      lamp.range = 85.0f;
      lamp.color[0] = 6.0f;
      lamp.color[1] = 5.6f;
      lamp.color[2] = 4.6f;
      lamp.cone = 26.0f;
      (void)canvas->lamp(&lamp);
    }
    {
      SegaModCanvasInstance q = in;
      shift(&q, 0.0f, 20.0f, 14.0f);
      for (i = 0; i < 3; ++i) {
        lamp.position[i] = q.transform[4 * i + 3];
        lamp.direction[i] = 0.0f;
      }
      lamp.direction[1] = -1.0f;
      lamp.range = 5.0f;
      lamp.color[0] = brake ? 6.0f : 2.2f;
      lamp.color[1] = lamp.color[2] = brake ? 0.35f : 0.12f;
      lamp.cone = 0.0f;
      (void)canvas->lamp(&lamp);
    }
  }
}

static void small_car(SegaModCanvasInstance in) { /* without the lamps and the smoke: it stands in a picture */
  int k;
  When w = ALWAYS;
  shift(&in, 0.0f, 0.0f, 75.0f);
  for (k = 0; k < (int)PAINTS; ++k) {
    SegaModCanvasInstance q = in;
    w.paint = (uint8_t)BIT(k);
    tint(&q, PAINT[k][0], PAINT[k][1], PAINT[k][2]);
    q.gloss = 0.26f;
    add(model_id(M_CAR, 0, PART_PAINT), VOXEL_TEXTURE, 0U, w, &q);
  }
  add(model_id(M_CAR, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, ALWAYS, &in);
  add(model_id(M_CREW, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, ALWAYS, &in);
  add(model_id(M_CAR, 0, PART_HEAD), 0U, 0U, ALWAYS, &in);
  add(model_id(M_CAR, 0, PART_TAIL), 0U, 0U, ALWAYS, &in);
  for (k = 0; k < 4; ++k) {
    SegaModCanvasInstance q = in;
    shift(&q, (k & 1) ? 38.0f : -38.0f, 0.0f, (9.5f * 1.15f) - ((k < 2 ? (float)HERO_REAR : (float)HERO_FRONT) + 0.5f) * HERO_UNIT);
    add(model_id(M_WHEEL, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, ALWAYS, &q);
  }
  {
    SegaModCanvasInstance q = in;
    q.gloss = 0.95f;
    tint(&q, 0.75f, 0.90f, 1.0f);
    q.color[3] = 0.22f;
    add(model_id(M_CAR, 0, PART_GLASS), 0U, SEGA_MOD_CANVAS_BLEND | SEGA_MOD_CANVAS_NO_SHADOW | SEGA_MOD_CANVAS_DOUBLE_SIDED, ALWAYS, &q);
  }
}

/* ---- cameras and light ---- */
enum { SHOW_RACE, SHOW_TITLE, SHOW_MUSIC };
static int showing;
static int whirl = -1, party, party_age, skid_in;
static float goal_d; /* how far the GOAL still is */
static float spin; /* how far the car is turned from its way */
static void point(float *o, float x, float y, float d) {
  o[0] = x * U;
  o[1] = y * U;
  o[2] = -d * U;
}
static void cameras(uint32_t frame, float yaw, float pitch, float car_y, float shake) {
  SegaModCanvasCamera c;
  When w = ALWAYS;
  int k;
  const float v = view_slope;
  for (k = 0; k < CAMERAS; ++k) {
    c.up[0] = 0.0f;
    c.up[1] = 1.0f;
    c.up[2] = 0.0f;
    c.near_z = 0.35f;
    c.far_z = 1500.0f;
    c.id = 1U;
    point(c.pivot, 0.0f, car_y + 24.0f, CAR_D);
    switch (party && k == CAM_DRIVER ? CAM_CHASE : k) { /* at the goal he is not in the car any more */
    case CAM_CHASE:
      point(c.eye, lag * 1.6f, vx_max(116.0f - 309.0f * v, track_y(257.0f) + 70.0f) + shake, 62.0f);
      point(c.target, -lag * 0.5f + turns_off * 0.35f, 58.0f + 289.0f * v, 660.0f);
      c.up[0] = -lag * 0.0011f;
      c.fov_y = 47.0f;
      break;
    case CAM_ORIGINAL:
      point(c.eye, 0.0f, vx_max(64.0f - 371.0f * v, track_y(260.0f) + 50.0f), 0.0f);
      point(c.target, 0.0f, 64.0f + 48.0f * 1000.0f / 280.0f + 629.0f * v, 1000.0f);
      c.fov_y = 43.6f;
      break;
    case CAM_LOW:
      point(c.eye, -74.0f + lag, vx_max(30.0f - 213.0f * v, track_y(252.0f) + 18.0f) + shake, 158.0f);
      point(c.target, 34.0f + yaw * 200.0f, 52.0f + 389.0f * v, 760.0f);
      c.fov_y = 58.0f;
      break;
    case CAM_DRIVER: { /* his head goes with the car */
      const SegaModCanvasInstance q =
          pose(1.2f * (float)skid_in, car_y, CAR_D, yaw + spin, pitch * vx_cos(spin), pitch * vx_sin(spin) - 0.22f * yaw, 1.0f);
      const float *m = q.transform, at[3] = {-15.5f, 39.5f + shake * 0.6f, -2.0f};
      const float ahead[3] = {-15.5f + 7.5f + 0.85f * turns_off * 0.30f, -5.5f, -1000.0f};
      float e[3], t[3];
      int i;
      for (i = 0; i < 3; ++i) {
        e[i] = (m[4 * i] * at[0] + m[4 * i + 1] * at[1] + m[4 * i + 2] * at[2] + m[4 * i + 3]) / U;
        t[i] = (m[4 * i] * ahead[0] + m[4 * i + 1] * ahead[1] + m[4 * i + 2] * ahead[2] + m[4 * i + 3]) / U;
      }
      point(c.eye, e[0], e[1], -e[2]);
      point(c.target, t[0], t[1], -t[2]);
      c.up[0] = yaw * 0.25f;
      c.fov_y = 64.0f;
      c.near_z = 0.12f;
      break;
    }
    case CAM_AIR:
      point(c.eye, lag * 2.0f, 660.0f, -330.0f);
      point(c.target, turns_off * 0.3f, 0.0f, 640.0f);
      c.fov_y = 46.0f;
      break;
    default: { /* a film of the drive: a new shot every few seconds */
      const uint32_t shot = frame / 330U;
      const float t = (float)(frame % 330U) / 330.0f;
      c.id = 100U + (shot & 0xFFFFU);
      switch (shot % 5U) {
      case 0U: {
        const float a = 0.6f + t * 1.5f;
        point(c.eye, 330.0f * vx_sin(a), car_y + 62.0f + 40.0f * t, CAR_D - 330.0f * vx_cos(a));
        point(c.target, 0.0f, car_y + 26.0f, CAR_D);
        c.fov_y = 40.0f;
        break;
      }
      case 1U:
        point(c.eye, -118.0f, car_y + 15.0f, CAR_D + 40.0f + 110.0f * t);
        point(c.target, 10.0f, car_y + 22.0f, CAR_D + 10.0f);
        c.fov_y = 50.0f;
        break;
      case 2U:
        point(c.eye, 260.0f - 420.0f * t, car_y + 40.0f, CAR_D + 430.0f - 60.0f * t);
        point(c.target, 0.0f, car_y + 26.0f, CAR_D);
        c.fov_y = 34.0f;
        break;
      case 3U:
        point(c.eye, 0.0f, 360.0f - 210.0f * t, -40.0f + 20.0f * t);
        point(c.target, 0.0f, car_y + 20.0f, CAR_D + 260.0f * t);
        c.fov_y = 44.0f;
        break;
      default:
        point(c.eye, 130.0f, car_y + 30.0f, CAR_D - 210.0f + 60.0f * t);
        point(c.target, -40.0f, car_y + 40.0f, CAR_D + 500.0f);
        c.fov_y = 54.0f;
        break;
      }
      break;
    }
    }
    w.camera = (uint8_t)BIT(k);
    when(w);
    (void)canvas->camera(&c);
  }
}
static void light(uint32_t frame) {
  int t, s, i;
  When w = ALWAYS;
  for (t = 0; t < TIMES; ++t)
    for (s = 0; s < SKIES; ++s) {
      Light l = t == TIME_STAGE ? own : t == TIME_DAY ? DAY : t == TIME_SUNSET ? SUNSET : NIGHT;
      SegaModCanvasEnvironment e;
      const float grey = 0.30f * l.low[0] + 0.55f * l.low[1] + 0.15f * l.low[2];
      /* the sun goes round a little with the bends, but never behind what lies ahead; the same again after a full turn */
      const float turn = 0.5f * vx_sin(heading), c = vx_cos(turn), n = vx_sin(turn);
      const float sx = l.sun[0] * c - l.sun[2] * n, sz = l.sun[2] * c + l.sun[0] * n;
      if (s >= SKY_RAIN) {
        const float k = s == SKY_RAIN ? 0.30f : 0.42f, a = s == SKY_RAIN ? 0.62f : 0.95f;
        for (i = 0; i < 3; ++i) {
          l.light[i] = vx_mix(l.light[i], (l.light[0] + l.light[1] + l.light[2]) / 3.0f, 0.6f) * k;
          l.top[i] = vx_mix(l.top[i], grey * a * (i == 2 ? 0.92f : 0.80f), 0.75f);
          l.low[i] = vx_mix(l.low[i], grey * a, 0.75f);
        }
        l.fog = l.fog * 2.2f + 0.0016f;
        l.disc = 0.0f;
        l.clouds = 1.0f;
        l.stars = 0.0f;
        l.ambient *= 1.15f;
        if (s == SKY_SNOW)
          for (i = 0; i < 3; ++i) l.under[i] = l.under[i] * 0.4f + 0.55f * grey;
      }
      e.sun_direction[0] = sx;
      e.sun_direction[1] = l.sun[1];
      e.sun_direction[2] = sz;
      for (i = 0; i < 3; ++i) {
        e.sun_color[i] = l.light[i];
        e.sky_top[i] = l.top[i];
        e.sky_horizon[i] = l.low[i];
        e.ground[i] = l.under[i];
      }
      e.ambient = l.ambient;
      e.fog_density = l.fog;
      e.fog_start = 26.0f;
      e.sun_size = l.disc;
      e.stars = l.stars;
      e.clouds = l.clouds;
      e.time = (float)(frame % 216000U) / 60.0f;
      e.exposure = l.exposure;
      e.bloom = l.bloom;
      e.shadow_radius = 17.0f;
      e.mirror_height = (s == SKY_WET || s == SKY_RAIN ? track_y(CAR_Z) + 0.3f : sea_y) * U;
      e.ripple = s == SKY_RAIN ? 0.55f : s == SKY_WET ? 0.24f : 0.42f;
      e.sky_turn = heading;
      w.time = (uint8_t)BIT(t);
      w.sky = (uint8_t)BIT(s);
      when(w);
      (void)canvas->environment(&e);
    }
}

/* ---- the display ---- */
static uint32_t length(const char *s) {
  uint32_t n = 0U;
  while (s[n] != 0) ++n;
  return n;
}
static void say(float x, float y, float h, uint32_t anchor, uint32_t rgba, const char *s) {
  (void)canvas->text(x + h * 0.07f, y + h * 0.09f, h, anchor, 0x000000A0U, s, length(s));
  (void)canvas->text(x, y, h, anchor, rgba, s, length(s));
}
#define DIGIT_TEXTURE 5U
#define DIGITS 12
static const uint8_t DIGIT[DIGITS][7] = {{14, 17, 17, 17, 17, 17, 14}, {4, 12, 4, 4, 4, 4, 14},  {14, 17, 1, 6, 8, 16, 31},
                                         {14, 17, 1, 6, 1, 17, 14},    {2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14},
                                         {6, 8, 16, 30, 17, 17, 14},   {31, 1, 2, 4, 4, 8, 8},   {14, 17, 17, 14, 17, 17, 14},
                                         {14, 17, 17, 15, 1, 2, 12},   {4, 4, 8, 0, 0, 0, 0},    {10, 10, 20, 0, 0, 0, 0}};
static void number(float x, float y, float h, uint32_t anchor, uint32_t rgba,
                   const char *s) { /* the package's own figures: h = their height; x = their left, middle or right */
  SegaModCanvasQuad q[24];
  uint32_t n = 0U;
  int pass, i, k, len = 0;
  const float dot = h / 7.0f, step = 6.0f * dot;
  float wide;
  while (s[len] != 0 && len < 11) ++len;
  wide = (float)len * step - dot;
  if (anchor & SEGA_MOD_CANVAS_RIGHT) x -= wide;
  else if (anchor & SEGA_MOD_CANVAS_CENTER) x -= wide * 0.5f;
  for (pass = 0; pass < 2; ++pass)
    for (i = 0; i < len; ++i) {
      const int g = s[i] >= '0' && s[i] <= '9' ? s[i] - '0' : s[i] == '\'' ? 10 : s[i] == '"' ? 11 : -1;
      SegaModCanvasQuad *o = &q[n];
      if (g < 0) continue;
      ++n;
      o->x = x + (float)i * step - 0.5f * dot + (pass ? 0.0f : 0.8f * dot);
      o->y = y - 0.5f * dot + (pass ? 0.0f : 0.9f * dot);
      o->w = 6.0f * dot;
      o->h = 8.0f * dot;
      o->uv[0] = (float)g / (float)DIGITS;
      o->uv[2] = (float)(g + 1) / (float)DIGITS;
      o->uv[1] = 0.0f;
      o->uv[3] = 1.0f;
      for (k = 0; k < 4; ++k) o->color[k] = pass ? (uint8_t)(rgba >> (24U - 8U * (unsigned)k)) : (uint8_t)(k == 3 ? 170U : 8U);
      o->texture = DIGIT_TEXTURE;
      o->anchor = anchor;
      o->radius = 0.0f;
    }
  if (n != 0U) (void)canvas->quad(q, n);
}
static void bar(float x, float y, float w, float h, uint32_t rgba, float radius, uint32_t anchor) {
  SegaModCanvasQuad q;
  int i;
  q.x = x;
  q.y = y;
  q.w = w;
  q.h = h;
  q.uv[0] = q.uv[1] = 0.0f;
  q.uv[2] = q.uv[3] = 1.0f;
  for (i = 0; i < 4; ++i) q.color[i] = (uint8_t)(rgba >> (24U - 8U * (unsigned)i));
  q.texture = 0U;
  q.anchor = anchor;
  q.radius = radius;
  (void)canvas->quad(&q, 1U);
}
static void digits(char *o, int v, int n, int zeros) {
  int k;
  o[n] = 0;
  for (k = n - 1; k >= 0; --k) {
    o[k] = (char)(v > 0 || k == n - 1 || zeros ? '0' + v % 10 : ' ');
    v /= 10;
  }
}
static void cells(char *o, const uint8_t *vram, uint32_t a, int n) {
  int k;
  for (k = 0; k < n; ++k) {
    const uint32_t t = u16(vram, a + 2U * (uint32_t)k) & 0x7FFU;
    o[k] = t >= 0x5E0U && t < 0x5EAU ? (char)('0' + (int)(t - 0x5E0U)) : t == 0x5EAU ? '\'' : t == 0x5EBU ? '"' : ' ';
  }
  o[n] = 0;
}
static const char *trim(const char *s) {
  while (*s == ' ') ++s;
  return s;
}
static void course_map(uint32_t frame) { /* the way through the fifteen stages, as on the original's panel */
  const float w = 4.4f, h = 2.2f, wide = 5.0f * w + 5.0f, x = -12.0f, top = 34.0f; /* no larger than there, and in the same corner */
  const uint32_t at = SEGA_MOD_CANVAS_RIGHT;
  char b[2];
  int c, r, stage = 1;
  while (stage < 5 && way_taken[stage] != 0U) ++stage;
  b[0] = (char)('0' + stage);
  b[1] = 0;
  say(x - wide - 15.0f, top + 8.0f, 8.0f, at, 0xFFFFFFFFU, "STAGE");
  number(x - wide - 5.0f, top + 7.0f, 10.0f, at, 0xFFD838FFU, b);
  bar(x - wide, top, wide, 9.0f * h + 4.6f, 0xFCFCFCF0U, 2.0f, at);
  for (c = 0; c < 5; ++c)
    for (r = 0; r <= c; ++r) {
      const int on = way_taken[c] == r + 1, here = on && c + 1 == stage;
      bar(x - wide + 2.5f + (float)c * w, top + 2.3f + (float)(4 - c + 2 * r) * h, w, h,
          here && ((frame / 16U) & 1U) ? 0xFF7060FFU : on ? 0xC00808FFU : 0x10106CFFU, 0.0f, at);
    }
}
static void window_of_original(void) {
  const int music = showing == SHOW_MUSIC; /* there it lies over the glove box, clear of the names */
  const uint32_t at = music ? SEGA_MOD_CANVAS_RIGHT : SEGA_MOD_CANVAS_LEFT;
  const float x = music ? -108.0f : 10.0f, y = music ? 147.0f : 42.0f;
  SegaModCanvasQuad q;
  When w = ALWAYS;
  (void)canvas->when(OPT_WINDOW, 2U);
  when(w);
  bar(x, y, 100.0f, 71.0f, 0x0A1020E0U, 3.0f, at);
  q.x = x + 2.0f;
  q.y = y + 2.0f;
  q.w = 96.0f;
  q.h = 67.0f;
  q.uv[0] = q.uv[1] = 0.0f;
  q.uv[2] = q.uv[3] = 1.0f;
  q.color[0] = q.color[1] = q.color[2] = q.color[3] = 255U;
  q.texture = SEGA_MOD_CANVAS_GAME;
  q.anchor = at;
  q.radius = 2.0f;
  (void)canvas->quad(&q, 1U);
  (void)canvas->when(OPT_WINDOW, 0U);
}
static void speedometer(const uint8_t *r) { /* and the gear, and how fast the engine turns; away while they celebrate there */
  char b[16];
  const int speed = (int)u16(r, 0xF03EU);
  int k;
  When w = ALWAYS;
  digits(b, speed, 3, 0);
  number(-43.0f, -33.0f, 21.0f, SEGA_MOD_CANVAS_RIGHT | SEGA_MOD_CANVAS_BOTTOM, 0xFFFFFFFFU, trim(b));
  say(-10.0f, -21.0f, 9.0f, SEGA_MOD_CANVAS_RIGHT | SEGA_MOD_CANVAS_BOTTOM, 0xFFD838FFU, "KM/H");
  { /* the gear, as the original shows it: H or L on black */
    const uint32_t at = SEGA_MOD_CANVAS_RIGHT | SEGA_MOD_CANVAS_BOTTOM;
    const int high = (r[0xF038] & 0x20) != 0;
    bar(-114.0f, -32.0f, 16.0f, 19.0f, 0x101010F0U, 2.0f, at);
    bar(-111.0f, -29.0f, 3.0f, 13.0f, 0xFFFFFFFFU, 0.0f, at);
    if (high) bar(-104.0f, -29.0f, 3.0f, 13.0f, 0xFFFFFFFFU, 0.0f, at);
    bar(-108.0f, high ? -24.0f : -19.0f, high ? 4.0f : 7.0f, 3.0f, 0xFFFFFFFFU, 0.0f, at);
  }
  w.display = 1U;
  when(w);
  for (k = 0; k < 24; ++k) {
    const int on = speed * 24 > k * 190;
    const float h = 4.0f + (float)(k * k) * 0.022f;
    bar(-10.0f - (float)(24 - k) * 4.2f, -36.0f - h, 3.2f, h,
        on ? (k > 20   ? 0xFF4038FFU
              : k > 14 ? 0xFFD838FFU
                       : 0x50E878FFU)
           : 0x10182880U,
        1.0f, SEGA_MOD_CANVAS_RIGHT | SEGA_MOD_CANVAS_BOTTOM);
  }
}
enum { SAYS_NOTHING, SAYS_EXTENDED, SAYS_BONUS };
static int says; /* what the game says in the middle of its picture */
static void message(const uint8_t *r, const uint8_t *vram) {
  const uint32_t at = SEGA_MOD_CANVAS_CENTER;
  if (says == SAYS_EXTENDED) { /* a ribbon that blinks as the original's does, and the time of the stage that is done */
    char b[16];
    if (!((r[0xF161] + 1U) & 8U)) {
      int k;
      for (k = 0; k < 2; ++k) { /* its two ends, behind it */
        const float s = k ? 1.0f : -1.0f;
        bar(s * 80.0f - 11.0f, 61.0f, 22.0f, 20.0f, 0x101868FFU, 1.0f, at);
        bar(s * 80.0f - 9.5f, 62.5f, 19.0f, 17.0f, 0xC8CCE4FFU, 0.0f, at);
      }
      bar(-76.0f, 56.0f, 152.0f, 22.0f, 0x101868FFU, 2.0f, at);
      bar(-74.5f, 57.5f, 149.0f, 19.0f, 0xFCFCFCFFU, 1.0f, at);
      (void)canvas->text(0.0f, 61.0f, 12.0f, at, 0xA01020FFU, "EXTENDED PLAY!", 14U);
    }
    if (vram != NULL) {
      cells(b, vram, 0xDD24U, 8);
      if (b[2] == '\'' && b[5] == '"') {
        say(-56.0f, 90.0f, 12.0f, at, 0xFFFFFFFFU, "LAP");
        number(20.0f, 89.0f, 14.0f, at, 0xFFD838FFU, b);
      }
    }
  } else if (says == SAYS_BONUS) { /* the seconds that were left become points */
    char b[] = "00.0 SEC x 200000 PTS";
    const int tenth = r[0xF11F] / 2;
    b[0] = (char)('0' + r[0xF11C] % 10);
    b[1] = (char)('0' + r[0xF11D] % 10);
    b[3] = (char)('0' + (tenth > 9 ? 9 : tenth));
    say(0.0f, 57.0f, 17.0f, at, 0xFFB838FFU, "BONUS POINTS");
    say(0.0f, 80.0f, 10.0f, at, 0xFFFFFFFFU, b);
  }
}
static void display(const uint8_t *r, const uint8_t *vram, uint32_t frame) {
  char b[16];
  const int t = r[0xF130] * 10 + r[0xF131], low = t < 10;
  When w = ALWAYS;
  w.display = 3U;
  when(w);
  if (!party && goal_d > 5200.0f && !(start_line && last_pos_f < (float)start_pos + 28.0f)) { /* START and GOAL hang there; then the time is not running */
    digits(b, t, 2, 0);
    number(0.0f, 19.0f, 22.0f, SEGA_MOD_CANVAS_CENTER, low && (frame & 16U) ? 0xFF4038FFU : 0xFFD838FFU, trim(b));
    say(0.0f, 8.0f, 8.0f, SEGA_MOD_CANVAS_CENTER, 0xFFFFFFFFU, "TIME");
  }
  if (!party) speedometer(r);
  w.display = 1U;
  when(w);
  if (vram != NULL) {
    cells(b, vram, 0xD922U, 8);
    say(12.0f, 8.0f, 8.0f, SEGA_MOD_CANVAS_LEFT, 0xFFFFFFFFU, "SCORE");
    number(12.0f, 19.0f, 10.0f, SEGA_MOD_CANVAS_LEFT, 0xFFD838FFU, trim(b));
    cells(b, vram, 0xD93EU, 8);
    say(-12.0f, 8.0f, 8.0f, SEGA_MOD_CANVAS_RIGHT, 0xFFFFFFFFU, "LAP");
    number(-12.0f, 19.0f, 10.0f, SEGA_MOD_CANVAS_RIGHT, 0xFFD838FFU, trim(b));
  }
  course_map(frame);
  w.display = 3U;
  when(w);
  window_of_original();
  when(w);
  message(r, vram); /* over the corner of the small picture in a narrow window */
}

static void stand(Thing *q, int m, uint32_t fl, int ex, int salt) { /* where the game has it, moved to where the model stands best */
  const int left = (fl & 0x2000U) != 0U;
  const float out = left ? -1.0f : 1.0f;
  q->yaw = 0.0f;
  q->road = (fl & 0x800U) ? ROAD_GAME : left ? ROAD_LEFT : (fl & 0x1000U) ? ROAD_RIGHT : ROAD_BOTH;
  q->x = (fl & 0x800U) ? (float)(ex - 0x8000) : (fl & 0x3000U) ? out * (224.0f + (float)(int16_t)ex) : 0.0f;
  if (m == M_SIGNL && left) m = M_SIGNR; /* a bend to the right has its sign on the left */
  if (m == M_STAND) {
    q->x += 120.0f * out;
    q->yaw = 0.12f * out;
  } else if (m == M_SHACK) {
    q->x += 135.0f * out;
    q->yaw = 0.25f * out;
  } else if (m == M_BOARD1 || m == M_BOARD2 || m == M_BOARD3 || m == M_SCREEN) {
    q->x += 80.0f * out;
    q->yaw = 0.20f * out;
  } else if (m == M_BOAT) q->x += 420.0f * out;
  else if (m == M_MILL) {
    q->x += 120.0f * out;
    q->yaw = 0.35f * out;
  } else if (m == M_CHECK) { /* one at each edge of the way, held out over the road */
    q->x = 152.0f * out;
    if (left) m = M_CHECK_L;
  } else if (m == M_GOAL || m == M_BEAM) { /* from pillar to pillar */
    q->x = 0.0f;
    q->road = ROAD_BOTH;
  } else if (m == M_PILLAR) q->x += 50.0f * out;
  else if (m == M_FORK) q->x += 70.0f * out;
  else if (m == M_BUSH || m == M_FLOWER || m == M_CACTUS || m == M_ROCK || m == M_ROCK2 || m == M_DEAD || m == M_DEAD2 || m >= M_OAK) {
    float side = 30.0f, deep; /* its edge stands at the road, not its middle */
    (void)bulk(m, &side, &deep);
    q->x += (m == M_DEAD || m == M_DEAD2 || m == M_BARE    ? 40.0f
             : m == M_CLIFF || m == M_BLUFF || m == M_VINE ? side + 30.0f
             : m == M_OAK || m == M_BLOSSOM                ? 85.0f
             : m == M_DUNE                                 ? 300.0f
                                                           : side) *
            out;
    q->yaw = m == M_CLIFF || m == M_BLUFF ? 0.12f * (float)((int)(vx_hash(salt, 4) % 5U) - 2)
             : m == M_DUNE || m == M_VINE ? 0.0f
                                          : (float)(vx_hash(salt, 4) % 63U) * 0.1f;
  }
  q->model = m;
}
static int is_known(int at, uint32_t fl) { /* whether the course has it already: then it stands there for good */
  int k = 0;
  const CourseThing *t;
  if (!course_there || (fl & 0x800U)) return 0;
  while ((t = course_thing(at - 16, at + 34, &k)) != NULL) /* at full speed the two are up to a step and a half apart */
    if ((t->fl & 0x3100U) == (fl & 0x3100U)) return 1;
  return 0;
}
static void spectators(float z, float pos, uint32_t frame) { /* behind the goal, from one side to the other */
  int k;
  for (k = 0; k < 14; ++k) {
    const int slope = k >= 8;
    Thing t;
    t.model = slope ? M_MOUND : M_CROWD0 + (k * 2) % 3;
    t.z = z - (slope ? 24.0f : 14.0f);
    t.x = slope ? ((k & 1) ? -1.0f : 1.0f) * (450.0f + 296.0f * (float)((k - 8) / 2)) : 268.0f * ((float)k - 3.5f);
    t.yaw = 0.0f;
    t.road = ROAD_BOTH;
    t.def = 0;
    t.fl = t.tick = 0U;
    t.first = -1;
    t.id = 0x910000U + (uint32_t)k;
    thing(&t, pos, frame);
  }
}
static void known(const uint8_t *r, float pos, uint32_t frame) { /* all that stands beside the way, from behind the car to the horizon */
  const int from = vx_floor(pos) - 520, till = vx_floor(pos) + 740;
  int k = 0;
  const CourseThing *c;
  goal_d = 1.0e6f;
  while ((c = course_thing(from, till, &k)) != NULL) {
    const uint32_t row = 0xD004U + 8U * (uint32_t)c->def, def = u16(r, row) << 16U | u16(r, row + 2U);
    const CourseSlab *q = course_slab(vx_floor((float)c->at / (float)SLAB));
    const int salt = (int)(c->id & 0xFFFFU) * 7;
    Thing t;
    int m;
    if (q == NULL) continue;
    paint_slab(q); /* what the plants of a field look like, and what grows here */
    m = model_of(def, c->def == 0x29U ? 0U : c->def >= 0x22U && c->def <= 0x28U ? 0xF000U : 0x6000U, c->fl, salt);
    if (m == KIND_NONE || m == KIND_WATER || m == KIND_WATER_R || (m == M_GOAL && (c->fl & 0x2000U))) continue;
    if (m == M_BOAT && c->nth % 4U != 0U) continue; /* so far ahead can be seen here that a row of the game's would be a wall of sails */
    if ((m == M_SHACK || m == M_MILL) && (c->nth + ((c->fl & 0x1000U) ? 1U : 0U)) % 3U != 0U) m = salt % 2 ? M_BUSH : M_FLOWER; /* something to hit all the same */
    t.z = pos - (float)c->at;
    if (m == KIND_FIELD) {
      if (t.z > 300.0f) continue;
      if (c->fl & 0x2000U || (c->fl & 0x3000U) == 0U) field(t.z, 1, def, pos);
      if (c->fl & 0x1000U || (c->fl & 0x3000U) == 0U) field(t.z, 0, def, pos);
      continue;
    }
    if (q->two && q->wide > 1500.0 && m != M_FORK && !(c->fl & (q->side ? 0x1000U : 0x2000U))) continue; /* on the way not taken */
    t.def = (int)def;
    t.fl = c->fl;
    t.first = -1;
    t.id = c->id;
    t.tick = 0U;
    stand(&t, m, c->fl, c->off, salt);
    if (t.model == M_BOAT) { /* it lies in the water, however wide the beach is */
      const float drop = vx_clamp((track_y(t.z) - sea_y) / 0.17f, 0.0f, 1500.0f) + 620.0f;
      if (vx_abs(t.x) < drop) t.x = t.x < 0.0f ? -drop : drop;
      t.x += (t.x < 0.0f ? -1.0f : 1.0f) * 230.0f * (float)(vx_hash(salt, 6) % 6U); /* some farther out than others */
      t.yaw = 0.5f * (vx_rnd(salt, 7) - 0.5f);
    }
    thing(&t, pos, frame);
    if (m == M_GOAL) {
      goal_d = track_distance(t.z);
      spectators(t.z, pos, frame);
    }
  }
}
static int step_due(const uint8_t *r) { /* the game has finished a step: it moves the course or the car first and the things one frame later */
  const uint32_t at = (uint32_t)u16(r, 0xF066U) << 16U | u16(r, 0xF08CU);
  const int due = step_moved || step_age >= 7;
  ++step_age;
  step_moved = at != step_at;
  step_at = at;
  return due;
}
static void step_read(const uint8_t *r, uint32_t frame, int fresh) {
  const int raw = (int)u16(r, 0xF066U), apart = s16(r, 0xF076U), l = (int)u16(r, 0xF088U) - 0x8000, e = (int)u16(r, 0xF08AU) - 0x8000;
  const float before = steps[step_n % STEPS].pos;
  Step *t;
  int s, k, pos;
  if (!fresh) {
    if (raw + 64 < pos_raw) pos_add += (pos_raw + pos_step - raw + 8) & ~15; /* the count begins again with a stage; the course goes on */
    else pos_step = raw - pos_raw;
  }
  pos_raw = raw;
  pos = raw + pos_add;
  if (fresh || !course_follow(r, pos, raw)) {
    const int at = course_find(r, raw, fresh);
    course_there = at >= 0;
    if (at >= 0) {
      if (!fresh) track.pos += (float)(at - pos);
      for (k = 0; k < (int)STEPS; ++k) steps[k].pos += (float)(at - pos);
      for (k = 0; k < 48; ++k) gone[k].model = -1;
      last_pos_f += (float)(at - pos);
      start_pos += at - pos;
      pos_add = at - raw;
      pos = at;
    }
    (void)course_follow(r, pos, raw);
  }
  ++step_n;
  t = &steps[step_n % STEPS];
  t->pos = (float)pos;
  t->cam = (float)((int)u16(r, 0xF08CU) - 0x8000);
  t->two = (r[0xF052] & 0x80) != 0;
  t->joined = (r[0xF052] & 0x40) != 0;
  t->side = (r[0xF052] & 0x20) != 0;
  t->left = (float)(l + 256);
  t->right = (float)(e - 256);
  if (!t->two) t->right = t->left;
  else if (!t->joined) { /* the limits hold one road only: the other one is beside it, on the side it left or will come from */
    if (t->side) t->left = t->right - (float)apart;
    else t->right = t->left + (float)apart;
  }
  t->things = 0;
  for (s = 2; s < 64; ++s) {
    const uint32_t a = 0xA000U + 32U * (uint32_t)s, fl = u16(r, a), kind = u16(r, a + 2U), def = (u16(r, a + 4U) << 16U) | u16(r, a + 6U);
    const int zi = s16(r, a + 0xEU), ex = (int)u16(r, a + 0xAU), m0 = model_of(def, kind, fl, s * 7),
              live = (fl & 0x8000U) != 0U && zi >= 0 && zi <= 262 && (fl & 0x3900U) != 0U;
    const float z = (float)zi;
    Slot *o = &slots[s];
    Thing *q = &t->thing[t->things];
    int m = m0; /* the game draws a car from two definitions in turn: the model tells whether it is still the same thing */
    if (o->live && (!live || m0 != o->made || z < o->z - 40.0f)) {
      if (o->z > 225.0f && o->kind >= 0) { /* cars drive on until they are out of the picture */
        Thing *g = &gone[gone_next];
        gone_next = (gone_next + 1) % 48;
        g->model = o->kind;
        g->def = o->def;
        g->x = o->x;
        g->z = before - o->z;
        g->id = o->id;
        g->fl = o->fl;
        g->yaw = o->yaw;
        g->run = (o->fl & 0x800U) ? o->run : 0.0f;
        g->road = o->road;
        g->first = -1;
        g->tick = step_n;
      }
      o->live = 0;
    }
    if (live && is_known(pos - zi, fl)) continue;
    if (!live || m == KIND_NONE || m == KIND_WATER || m == KIND_WATER_R || (m == M_GOAL && (fl & 0x2000U))) continue;
    if (o->live) o->run = vx_clamp(vx_mix(o->run, (float)pos - z - (before - o->z), 0.4f), 0.0f, 24.0f);
    if (!o->live) {
      o->run = 0.0f;
      o->live = 1;
      o->made = m0;
      o->id = next_id++;
      o->since = z > 40.0f && !fresh ? (int)frame : -1;
    }
    o->def = (int)def;
    o->fl = fl;
    o->z = z;
    o->kind = m;
    q->x = q->yaw = 0.0f;
    q->model = m;
    q->road = (fl & 0x2000U) ? ROAD_LEFT : (fl & 0x1000U) ? ROAD_RIGHT : ROAD_BOTH;
    if (m != KIND_FIELD) stand(q, m, fl, ex, s);
    m = q->model;
    o->x = q->x;
    o->yaw = q->yaw;
    o->road = q->road;
    o->kind = m;
    q->model = m;
    q->def = (int)def;
    q->z = z;
    q->first = (fl & 0x800U) ? -1 : o->since;
    q->id = o->id;
    q->fl = fl;
    q->tick = step_n;
    ++t->things;
  }
  if (fresh)
    for (k = 0; k < (int)STEPS; ++k)
      if (&steps[k] != t) steps[k] = *t;
}

/* ---- one frame ---- */
/* Where the car is across its own road: the game's distance from the middle of that road alone, for its two roads part otherwise than those of the
   course do. It moves evenly from one step of the game to the next, about one step late. */
static void sideways(int fresh, int same) {
  const Step *n = &steps[step_n % STEPS];
  const float l = n->cam - n->left, r = n->cam - n->right;
  /* 2 = the way, while the game has one road; when there are two, the one it is on */
  const int side = !n->two ? 2 : vx_abs(l - r) < 24.0f ? l + r > 0.0f : vx_abs(vx_abs(l) - vx_abs(r)) >= 24.0f ? vx_abs(r) < vx_abs(l) : car_side < 2 ? car_side : l + r > 0.0f;
  const float to = side == 1 ? r : l;
  if (same && !fresh) return;
  fix_v = fix_v * 0.80f - car_fix * 0.01f; /* it goes away without a jerk */
  car_fix += fix_v;
  if (side != car_side) { /* the same place, counted from the other road; what the two differ in goes away by and by */
    const Step *o = step_age == 0 ? &steps[(step_n + STEPS - 1U) % STEPS] : n; /* what is known of the car is from there */
    const float by = side > 1 || car_side > 1 ? 0.0f : side ? o->left - o->right : o->right - o->left;
    car_fix += road_x(CAR_Z, car_side) - road_x(CAR_Z, side) - by;
    off_from += by;
    off_to += by;
    off_now += by;
    car_off += by;
    last_off += by;
    car_side = side;
  }
  if (fresh || vx_abs(to - off_to) > 200.0f) { /* put somewhere else */
    off_from = off_to = off_now = car_off = to;
    off_age = 0.0f;
    if (fresh) car_fix = fix_v = 0.0f;
  } else {
    if (step_age == 0) {
      off_from = off_now;
      off_to = to;
      off_age = 0.0f;
    }
    off_age += 1.0f;
    off_now = vx_mix(off_from, off_to, vx_clamp(off_age / (vx_clamp(pace, 2.0f, 6.0f) + 0.35f), 0.0f, 1.0f));
    car_off += (off_now - car_off) * 0.5f;
  }
}
/* ---- people: the start and the goal ---- */
static When crowd_when;
static void person_part(int limb, const SegaModCanvasInstance *in) {
  add(model_id(M_LIMBS + limb, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, crowd_when, in);
}
static void prop(int m, SegaModCanvasInstance in) {
  in.gloss = 0.15f;
  model(m, in, NULL, 0.0f, ALWAYS, 0);
}
/*                               lean  side  nod   look    left arm: forward, out, elbow, inward    right arm              legs: forward,
 * out, knee */
static const Pose EASY = {0.0f,
                          0.0f,
                          0.0f,
                          0.0f,
                          {{0.05f, 0.10f, 0.25f, 0.0f}, {-0.05f, 0.12f, 0.20f, 0.0f}},
                          {{0.10f, 0.06f, 0.05f}, {-0.05f, 0.08f, 0.02f}}},
                  AKIMBO = {0.0f,
                            0.03f,
                            0.0f,
                            0.0f,
                            {{-0.20f, 0.85f, 0.30f, 1.55f}, {-0.20f, 0.85f, 0.30f, 1.55f}},
                            {{0.08f, 0.10f, 0.04f}, {-0.05f, 0.12f, 0.0f}}},
                  FOLDED = {-0.03f,
                            0.0f,
                            0.05f,
                            0.0f,
                            {{0.55f, 0.18f, 1.05f, 1.25f}, {0.45f, 0.18f, 1.05f, 1.30f}},
                            {{0.05f, 0.10f, 0.0f}, {-0.05f, 0.10f, 0.0f}}},
                  FILMING = {0.12f,
                             0.0f,
                             0.15f,
                             0.0f,
                             {{0.75f, 0.10f, 0.95f, 0.45f}, {0.75f, 0.10f, 0.95f, 0.45f}},
                             {{0.15f, 0.12f, 0.10f}, {-0.10f, 0.12f, 0.10f}}},
                  CHEER = {-0.05f,
                           0.0f,
                           -0.10f,
                           0.0f,
                           {{2.85f, 0.22f, 0.10f, 0.0f}, {2.85f, 0.22f, 0.10f, 0.0f}},
                           {{0.04f, 0.08f, 0.0f}, {-0.04f, 0.08f, 0.0f}}},
                  SEATED = {-0.18f,
                            0.0f,
                            0.10f,
                            0.0f,
                            {{0.80f, 0.10f, 0.55f, 0.15f}, {0.75f, 0.10f, 0.60f, 0.15f}},
                            {{1.35f, 0.08f, 0.55f}, {1.35f, 0.08f, 0.55f}}},
                  RESTING = {-0.30f,
                             0.0f,
                             0.10f,
                             0.3f,
                             {{-0.75f, 0.25f, 0.0f, 0.0f}, {0.95f, 0.0f, 0.55f, 0.35f}},
                             {{1.55f, 0.10f, 0.25f}, {1.95f, 0.05f, 1.45f}}},
                  READY = {0.30f, /* to catch him: a little in the knees, the arms before them */
                           0.0f,
                           -0.35f,
                           0.0f,
                           {{0.70f, 0.10f, 1.00f, 0.0f}, {0.70f, 0.10f, 1.00f, 0.0f}},
                           {{0.62f, 0.12f, 1.05f}, {0.38f, 0.12f, 0.95f}}},
                  UPRIGHT = {0.0f,
                             0.0f,
                             -0.45f,
                             0.0f,
                             {{2.70f, 0.18f, 0.20f, 0.0f}, {2.70f, 0.18f, 0.20f, 0.0f}},
                             {{0.05f, 0.09f, 0.02f}, {-0.05f, 0.09f, 0.02f}}},
                  WAVES = {0.0f,
                           0.05f,
                           0.0f,
                           0.0f,
                           {{-0.15f, 0.55f, 0.6f, 0.9f}, {0.50f, 1.45f, 1.45f, -0.4f}},
                           {{0.03f, 0.05f, 0.0f}, {-0.03f, 0.06f, 0.0f}}},
                  LYING = {0.0f, /* on his back */
                           0.0f,
                           0.25f,
                           0.0f,
                           {{0.35f, 0.85f, 0.45f, 0.0f}, {0.30f, 0.90f, 0.40f, 0.0f}},
                           {{0.16f, 0.10f, 0.14f}, {0.08f, 0.12f, 0.06f}}},
                  FLYING = {0.10f,
                            0.0f,
                            0.10f,
                            0.0f,
                            {{1.70f, 0.90f, 0.35f, 0.0f}, {1.75f, 0.85f, 0.30f, 0.0f}},
                            {{0.65f, 0.20f, 0.70f}, {0.35f, 0.22f, 0.45f}}},
                  CLAP = {0.0f,
                          0.0f,
                          0.0f,
                          0.0f,
                          {{0.65f, 0.05f, 1.15f, 0.55f}, {0.65f, 0.05f, 1.15f, 0.55f}},
                          {{0.06f, 0.05f, 0.05f}, {-0.05f, 0.06f, 0.0f}}},
                  ON_HIP = {0.0f, /* one hand at her side */
                            0.04f,
                            0.0f,
                            -0.35f,
                            {{0.06f, 0.10f, 0.22f, 0.0f}, {-0.20f, 0.85f, 0.30f, 1.55f}},
                            {{0.10f, 0.05f, 0.14f}, {-0.03f, 0.06f, 0.0f}}},
                  POINT_LOW = {0.0f,
                               0.0f,
                               0.0f,
                               0.5f,
                               {{-0.20f, 0.70f, 0.30f, 1.45f}, {0.15f, 0.85f, 0.10f, 0.0f}},
                               {{0.06f, 0.10f, 0.0f}, {-0.05f, 0.12f, 0.0f}}};
typedef struct {
  float x, ahead, yaw; /* from the middle of the road; before the car; 0 looks the way the car goes, a quarter turn to the right */
  const Pose *pose;
  Look look;
} Bystander;
static const Bystander AT_START[] = {
    {-206.0f, 62.0f, 1.9f, &EASY, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_CAP, 0, 0, 0xC01830, 0xF0F0EC, 0x50586CU, 0x4A2C1C, 0xC01830}},
    {-214.0f, 8.0f, 1.7f, &EASY, {1, SLEEVES_SHORT, LEGS_SHORTS, HEAD_CAP, 0, 0, 0xF4F8F8, 0x189838, 0xF4F4F4, 0x7A4826, 0xF4F0E0}},
    {-172.0f, 12.0f, 1.15f, &FILMING, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_CAP, 0, 0, 0x202024, 0x3C4878, 0x202024, 0x2A1C14, 0x202024}},
    {-158.0f, 86.0f, 2.2f, &EASY, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 0, 0xEAF6FA, 0x1888B0, 0x503828, 0x7A4826, 0U}},
    {-128.0f, 92.0f, 2.5f, &FOLDED, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_CAP, 0, 0, 0x18181C, 0x2C4C98, 0x382820, 0x20140E, 0x18181C}},
    {-116.0f, 176.0f, 2.4f, &EASY, {0, SLEEVES_LONG, LEGS_LONG, HEAD_CAP, 0, 0, 0xA01828, 0x484858, 0x202020, 0x20140E, 0x204090}},
    {-98.0f, 158.0f, 2.7f, &CLAP, {1, SLEEVES_LONG, LEGS_SKIRT, HEAD_BARE, 0, 0, 0x2C3C78, 0x2C3C78, 0xF0F0F0, 0x140E0C, 0U}},
    {118.0f, 160.0f, -2.6f, &FILMING, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 0, 0x303038, 0x2890B8, 0x202020, 0x181010, 0U}},
    {128.0f, 82.0f, -2.2f, &EASY, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 1, 0, 0xF4F8FA, 0x1890B8, 0x382820, 0x8A4A20, 0U}},
    {150.0f, 26.0f, -1.9f, &EASY, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_CAP, 0, 0, 0xB01428, 0xF0F0F0, 0x606878, 0x8A6A30, 0xF0F0F0}},
    {182.0f, 70.0f, -2.2f, &FOLDED, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 0, 0x34406C, 0x2C4890, 0x904820, 0x8A4A20, 0U}},
    {192.0f, 10.0f, -1.7f, &CLAP, {1, SLEEVES_LONG, LEGS_SKIRT, HEAD_BARE, 0, 0, 0x34447C, 0x34447C, 0xF4F4F4, 0x100C0A, 0U}},
    {226.0f, 34.0f, -1.9f, &AKIMBO, {0, SLEEVES_SHORT, LEGS_LONG, HEAD_CAP, 0, 0, 0xB01428, 0xF4F4F4, 0x303030, 0x4A2C1C, 0xC01830}},
};
#define BYSTANDERS ((int)(sizeof AT_START / sizeof AT_START[0]))
static SegaModCanvasInstance beside_road(float x, float ahead, float yaw,
                                         float pos) { /* a place at the start, which stays there as the car leaves */
  const float z = CAR_Z - ahead / 13.0f + pos - (float)start_pos;
  return pose(road_x(z, 0) + x - cam, track_y(z), track_distance(z), yaw, 0.0f, 0.0f, 1.0f);
}
static void start_scene(const uint8_t *r, float pos, uint32_t frame) {
  static const Look STARTER = {0, SLEEVES_SHORT, LEGS_LONG, HEAD_CAP, 0, 0, 0xC81828, 0x181C70, 0x5A3018, 0x20140E, 0x182060};
  static const Look BOY = {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 0, 0xF0F8FA, 0x2468C0, 0xF0F0F0, 0x8A4A20, 0U};
  static const float LAMP[3][3] = {{1.0f, 0.01f, 0.02f}, {1.0f, 0.01f, 0.02f}, {0.01f, 0.12f, 1.0f}};
  const int lights = (r[0xA280] & 0x80) != 0 && u16(r, 0xA284U) == 5U, starts = (r[0xA2A0] & 0x80) != 0 && u16(r, 0xA2A4U) == 5U,
            lamp = lights                          ? (int)u16(r, 0xA290U)
                   : pos > (float)start_pos + 1.0f ? 3
                                                   : 0,
            does = starts                          ? (u16(r, 0xA2A6U) == 0x7FA2U ? 0
                                                      : u16(r, 0xA2B0U) != 0U    ? 2
                                                                                 : 1)
                   : pos > (float)start_pos + 1.0f ? 2
                                                   : 0; /* the flag: low, up, waved */
  static float flag_up;
  const float beat = (float)frame * 0.09f;
  int k;
  Thing t;
  SegaModCanvasInstance in;
  crowd_when = ALWAYS;
  t.model = M_START;
  t.z = 205.0f + pos - (float)start_pos;
  t.x = t.yaw = 0.0f;
  t.def = 0;
  t.first = -1;
  t.road = ROAD_LEFT;
  t.fl = t.tick = 0U;
  t.id = 0x900000U;
  if (t.z < 420.0f) thing(&t, pos, frame);
  for (k = 0; k < BYSTANDERS; ++k) {
    const Bystander *b = &AT_START[k];
    Pose p = *b->pose;
    const float s = vx_sin(beat * 0.5f + (float)k * 1.7f);
    in = beside_road(b->x, b->ahead, b->yaw, pos);
    if (b->pose == &CLAP) p.arm[0][3] = p.arm[1][3] = 0.45f + 0.25f * vx_sin(beat * 3.0f + (float)k);
    if (does == 2 && b->pose == &EASY) p = pose_mix(&EASY, &CHEER, 0.75f + 0.25f * vx_sin(beat * 2.0f + (float)k)); /* off they go */
    p.look += 0.25f * s;
    p.side += 0.03f * s;
    person_draw(in, &b->look, &p, 1, 0x66000000U + (uint32_t)k * 16U, person_part);
    if (b->pose == &FILMING) {
      frame_shift(&in, 0.0f, 0.0f, -13.0f);
      prop(M_TRIPOD, in);
    }
  }
  in = beside_road(-138.0f, 2.0f, 1.3f, pos); /* the boy who leans on the cool box */
  frame_shift(&in, 0.0f, 6.0f, 0.0f);
  person_draw(in, &BOY, &RESTING, 0, 0x66000000U + 15U * 16U, person_part);
  in = beside_road(-150.0f, -22.0f, 0.15f, pos);
  prop(M_COOLER, in);
  { /* the starter */
    Pose p = POINT_LOW;
    flag_up += ((does ? 1.0f : 0.0f) - flag_up) * 0.10f;
    if (does == 0 && flag_up < 0.02f) flag_up = 0.0f;
    p = pose_mix(&POINT_LOW, &CHEER, flag_up);
    p.look = 0.5f * (1.0f - flag_up);
    if (does == 2) p.side = 0.22f * vx_sin(beat * 2.6f);
    in = beside_road(-88.0f, 66.0f, 0.75f - 0.45f * flag_up, pos);
    person_draw(in, &STARTER, &p, 1, 0x66000000U + 14U * 16U, person_part);
    { /* the flag from his right hand: out and down over the bonnet, or up in the air */
      const float s = does == 2 ? vx_sin(beat * 2.6f) : 0.0f;
      SegaModCanvasInstance f = in;
      frame_shift(&f, vx_mix(23.0f, 8.0f, flag_up) + 14.0f * s, vx_mix(42.0f, 72.0f, flag_up), vx_mix(-3.0f, 0.0f, flag_up));
      frame_tip(&f, -vx_mix(1.95f, 0.15f, flag_up) - 0.55f * s);
      prop(((frame / 9U) & 1U) ? M_FLAG2 : M_FLAG, f);
    }
  }
  prop(M_ADS_L, beside_road(-286.0f, 176.0f, 0.10f, pos));
  prop(M_ADS_R, beside_road(286.0f, 186.0f, -0.10f, pos));
  in = beside_road(-238.0f, 188.0f, 0.06f, pos);
  prop(M_SIGNAL, in);
  if (lamp > 0 && lamp < 4) {
    const float *c = LAMP[lamp - 1];
    frame_shift(&in, -0.0f, (77.0f - 17.0f * (float)(lamp - 1) - 6.5f) * 1.7f, -1.6f);
    tint(&in, c[0], c[1], c[2]);
    in.glow = 2.2f;
    add(model_id(M_DISC, 0, PART_PLAIN), 0U, SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &in);
  }
}
static const Look DRIVER = {0, SLEEVES_NONE, LEGS_LONG, HEAD_BARE, 1, 0, 0x1C2C88, 0xBCE8F0, 0x5A3C24, 0x4A2C1C, 0U},
                  BLONDE = {1, SLEEVES_NONE, LEGS_BARE, HEAD_BARE, 0, 0, 0xB02060, 0x2028A0, 0xF0D8C0, 0xFCD848, 0U};
/* The celebration, told by the game's own figures: where each of them is on its screen, and in which picture of their play. */
typedef struct {
  float from, to, now;
  int age;
} Glide; /* they move once in twelve frames; here evenly */
static void glide(Glide *g, float to, int steps, int fresh) {
  if (fresh) {
    g->from = g->to = g->now = to;
    g->age = steps;
    return;
  }
  if (to != g->to) {
    g->from = g->now;
    g->to = to;
    g->age = 0;
  }
  if (g->age < steps + 9) ++g->age;
  g->now = vx_mix(g->from, g->to, vx_min((float)g->age / (float)steps, 1.0f));
}
static int goes(const Glide *g, int steps) { return g->age < steps + 3; } /* the next step follows at once, or it has stopped */
/* The tossing. In the original he is in their hands once in 96 frames, and rises and falls in between. Here he follows one line without a
 * break: they give way under him, push, let go, and he flies. The hands go with him, so far as the arms are long. */
#define TOSS_HANDS 68.0f /* as high as they still have hold of him */
#define TOSS_GIVE 28.0f  /* so far down they give way */
#define TOSS_AIR 56.0f   /* so much higher he flies */
#define TOSS_HOLD 16.0f  /* frames from the lowest place to letting go; flies twice as long to the top */
#define TOSS_TURN 96
#define TOSS_FIRST 108 /* taken hold of, laid down, a little throw to begin with, and into the hands */
#define TOSS_LAID 36
static float toss_high(int t) { /* t: from the lowest place in their hands, as they go on with it */
  const float a = vx_abs((float)t), up = (48.0f - a) / 32.0f, in = a / TOSS_HOLD;
  return a <= TOSS_HOLD ? TOSS_HANDS - TOSS_GIVE * (1.0f - in * in) : TOSS_HANDS + TOSS_AIR * (1.0f - up * up);
}
static float toss_begin(int g) { /* g: from when they take hold of him; from TOSS_LAID on */
  const float in = (float)(g - TOSS_LAID) / TOSS_HOLD, up = ((float)g - 72.0f) / 20.0f;
  return in <= 1.0f ? TOSS_HANDS - 17.5f * (1.0f - in * in) : g < 92 ? TOSS_HANDS + 21.875f * (1.0f - up * up) : toss_high(g - TOSS_FIRST);
}
static float toss_drop(int t) { /* t: from where they should have caught him */
  const float a = (float)t;
  return vx_max(7.0f, TOSS_HANDS - 3.5f * a - (TOSS_AIR / 1024.0f) * a * a);
}
#define TOSS_FLOOR 15 /* as long as that takes */
typedef struct {
  Pose from, now;
  int does, age;
} Actor; /* from what he does to the next thing without a jump */
static Pose act(Actor *a, int does, const Pose *p, int same) {
  if (a->does == 0) {
    a->does = does;
    a->age = 14;
  } else if (a->does != does) {
    a->from = a->now;
    a->does = does;
    a->age = 0;
  }
  if (!same && a->age < 14) ++a->age;
  a->now = a->age < 14 ? pose_mix(&a->from, p, vx_smooth(0.0f, 14.0f, (float)a->age)) : *p;
  return a->now;
}
#define FIGURE(s) (0xA000U + 32U * (uint32_t)(s))
static void breakdown(const uint8_t *r, SegaModCanvasInstance middle, float pos, uint32_t frame, Actor *cast, int out, int same) {
  static int up, shrugs, grief; /* frames since he and she did this */
  const uint32_t man = FIGURE(7), her = FIGURE(8), door = FIGURE(9);
  const float beat = (float)frame * 0.09f;
  SegaModCanvasInstance in = middle;
  Pose p;
  float hand[2][3];
  int k, i;
  if (!same) {
    if (!broken.on) up = shrugs = grief = 0;
    broken.on = 1;
    ++broken.door;
    if (broken.off > 0 || (u16(r, door + 16U) >= 4U && u16(r, door + 16U) <= 7U)) ++broken.off;
    if (broken.lids > 0 || r[FIGURE(6) + 17U] >= 2U) ++broken.lids;
    if (up > 0 || s16(r, her + 12U) <= 332) ++up;
    if (shrugs > 0 || (u16(r, man + 6U) == 0x01B4U && u16(r, man + 16U) >= 8U)) ++shrugs;
    if (grief > 0 || u16(r, her + 6U) == 0x01B4U) ++grief;
    if (frame % 4U == 0U && (broken.lids == 0 ? (r[FIGURE(10)] & 0x80) != 0 : 1)) /* the engine is on fire, or nearly */
      puff(car_off + 48.0f + 14.0f * vx_rnd((int)frame, 3), 30.0f, pos - CAR_Z, 0.25f + 0.3f * vx_rnd((int)frame, 5), 1.1f,
           6.0f + 4.0f * vx_rnd((int)frame, 7), 0.45f, 52, 0);
    if (broken.lids == 1)
      for (k = 0; k < 12; ++k)
        puff(car_off + (k & 1 ? 52.0f : -62.0f), 24.0f, pos - CAR_Z, (vx_rnd((int)frame, k) - 0.5f) * 3.0f,
             0.8f + vx_rnd((int)frame, k + 20), 9.0f, 0.9f, 34, 0);
  }
  if (out >= 80) { /* he looks at it, and has no idea */
    const float fell = vx_smooth(0.0f, 10.0f, (float)broken.lids);
    frame_shift(&in, -10.0f, 0.0f, 52.0f);
    frame_turn(&in, PI - 0.15f);
    p = EASY;
    if (shrugs) p.look = 0.12f * vx_sin(beat * 0.5f), p.side = 0.03f * vx_sin(beat * 0.5f);
    else p.look = vx_mix(0.0f, vx_sin(beat * 0.55f) > 0.0f ? 0.9f : -0.9f, fell);
    p = act(&cast[8], shrugs ? 2 : p.look < -0.5f ? 3 : p.look > 0.5f ? 4 : 1, &p, same);
    for (k = 0; k < 2; ++k) { /* both hands out, the palms up */
      SegaModCanvasInstance at = in;
      const float lift = 1.5f * vx_sin(beat * 0.9f + (float)k);
      frame_shift(&at, k ? 24.0f : -24.0f, 42.0f + lift, -8.0f);
      for (i = 0; i < 3; ++i) hand[k][i] = at.transform[4 * i + 3];
    }
    person_reach(in, &DRIVER, &p, 1, 0x67000000U, person_part, hand, vx_smooth(0.0f, 16.0f, (float)shrugs));
  }
  in = middle;
  {
    const float rose = vx_smooth(0.0f, 26.0f, (float)up), round = vx_smooth(0.0f, 22.0f, (float)grief);
    if (up == 0) {
      frame_turn(&in, 0.5f * PI);
      frame_shift(&in, 15.5f, 12.5f, 3.0f);
      p = SEATED;
      p.look = -0.7f;
    } else { /* on the seat; she calls to the people, then sees it */
      frame_shift(&in, 3.0f, vx_mix(12.5f, 47.0f, rose), -15.5f);
      frame_turn(&in, vx_mix(0.5f * PI, vx_mix(-0.35f, PI + 0.1f, round), rose));
      p = WAVES;
      p.arm[1][0] += 0.35f * vx_sin(beat * 2.2f);
      if (grief) p = EASY, p.nod = 0.22f, p.look = 0.35f * vx_sin(beat * 0.9f);
      p = pose_mix(&SEATED, &p, rose);
    }
    p = act(&cast[6], up == 0 ? 1 : grief ? 3 : 2, &p, same);
    for (k = 0; k < 2; ++k) { /* both hands to her head */
      SegaModCanvasInstance at = in;
      frame_shift(&at, k ? 5.5f : -5.5f, 30.5f, -1.0f);
      for (i = 0; i < 3; ++i) hand[k][i] = at.transform[4 * i + 3];
    }
    person_reach(in, &BLONDE, &p, 0, 0x67000010U, person_part, hand, round);
  }
}
static void celebration(const uint8_t *r, float ground, float pos, uint32_t frame, int same) {
  static const Look SWIMMER = {1, SLEEVES_NONE, LEGS_SWIM, HEAD_BARE, 0, 0, 0xB01020, 0xB01020, 0x104820, 0x8A5028, 0U};
  static const Look FRIEND[6] = {{0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 0, 0x781828, 0x0C4C24, 0x5A3018, 0x20140E, 0U},
                                 {0, SLEEVES_LONG, LEGS_LONG, HEAD_STRAW, 0, 0, 0x28A8D0, 0xB01078, 0xC87028, 0x20140E, 0xF4F4F0},
                                 {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 0, 0xE0E0E8, 0xF4D818, 0xC87028, 0x4A2C1C, 0U},
                                 {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 1, 0x901850, 0x5C3820, 0x402818, 0x181010, 0U},
                                 {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 0, 0x202830, 0xF08018, 0xC87028, 0x20140E, 0U},
                                 {0, SLEEVES_SHORT, LEGS_LONG, HEAD_BARE, 0, 0, 0xF4F4F4, 0x1828A8, 0xC87028, 0x4A2C1C, 0U}};
  static const float SPOT[6][2] = {{-63.0f, 57.0f}, {-53.0f, 88.0f}, {-35.0f, 57.0f},
                                   {-25.0f, 88.0f}, {-6.0f, 57.0f},  {4.0f, 88.0f}}; /* three on either side of him */
  static Glide man_x, man_y, her_x, her_y, them;
  static int out, held, beat_, watch, missed, lies, turn_no, her_up, man_was, wrecked, came;
  static float her_way;
  static Actor cast[9];
  const uint32_t man = FIGURE(7), her = FIGURE(8), us = FIGURE(9), guest = FIGURE(10);
  const int here[4] = {(r[man] & 0x80) != 0, (r[her] & 0x80) != 0,
                       (r[us] & 0x80) != 0 && u16(r, us + 10U) != 0U && u16(r, us + 10U) != 0x8000U,
                       (r[guest] & 0x80) != 0 && u16(r, guest + 10U) != 0U && u16(r, guest + 10U) != 0x8000U};
  const float beat = (float)frame * 0.09f;
  const SegaModCanvasInstance middle = pose(0.0f, ground, CAR_D, 0.0f, 0.0f, 0.0f, 1.0f);
  SegaModCanvasInstance in, body = middle;
  float high = 0.0f;
  Pose p;
  int k;
  crowd_when = ALWAYS;
  if (!same || party_age == 0) {
    const int first = party_age == 0;
    const float mx = (float)(int)(u16(r, man + 10U) & 0x7FFFU), my = (float)s16(r, man + 12U),
                hx = (float)(int)(u16(r, her + 10U) & 0x7FFFU);
    if (first) {
      out = held = beat_ = watch = missed = lies = turn_no = her_up = man_was = wrecked = came = 0;
      her_way = 0.0f;
      for (k = 0; k < 9; ++k) cast[k].does = 0;
    }
    ++party_age;
    if (here[0] && my > 200.0f) {
      if (my < 350.0f || out) ++out;
      glide(&man_x, mx, 12, first || out < 2);
      glide(&man_y, my, 12, first || out < 2);
    }
    if (held == 0 && !wrecked && here[0] && here[2] && them.to >= 231.0f && my > 330.0f && my <= 346.0f) held = 1;
    else if (held) ++held;
    ++beat_;
    if (held && my == 320.0f && man_was != 320 && !missed) { /* he is in their hands */
      beat_ = 0;
      ++turn_no;
      missed = watch;
    }
    man_was = (int)my;
    if (here[2] && u16(r, us + 6U) == 0x8076U) watch = 1; /* there comes something better to look at */
    if (missed && beat_ > TOSS_TURN - (int)TOSS_HOLD) ++lies;
    if (here[1] && hx > 100.0f) {
      if ((float)s16(r, her + 12U) >= 331.0f && her_up < 1000) ++her_up;
      glide(&her_x, hx, 12, her_x.to == 0.0f || first);
      glide(&her_y, (float)s16(r, her + 12U), 12, her_y.to == 0.0f || first);
    } else her_x.to = her_y.to = 0.0f;
    if (here[2]) glide(&them, (float)(int)(u16(r, us + 10U) & 0x7FFFU), 12, them.to == 0.0f);
    else them.to = 0.0f;
    if (!here[3]) came = 0;
    else if (came == 0 && (u16(r, guest + 10U) & 0x7FFFU) > 0x90U) came = 999; /* she has been there for a while */
    else ++came;
  }
  if (!same && here[0] && here[1] && u16(r, her + 6U) == 0x000CU) wrecked = 1;
  if (wrecked) {
    breakdown(r, middle, pos, frame, cast, out, same);
    if (out >= 80) return;
  }
  { /* he: at the wheel, over the door, on his feet, in the air, and on the ground */
    const float t = vx_clamp((float)out / 80.0f, 0.0f, 1.0f);
    in = middle;
    if (held) {
      const int g = held - 1, k_ = beat_ <= TOSS_TURN / 2 ? beat_ : beat_ < TOSS_TURN ? beat_ - TOSS_TURN : 0, small = turn_no == 0;
      const float laid = vx_smooth(0.0f, (float)TOSS_LAID, (float)g),
                  free_ = small ? vx_smooth(52.0f, 72.0f, (float)g) * vx_smooth(92.0f, 72.0f, (float)g)
                                : vx_smooth(TOSS_HOLD, 48.0f, vx_abs((float)k_)),
                  way = (turn_no & 1) ? 1.0f : -1.0f, tumble = lies ? vx_smooth(0.0f, 12.0f, (float)lies) : 0.0f,
                  hop = lies ? vx_clamp(((float)lies - (float)TOSS_FLOOR) / 26.0f, 0.0f, 1.0f) : 0.0f;
      Pose fly = FLYING;
      if (lies) high = toss_drop(lies) + 36.0f * hop * (1.0f - hop);
      else if (small) high = g < TOSS_LAID ? vx_mix(32.0f, toss_begin(TOSS_LAID), laid) : toss_begin(g);
      else high = toss_high(k_);
      frame_shift(&in, vx_mix(-10.0f, -26.0f, laid) + 62.0f * hop, high, vx_mix(52.0f, 72.0f, laid));
      frame_turn(&in, vx_mix(PI - 0.15f, 0.5f * PI, laid) + 0.30f * way * free_);
      frame_nod(&in, 0.5f * PI * laid + (small ? 0.15f : 0.38f) * way * free_ + 0.22f * vx_sin(PI * hop));
      fly.arm[0][0] += 0.6f * vx_sin(beat * 2.2f);
      fly.arm[1][0] += 0.6f * vx_cos(beat * 2.0f);
      fly.leg[0][0] += 0.3f * vx_sin(beat * 1.9f);
      fly.leg[1][0] -= 0.3f * vx_sin(beat * 1.9f);
      p = pose_mix(&LYING, &fly, vx_clamp(free_ + tumble * (1.0f - hop), 0.0f, 1.0f));
      if (laid < 1.0f) p = pose_mix(&AKIMBO, &p, laid);
      body = in;
      person_draw(in, &DRIVER, &p, 0, 0x67000000U, person_part);
    } else if (out == 0) {
      frame_turn(&in, 0.5f * PI);
      frame_shift(&in, -15.5f, 12.5f, 3.0f);
      p = SEATED;
      p.look = -0.9f * vx_smooth(0.0f, 30.0f, (float)party_age);
      person_draw(in, &DRIVER, &p, 0, 0x67000000U, person_part);
    } else {
      const float leave = vx_smooth(0.0f, 1.0f, t);
      frame_shift(&in, vx_mix(3.0f, -10.0f, leave), vx_mix(12.5f, 32.0f, vx_smooth(0.0f, 0.45f, t)) + 13.0f * vx_sin(PI * t) + 0.0f,
                  vx_mix(15.5f, 52.0f, leave));
      frame_turn(&in, vx_mix(0.5f * PI, PI - 0.15f, leave));
      p = pose_mix(&SEATED, &EASY, vx_smooth(0.15f, 0.9f, t));
      if (t > 0.3f)
        p.leg[1][0] += 0.9f * vx_sin(PI * vx_smooth(0.3f, 1.0f, t)), p.leg[1][2] += 0.9f * vx_sin(PI * vx_smooth(0.3f, 1.0f, t));
      if (t >= 1.0f) { /* proud of himself */
        in = middle;
        frame_shift(&in, -10.0f, 0.0f, 52.0f);
        frame_turn(&in, PI - 0.15f);
        p = pose_mix(&EASY, &AKIMBO, vx_smooth(80.0f, 110.0f, (float)out));
        p.look = 0.35f * vx_sin(beat * 0.45f);
      }
      person_draw(in, &DRIVER, &p, t >= 1.0f, 0x67000000U, person_part);
    }
  }
  if (wrecked) return;
  if (her_x.to != 0.0f) { /* she climbs out at the far side, comes round the tail and watches */
    const float rose = vx_smooth(0.0f, 34.0f, (float)her_up), round = vx_smooth(332.0f, 346.0f, her_y.now), gone_by = her_x.now - 288.0f,
                x = vx_min(12.0f + 1.62f * gone_by, 112.0f), back = vx_mix(-62.0f, 66.0f, round);
    const int walks = goes(&her_x, 12) || goes(&her_y, 12), angry = u16(r, her + 6U) == 0xADA4U;
    in = middle;
    if (rose <= 0.0f) {
      frame_turn(&in, 0.5f * PI);
      frame_shift(&in, 15.5f, 12.5f, 3.0f);
      p = SEATED;
      p.look = -0.7f;
      person_draw(in, &BLONDE, &p, 0, 0x67000010U, person_part);
    } else {
      const float facing = her_y.now < 332.5f ? -0.5f * PI : her_y.now < 345.5f ? PI : 0.5f * PI + 0.2f;
      static float turned, her_at[2];
      const float by = facing - turned - 2.0f * PI * (float)vx_floor((facing - turned) / (2.0f * PI) + 0.5f);
      if (rose < 1.0f) turned = 0.5f * PI;
      else if (!same) turned += by * 0.09f;
      if (!same) her_way += vx_abs(x - her_at[0]) + vx_abs(back - her_at[1]);
      her_at[0] = x;
      her_at[1] = back;
      frame_shift(&in, vx_mix(3.0f, x, rose), vx_mix(12.5f, 32.0f, rose) + 24.0f * vx_sin(PI * rose), vx_mix(-15.5f, back, rose));
      frame_turn(&in, rose < 1.0f ? 0.5f * PI : turned);
      p = pose_walk(her_way / 48.0f);
      if (!walks) {
        p = angry ? AKIMBO : CLAP;
        if (angry) p.look = 0.3f * vx_sin(beat * 1.5f), p.nod = 0.15f;
        else {
          p.arm[0][3] = p.arm[1][3] = 0.45f + 0.25f * vx_sin(beat * 3.0f);
          p.nod = held && !lies ? -0.10f - 0.006f * vx_max(0.0f, high - 50.0f) : 0.0f;
        }
      }
      if (rose < 1.0f) p = pose_mix(&SEATED, &EASY, rose);
      p = act(&cast[6], rose < 1.0f ? 1 : walks ? 2 : angry ? 3 : 4, &p, same);
      if (rose >= 1.0f) frame_shift(&in, 0.0f, -32.0f, 0.0f);
      person_draw(in, &BLONDE, &p, rose >= 1.0f, 0x67000010U, person_part);
    }
  } else if (!here[1] || party_age < 40) {
    in = middle;
    frame_turn(&in, 0.5f * PI);
    frame_shift(&in, 15.5f, 12.5f, 3.0f);
    p = SEATED;
    person_draw(in, &BLONDE, &p, 0, 0x67000010U, person_part);
  }
  if (them.to != 0.0f) { /* six friends come in from the left, take hold of him, and up he goes */
    const float left = (232.0f - them.now) * 1.2f, near_ = vx_smooth(60.0f, 0.0f, left),
                took = vx_smooth(0.0f, (float)TOSS_LAID, (float)held),
                deep = held == 0 ? 0.0f : vx_smooth(TOSS_HANDS, TOSS_HANDS - TOSS_GIVE, high) * took,
                up = vx_clamp((high - 60.0f) / 64.0f, 0.0f, 1.0f),
                away = missed ? vx_smooth(TOSS_HOLD, 44.0f, (float)beat_) : 0.0f; /* they look somewhere else */
    for (k = 0; k < 6; ++k) {
      const float *s = SPOT[k], side = k & 1 ? 1.0f : -1.0f, x = vx_mix(15.5f * (float)k - 78.0f, s[0], near_) - left;
      const int walks = left > 0.5f;
      float hand[2][3];
      int i, n;
      in = middle;
      frame_shift(&in, x, 0.0f, vx_mix(k & 1 ? 84.0f : 64.0f, s[1], near_));
      frame_turn(&in, vx_mix(-0.5f * PI, k & 1 ? 0.0f : -PI, vx_smooth(26.0f, 0.0f, left)));
      if (walks) p = pose_walk(0.31f * (float)k - left / 48.0f);
      else {
        p = pose_mix(&UPRIGHT, &READY, deep * (1.0f - away));
        if (held == 0) p = EASY;
        p.nod = (held ? -0.10f - 0.50f * up : 0.0f) * (1.0f - away);
        p.look = -1.15f * side * away;
        for (n = 0; n < 2; ++n) p.arm[n][0] += 0.12f * away * vx_sin(beat * 2.0f + (float)k);
      }
      p = act(&cast[k], walks ? 1 : 2, &p, same);
      for (n = 0; n < 2; ++n) { /* under his back and his legs, wherever he is */
        SegaModCanvasInstance at = body;
        frame_shift(&at, -2.0f * side, vx_clamp(s[0] + 26.0f + (n ? 6.0f : -6.0f) * side, -29.0f, 25.0f), 5.5f);
        for (i = 0; i < 3; ++i) hand[n][i] = at.transform[4 * i + 3];
      }
      person_reach(in, &FRIEND[k], &p, 1, 0x67000020U + (uint32_t)k * 16U, person_part, hand, took * (1.0f - away));
    }
  }
  if (came > 0) { /* a guest from the beach walks in, from outside the picture, and stays to watch */
    const float t = (float)came, slow = vx_clamp(t - 78.0f, 0.0f, 20.0f), way = 0.955f * (vx_min(t, 78.0f) + slow - slow * slow / 40.0f);
    in = middle;
    frame_shift(&in, -233.0f + way, 0.0f, 84.0f);
    frame_turn(&in, -0.5f * PI - 0.75f * vx_smooth(74.0f, 104.0f, t));
    if (came < 90) p = pose_walk(way / 48.0f);
    else {
      p = ON_HIP;
      p.side += 0.03f * vx_sin(beat * 0.5f);
      p.look += 0.12f * vx_sin(beat * 0.35f);
    }
    p = act(&cast[7], came < 90 ? 1 : 2, &p, same);
    person_draw(in, &SWIMMER, &p, 1, 0x670000A0U, person_part);
  }
}

/* ---- the title and the choice of the music ---- */
#define VIEW_DOTS 257.6f /* so far away, a dot of the original's picture is as large as a unit: 112 / tan(47 / 2) */
#define VIEW_NOD 0.1312f /* the horizon where the original has it, 34 dots under the middle */
static float view_eye = 120.0f;
static SegaModCanvasInstance
on_picture(float x, float y, float away) { /* x, y: dots of the original from the middle of its picture, up; it faces the viewer */
  const float k = away / VIEW_DOTS, s = vx_sin(VIEW_NOD), c = vx_cos(VIEW_NOD);
  return pose(x * k, view_eye + y * k * c + away * s, away * c - y * k * s, 0.0f, VIEW_NOD, 0.0f, k);
}
static void stretch(SegaModCanvasInstance *in, float x, float y, float z) {
  int i;
  for (i = 0; i < 3; ++i) {
    in->transform[4 * i] *= x;
    in->transform[4 * i + 1] *= y;
    in->transform[4 * i + 2] *= z;
  }
}
static void block(SegaModCanvasInstance in, float x, float y, float back, float w, float h, float deep, float glow) { /* its middle */
  shift(&in, x, y, back);
  stretch(&in, w, h, deep);
  in.glow = glow;
  add(cube_mesh(), 0U, SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &in);
}
static void solo(int k, const SegaModCanvasInstance *in) { add(model_id(M_FRONT + k, 0, PART_PLAIN), VOXEL_TEXTURE, 0U, ALWAYS, in); }
static void words(SegaModCanvasInstance at, const char *s, float wide, float high, float middle, uint32_t id,
                  float turned) { /* dots a letter; turned: how many letters have come round, < 0 = all */
  const int n = (int)length(s);
  int k;
  for (k = 0; k < n; ++k) {
    const int m = front_letter(s[k]);
    const float t = turned < 0.0f ? 1.0f : vx_smooth(0.0f, 1.0f, (turned - (float)k) * 0.25f);
    SegaModCanvasInstance q = at;
    if (m < 0 || t <= 0.0f) continue;
    shift(&q, ((float)k + 0.5f - middle * (float)n) * wide, s[k] == '~' ? 1.6f * vx_sin((float)last_frame * 0.10f + (float)k * 1.4f) : 0.0f,
          0.0f);
    frame_turn(&q, (1.0f - t) * 1.5f);
    stretch(&q, wide / LETTER_STEP, high / 28.0f, 0.6f);
    q.glow = 0.55f;
    q.id = id + (uint32_t)k;
    add(model_id(M_FRONT + m, 0, PART_PLAIN), VOXEL_TEXTURE, SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &q);
  }
}
static void front_camera(uint32_t frame, float sway) { /* the same one for every choice */
  SegaModCanvasCamera c;
  const float t = (float)(frame % 1257U) * 0.005f;
  point(c.eye, sway * vx_sin(t), view_eye + 0.3f * sway * vx_sin(2.0f * t), showing == SHOW_TITLE ? -50.0f : 0.0f);
  point(c.target, 0.0f, view_eye + 1000.0f * VIEW_NOD * 1.0058f, 1000.0f);
  point(c.pivot, 0.0f, 60.0f, 600.0f);
  c.up[0] = c.up[2] = 0.0f;
  c.up[1] = 1.0f;
  c.fov_y = 47.0f;
  c.near_z = 0.35f;
  c.far_z = 1500.0f;
  c.id = 200U + (uint32_t)showing;
  when(ALWAYS);
  (void)canvas->camera(&c);
}
/* The badge stands over the road, with the car jumping out of it. The game's things on this screen: 2 "press start", 5 the badge, 19 and 20
 * the two lines of the menu. */
static float badge_in;
static void title_scene(const uint8_t *r, float pos, uint32_t frame, int same) {
  const float t = (float)(frame % 62832U), bob = vx_sin(t * 0.02f), away = 620.0f,
              k = 0.445f; /* the badge: 405 wide, 176 dots in the original */
  const int there = (r[0xA0A0] & 0x80) != 0, press = (r[0xA040] & 0x80) != 0 && u16(r, 0xA050U) == 1U, menu = (r[0xA260] & 0x80) != 0;
  SegaModCanvasInstance at;
  int i;
  view_eye = 92.0f;
  if (!same) badge_in += ((there ? 1.0f : 0.0f) - badge_in) * 0.14f;
  if (badge_in > 0.01f) {
    at = on_picture(3.0f, 21.0f + 110.0f * (1.0f - badge_in) + 0.8f * bob, away);
    frame_turn(&at, 0.05f * vx_sin(t * 0.011f));
    stretch(&at, k, k, k);
    at.glow = 0.22f;
    for (i = 0; i < 2; ++i) {
      SegaModCanvasInstance q = at;
      shift(&q, i ? 101.2f : -101.2f, -110.0f, 0.0f);
      q.id = 0x68000000U + (uint32_t)i;
      solo(FRONT_BADGE_L + i, &q);
      q = at;
      shift(&q, i ? 101.0f : -44.0f, -16.0f + (i ? 0.0f : 3.0f), 24.0f);
      q.id = 0x68000002U + (uint32_t)i;
      q.glow = 0.34f;
      solo(FRONT_OUT + i, &q);
    }
    { /* the car leaps out of the picture, the water flies */
      SegaModCanvasInstance q = at;
      shift(&q, -2.0f, -92.0f + 2.0f * vx_sin(t * 0.05f), 62.0f);
      frame_nod(&q, 0.40f); /* seen from above */
      frame_tip(&q, -0.20f + 0.02f * vx_sin(t * 0.05f));
      frame_turn(&q, PI - 0.75f);
      stretch(&q, 0.80f, 0.80f, 0.80f);
      small_car(q);
      for (i = 0; i < 26; ++i) {
        const float a = vx_rnd(i, 71), b = vx_rnd(i, 72), age = (float)((frame + (uint32_t)(i * 7)) % 90U) / 90.0f;
        SegaModCanvasInstance p = at;
        shift(&p, 52.0f + 34.0f * a + 16.0f * age, -92.0f + 74.0f * b * (0.5f + 0.5f * age), 20.0f + 18.0f * a);
        for (int j = 0; j < 12; ++j)
          if (j % 4 != 3) p.transform[j] = j % 5 == 0 ? (20.0f + 15.0f * vx_rnd(i, 73) + 10.0f * age) * k * away / VIEW_DOTS * U : 0.0f;
        tint(&p, 0.96f, 0.93f, 1.0f);
        p.glow = 0.30f;
        p.color[3] = 0.62f * vx_smooth(0.0f, 0.2f, age) * (1.0f - vx_smooth(0.6f, 1.0f, age));
        p.id = 0x68000010U + (uint32_t)i;
        add(card_mesh(), SOFT_TEXTURE, SEGA_MOD_CANVAS_BLEND | SEGA_MOD_CANVAS_BILLBOARD | SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &p);
      }
      for (i = 0; i < 3; ++i) { /* the gulls round it */
        const float a = t * (0.009f + 0.002f * (float)i) + (float)i * 2.1f;
        SegaModCanvasInstance g = at;
        shift(&g, 150.0f * vx_sin(a), 62.0f + 12.0f * (float)i + 9.0f * vx_sin(a * 2.3f), 40.0f + 34.0f * vx_cos(a));
        frame_turn(&g, vx_cos(a) > 0.0f ? -1.2f : 1.2f);
        g.id = 0x68000040U + (uint32_t)i;
        model(((frame / 9U + (uint32_t)i) & 1U) ? M_GULL1 : M_GULL0, g, NULL, 0.0f, ALWAYS, 0);
      }
    }
  }
  if (press || menu) {
    at = on_picture(0.0f, press ? -40.0f : -41.0f, 330.0f);
    tint(&at, 0.06f, 0.86f, 0.10f);
    if (press) words(at, "PRESS START BUTTON", 8.2f, 9.0f, 0.5f, 0x68000100U, -1.0f);
    else {
      const int second = r[0xF008] & 4;
      SegaModCanvasInstance q = at;
      shift(&q, -25.0f, 0.0f, 0.0f);
      if (second) tint(&q, 0.05f, 0.50f, 0.08f);
      words(q, "START", 8.2f, second ? 9.0f : 10.0f, 0.0f, 0x68000100U, -1.0f);
      tint(&q, 0.05f, second ? 0.86f : 0.50f, 0.08f);
      shift(&q, 0.0f, -15.0f, 0.0f);
      words(q, "OPTIONS", 8.2f, second ? 10.0f : 9.0f, 0.0f, 0x68000120U, -1.0f);
      tint(&q, 1.0f, 0.86f, 0.16f);
      shift(&q, -12.0f + 1.5f * vx_sin(t * 0.13f), second ? 0.0f : 15.0f, 0.0f);
      words(q, ">", 8.2f, 9.0f, 0.0f, 0x68000140U, -1.0f);
    }
  }
  (void)pos;
}
/* In the car, at the radio */
static int song_was = -1, song_age;
static float knob_at;
static void music_scene(const uint8_t *r, uint32_t frame) {
  static const char *const SONG[4] = {"~~MAGICAL SOUND SHOWER", "~~PASSING BREEZE", "~~SPLASH WAVE", "~~STEP ON BEAT"};
  static const int BAND[4] = {692, 746, 803, 803};
  static const uint8_t SEGMENTS[10] = {0x77, 0x24, 0x5D, 0x6D, 0x2E, 0x6B, 0x7B, 0x25, 0x7F, 0x6F};
  const int song = r[0xF1ED] & 3, same = seen && frame == last_frame;
  const float t = (float)(frame % 62832U);
  SegaModCanvasInstance dash, q;
  int k, i;
  view_eye = 120.0f;
  dash = on_picture(0.0f, 0.0f, 246.0f);
  if (!seen || frame - last_frame > 30U) {
    song_was = -1;
    song_age = 100;
    knob_at = (float)song;
  }
  seen = 1;
  last_frame = frame;
  if (song != song_was) {
    if (song_was >= 0) song_age = 0;
    song_was = song;
  } else if (!same) ++song_age;
  if (!same) knob_at += ((float)song - knob_at) * 0.16f;
  stretch(&dash, VIEW_DOTS / 246.0f, VIEW_DOTS / 246.0f, 1.0f);
  dash.glow = 0.10f;
  { /* the parts of the dashboard stand side by side; each has its middle at the bottom */
    static const struct {
      int8_t what;
      int16_t middle;
    } ROW[] = {{FRONT_DIALS, 42},  {FRONT_RADIO, 168}, {FRONT_GLOVES, 292}, {FRONT_PANEL, 384}, {FRONT_PANEL, 448},
               {FRONT_PANEL, 512}, {FRONT_PANEL, -52}, {FRONT_PANEL, -116}, {FRONT_PANEL, -180}};
    for (k = 0; k < (int)(sizeof ROW / sizeof ROW[0]); ++k) {
      q = dash;
      shift(&q, (float)ROW[k].middle - 160.0f, 112.0f - 240.0f, 0.0f);
      q.gloss = 0.18f;
      q.id = 0x69000000U + (uint32_t)k;
      solo(ROW[k].what, &q);
    }
  }
  q = dash; /* the white of the bonnet, beyond the ledge */
  tint(&q, 0.86f, 0.86f, 0.98f);
  frame_tip(&q, 0.045f);
  block(q, 170.0f, -57.0f, -75.0f, 560.0f, 8.0f, 60.0f, 0.10f);
  q = dash;
  shift(&q, 2.0f - 160.0f, 112.0f - 207.0f - 64.0f, 34.0f);
  frame_shift(&q, 0.0f, 64.0f, 0.0f);
  frame_tip(&q, 0.02f * vx_sin(t * 0.013f));
  shift(&q, 0.0f, -64.0f, 0.0f);
  q.gloss = 0.35f;
  q.id = 0x69000020U;
  solo(FRONT_WHEEL, &q);
  { /* the figures of the radio, and how loud it is */
    const int n = song_age < 24 ? 690 + (int)(120.0f * vx_rnd((int)(frame / 3U), 9)) : BAND[song];
    const int figure[3] = {n / 100, n / 10 % 10, n % 10};
    q = dash;
    for (k = 0; k < 3; ++k)
      for (i = 0; i < 7; ++i) {
        static const float AT[7][4] = {{0, 4.5f, 1, 0},      {-1.9f, 2.3f, 0, 0}, {1.9f, 2.3f, 0, 0}, {0, 0, 1, 0},
                                       {-1.9f, -2.3f, 0, 0}, {1.9f, -2.3f, 0, 0}, {0, -4.5f, 1, 0}};
        if (!((SEGMENTS[figure[k]] >> i) & 1)) continue;
        tint(&q, 0.10f, 0.95f, 0.25f);
        block(q, -11.0f + 7.5f * (float)k + (k == 2 ? 2.0f : 0.0f) + AT[i][0], -75.0f + AT[i][1], -9.0f, AT[i][2] > 0.0f ? 3.2f : 1.1f,
              AT[i][2] > 0.0f ? 1.1f : 3.6f, 1.0f, 1.6f);
      }
    block(q, 1.3f, -79.4f, -9.0f, 1.2f, 1.2f, 1.0f, 1.6f);
    tint(&q, 1.0f, 0.10f, 0.08f);
    block(q, 21.0f, -75.0f, -9.0f, 2.4f, 2.4f, 1.0f, 1.6f);
    for (k = 0; k < 9; ++k) {
      const float loud = 5.0f + 3.4f * vx_sin(t * 0.21f) * vx_sin(t * 0.057f + 1.0f) + 1.5f * vx_sin(t * 0.43f);
      const int on = (float)k < loud && song_age > 12;
      tint(&q, k > 6 ? 0.95f : 0.12f, k > 6 ? 0.40f : 0.90f, 0.15f);
      block(q, -12.0f + 4.0f * (float)k, -86.5f, -9.0f, 3.0f, 3.2f, 1.0f, on ? 1.4f : -0.0f);
      if (!on) pool[pool_n - 1].color[0] = pool[pool_n - 1].color[1] = pool[pool_n - 1].color[2] = 0.05f;
    }
  }
  q = dash;
  shift(&q, 60.0f, -73.0f, 0.0f);
  frame_tip(&q, -0.9f + 0.6f * knob_at);
  shift(&q, 0.0f, -12.0f, 1.0f);
  q.gloss = 0.6f;
  solo(FRONT_KNOB, &q);
  { /* his hand turns it */
    const float busy = vx_smooth(1.0f, 0.0f, vx_clamp((float)song_age / 30.0f, 0.0f, 1.0f)),
                turn = 0.10f * (knob_at - 1.5f) + 0.05f * busy * vx_sin(t * 0.5f);
    q = dash;
    shift(&q, 64.0f, -76.0f, 22.0f);
    frame_tip(&q, -turn);
    frame_nod(&q, 0.12f * turn);
    shift(&q, -64.0f, 76.0f, 0.0f);
    shift(&q, 110.0f + 64.0f - 160.0f, 112.0f - 260.0f, 0.0f);
    tint(&q, 0.84f, 0.58f, 0.42f);
    q.id = 0x69000021U;
    solo(FRONT_HAND, &q);
  }
  /* the bay */
  q = pose(0.0f, 0.0f, 14000.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  q.transform[0] = 60000.0f * U;
  q.transform[10] = 27000.0f * U;
  tint(&q, 0.10f, 0.66f, 0.50f);
  q.gloss = 0.55f;
  add(water_mesh(), 0U, SEGA_MOD_CANVAS_NO_SHADOW, ALWAYS, &q);
  for (k = 0; k < 90; ++k) { /* it glitters, most of all far out */
    const float d = 2600.0f + 24000.0f * vx_rnd(k, 81), on = vx_sin(t * (0.05f + 0.06f * vx_rnd(k, 82)) + (float)k * 2.0f);
    if (on < 0.0f) continue;
    q = pose((vx_rnd(k, 83) - 0.5f) * 1.8f * d, 6.0f, d, 0.0f, 0.0f, 0.0f, 1.0f);
    tint(&q, 0.92f, 1.0f, 0.98f);
    q.id = 0x69000100U + (uint32_t)k;
    block(q, 0.0f, 0.0f, 0.0f, 0.012f * d * (0.4f + on), 0.0024f * d, 10.0f, 0.4f);
  }
  q = pose(9800.0f, -120.0f, 17000.0f, 0.2f, 0.0f, 0.0f, 13.0f);
  q.glow = 0.06f;
  stretch(&q, 1.6f, 0.42f, 1.0f);
  tint(&q, 0.42f, 0.62f, 0.34f);
  model(M_BLUFF, q, NULL, 0.0f, ALWAYS, 0);
  q = pose(13200.0f, -220.0f, 17600.0f, -0.6f, 0.0f, 0.0f, 11.0f);
  q.glow = 0.06f;
  stretch(&q, 1.6f, 0.42f, 1.0f);
  tint(&q, 0.42f, 0.62f, 0.34f);
  model(M_BLUFF, q, NULL, 0.0f, ALWAYS, 0);
  for (k = 0; k < 14; ++k) { /* a low row of clouds, on their way */
    const float x = (float)((int)(vx_rnd(k, 91) * 640.0f + t * 0.02f) % 640) - 320.0f + (t * 0.02f - (float)vx_floor(t * 0.02f)),
                wide = 7.0f + 14.0f * vx_rnd(k, 92);
    q = on_picture(x, -9.0f + 1.5f * vx_rnd(k, 93), 20000.0f);
    tint(&q, 1.0f, 1.0f, 1.0f);
    for (i = 0; i < 4; ++i)
      block(q, wide * (vx_rnd(k, 94 + i) - 0.5f), 1.1f * (float)(i / 2), 0.0f, wide * (1.0f - 0.22f * (float)i), 2.2f, 2.0f, 0.5f);
  }
  { /* the palm at the left, leaning in; the sun behind its leaves */
    q = on_picture(-172.0f, 96.0f, 560.0f);
    frame_tip(&q, -0.62f);
    stretch(&q, 1.30f, 1.30f, 1.30f);
    shift(&q, 0.0f, -205.0f, 0.0f);
    frame_tip(&q, 0.016f * vx_sin(t * 0.021f) + 0.006f * vx_sin(t * 0.053f + 1.0f)); /* its foot stands still, the wind moves the crown */
    q.glow = 0.12f;
    q.id = 0x69000022U;
    model(M_PALM, q, NULL, 0.0f, ALWAYS, 0);
    q = on_picture(-93.0f, 61.0f, 700.0f);
    for (k = 0; k < 14; ++k) { /* its rays */
      const float a = (float)k * 0.4488f + 0.03f * vx_sin(t * 0.017f + (float)k),
                  len = (k & 1 ? 26.0f : 48.0f) * (1.0f + 0.12f * vx_sin(t * 0.06f + 1.7f * (float)k));
      SegaModCanvasInstance p = q;
      frame_tip(&p, a);
      shift(&p, 0.0f, -len * 0.62f, 0.0f);
      stretch(&p, k & 1 ? 0.5f : 0.8f, len, 0.2f);
      tint(&p, 1.0f, 0.97f, 0.86f);
      p.color[3] = 0.42f;
      add(card_mesh(), 0U, SEGA_MOD_CANVAS_ADD | SEGA_MOD_CANVAS_UNLIT | SEGA_MOD_CANVAS_NO_SHADOW | SEGA_MOD_CANVAS_DOUBLE_SIDED, ALWAYS,
          &p);
    }
    for (k = 0; k < 2; ++k) {
      SegaModCanvasInstance p = q;
      stretch(&p, k ? 24.0f : 90.0f, k ? 24.0f : 90.0f, 1.0f);
      tint(&p, 1.0f, 0.95f, 0.80f);
      p.color[3] = k ? 1.0f : 0.55f;
      add(card_mesh(), GLOW_TEXTURE, SEGA_MOD_CANVAS_ADD | SEGA_MOD_CANVAS_UNLIT | SEGA_MOD_CANVAS_NO_SHADOW | SEGA_MOD_CANVAS_DOUBLE_SIDED,
          ALWAYS, &p);
    }
  }
  for (k = 0; k < 3; ++k) {
    const float a = t * 0.0012f + 0.37f * (float)k, x = (a - (float)vx_floor(a)) * 520.0f - 260.0f;
    q = on_picture(x, 34.0f + 17.0f * (float)k + 4.0f * vx_sin(t * 0.02f + (float)k), 900.0f);
    frame_turn(&q, -1.35f);
    stretch(&q, 0.30f, 0.30f, 0.30f);
    q.id = 0x69000030U + (uint32_t)k;
    model(((frame / 10U + (uint32_t)k) & 1U) ? M_GULL1 : M_GULL0, q, NULL, 0.0f, ALWAYS, 0);
  }
  q = on_picture(0.0f, 8.0f, 330.0f);
  tint(&q, 1.0f, 0.62f, 0.22f);
  words(q, SONG[song], 9.4f, 15.0f, 0.5f, 0x69000200U + (uint32_t)song * 32U, song_age < 90 ? (float)song_age * 0.7f : -1.0f);
  if ((frame / 32U) & 1U) {
    q = on_picture(0.0f, -41.0f, 215.0f);
    tint(&q, 1.0f, 0.62f, 0.95f);
    words(q, "PRESS START BUTTON", 8.2f, 8.4f, 0.5f, 0x69000300U, -1.0f);
  }
  flush();
  front_camera(frame, 5.0f);
  {
    static const float SUN[3] = {-0.45f, 0.70f, 0.75f}, LIGHT[3] = {1.9f, 1.8f, 1.6f}, TOP[3] = {0.04f, 0.34f, 0.98f},
                       LOW[3] = {0.16f, 0.50f, 0.98f}, UNDER[3] = {0.42f, 0.46f, 0.60f};
    SegaModCanvasEnvironment e;
    for (i = 0; i < 3; ++i) {
      e.sun_direction[i] = SUN[i];
      e.sun_color[i] = LIGHT[i];
      e.sky_top[i] = TOP[i];
      e.sky_horizon[i] = LOW[i];
      e.ground[i] = UNDER[i];
    }
    e.ambient = 1.05f;
    e.fog_density = 0.0004f;
    e.fog_start = 60.0f;
    e.sun_size = 0.0f;
    e.stars = 0.0f;
    e.clouds = 0.0f;
    e.time = (float)(frame % 216000U) / 60.0f;
    e.exposure = 1.0f;
    e.bloom = 0.5f;
    e.shadow_radius = 12.0f;
    e.mirror_height = 0.0f;
    e.ripple = 0.4f;
    e.sky_turn = 0.0f;
    when(ALWAYS);
    (void)canvas->environment(&e);
  }
  window_of_original();
  when(ALWAYS);
}

static void scene(const uint8_t *r, const uint8_t *vram, uint32_t frame) {
  const int speed = (int)u16(r, 0xF03EU), same = frame == last_frame;
  int k, fresh = 0;
  float yaw, car_y, pitch, shake, pos, moved, part;
  const Step *a, *b;
  uint32_t upto;
  if (!seen || frame - last_frame > 30U || ((int)u16(r, 0xF066U) + 64 < pos_raw && speed == 0)) {
    fresh = 1;
    start_line = (int)u16(r, 0xF066U) < 700;
    start_pos = 256;
    for (k = 0; k < 64; ++k) slots[k].live = 0;
    for (k = 0; k < 48; ++k) gone[k].model = -1;
    for (k = 0; k < PUFFS; ++k) puffs[k].life = 0;
    confetti = 0;
    wheel = slide = in_bend = lean = lag = 0.0f;
    pos_add = pos_step = 0;
    pace = 3.0f;
    rate = 1.0f / 3.0f;
  }
  seen = 1;
  if (fresh || (!same && step_due(r))) {
    if (!fresh && step_age < 7) pace += ((float)step_age - pace) * 0.30f;
    step_read(r, frame, fresh);
    step_age = 0;
    if (fresh) play = 0.0f; /* counted back from the newest step: 0 = there */
    else play -= 1.0f;
  }
  if (!same && !fresh) {
    /* some of its steps take longer than others, and when much is going on all of them do: keep a little in hand, slow down before it runs out */
    const float want = (float)(step_age + 1) / pace - 2.05f, left = vx_clamp(-play / 0.25f, 0.0f, 1.0f);
    rate += ((1.0f / pace + (want - play) * 0.05f) - rate) * 0.25f;
    play = vx_clamp(play + rate * (0.45f + 0.55f * left), -2.95f, 0.0f);
  }
  k = vx_floor(play);
  if (k > -1) k = -1;
  part = play - (float)k;
  upto = step_n + (uint32_t)(k + 1);
  a = &steps[(upto - 1U) % STEPS];
  b = &steps[upto % STEPS];
  pos = vx_mix(a->pos, b->pos, part);
  {
    const int jump = vx_abs(a->left - b->left) > 200.0f || vx_abs(a->right - b->right) > 200.0f || a->two != b->two;
    road_l = jump ? b->left : vx_mix(a->left, b->left, part);
    road_r = jump ? b->right : vx_mix(a->right, b->right, part);
    roads_two = b->two;
    roads_joined = b->joined;
  }
  track_make(&track, pos);
  heading = track.heading;
  view_slope += (track.slope - view_slope) * (fresh ? 1.0f : same ? 0.0f : 0.07f);
  read_land(r, pos, fresh);
  sideways(fresh, same);
  cam = road_x(CAR_Z, car_side) + car_off + car_fix;
  {
    const float to = road_x(200.0f, car_side) - road_x(CAR_Z, car_side);
    turns_off += (to - turns_off) * (fresh ? 1.0f : same ? 0.0f : 0.12f);
  }
  {
    const int t = r[0xF130] * 10 + r[0xF131];
    const int more = !fresh && t > last_time + 5;
    if (more) confetti = 200;
    if (u16(r, 0xF160U) == 0U) says = SAYS_NOTHING; /* it counts down while there is something to read */
    else if (says == SAYS_NOTHING || fresh)         /* past the last stage the clock stands, and what is left of it is counted */
      says = r[0xF031] >= 10U && !more && (r[0xF11C] | r[0xF11D] | (r[0xF160] & 0x10)) != 0 ? SAYS_BONUS : SAYS_EXTENDED;
    last_time = t;
  }
  whirl = u16(r, 0xA024U) == 1U && u16(r, 0xA026U) == 0x7FD2U ? (int)u16(r, 0xA030U)
                                                              : -1; /* which way it is turned, in eighths; 8 = not there */
  party = speed == 0 && course_goal(r, pos_raw + pos_add, (int)u16(r, 0xF066U));
  skid_in = party ? 0 : s16(r, 0xF172U);
  if (skid_in < 0 || skid_in > 200 || whirl < 0) skid_in = 0;
  if (!same || fresh) { /* to the nearest turn that looks so */
    const float to = party || whirl == 6       ? -0.5f * PI
                     : whirl >= 0 && whirl < 8 ? -0.25f * PI * (float)(8 - whirl)
                                               : 0.0f,
                by = to - spin - 2.0f * PI * (float)vx_floor((to - spin) / (2.0f * PI) + 0.5f);
    spin += by * (fresh ? 1.0f : whirl >= 0 ? 0.30f : 0.14f);
  }
  if (!party) party_age = broken.on = broken.door = broken.off = broken.lids = 0;
  brake = speed < last_speed - 1 || speed < 4;
  last_speed = speed;
  moved = fresh ? 0.0f : pos - last_pos_f;
  last_pos_f = pos;
  roll_wheel += moved * 0.9f;
  if (!same) { /* the nose points where the wheel is turned and into the bend, never where the car is carried */
    const int pad = r[0xF004], held = speed > 4 ? ((pad >> 3) & 1) - ((pad >> 2) & 1) : 0;
    const float rate = vx_clamp((float)speed / 90.0f, 0.0f, 1.0f), slides = (u16(r, 0xA004U) << 16U | u16(r, 0xA006U)) == SKID && speed > 90;
    const float to = vx_clamp(track.turn * 62.0f, -0.17f, 0.17f) * rate;
    wheel += ((float)held - wheel) * 0.12f;
    slide += (slides - slide) * 0.06f;
    in_bend += (to - in_bend) * 0.08f;
    lean += (vx_clamp(car_off - last_off, -8.0f, 8.0f) - lean) * 0.06f;
    lag += (vx_clamp(lean * -4.0f, -24.0f, 24.0f) - lag) * 0.05f;
    last_off = car_off;
  }
  last_frame = frame;
  yaw = wheel * 0.085f * vx_clamp((float)speed / 90.0f, 0.0f, 1.0f) + in_bend * (0.55f + 0.95f * slide);
  car_y = track_y(CAR_Z);
  pitch = vx_atan((track_y(CAR_Z - 9.0f) - track_y(CAR_Z + 9.0f)) /
                  (track_distance(CAR_Z - 9.0f) - track_distance(CAR_Z + 9.0f)));

  /* the game's objects */
  {
    const float to = course_sea(vx_floor(pos), -1.0e6f);
    if (to > -0.9e6f) sea_y = track_level((double)to);
    else sea_y = track_y(CAR_Z) - 13.0f;
  }
  known(r, pos, frame);
  for (k = 0; k < b->things && showing == SHOW_RACE; ++k) {
    Thing t = b->thing[k];
    int i;
    for (i = 0; i < a->things && a->thing[i].id != t.id; ++i) {
    }
    if (i < a->things) {
      t.x = vx_mix(a->thing[i].x, t.x, part);
      t.z = vx_mix(a->thing[i].z, t.z, part);
    } else if (!(t.fl & 0x800U)) t.z += pos - b->pos;
    if (t.z < 0.0f) continue;
    if (t.model == KIND_FIELD) {
      if (t.fl & 0x2000U || (t.fl & 0x3000U) == 0U) field(t.z, 1, (uint32_t)t.def, pos);
      if (t.fl & 0x1000U || (t.fl & 0x3000U) == 0U) field(t.z, 0, (uint32_t)t.def, pos);
      continue;
    }
    thing(&t, pos, frame);
  }
  for (k = 0; k < 48; ++k)
    if (gone[k].model >= 0) {
      Thing t = gone[k];
      if ((int32_t)(upto - t.tick) < 0) continue; /* it still stands in the step that is drawn */
      t.z = pos - t.z - t.run * ((float)(upto - t.tick) + part);
      if (t.z > (t.run > 0.0f ? 330.0f : 520.0f) || (t.run > 0.0f && t.z < 215.0f)) {
        gone[k].model = -1;
        continue;
      }
      thing(&t, pos, frame);
    }
  ground(pos);
  dressing(pos, frame);
  paint_slab(course_slab(vx_floor((pos - 240.0f) / (float)SLAB)));
  land = LAND_OF[stage_no];
  far_away(frame);
  weather(frame, (float)speed);

  if (showing == SHOW_TITLE) title_scene(r, pos, frame, same);
  else if (start_line && pos < (float)start_pos + 420.0f) start_scene(r, pos, frame);
  if (party) celebration(r, car_y, pos, frame, same);

  { /* the car */
    const uint32_t does = u16(r, 0xA004U) << 16U | u16(r, 0xA006U), step = frame / 3U; /* what the game shows about it */
    const int off = !(vx_abs(cam - road_x(CAR_Z, car_side)) < ROAD_HALF + 12.0f), crash = (does >> 16U) == 4U,
              gone_ = !party && whirl == 8; /* it is being put back on the road */
    const int skids = does == SKID || (whirl > 0 && whirl < 8 && speed > 0) || skid_in > 0 || (!crash && (r[0xF004] & 0x40) && speed > 45),
              dust = (does >> 16U) == 7U || (off && !crash && speed > 15);
    float x = 0.0f, y = car_y, d = CAR_D, roll = -0.22f * yaw, turn = yaw;
    x = 1.2f * (float)skid_in;
    turn += spin;
    shake = off && speed > 15 ? 0.7f * vx_sin((float)(frame % 4096U) * 0.83f) * vx_sin((float)(frame % 4096U) * 0.19f) : 0.0f;
    if (speed > 15) y += off ? 2.0f * vx_rnd((int)(frame / 2U), 2) : (step & 1U) ? 0.35f : 0.0f;
    if (crash) {
      const float t = (float)crash_t;
      float away;
      y += wreck_car(t, &roll, &away) + 20.0f;
      d += away;
      y += track_y(CAR_Z - away / 13.0f) - car_y + 6.0f * (1.0f - vx_cos(roll));
      turn = 0.5f * PI * vx_smooth(0.0f, 7.0f, t);
      thrown(t, car_y);
      if (!same) {
        const int lands = crash_t == 0 || crash_t == 30 || crash_t == 78 || crash_t == 118;
        ++crash_t;
        if (crash_t < 70 && speed > 20)
          for (k = 0; k < 2; ++k)
            puff((vx_rnd((int)frame, k) - 0.5f) * 90.0f + car_off, 10.0f, pos - CAR_Z + away / 13.0f, (vx_rnd((int)frame, k + 4) - 0.5f) * 14.0f,
                 4.0f + 5.0f * vx_rnd((int)frame, k + 8), 2.2f, 0.0f, 30, 2);
        for (k = 0; k < (lands ? 14 : 0); ++k)
          puff(car_off + (vx_rnd((int)frame, k + 12) - 0.5f) * 170.0f, 9.0f, pos - CAR_Z + away / 13.0f, (vx_rnd((int)frame, k + 40) - 0.5f) * 9.0f,
               0.8f + 1.6f * vx_rnd((int)frame, k + 60), 22.0f, 2.0f, 46, off ? 1 : 0);
      }
    } else crash_t = 0;
    if (!crash) roll += pitch * vx_sin(spin); /* across the slope it leans */
    if (!gone_)
      car(x, y, d, turn, crash ? 0.0f : pitch * vx_cos(spin), roll, wheel * 0.34f - slide * in_bend * 1.3f, frame, speed, crash,
          !crash && !party);
    if (!crash && !same && !gone_ && (skids || dust))
      for (k = 0; k < 6; ++k) { /* thick from both wheels, billowing out to the sides */
        const float side = (k & 1) ? 1.0f : -1.0f, a = vx_rnd((int)frame, k), b = vx_rnd((int)frame, k + 7), wide = k < 2 ? 0.4f : k < 4 ? 1.6f : 2.9f;
        if (dust && k > 3) continue;
        puff(car_off + x + side * ((whirl < 8 ? 60.0f : 36.0f) + 6.0f * a), 6.0f + 4.0f * b, pos - CAR_TAIL_Z + 1.0f + 1.5f * a,
             side * (wide + 1.2f * a), 0.5f + 1.0f * b, 11.0f + 6.0f * a, k < 4 ? 1.25f : 1.55f, 24 + (int)(12.0f * b), dust ? 1 : 0);
      }
    rumble_low = crash && crash_t < 40 ? 52000 - crash_t * 1000 : off && speed > 15 ? 16000 : 0;
    rumble_high = crash && crash_t < 24 ? 40000 : off && speed > 15 ? 6000 : skids && speed > 90 ? 5000 : 0;
  }
  particles(pos, moved);
  flush();
  if (showing == SHOW_TITLE) front_camera(frame, 16.0f);
  else cameras(frame, yaw, pitch, car_y, shake);
  light(frame);
  {
    When w = ALWAYS;
    when(w);
  }
  if (showing == SHOW_TITLE) {
    say(-16.0f, 200.0f, 7.0f, SEGA_MOD_CANVAS_RIGHT, 0x20E030FFU, "(C) 1986, 1991 SEGA");
    window_of_original();
  } else display(r, vram, frame);
  {
    When w = ALWAYS;
    when(w);
  }
}

/* ---- what the models are drawn with ---- */
static void textures(void) {
  static uint8_t px[128 * 128 * 4];
  int x, y, k;
  for (y = 0; y < 128; ++y)
    for (x = 0; x < 128; ++x) { /* four blocks by four: a light rim, a dark seam, each block its own shade */
      const int a = x % 32, b = y % 32;
      const float own_ = 0.955f + 0.045f * vx_rnd(x / 32 + 7, y / 32);
      float v = a < 1 || b < 1 || a > 30 || b > 30 ? 0.80f : a < 3 || b < 3 ? 1.0f : a > 28 || b > 28 ? 0.93f : own_;
      uint8_t *p = px + 4 * (y * 128 + x);
      for (k = 0; k < 3; ++k) p[k] = (uint8_t)(v * 255.0f);
      p[3] = 255U;
    }
  (void)canvas->texture(VOXEL_TEXTURE, 1U, 128U, 128U, px);
  for (k = 0; k < 2; ++k) {
    for (y = 0; y < 64; ++y)
      for (x = 0; x < 64; ++x) {
        const float a = ((float)x - 31.5f) / 31.5f, b = ((float)y - 31.5f) / 31.5f, r = a * a + b * b,
                    n = k ? 0.0f : 0.55f * (vx_noise((float)x * 0.16f, (float)y * 0.16f) - 0.5f),
                    v = vx_clamp((1.0f - r) * 1.2f + n * (1.0f - r) * 1.6f, 0.0f, 1.0f) * vx_smooth(1.0f, 0.55f, r);
        uint8_t *p = px + 4 * (y * 64 + x);
        p[0] = p[1] = p[2] = k ? (uint8_t)(v * v * 255.0f) : (uint8_t)(225.0f + 30.0f * vx_clamp(0.5f - b, 0.0f, 1.0f));
        p[3] = k ? 255U : (uint8_t)(v * 255.0f);
      }
    (void)canvas->texture(k ? GLOW_TEXTURE : SOFT_TEXTURE, 1U, 64U, 64U, px);
  }
  for (y = 0; y < 128; ++y)
    for (x = 0; x < 128; ++x) {
      const float v = 0.90f + 0.10f * vx_rnd(x, y) - ((x == 0 || y == 0) ? 0.05f : 0.0f);
      uint8_t *p = px + 4 * (y * 128 + x);
      for (k = 0; k < 3; ++k) p[k] = (uint8_t)(v * 255.0f);
      p[3] = 255U;
    } /* asphalt */
  (void)canvas->texture(VOXEL_TEXTURE + 3U, 1U, 128U, 128U, px);
  {
    static uint8_t d[64 * 48 * DIGITS * 4];
    for (y = 0; y < 64; ++y)
      for (x = 0; x < 48 * DIGITS; ++x) {
        const int cx = x % 48 - 4, cy = y - 4;
        const int on = cx >= 0 && cy >= 0 && cx < 40 && cy < 56 && ((DIGIT[x / 48][cy / 8] >> (unsigned)(4 - cx / 8)) & 1U);
        uint8_t *p = d + 4 * (y * 48 * DIGITS + x);
        p[0] = p[1] = p[2] = 255U;
        p[3] = on ? 255U : 0U;
      }
    (void)canvas->texture(DIGIT_TEXTURE, 1U, 48U * DIGITS, 64U, d);
  }
}
static int prepare(void) { /* one thing a frame, from the title on: no pause when the race begins */
  if (canvas->revision_of(1U, VOXEL_TEXTURE) == 0U) {
    models_forget();
    world_forget();
    made_all = 0;
    textures();
    return 0;
  }
  if (made_all) return 1;
  if (!world_step(canvas) && !models_step(canvas) && sky_dome(canvas, SKY_MESH) && sky_step(canvas, 0, 16)) made_all = 1;
  return made_all;
}

/* ---- host glue ---- */
static const SegaGenesisFeatures *features(const SegaModHost *host) {
  const SegaGenesisFeatures *f = (const SegaGenesisFeatures *)host->platform_features;
  return f != NULL && f->size >= offsetof(SegaGenesisFeatures, canvas) + sizeof f->canvas ? f : NULL;
}
static int drive_init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM && features(host) != NULL ? 0 : 1;
}
static void drive_phase(void *state, const SegaModHost *host) {
  const SegaGenesisFeatures *f = features(host);
  const uint8_t *r;
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_RESET) {
    seen = 0;
    rumble_low = rumble_high = 0;
    return;
  }
  if (f == NULL) return;
  if (host->phase == SEGA_MOD_PHASE_FRAME_END) {
    if (f->rumble != NULL && (rumble_low | rumble_high) != 0 && host->frame % 4U == 0U)
      (void)f->rumble(1U, (uint32_t)rumble_low, (uint32_t)rumble_high, 90U);
    return;
  }
  if (host->phase != SEGA_MOD_PHASE_RENDER || f->canvas == NULL || f->frame == NULL) return;
  canvas = f->canvas;
  now_when = ALWAYS;
  (void)canvas->option(OPT_CAMERA, "Camera", "Chase\nOriginal\nLow\nDriver\nAerial\nFilm", CAM_CHASE);
  (void)canvas->option(OPT_TIME, "Time of Day", "By stage\nDay\nSunset\nNight", TIME_STAGE);
  (void)canvas->option(OPT_WEATHER, "Weather", "Clear\nAfter rain\nRain\nSnow", SKY_CLEAR);
  (void)canvas->option(OPT_PAINT, "Paint", "Red\nYellow\nBlue\nWhite\nBlack\nTeal\nPink", 0U);
  (void)canvas->option(OPT_DISPLAY, "Display", "Full\nSmall\nOff", 0U);
  (void)canvas->option(OPT_WINDOW, "Original in a Corner", "Off\nOn", 0U);
  r = f->frame->work_ram;
  if (r != NULL && u16(r, 0xF000U) == 0U) (void)prepare(); /* the maker's name stands still: twice as fast, to be there for the title */
  if (!course_load(host) || !prepare() || r == NULL) {
    rumble_low = rumble_high = 0;
    return;
  }
  {
    const uint32_t mode = u16(r, 0xF000U), stage = u16(r, 0xF00CU);
    const int show = u16(r, 0xF002U) != 0x8164U            ? -1 /* the picture is off */
                     : mode == 0x0800U && stage == 0x0800U ? SHOW_RACE
                     : mode == 0x2000U && stage == 0x0800U ? SHOW_TITLE
                     : mode == 0x0400U && stage == 0x0400U ? SHOW_MUSIC
                                                           : -1;
    if (show != showing) seen = 0;
    showing = show;
  }
  if (showing < 0) {
    rumble_low = rumble_high = 0;
    return;
  } /* the options, the map and the table of scores stay the game's own */
  (void)canvas->show();
  if (showing == SHOW_MUSIC) {
    rumble_low = rumble_high = 0;
    music_scene(r, (uint32_t)host->frame);
  } else scene(r, f->frame->vram, (uint32_t)host->frame);
}
static int drive_save(void *state, uint8_t *out, uint32_t cap, uint32_t *len) {
  (void)state;
  if (cap < 1U) return 1;
  out[0] = 1U;
  *len = 1U;
  return 0;
} /* the picture follows from the game's state; only its smoothing starts anew */
static int drive_load(void *state, const uint8_t *in, uint32_t len) {
  (void)state;
  (void)in;
  if (len != 1U) return 1;
  seen = 0;
  return 0;
}
static const SegaModProvider provider = {sizeof(SegaModProvider),
                                         SEGA_MOD_ABI_MAJOR,
                                         9U,
                                         SEGA_MOD_PLATFORM,
                                         "outrun-voxel-drive",
                                         1U,
                                         drive_init,
                                         drive_phase,
                                         NULL,
                                         drive_save,
                                         drive_load,
                                         {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};
const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = &seen;
  return &provider;
}
