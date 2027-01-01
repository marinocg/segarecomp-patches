#include "src/course.h"

static uint8_t rom[COURSE_BYTES];
static uint32_t have;
int course_load(const SegaModHost *host) { /* 4096 bytes a frame, half of what a call may read */
  uint32_t k;
  if (have >= COURSE_BYTES) return 1;
  if (host->read == NULL) return 0;
  for (k = 0; k < 1024U && have < COURSE_BYTES; ++k, have += 4U) {
    uint32_t v = 0U;
    if (host->read(SEGA_GEN_SPACE_M68K_ROM, COURSE_FROM + have, 4U, &v) != 0) return 0;
    rom[have] = (uint8_t)(v >> 24U);
    rom[have + 1U] = (uint8_t)(v >> 16U);
    rom[have + 2U] = (uint8_t)(v >> 8U);
    rom[have + 3U] = (uint8_t)v;
  }
  return have >= COURSE_BYTES;
}
static uint32_t b8(uint32_t a) { return a - COURSE_FROM < COURSE_BYTES ? rom[a - COURSE_FROM] : 0U; }
static uint32_t b16(uint32_t a) { return b8(a) << 8U | b8(a + 1U); }
static uint32_t to(uint32_t a) { return b8(a + 1U) << 16U | b16(a + 2U); } /* an address in a command */

/* ---- reading a stage as the game does: a block of 16 units at a time ---- */
#define STAGES 17U
#define LAST_STAGES 10 /* 10 to 14: behind their forks lies the goal */
#define BLOCKS 1024
#define BEFORE 15 /* the car is so many blocks behind the place where the lists are read */
typedef struct {
  int at, local;            /* the block, and its number within the stage */
  uint32_t list, back, way; /* what is next: things and orders, the caller's place, bends and hills */
  uint32_t fork[2];
  int bend, hill, turn_over, stage, two, side, forking, choice; /* forking: 1 = ordered, 2 = the roads part */
  int apart, apart_to, apart_by;
  int things, waters, goal;   /* goal: past the last stage's fork, on the way to the finish */
  struct {
    int def, at, count;
  } row[2]; /* at the left, at the right: what stands there one after another */
} Reader;
typedef struct {
  int at;
  int16_t local, bend, wide; /* bend: to the left < 0, as strong as the game's table has it */
  uint16_t list;
  int8_t hill, side, two;
  uint8_t stage, fork, goal;
} Block;
typedef struct {
  int from, till, side, set;
  float level;
} Water;
#define THINGS 4096
#define WATERS 32
#define LAID 2048
static Block block[BLOCKS];
static CourseThing things[THINGS];
static Water water[WATERS];
static CourseSlab laid[LAID];
static Reader reader, at_fork;
static int laid_to, fork_known, lost, rest, quiet; /* quiet: only looking for a place, without the things */

static int strength(int c) { /* the game has five kinds of bend */
  const int a = c < 0 ? -c : c, s = a == 0 ? 0 : 6 + 2 * ((a - 1) / 4 > 4 ? 4 : (a - 1) / 4);
  return c < 0 ? -s : s;
}
static void put_things(Reader *d, uint32_t a) {
  const uint32_t c = b8(a), kind = b8(a + 1U);
  const int gap = (int)((c + 1U) & 15U) * ((c & 16U) ? 4 : 8), off = (int)(int8_t)b8(a + 2U) * 32, count = (int)b8(a + 3U) + 1;
  const uint32_t fl = 0x8000U | ((c & 0x20U) ? 0x2000U : 0x1000U) | (kind >= 0xB8U && kind < 0xD0U ? 0x100U | (kind - 0xB7U) : 0U);
  int k;
  if (quiet) return;
  if (kind == 1U || kind == 2U) { /* the sea: a stretch, not a row of pictures */
    const int side = (c & 0x20U) ? 0 : 1, from = d->at * 16 - 10, till = from + gap * (count + 1);
    Water *w = d->waters > 0 ? &water[(d->waters - 1) % WATERS] : NULL;
    if (w == NULL || w->side != side || from > w->till + 64) {
      w = &water[d->waters++ % WATERS];
      w->from = from;
      w->till = till;
      w->side = side;
      w->set = 0;
    } else if (till > w->till) w->till = till;
    return;
  }
  for (k = 1; k <= count; ++k) {
    CourseThing *t = &things[d->things % THINGS];
    t->at = d->at * 16 + gap * k - 10;
    t->off = (int16_t)off;
    t->def = (uint16_t)kind;
    t->fl = (uint16_t)((fl & 0x100U) ? fl & ~0x3000U : fl);
    t->id = 0x2000000U + (uint32_t)(d->things % 0x100000);
    {
      const int side = (c & 0x20U) ? 0 : 1;
      if (d->row[side].def != (int)kind || t->at > d->row[side].at + 200) d->row[side].count = 0;
      d->row[side].def = (int)kind;
      d->row[side].at = t->at;
      t->nth = (uint16_t)d->row[side].count++;
    }
    ++d->things;
  }
}
static void read_block(Reader *d) {
  Block *q = &block[d->at & (BLOCKS - 1)];
  int orders = 0;
  const Block *near_ = &block[(d->at - BEFORE) & (BLOCKS - 1)];
  if (d->two && d->apart != d->apart_to) {
    const int left = d->apart_to - d->apart;
    d->apart += left > 0 ? (left < d->apart_by ? left : d->apart_by) : (-left < d->apart_by ? left : -d->apart_by);
  }
  if (d->forking && near_->at == d->at - BEFORE && near_->bend != 0 && near_->fork) { /* the roads part under the car */
    d->apart += 32;
    d->apart_to += 32;
    if (d->forking == 1 && d->apart_to >= 512) { /* now it is decided: the next stage begins */
      d->forking = 2;
      d->local = 0;
      d->list = d->fork[d->choice];
      d->side = d->choice;
      d->goal = d->stage >= LAST_STAGES;
    }
  }
  if (d->list != 0U && b16(d->list + 2U) == (uint32_t)d->local) {
    uint32_t a = d->list + 4U;
    while (b8(a) != 0U && ++orders < 200) {
      const uint32_t c = b8(a), low = c & 15U;
      if (c < 0x40U) {
        switch (c & 7U) {
        case 0U:
          d->way = to(a);
          a += 4U;
          continue;
        case 1U:
          d->apart_to = (int)(b8(a + 1U) & 7U) * 128;
          d->apart_by = (int)(b8(a + 1U) & 0xF0U) >> 2;
          break;
        case 4U:
        case 5U: { /* another road joins, from the right or from the left */
          int k;
          d->two = 1;
          d->forking = 0;
          d->side = (int)(c & 1U);
          d->apart = d->apart_to = 768;
          for (k = 1; k <= 6; ++k) {
            Block *e = &block[(d->at - k) & (BLOCKS - 1)];
            if (e->at != d->at - k || e->two) break;
            e->two = 1;
            e->side = (int8_t)d->side;
            e->wide = (int16_t)(768 + 40 * k * k);
          }
          break;
        }
        case 6U:
          d->fork[0] = to(a);
          d->fork[1] = to(a + 4U);
          a += 8U;
          at_fork = *d;
          at_fork.list = 0U; /* it goes on from the block after this one */
          d->forking = 1;
          d->two = 1;
          fork_known = 1;
          continue;
        default:
          break;
        }
        a += 2U;
      } else if (c < 0x80U) {
        put_things(d, a);
        a += 4U;
      } else if (c < 0xC0U) {
        if (low == 1U) a = to(a);
        else if (low == 2U) {
          d->back = a + 4U;
          a = to(a);
        } else if (low == 3U) a = d->back;
        else if (low == 7U) {
          d->way = to(a);
          a += 4U;
        } else {
          if (low == 6U) d->stage = (int)b8(a + 1U);
          if (low == 13U) d->local = 0; /* the stage counts from here */
          a += 2U;
        }
      } else a += 2U;
    }
    d->list = a;
  }
  if (d->way != 0U && b16(d->way) == (uint32_t)d->local) {
    const int before = d->bend;
    d->bend = strength((int)(int8_t)b8(d->way + 2U));
    d->hill = d->goal ? 0 : (int)(int8_t)b8(d->way + 3U); /* the table has one long descent there, but the game draws the way to the goal level */
    d->way += 4U;
    if (d->forking == 2 && before != 0 && d->bend == 0) {
      d->forking = 0; /* the other road is gone */
      d->two = 0;
      d->apart = d->apart_to = 0;
    }
  }
  q->at = d->at;
  q->local = (int16_t)d->local;
  q->bend = (int16_t)(d->forking && d->choice ? -d->bend : d->bend);
  q->hill = (int8_t)d->hill;
  q->side = (int8_t)(d->forking ? d->choice : d->side);
  q->two = (int8_t)d->two;
  q->wide = (int16_t)d->apart;
  q->list = (uint16_t)d->list;
  q->stage = (uint8_t)d->stage;
  q->fork = d->forking && d->bend != 0;
  q->goal = (uint8_t)d->goal;
  if (d->forking == 1 && at_fork.at == d->at) { /* the state to come back to, if the other way is taken */
    const int choice = d->choice;
    at_fork = *d;
    at_fork.choice = choice;
    ++at_fork.at;
    ++at_fork.local;
  }
  ++d->at;
  ++d->local;
}

/* ---- laying it out ---- */
#define TURN (0.000382 * 0.55)
#define CLIMB (0.000900 * 0.45)
#define LONG (13.0 * (double)SLAB) /* a slab in the units of the picture */
static const Block *block_of(int at) {
  const int k = vx_floor((float)at / 16.0f);
  const Block *b = &block[k & (BLOCKS - 1)];
  return k >= 0 && b->at == k ? b : NULL;
}
static float sea_off(int side, int at) { /* how far from the nearest stretch of sea on that side */
  int k, best = 100000;
  for (k = 0; k < WATERS; ++k) {
    const int d = at < water[k].from ? water[k].from - at : at > water[k].till ? at - water[k].till : 0;
    if (water[k].side == side && d < best) best = d;
  }
  return (float)best;
}
static int is_wet(int side, int from, int till) {
  int k;
  for (k = 0; k < WATERS; ++k)
    if (water[k].till > from && water[k].from < till && water[k].side == side) return 1;
  return 0;
}
static void lay_slab(int s) {
  const CourseSlab *b = &laid[(s - 1) & (LAID - 1)];
  CourseSlab *q = &laid[s & (LAID - 1)], a;
  const int at = s * SLAB;
  const Block *here = block_of(at + 16), *car = block_of(at + BEFORE * 16), *next = block_of(at + BEFORE * 16 + 16);
  double bend = 0.0, hill = 0.0, wide = 0.0, by;
  int k, n = 0;
  if (b->at != s - 1) {
    a.x = a.turned = a.y = a.wide = a.apart_by = 0.0;
    a.slope = 0.0f;
    a.calm = 1.0f;
    a.rise[0] = a.rise[1] = a.open[0] = a.open[1] = 1.0f;
    a.stage = a.stage_before = here != NULL ? here->stage : 0U;
    a.since = 255U;
    a.at = s - 1;
    a.fork = 0U;
    a.side = a.two = 0;
  } else a = *b;
  for (k = -3; k <= 3; ++k) { /* the bends of a road begin gently */
    const Block *e = block_of(at + 19 + 8 * k);
    if (e == NULL) continue;
    bend += (double)e->bend;
    hill += (double)e->hill;
    ++n;
  }
  if (n) bend /= (double)n, hill /= (double)n;
  by = bend * TURN * (double)SLAB;
  q->at = s;
  q->wet[0] = (uint8_t)is_wet(0, at, at + SLAB);
  q->wet[1] = (uint8_t)is_wet(1, at, at + SLAB);
  { /* the road comes down to a sea well before it, and keeps to its level */
    const float l = sea_off(0, at), r = sea_off(1, at), n_ = vx_min(l, r);
    q->rise[0] = 0.04f + 0.96f * vx_smooth(30.0f, 420.0f, l);
    q->rise[1] = 0.04f + 0.96f * vx_smooth(30.0f, 420.0f, r);
    q->calm = vx_smooth(80.0f, 560.0f, n_);
  }
  q->stage = here != NULL ? here->stage : a.stage;
  q->since = q->stage != a.stage ? 0U : a.since < 255U ? (uint8_t)(a.since + 1U) : a.since;
  q->stage_before = q->stage != a.stage ? a.stage : a.stage_before;
  q->fork = here != NULL ? here->fork : 0U;
  if (q->fork || (a.fork && here != NULL && here->two)) { /* the roads part as the game has it where the car is, and bend away from each other after that */
    const double was = a.fork ? a.apart_by : 0.0;
    q->apart_by = a.fork && a.wide > 560.0 ? was + 2.0 * (bend < 0.0 ? -bend : bend) * TURN * (double)SLAB : was < 0.17 ? was + 0.034 : was;
    if (here->fork) by = (here->side ? 0.5 : -0.5) * (q->apart_by - was); /* both alike */
  } else q->apart_by = 0.0;
  { /* from the slab before to here */
    const double up = hill * CLIMB * (double)SLAB * (double)q->calm;
    q->x = a.x + LONG * (a.turned + 0.5 * by);
    q->turned = a.turned + by;
    q->y = a.y + LONG * ((double)a.slope + 0.5 * up);
    q->slope = (float)(((double)a.slope + up) * (1.0 - (double)SLAB / (90.0 + 330.0 * (double)q->calm))); /* over the hills it always comes back to level */
  }
  if (q->fork || (a.fork && here != NULL && here->two)) {
    wide = (a.wide > 0.0 ? a.wide : 0.0) + LONG * q->apart_by;
    q->two = wide < 5200.0;
    q->side = here->side;
    if (q->side != a.side && !a.fork) q->x += (q->side ? 1.0 : -1.0) * a.wide; /* the way goes on along the other of the two */
    q->fork = 1U;
  } else {
    const float part = (float)(at & 15) / 16.0f;
    q->two = car != NULL && car->two && !car->fork && !(here != NULL && here->fork);
    if (q->two) wide = next != NULL && next->two ? vx_mix((float)car->wide, (float)next->wide, part) : (float)car->wide;
    if (car != NULL && car->fork && here != NULL && !here->fork && a.two) q->two = 1, wide = a.wide; /* the fork is ahead */
    q->side = q->two && car != NULL && !car->fork ? car->side : a.side;
    if (!q->two) wide = 0.0;
  }
  q->wide = wide;
  for (k = 0; k < 2; ++k) {
    q->open[k] = vx_min(1.0f, a.open[k] + 0.016f);
    if (q->fork && k != q->side) q->open[k] = 0.0f;
    q->rise[k] *= 0.04f + 0.96f * vx_smooth(0.0f, 1.0f, q->open[k]);
  }
}
static void lay(int till) { /* up to that place */
  while ((reader.at - 1) * 16 < till + (BEFORE + 40) * 16) read_block(&reader);
  while (laid_to * SLAB < till) lay_slab(++laid_to);
}
static void begin(uint32_t list) {
  static const Reader none;
  int k;
  reader = none;
  reader.list = list;
  reader.apart = reader.apart_to = 640;
  for (k = 0; k < BLOCKS; ++k) block[k].at = -1;
  for (k = 0; k < THINGS; ++k) things[k].at = -100000;
  for (k = 0; k < WATERS; ++k) water[k].from = water[k].till = -100000;
  for (k = 0; k < LAID; ++k) laid[k].at = -100000;
  laid_to = -121;
  fork_known = lost = 0;
}
static void take(int choice) { /* the way beyond the fork, anew */
  int k;
  for (k = at_fork.things; k < reader.things; ++k) things[k % THINGS].at = -100000;
  for (k = at_fork.waters; k < reader.waters; ++k) water[k % WATERS].from = water[k % WATERS].till = -100000;
  reader = at_fork;
  reader.choice = choice;
  for (k = 0; k < BLOCKS; ++k) {
    Block *b = &block[k];
    if (b->at >= reader.at) b->at = -1;
    else if (b->at > reader.at - 40 && b->fork && b->side != choice) { /* where the roads part, the way follows the other one */
      b->bend = (int16_t)-b->bend;
      b->side = (int8_t)choice;
    }
  }
  k = (reader.at - 2 * BEFORE - 6) * 16 / SLAB; /* from before the first piece that knows of the fork: a bend begins gently */
  if (laid_to > k) laid_to = k;
}
static uint32_t word(const uint8_t *r, uint32_t a) { return (uint32_t)r[a] << 8U | r[a + 1U]; }
static int agrees(const uint8_t *r, int at, int raw) {
  const Block *b = block_of(at);
  return b != NULL && b->list == (uint16_t)word(r, 0xF0C2U) && b->local == raw >> 4;
}
int course_goal(const uint8_t *ram, int at, int raw) { return agrees(ram, at, raw) && block_of(at)->goal; }
int course_follow(const uint8_t *ram, int at, int raw) {
  if (have < COURSE_BYTES) return 0;
  lay(at + COURSE_AHEAD);
  if (fork_known && at / 16 >= at_fork.at - 260 && at / 16 < at_fork.at + 120 && (word(ram, 0xF052U) & 0x100U)) {
    /* which of the two: the side of the road the car is on, long before the fork is in view; then what the game made of it */
    const int sure = word(ram, 0xF076U) == 0U ? 40 : 12;
    const int split = (word(ram, 0xF052U) & 0x4000U) == 0U,
              mid = (int)word(ram, 0xF086U) - (int)word(ram, 0xF08CU), choice = split ? reader.choice : mid < 0;
    if (choice != at_fork.choice && (mid < -sure || mid > sure)) {
      at_fork.choice = choice;
      take(choice);
      lay(at + COURSE_AHEAD);
    }
  }
  if (agrees(ram, at, raw)) lost = 0;
  else if (fork_known && at / 16 >= at_fork.at && ++lost > 1) {
    take(at_fork.choice = !at_fork.choice);
    lay(at + COURSE_AHEAD);
    if (agrees(ram, at, raw)) lost = 0;
    else {
      take(at_fork.choice = !at_fork.choice);
      lay(at + COURSE_AHEAD);
    }
  } else ++lost;
  return lost < 6;
}
static int enter(uint32_t k) { /* a stage from its own beginning, or as it is entered from a fork */
  uint32_t side = k / STAGES;
  int goal;
  const uint32_t list = to(COURSE_FROM + 4U * (k % STAGES));
  begin(list);
  if (k % STAGES > 0U) reader.stage = (int)(k % STAGES) - 1;
  if (list == 0U) return 0;
  if (side > 0U) {
    while (!fork_known && reader.at < 1200) read_block(&reader);
    if (!fork_known) return 0;
    side = at_fork.fork[side - 1U];
    goal = at_fork.stage >= LAST_STAGES;
    begin(side);
    reader.goal = goal;
    reader.forking = 2;
    reader.two = 1;
    reader.choice = reader.side = (int)(k / STAGES) - 1;
    reader.apart = reader.apart_to = 512;
  }
  return 1;
}
int course_find(const uint8_t *ram, int raw, int must) {
  const int now = raw >> 4;
  const uint16_t list = (uint16_t)word(ram, 0xF0C2U);
  uint32_t k;
  if (have < COURSE_BYTES) return -1;
  if (!must && rest > 0) { /* it was nowhere: not again at every step */
    --rest;
    return -1;
  }
  for (k = 0; k < STAGES * 3U; ++k) {
    int there;
    quiet = 1;
    if (enter(k))
      while (reader.at < 1300) {
        const Block *b;
        read_block(&reader);
        b = &block[(reader.at - 1) & (BLOCKS - 1)];
        if (b->local != now || b->list != list) continue;
        there = b->at;
        quiet = 0;
        (void)enter(k);
        while (reader.at <= there) read_block(&reader);
        laid_to = there * 16 / SLAB - 120;
        rest = 0;
        return there * 16 + (raw & 15);
      }
  }
  quiet = 0;
  rest = 60;
  begin(0U); /* a straight road, then */
  return -1;
}
const CourseSlab *course_slab(int slab) {
  const CourseSlab *q = &laid[slab & (LAID - 1)];
  return q->at == slab ? q : NULL;
}
const CourseThing *course_thing(int from, int till, int *at) {
  while (*at < THINGS) {
    const CourseThing *t = &things[(*at)++];
    if (t->at >= from && t->at < till) return t;
  }
  return NULL;
}
float course_sea(int at, float fallback) { /* one level from end to end of a bay */
  int k, best = -1;
  for (k = 0; k < WATERS; ++k)
    if (water[k].till > at - 160 && water[k].from < at + 1200 && (best < 0 || water[k].from < water[best].from)) best = k;
  if (best < 0) return fallback;
  if (!water[best].set) {
    int from = water[best].from, till = water[best].till, s;
    double low = 1.0e9;
    for (k = 0; k < WATERS; ++k)
      if (water[k].till > from && water[k].from < till) {
        if (water[k].from < from) from = water[k].from;
        if (water[k].till > till) till = water[k].till;
      }
    for (s = from / SLAB; s <= till / SLAB; ++s) {
      const CourseSlab *q = course_slab(s);
      if (q != NULL && q->y < low) low = q->y;
    }
    if (low > 0.9e9) return fallback;
    for (k = 0; k < WATERS; ++k)
      if (water[k].till > from && water[k].from < till) water[k].set = 1, water[k].level = (float)(low - 13.0);
  }
  return water[best].level;
}
