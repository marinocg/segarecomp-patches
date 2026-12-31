"""OutRun Road Fix and OutRun Voxel Drive (patches/genesis/outrun) on FABRICATED memory: no game image and no data of one. The manifests and the shared edits, and the provider of Voxel Drive run against a
small canvas that checks every call. That part needs SEGARECOMP_SDK_DIR with segarecomp_mod_canvas.h (native ABI 2 minor 9) and a C compiler, and is skipped with an older product."""
import re
import os, pathlib, shutil, subprocess, tempfile, unittest
try:
    import tomllib
except ImportError:
    tomllib = None

ROOT = pathlib.Path(__file__).resolve().parent.parent / "patches/genesis/outrun"
IMAGE = "231f528443989b5a3792c9ff70465a5bcec69267f9ef6e722f3188aafc51941a"
SDK = os.environ.get("SEGARECOMP_SDK_DIR")
HAS_CANVAS = bool(SDK) and (pathlib.Path(SDK) / "sdk/segarecomp_mod_canvas.h").is_file()

HOST = r"""
#include <segarecomp_mod_genesis.h>
#define road_x its_road_x   /* the host has its own */
#include "src/course.h"
#undef road_x
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[65536], vram[65536]; static int host_phase;
static uint32_t mesh_rev[1025], tex_rev[257], shows, draws, instances, cams, envs, faults; static unsigned long long digest = 1469598103934665603ULL;
#define LOW 4.2f
#define NOSE 40.0f   /* units to the metre: 1 = square across the road */
static float line_at[1025][4]; static int lines_in[1025]; static float lane[2][4]; static int lanes_in[2]; static uint32_t lane_slab;   /* the dashes between the lanes, of the left and of the right road */
static float front_of[1025], board_front = -1.0e9f, lit = 1.0e9f; /* the front of a screen's board, and how far before it the picture is, at the least */
static float sun_seen[3], passed; static int passing;
static float foot[1025][4], span[2], marks[8][3];
static void mix(const void *p, size_t n) { const uint8_t *b = p; while (n--) digest = (digest ^ *b++) * 1099511628211ULL; }
static int bad(const char *what) { if (faults++ < 5U) printf("FAULT %s\n", what); return 1; }
static int floats(const float *f, int n) { while (n--) { if (!(fabsf(*f) <= SEGA_MOD_CANVAS_REACH)) return 0; ++f; } return 1; }
static uint32_t revision_of(uint32_t kind, uint32_t id) { return kind ? tex_rev[id] : mesh_rev[id]; }
static int mesh(uint32_t id, uint32_t rev, const SegaModCanvasVertex *v, uint32_t n, const uint32_t *ix, uint32_t m, uint32_t flags) {
  uint32_t i; (void)flags;
  if (id < 1U || id > 1024U || rev == 0U || n == 0U || n > SEGA_MOD_CANVAS_MESH_VERTICES || m == 0U || m % 3U || m > SEGA_MOD_CANVAS_MESH_INDICES) return bad("mesh");
  for (i = 0; i < n; ++i) if (!floats(v[i].position, 8)) return bad("mesh number");
  for (i = 0; i < m; ++i) if (ix[i] >= n) return bad("mesh index");
  { float *b = foot[id]; b[0] = b[2] = 1e9f; b[1] = b[3] = -1e9f;   /* the ground it needs, up to the height of a car's roof and well above */
    for (i = 0; i < n; ++i) if (v[i].position[1] < LOW) { const float x = v[i].position[0], z = v[i].position[2]; b[0] = fminf(b[0], x); b[1] = fmaxf(b[1], x); b[2] = fminf(b[2], z); b[3] = fmaxf(b[3], z); } }
  lines_in[id] = 0; front_of[id] = -1.0e9f; for (i = 0; i < n; ++i) front_of[id] = fmaxf(front_of[id], v[i].position[2]);
  for (i = 0; i + 3U < n && n <= 24U; i += 4U) { const float x = (v[i].position[0] + v[i + 2U].position[0]) / 2.0f; int k; for (k = 0; k < lines_in[id] && fabsf(line_at[id][k] - x) > 0.01f; ++k) { } if (k == lines_in[id] && k < 4) line_at[id][lines_in[id]++] = x; }
  mesh_rev[id] = rev; mix(v, n * sizeof *v); return 0; }
static int texture(uint32_t id, uint32_t rev, uint32_t w, uint32_t h, const uint8_t *p) { if (id < 1U || id > 256U || rev == 0U || w == 0U || h == 0U || w > 2048U || h > 2048U) return bad("texture"); tex_rev[id] = rev; mix(p, w * h * 4U); return 0; }
static int option(uint32_t id, const char *l, const char *c, uint32_t i) { uint32_t n = 1; const char *p; for (p = c; *p; ++p) n += *p == '\n'; return id < 1U || id > 8U || !*l || n < 2U || n > 8U || i >= n ? bad("option") : 0; }
static uint32_t eyes_of = 1U; static float eye[3], beside = 1.0e9f;   /* the first camera; how far beside it the nearest vehicle goes by */
static int when(uint32_t o, uint32_t c) { if (o == 1U) eyes_of = c != 0U ? c : ~0U; mix(&o, 4); mix(&c, 4); return o > 8U && o != SEGA_MOD_CANVAS_DETAIL ? bad("when") : 0; }
static int show(void) { ++shows; return 0; }
static int camera(const SegaModCanvasCamera *c) { ++cams; if (eyes_of & 1U) memcpy(eye, c->eye, sizeof eye); mix(c, sizeof *c); return floats(c->eye, 15) && c->fov_y >= 10.0f && c->fov_y <= 120.0f && c->near_z > 0.0f && c->far_z > c->near_z ? 0 : bad("camera"); }
static float sky_seen[3], sea_level, fork_turn[2], fork_at[2], fork_gap[2]; static uint32_t painted;
static int environment(const SegaModCanvasEnvironment *e) { ++envs; mix(e, sizeof *e); if (envs == 1U) { memcpy(sky_seen, e->sky_horizon, sizeof sky_seen); sea_level = e->mirror_height; memcpy(sun_seen, e->sun_direction, sizeof sun_seen); } return floats((const float *)e, (int)(sizeof *e / 4U)) ? 0 : bad("environment"); }
static int lamp(const SegaModCanvasLamp *l) { return floats((const float *)l, (int)(sizeof *l / 4U)) ? 0 : bad("lamp"); }
static float road_x[2], rock_x, rock_y, slab_z[2]; static uint32_t slab_id; static int rock_seen;
static float road_z[4096], road_z0[4096], road_turn[4096], road_y[4096], thing_z[32768], nose, late = -1000.0f; static uint32_t clouds, people, cells, red, figures;   /* by slab */
static float limb[2][12], jerk[2], limb_x[2]; static int limb_seen[2];   /* a leg of the guest at the goal and one of the driver's friend: the most it turns in a frame */
static void look(const SegaModCanvasInstance *in) {   /* a stretch of road (0 the left one, 1 the right one) before the car, and the one thing beside it */
  const float z = in->transform[11];
  if (in->id >> 24U == 0x20U && in->id % 8U == 0U) { road_z[in->id / 8U % 4096U] = z; road_turn[in->id / 8U % 4096U] = -in->transform[2] / in->transform[10]; road_y[in->id / 8U % 4096U] = in->transform[7]; }
  if (in->id >> 24U == 0x10U && in->id % 8U == 1U) { float *t = &thing_z[in->id / 8U % 32768U]; if (*t == 0.0f) { *t = z; if (z > late) late = z; } }   /* where it is when it comes into sight */
  if (in->id >> 24U == 0x20U && in->id % 8U < 2U && z < -9.0f && z > -11.5f) {   /* which way each road leads, at the car, and how far beside the car it is */
    const unsigned s = in->id % 8U; const float turn = -in->transform[2] / in->transform[10], gap = z > -10.25f ? z + 10.25f : -10.25f - z;
    fork_turn[s] = turn;
    if (gap < fork_gap[s]) { fork_gap[s] = gap; fork_at[s] = in->transform[3] + turn * (z + 10.25f); }
  }
  if (in->id == 1U) nose = -in->transform[2];
  { int k; for (k = 0; k < 2; ++k) if (in->id == (k ? 0x67000013U : 0x670000A3U)) { float by = 0.0f; int c; for (c = 0; c < 11; ++c) if (c % 4 != 3) by = fmaxf(by, fabsf(in->transform[c] - limb[k][c])); if (limb_seen[k] && by > jerk[k]) jerk[k] = by; memcpy(limb[k], in->transform, sizeof limb[k]); limb_seen[k] = 1; limb_x[k] = in->transform[3]; } }
  clouds += in->id >> 24U == 0x64U; people |= in->id >> 24U == 0x65U ? 1U << (in->id & 1U) : 0U; if (in->id >> 24U == 0x67U && in->id % 16U == 2U) figures |= 1U << (in->id / 16U % 32U);
  if (in->id >> 24U == 0x20U && in->id % 8U < 2U && z < -8.0f && z > -30.0f) road_x[in->id % 8U] = in->transform[3];
  if (in->id == slab_id) slab_z[1] = z;
  if (in->id >> 24U == 0x20U && in->id % 8U == 0U && slab_id == 0U && z < -60.0f && z > -90.0f) { slab_id = in->id; slab_z[0] = slab_z[1] = z; }
  if (in->id != 0U && in->id < 0x100000U && in->id % 8U == 1U && z < -20.0f) { rock_x = in->transform[3]; rock_y = in->transform[7]; rock_seen = 1; } }
static int draw(uint32_t m, uint32_t t, uint32_t f, const SegaModCanvasInstance *in, uint32_t n) {
  uint32_t i; if (draws == 0U) board_front = -1.0e9f; if (f & SEGA_MOD_CANVAS_SKY) painted = t; if (m < 1U || m > 1024U || mesh_rev[m] == 0U) return bad("draw mesh"); if (t != 0U && t != SEGA_MOD_CANVAS_GAME && (t > 256U || tex_rev[t] == 0U)) return bad("draw texture");
  for (i = 0; i < n; ++i) if (!floats(in[i].transform, 18)) return bad("instance");
  for (i = 0; i < n; ++i) {
    const uint32_t kind = in[i].id >> 25U; const float *q = in[i].transform; int c;
    look(&in[i]);
    if (in[i].id > 1U && in[i].id < 0x100000U && in[i].id % 8U == 1U && t != SEGA_MOD_CANVAS_GAME) board_front = fmaxf(board_front, q[11] + q[10] * front_of[m]);
    if (in[i].id > 1U && in[i].id < 0x100000U && in[i].id % 8U == 2U && t == SEGA_MOD_CANVAS_GAME) lit = fminf(lit, q[11] - board_front);
    if (kind == 17U && q[11] < -12.0f && in[i].id % 8U < 2U && (lane_slab == 0U || lane_slab == in[i].id / 8U)) { const unsigned part = in[i].id % 8U; lane_slab = in[i].id / 8U; for (c = 0; c < lines_in[m]; ++c) lane[part][c] = q[3] + q[0] * line_at[m][c]; lanes_in[part] = lines_in[m]; }
    if (in[i].id > 1U && in[i].id < 0x100000U && in[i].id % 8U == 1U) { passed = q[11]; passing = 1; }
    if (eyes_of & 1U && in[i].id > 1U && in[i].id < 0x100000U && in[i].id % 8U == 1U && foot[m][0] < foot[m][1] && q[11] + q[10] * foot[m][2] < eye[2] && q[11] + q[10] * foot[m][3] > eye[2]) { const float a = q[3] + q[0] * foot[m][0] - eye[0], b = eye[0] - q[3] - q[0] * foot[m][1]; beside = fminf(beside, fmaxf(a, b)); }
    if (kind > 16U && kind < 22U && in[i].id % 8U == 0U && marks[kind - 17U][0] == 0.0f) memcpy(marks[kind - 17U], in[i].color, 12U);
    if (in[i].id != 0U && in[i].id < 0x100000U && in[i].id % 8U == 1U && q[11] < -20.0f && foot[m][0] < foot[m][1])
      for (c = 0; c < 4; ++c) { const float x = q[3] + q[0] * foot[m][c & 1] + q[2] * foot[m][2 + (c >> 1)]; span[0] = fminf(span[0], x); span[1] = fmaxf(span[1], x); } }
  mix(in, n * sizeof *in); ++draws; instances += n; return draws > SEGA_MOD_CANVAS_DRAWS || instances > SEGA_MOD_CANVAS_INSTANCES ? bad("too much") : 0; }
static uint32_t bars; static char said[600];
static int quad(const SegaModCanvasQuad *q, uint32_t n) { uint32_t i; bars += n; for (i = 0; i < n; ++i) if (q[i].texture != 0U && q[i].texture != SEGA_MOD_CANVAS_GAME && tex_rev[q[i].texture] == 0U) return bad("quad"); if (n == 1U && q->texture == 0U && q->radius == 0.0f && q->w < 5.0f && q->color[3] == 255U && q->color[1] < 0x71U && q->h < 2.5f) { ++cells; red += q->color[0] > 150U; } mix(q, n * sizeof *q); return 0; }
static int text(float x, float y, float h, uint32_t a, uint32_t c, const char *s, uint32_t n) { (void)x; (void)y; (void)h; (void)a; (void)c; mix(s, n); if (n < 40U && strlen(said) + n + 2U < sizeof said) { strncat(said, s, n); strcat(said, "|"); } return 0; }
static int rumble(uint32_t port, uint32_t low, uint32_t high, uint32_t ms) { return port < 1U || port > 2U || low > 65535U || high > 65535U || ms > 2000U ? bad("rumble") : 0; }
static void put(unsigned a, unsigned v) { ram[a] = (uint8_t)(v >> 8); ram[a + 1U] = (uint8_t)v; }
/* A made-up cartridge: a table of 17 lists, each some blocks of orders and things, then where the road bends and climbs. */
#define BASE 0xD000U
static uint8_t cart[0x2900]; static uint32_t cart_at = 0x100U, list_of[17], branch[2], course, reads;
static void c8(unsigned v) { cart[cart_at++] = (uint8_t)v; }
static void c16(unsigned v) { c8(v >> 8); c8(v & 255U); }
static void c32(unsigned v) { c16(v >> 16); c16(v & 65535U); }
static void block_at(unsigned local) { c16(0U); c16(local); }                                        /* the end of the block before, and the next */
static void put32(uint32_t at, uint32_t v) { const uint32_t was = cart_at; cart_at = at; c32(v); cart_at = was; }
static uint32_t new_list(unsigned k, unsigned stage) { const uint32_t a = cart_at; list_of[k] = BASE + a; put32(4U * k, BASE + a); block_at(0U); c8(0x86U); c8(stage); return a; }
static void end_list(void) { block_at(0x7FFFU); c16(0U); }
static void row(int left, unsigned kind, int off, unsigned gap, unsigned count) { c8(0x50U | (left ? 0x20U : 0U) | (gap / 4U - 1U)); c8(kind); c8((unsigned)off); c8(count - 1U); }
static void cart_make(void) {
  unsigned k; uint32_t bends;
  bends = cart_at; c16(0U); c8(0U); c8(0U); c16(90U); c8(14U); c8(0U); c16(130U); c8(0U); c8(0U); c16(170U); c8(0U); c8(20U); c16(185U); c8(0U); c8((unsigned)-20); c16(200U); c8(0U); c8(0U); c16(0x7FFFU); c16(0U);
  new_list(0U, 0U); c8(8U); c8(0U); c16(BASE + bends);            /* a bend to the right, a hill, rows of things and a bay with boats */
  block_at(20U); row(1, 0x40U, 2, 32U, 60U); row(0, 0x41U, 2, 32U, 60U);
  block_at(200U); row(1, 1U, 0, 60U, 40U); row(1, 0x42U, 4, 32U, 60U); end_list();
  bends = cart_at; c16(0U); c8(0U); c8((unsigned)-3); c16(0x7FFFU); c16(0U);   /* behind the last fork: one long descent, as the game's table has it */
  for (k = 0U; k < 2U; ++k) { branch[k] = cart_at; block_at(0U); c8(8U); c8(0U); c16(BASE + bends); c8(0x86U); c8(k + 1U); end_list(); }
  bends = cart_at; c16(0U); c8(0U); c8(0U); c16(40U); c8((unsigned)-14); c8(0U); c16(0x7FFFU); c16(0U);
  for (k = 1U; k < 15U; ++k) { new_list(k, k - 1U); if (k == 14U) { c8(8U); c8(0U); c16(BASE + bends); } end_list(); }  /* a plain road in each stage's land; the last one goes round and round */
  new_list(15U, 14U); c8(8U); c8(0U); c16(BASE + bends); block_at(20U); c8(1U); c8(0xF0U); c8(6U); c8(0U); c16(BASE + branch[0]); c16(0U); c16(BASE + branch[1]); block_at(35U); c8(1U); c8(0xF0U); end_list();   /* a fork */
  new_list(16U, 0U); block_at(20U); c8(4U); c8(0U); c8(1U); c8(0xF3U); block_at(80U); c8(5U); c8(0U); c8(1U); c8(0xF4U); end_list();   /* a second road at the right, 384 away; then one at the left, 512 away */
}
static int32_t cart_read(uint32_t space, uint32_t a, uint32_t w, uint32_t *v) {
  if (host_phase != SEGA_MOD_PHASE_RENDER || space != SEGA_GEN_SPACE_M68K_ROM || w != 4U || a % 2U || a < BASE || a + w > BASE + sizeof cart || ++reads > 2048U) return bad("read"), 1;
  a -= BASE; *v = (uint32_t)cart[a] << 24 | (uint32_t)cart[a + 1U] << 16 | (uint32_t)cart[a + 2U] << 8 | cart[a + 3U]; return 0; }
static unsigned c16_at(uint32_t a) { return (unsigned)cart[a - BASE] << 8 | cart[a - BASE + 1U]; }
static unsigned read_up_to(unsigned local) {   /* where the game has got to in the list */
  uint32_t a = list_of[course];
  while (c16_at(a + 2U) <= local) { a += 4U; while (cart[a - BASE] != 0U) a += cart[a - BASE] == 6U ? 8U : cart[a - BASE] == 8U || (cart[a - BASE] >= 0x40U && cart[a - BASE] < 0x80U) ? 4U : 2U; }
  return a; }
static void race(int roads, int left, int right, int apart, int car, int pos, int things_pos) {
  unsigned a;
  put(0xF000U, 0x0800U); put(0xF00CU, 0x0800U); put(0xF002U, 0x8164U); put(0xF03EU, 200U); put(0xA004U, 0U); ram[0xF052U] = (uint8_t)roads;   /* 0x80 two roads, 0x40 the car may be on both, 0x20 it is on the right one */
  put(0xF088U, (unsigned)(left + 0x8000)); put(0xF08AU, (unsigned)(right + 0x8000)); put(0xF08CU, (unsigned)(car + 0x8000)); put(0xF076U, (unsigned)apart); put(0xF066U, (unsigned)pos);
  for (a = 0; a < 128U; ++a) { put(0xB200U + 2U * a, 0U); put(0xB300U + 2U * a, 161U + a / 2U); }
  put(0xF0C2U, read_up_to((unsigned)pos >> 4));
  put(0xA040U, 0xA000U); put(0xA042U, 0x6000U); put(0xA044U, 0x0004U); put(0xA046U, 0xDAE4U); put(0xA04AU, 0U); put(0xA04EU, (unsigned)(things_pos % 250));   /* a rock at the left edge */
}
int main(int argc, char **argv) {
  static const SegaModCanvasApi canvas = {sizeof canvas, 0U, revision_of, mesh, texture, option, when, show, camera, environment, lamp, draw, quad, text, {0}};
  static SegaGenesisFrameView view; static SegaGenesisFeatures f; static SegaModHost host; void *state = NULL; const SegaModProvider *p = segarecomp_mod_provider(&state); unsigned long n, first = 0;
  view.work_ram = ram; view.vram = vram; f.size = sizeof f; f.frame = &view; f.canvas = &canvas; f.rumble = rumble;
  cart_make(); host.read = cart_read; host.size = sizeof host; host.platform = SEGA_MOD_PLATFORM; host.platform_features = &f;
  if (p == NULL || p->init(state, &host) != 0) return 2;
  host_phase = host.phase = SEGA_MOD_PHASE_RESET; p->phase(state, &host);
  for (n = 0; n < 2600UL; ++n) {
    const int race = n >= 2000UL, at = n < 295UL ? 0 : n < 1000UL ? 1 : n < 1200UL ? 2 : n < 1960UL ? 3 : race ? 4 : 0;   /* the logo, the title, the options, the music, the race */
    static const unsigned MODE[5] = {0U, 0x2000U, 0x0C00U, 0x0400U, 0x0800U}, STAGE[5] = {0x0400U, 0x0800U, 0x0400U, 0x0400U, 0x0800U}; static unsigned long title;
    host.frame = n; reads = draws = instances = cams = envs = 0U;
    put(0xF000U, MODE[at]); put(0xF00CU, STAGE[at]); put(0xF002U, n % 1000UL == 960UL ? 0x8124U : 0x8164U);
    if (at == 1) { put(0xA0A0U, 0x8485U); put(0xA040U, n < 700UL ? 0x8485U : 0U); put(0xA050U, 1U + (unsigned)(n / 25UL % 2UL)); put(0xA260U, n < 700UL ? 0U : 0x8485U); ram[0xF008] = n < 800UL ? 0x83U : 0x87U; }
    if (at == 3) ram[0xF1ED] = (uint8_t)(n / 90UL);   /* any number at all */
    if (race) { put(0xF03EU, (unsigned)((n - 2000UL) % 294UL)); put(0xA004U, n > 2300UL && n < 2420UL ? 4U : 0U); }
    if (race && n % 50UL == 0UL) { unsigned i; for (i = 0; i < 64U; ++i) ram[0x8000U + (unsigned)rand() % 0x3000U] = (uint8_t)rand(); put(0xA004U, 0U); }   /* nonsense must not hurt either */
    host_phase = host.phase = SEGA_MOD_PHASE_FRAME_END; p->phase(state, &host);
    { const uint32_t before = shows; host_phase = host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host);
      { if ((at == 0 || at == 2) && shows != before) bad("shown where the game has its own picture"); }
      { if (n % 1000UL == 960UL && n < 2000UL && shows != before) bad("shown while the picture is off"); }
      if (at == 1 && shows != before && title == 0UL) { title = n; printf("title %lu\n", n); } if (at == 3 && n != 1960UL && shows == before) bad("no music");
      if (race && shows != before && first == 0UL) first = n;
      if (shows != before && (cams == 0U || envs == 0U || draws < 10U)) bad("an incomplete picture"); }
  }
  if (argc > 1 && argv[1][0] == 'c') {
    static const int C[4][6] = {{0xC0, -256, 640, 384, 0, 800}, {0xE0, -752, 272, 512, 16, 1760}, {0xA0, -240, 272, 512, 16, 1760}, {0x80, -32, 480, 384, 224, 800}};   /* the other road right, left, left and right */
    int k, pos = 1000; float least = 1.0e9f, most = 0.0f;
    for (k = 0; k < 4; ++k) {
      course = 16U; memset(ram, 0, sizeof ram); host.frame = 10000UL + 1000UL * (unsigned long)k;
      for (n = 0; n < 30UL; ++n) { rock_seen = 0; lane_slab = 0U; lanes_in[0] = lanes_in[1] = 0; reads = draws = instances = 0U; ++host.frame; race(C[k][0], C[k][1], C[k][2], C[k][3], C[k][4], C[k][5], 180); host_phase = host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host); }
      printf("road %d %d %.2f %.2f %.2f\n", k, rock_seen, (double)road_x[0], (double)road_x[1], (double)rock_x);
      if (k == 0) { int i, j; printf("lanes"); for (i = 0; i < 2; ++i) for (j = 0; j < lanes_in[i]; ++j) printf(" %.3f", (double)lane[i][j]); printf("\n"); }
    }
    course = 1U; memset(ram, 0, sizeof ram); host.frame = 50000UL; slab_id = 0U;
    for (n = 0; n < 90UL; ++n) {   /* a step every third frame, the things a frame after the course */
      const float before = slab_z[1]; reads = draws = instances = 0U;
      if (n % 3UL == 0UL) pos += 9;
      race(0, -256, 256, 0, 0, pos, pos - 1000 - (n % 3UL == 0UL ? 9 : 0)); if (n == 60UL) slab_id = 0U; if (n == 61UL) slab_z[0] = slab_z[1];
      ++host.frame; host_phase = host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host);
      if (n > 62UL) { const float by = (slab_z[1] - before) / -before; if (by < least) least = by; if (by > most) most = by; }
    }
    printf("pace %.5f %.5f\n", (double)least, (double)most);
    { int z = 200, on = 0, last = -1; float at = 0.0f, back = 0.0f; host.frame += 1000UL; beside = 1.0e9f;   /* a lorry is overtaken; the game takes it away beside the car */
      for (n = 0; n < 130UL; ++n) {
        if (n % 3UL == 0UL) { pos += 9; z += 4; }
        race(0, -256, 256, 0, 0, pos, 0); put(0xA040U, z < 258 ? 0x8800U : 0U); put(0xA044U, 0x000DU); put(0xA046U, 0x5048U); put(0xA04AU, 0x8000U + 40U); put(0xA04EU, (unsigned)z);
        passing = 0; reads = draws = instances = 0U; ++host.frame; p->phase(state, &host);
        if (z >= 258 && passing) { ++on; last = (int)n; if (at != 0.0f && passed - at > back) back = passed - at; if (at != 0.0f && passed < at) back = 99.0f; }
        if (passing) at = passed; }
      printf("overtaken %d %d %.3f %.3f\n", on, last, (double)back, (double)beside); }
  }
  if (argc > 1 && argv[1][0] == 'g') {   /* the gear: an H has one stroke more than an L */
    uint32_t drawn[2]; int high;
    memset(ram, 0, sizeof ram); course = 15U;
    for (high = 0; high < 2; ++high)
      for (n = 0; n < 40UL; ++n) { host.frame = 600000UL + 40UL * (unsigned long)high + n; race(0xE1, -256, 256, 0, 0, 256, 180); ram[0xF038] = high ? 0x20U : 0U; bars = 0U; reads = draws = instances = envs = 0U;
        host.phase = host_phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host); drawn[high] = bars; }
    printf("gear %u %u\n", drawn[0], drawn[1]);
    race(0, -256, 256, 0, 0, 256, 180); put(0xF03EU, 0U); ++host.frame; draws = instances = 0U; p->phase(state, &host); printf("standing %u\n", draws > 0U);
    { static const unsigned LAP[8] = {0U, 1U, 0xAU, 0U, 3U, 0xBU, 6U, 3U}; int say_;   /* what the game says at a checkpoint, and past the last one */
      put(0xF03EU, 200U); ram[0xF130] = 1U; ram[0xF131] = 1U;
      for (say_ = 0; say_ < 6; ++say_) {
        if (say_ == 1) { ram[0xF130] = 7U; ram[0xF131] = 6U; for (n = 0; n < 8UL; ++n) { const unsigned c = 0xC5E0U + LAP[n], a = 0xDD24U + 2U * (unsigned)n; vram[a] = (uint8_t)(c >> 8); vram[a + 1U] = (uint8_t)c; } }
        put(0xF160U, say_ == 1 ? 0x4063U : say_ == 2 ? 0x005BU : say_ == 4 ? 0x0012U : say_ == 5 ? 0x0802U : 0U);
        ram[0xF031] = say_ < 3 ? 10U : 12U; ram[0xF11C] = say_ == 4; ram[0xF11D] = say_ == 4; ram[0xF11F] = say_ == 4 ? 14U : 0U;
        host.frame += 1U; reads = draws = instances = envs = 0U; said[0] = 0; bars = 0U; p->phase(state, &host); printf("says %d %u %s\n", say_, bars, said); }
      memset(vram, 0, sizeof vram); put(0xF160U, 0U); ram[0xF031] = 0U; put(0xF03EU, 0U); }
    for (high = 8; high >= 5; --high) {   /* knocked: the game shows it turned by eighths; 8 = not there */
      put(0xA024U, 1U); put(0xA026U, 0x7FD2U); put(0xA030U, (unsigned)high); nose = 9.0f;
      for (n = 0; n < 40UL; ++n) { ++host.frame; reads = draws = instances = envs = 0U; p->phase(state, &host); }
      printf("turned %.2f\n", (double)(nose * NOSE)); }
  }
  if (argc > 1 && argv[1][0] == 'f') {   /* a fork, taken to the left and to the right */
    int run;
    for (run = 0; run < 3; ++run) { const int side = run == 1; int over = 200; float led = 0.0f, swing = 0.0f;   /* the last one goes from the right to the left while the roads part */
      int pos = 256, seen_ = 0, sway = 0; float own = 0.0f, other = 0.0f, at = 0.0f, by = 0.0f, uneven = 0.0f, swayed = 0.0f;
      memset(ram, 0, sizeof ram); host.frame = 400000UL + 5000UL * (unsigned long)run;
      for (n = 0; n < 420UL; ++n) {
        const int parts = pos / 16 - 54, apart = parts > 0 ? parts * 32 : 0, decided = apart >= 512;
        reads = draws = instances = envs = 0U; course = 15U; ++host.frame; fork_gap[0] = fork_gap[1] = 9.0f;
        if (n % 3UL == 0UL && n >= 60UL) sway += (n / 30UL) % 4UL == 0UL ? 12 : (n / 30UL) % 4UL == 2UL ? -12 : 0;   /* from lane to lane and back, a step in three frames */
        race(!decided ? 0xE1 : side ? 0xA1 : 0x81, -256, decided ? 256 : 256 + apart, apart, run == 2 ? -100 + over * (apart + 200) / 200 : side ? apart + 100 - sway : -100 + sway, pos, 180);
        put(0xF086U, (unsigned)(apart / 2 + 0x8000));
        if (decided) { const uint32_t was = list_of[15]; list_of[15] = BASE + branch[side]; put(0xF066U, (unsigned)(pos - 70 * 16)); put(0xF0C2U, read_up_to((unsigned)pos / 16U - 70U)); list_of[15] = was; put(0xF088U, (unsigned)(0x8000 - 256 + (side ? apart : 0))); put(0xF08AU, (unsigned)(0x8000 + 256 + (side ? apart : 0))); }
        host.phase = host_phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host);
        if (pos / 16 == 66 && !seen_) { seen_ = 1; own = fork_turn[side]; other = fork_turn[!side]; }
        if (pos / 16 < 72 && fork_gap[side] < 9.0f) {   /* as long as both roads can be told apart by the test */
          const float now = fork_at[side] - at, more = now > by ? now - by : by - now, far = fork_at[side] < 0.0f ? -fork_at[side] : fork_at[side];
          if (n > 30UL && more > uneven) uneven = more;
          if (n > 30UL && far > swayed) swayed = far;
          at = fork_at[side]; by = now; }
        if (run == 2 && parts >= 6 && over > 0 && n % 3UL == 0UL) over -= 20;
        if (n > 30UL && pos / 16 < 72) { const float d = fork_turn[0] - led; if (d > swing) swing = d; if (-d > swing) swing = -d; }
        led = fork_turn[0];
        if (n % 3UL == 0UL) pos += 9; }
      { const CourseSlab *q = course_slab(pos / SLAB); if (q != NULL && q->at == pos / SLAB) printf("level %.4f\n", (double)q->slope); }
      if (run == 0) { put(0xF03EU, 0U); host.frame += 1U; draws = instances = 0U; p->phase(state, &host); printf("celebration %u %u", draws > 0U, figures);   /* it has stopped at the goal, the two still sit in the car */
        put(0xA0E0U, 0xCC45U); put(0xA0EAU, 0x00F8U); put(0xA0ECU, 256U); put(0xA100U, 0xCC45U); put(0xA10AU, 0x0148U); put(0xA10CU, 346U);   /* he is up in the air, she watches */
        put(0xA120U, 0xCC45U); put(0xA12AU, 0x00E8U); put(0xA140U, 0xCC45U); put(0xA14AU, 0x0084U);   /* the six and the guest have come */
        for (over = 0; over < 40; ++over) { host.frame += 1U; reads = draws = instances = envs = 0U; p->phase(state, &host); } printf(" %u %.2f", figures, (double)(nose * NOSE));
        put(0xF03EU, 90U); host.frame += 1U; draws = instances = 0U; figures = 0U; p->phase(state, &host); printf(" %u %u\n", draws > 0U, figures);
        put(0xA140U, 0U); put(0xA0E0U, 0U); put(0xA120U, 0U); put(0xF03EU, 0U); limb_seen[0] = limb_seen[1] = 0; host.frame += 500UL;   /* the two women walk: the game moves them once in twelve frames */
        for (over = 0; over < 260; ++over) {
          const int go = over / 12;
          put(0xA100U, 0xCC45U); put(0xA10AU, 0x015CU); put(0xA10CU, 333U + (unsigned)(go < 12 ? go : 12)); put(0xA140U, 0xCC45U); put(0xA14AU, 0x0084U + 4U * (unsigned)(go < 6 ? go : 6));
          host.frame += 1U; reads = draws = instances = envs = 0U; p->phase(state, &host); if (over == 0) printf("walk %.2f", (double)limb_x[0]); if (over < 50) jerk[1] = 0.0f; }
        printf(" %.2f %.3f %.3f\n", (double)limb_x[0], (double)jerk[0], (double)jerk[1]);
        put(0xF03EU, 90U); }
      printf("fork %d %.4f %.4f %u %.4f %.4f %.4f\n", run, (double)own, (double)other, painted, (double)uneven, (double)swayed, (double)swing); }
  }
  if (argc > 1 && argv[1][0] == 'l') {   /* each of the fifteen stages by its number */
    unsigned k;
    for (k = 0; k < 15U; ++k) {
      course = k + 1U; memset(ram, 0, sizeof ram); ram[0xF031U] = (uint8_t)k; host.frame = 100000UL + 1000UL * k; memset(marks, 0, sizeof marks);
      for (n = 0; n < 5UL; ++n) { reads = draws = instances = envs = 0U; ++host.frame; race(0, -256, 256, 0, 0, 1000, 180); host_phase = host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host); }
      printf("land %u %u %.2f %.2f %.2f\n", k, painted, (double)sky_seen[0], (double)sky_seen[1], (double)sky_seen[2]);
      { int i; printf("marks"); for (i = 0; i < 5; ++i) printf(" %.2f %.2f %.2f", (double)marks[i][0], (double)marks[i][1], (double)marks[i][2]); printf("\n"); }
    }
    for (k = 0; k < 5U; k += k ? k : 1U) {   /* one picture, neither left nor right of the road: leaves above it, a beam over it, crops beside it */
      memset(ram, 0, sizeof ram); ram[0xF031U] = 8U; course = 9U; host.frame = 200000UL + 1000UL * k;
      for (n = 0; n < 5UL; ++n) { reads = draws = instances = envs = 0U; rock_seen = 0; ++host.frame; race(0, -256, 256, 0, 0, 1000, 180); put(0xA044U, 0x000BU); put(0xA046U, 0x371AU); if (k) put(0xA040U, 0x8100U + k); host_phase = host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host); }
      printf("middle %u %d %d\n", k, rock_seen, rock_seen && rock_y > 2.0f);
      if (k == 2U) { course = 16U; for (n = 0; n < 5UL; ++n) { reads = draws = instances = envs = 0U; host.frame += n ? 1UL : 500UL; race(0xC0, -256, 640, 384, 0, 800, 180); put(0xA044U, 0x000BU); put(0xA046U, 0x371AU); put(0xA040U, 0x8102U); p->phase(state, &host); } course = 9U; }   /* and with two roads */
      if (k == 2U) printf("beam %.3f %.3f %.3f\n", (double)road_x[0], (double)rock_x, (double)road_x[1]);
    }
  }
  if (argc > 1 && argv[1][0] == 'd') {   /* a drive into a long bend to the right, told as the game tells it */
    static float early[4096], shore[4096], turned = 0.0f; int pos = 1000, k, counted = 0, bent = 0; float sun[3] = {0}, leap = 0.0f, front = 9.0f; float most = 0.0f, worst = 0.0f, warp = 0.0f, tide = 0.0f, far_ = 0.0f; static const int STAGES[4] = {0, 2, 4, 8};
    course = 0U; memset(ram, 0, sizeof ram); host.frame = 300000UL;
    for (n = 0; n < 900UL; ++n) {
      if (n % 3UL == 0UL) pos += 9;
      race(0, -256, 256, 0, 0, pos, 180);
      memcpy(road_z0, road_z, sizeof road_z); memset(road_z, 0, sizeof road_z); if (n == 30UL) late = -1000.0f;
      reads = draws = instances = envs = 0U; ++host.frame; host.phase = host_phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host);
      if (nose > turned) turned = nose;
      if (n > 30UL) for (k = 1; k < 4095; ++k) if (road_z[k] < 0.0f && road_z0[k] < 0.0f) {   /* everything near and far comes on alike */
        const float by = road_z[k] - road_z0[k], other = road_z[k + 1] - road_z0[k + 1], bend = road_turn[k + 1] - road_turn[k];
        if (road_z[k + 1] == 0.0f || road_z0[k + 1] == 0.0f) continue;
        if (fabsf(by - other) > worst) worst = fabsf(by - other);
        if (by > most) most = by;
        if (road_z[k] < far_) far_ = road_z[k];
        if (early[k] == 0.0f) { early[k] = bend + 1.0f; ++counted; bent += bend > 0.001f; }   /* and a stretch has its bend from its first sight on */
        if (fabsf(early[k] - 1.0f - bend) > warp) warp = fabsf(early[k] - 1.0f - bend);
        if (pos > 2600) { if (shore[k] == 0.0f) shore[k] = sea_level - road_y[k]; if (fabsf(shore[k] - (sea_level - road_y[k])) > tide) tide = fabsf(shore[k] - (sea_level - road_y[k])); } } }
    printf("rigid %.4f %.4f %d %d %.5f %.4f %.1f %.1f\n", (double)worst, (double)most, counted, bent, (double)warp, (double)tide, (double)far_, (double)late);
    printf("nose %.4f\n", (double)turned);
    course = 14U; memset(ram, 0, sizeof ram); ram[0xF031U] = 13U; host.frame += 1000UL;
    for (n = 0; n < 1500UL; ++n) { race(0, -256, 256, 0, 0, 1000 + 9 * (int)(n / 3UL), 180); reads = draws = instances = envs = 0U; ++host.frame; p->phase(state, &host);
      if (n > 30UL) { for (k = 0; k < 3; ++k) if (fabsf(sun_seen[k] - sun[k]) > leap) leap = fabsf(sun_seen[k] - sun[k]); front = fminf(front, sun_seen[2]); }
      memcpy(sun, sun_seen, sizeof sun); }
    printf("sun %.4f %.4f\n", (double)leap, (double)front);
    clouds = 0U; for (n = 0; n < 60UL; ++n) { ++host.frame; reads = draws = instances = 0U; race(0, -256, 256, 0, 0, pos, 180); if (n == 30UL) clouds = 0U; p->phase(state, &host); } printf("smoke %u", clouds);
    for (n = 0; n < 60UL; ++n) { ++host.frame; reads = draws = instances = 0U; race(0, -256, 256, 0, 0, pos, 180); put(0xA004U, 1U); put(0xA006U, 0xDD16U); if (n == 30UL) clouds = 0U; p->phase(state, &host); } printf(" %u\n", clouds);
    people = 0U; ++host.frame; race(0, -256, 256, 0, 0, pos, 180); reads = draws = instances = 0U; p->phase(state, &host); printf("thrown %u", people);
    for (n = 0; n < 150UL; ++n) { ++host.frame; people = 0U; reads = draws = instances = 0U; race(0, -256, 256, 0, 0, pos, 180); put(0xA004U, 4U); put(0xA006U, 0x2FCCU); p->phase(state, &host); if (n == 20UL || n == 149UL) printf(" %u", people); } printf("\n");
    for (k = 0; k < 4; ++k) { memset(ram, 0, sizeof ram); ram[0xF031U] = (uint8_t)STAGES[k]; ++host.frame; cells = red = 0U; reads = draws = instances = 0U; race(0, -256, 256, 0, 0, 1000, 180); p->phase(state, &host); printf("map %u %u\n", cells, red); }
  }
  if (argc > 1 && argv[1][0] == 's') {   /* every kind of thing at the very edge of the road, at both sides, near and far */
    int k;
    for (k = 2; k < argc; ++k) { const unsigned long def = strtoul(argv[k], NULL, 16); int side, z;
      for (side = 0; side < 2; ++side) for (z = 60; z < 200; z += 60) {
        course = 1U; memset(ram, 0, sizeof ram); host.frame += 1000UL; span[0] = 1e9f; span[1] = -1e9f;
        for (n = 0; n < 5UL; ++n) { reads = draws = instances = 0U; ++host.frame; race(0, -256, 256, 0, 0, 1000, z); put(0xA040U, side ? 0x9000U : 0xA000U); put(0xA044U, (unsigned)(def >> 16)); put(0xA046U, (unsigned)(def & 65535U)); host_phase = host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host); }
        if (span[0] < span[1]) printf("edge %06lx %d %.3f %.3f %.3f %.3f\n", def, side, (double)road_x[0], (double)road_x[1], (double)span[0], (double)span[1]); } }
  }
  printf("lit %.4f\n", (double)lit);
  printf("shows %u first %lu faults %u digest %016llx\n", shows, first, faults, digest);
  return 0;
}
"""


@unittest.skipUnless(tomllib is not None, "needs Python 3.11+")
class Manifests(unittest.TestCase):
    def test_both_name_the_one_image_and_hold_only_what_they_declare(self):
        for name, ident, kinds in (("road-fix", "outrun-road-fix", {"rom-edit-set"}), ("voxel-drive", "outrun-voxel-drive", {"native-c11", "rom-edit-set"})):
            m = tomllib.loads((ROOT / name / "mod.toml").read_text())
            self.assertEqual((m["mod"]["id"], m["mod"]["version"], [r["sha256"] for r in m["target"]["revision"]]), (ident, "0.1.0", [IMAGE]))
            self.assertEqual({s["kind"] for s in m["source"]}, kinds)
            files = {str(p.relative_to(ROOT / name)) for p in (ROOT / name).rglob("*") if p.is_file()}
            self.assertEqual(files - {"package.json"}, {s["path"] for s in m["source"]} | {"README.md", "mod.toml"})
        self.assertEqual(m["abi"], {"native": 2, "minor": 9})
        self.assertEqual([(r["space"], r["access"]) for r in m["memory"]], [("m68k.rom", "read")])
        self.assertLessEqual(sum(r["length"] for r in m["memory"]), 32768)
        self.assertEqual(m["capabilities"], {"required": ["frame.vdp", "frame.work_ram", "memory.read.m68k.rom", "render.canvas"], "optional": ["output.rumble"]}, "the mod reads; it has no way to write the game's memory")

    def test_the_edits_are_one_vector_and_one_routine_in_free_space(self):
        text = (ROOT / "road-fix/edits/raster.edits").read_text()
        self.assertEqual(text, (ROOT / "voxel-drive/edits/raster.edits").read_text())
        edits = [(int(a, 16), int(o, 16), int(n, 16)) for _, _, a, o, n in (l.split() for l in text.splitlines() if l and not l.startswith("#"))]
        (hi, _, h), (lo, _, l), *code = edits
        self.assertEqual((hi, lo, h << 16 | l), (0x70, 0x72, code[0][0]))
        self.assertEqual([a for a, _, _ in code], list(range(0xFE100, 0xFE100 + 2 * len(code), 2)))
        self.assertTrue(all(o == 0xFFFF for _, o, _ in code), "only unused space")
        self.assertEqual(code[-1][2], 0x4E73, "it ends with a return from the interrupt")


@unittest.skipUnless(HAS_CANVAS and shutil.which(os.environ.get("CC", "cc")), "set SEGARECOMP_SDK_DIR to the platforms directory of a product with segarecomp_mod_canvas.h")
class Provider(unittest.TestCase):
    def run_host(self, times, *args):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = pathlib.Path(tmp)
            (tmp / "host.c").write_text(HOST)
            sources = sorted((ROOT / "voxel-drive/src").glob("*.c"))
            subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall", "-Wextra", "-pedantic", "-Werror", "-ffp-contract=off", f"-I{ROOT / 'voxel-drive'}", *(f"-I{pathlib.Path(SDK) / d}" for d in ("sdk", "genesis/sdk", "genesis/runtime")),
                            tmp / "host.c", *sources, "-lm", "-o", tmp / "host"], check=True)
            return [subprocess.run([tmp / "host", *args], capture_output=True, text=True, timeout=120, check=True).stdout for _ in range(times)]

    def test_it_draws_the_title_the_music_and_the_race_breaks_no_rule_and_is_the_same_twice(self):
        one, two = self.run_host(2)
        self.assertEqual(one, two)
        words = one.split()
        self.assertEqual(words[words.index("faults") + 1], "0", one)
        self.assertLess(int(words[words.index("title") + 1]), 300, "the models are ready when the title appears: " + one)
        self.assertEqual(words[words.index("first") + 1], "2000", "the models are ready before the race and the first frame of it is drawn: " + one)

    def test_the_roads_lie_where_the_game_has_them_and_the_drive_is_even(self):
        out = self.run_host(1, "course")[0]
        lines = [l.split() for l in out.splitlines()]
        roads = [list(map(float, l[1:])) for l in lines if l[0] == "road"]
        self.assertEqual(len(roads), 4, out)
        for (_, seen, left, right, rock), (car, a, b) in zip(roads, ((0, 0, 384), (16, -496, 16), (16, -496, 16), (224, 224, 608))):
            self.assertEqual(seen, 1, out)
            self.assertAlmostEqual((right - left) / (b - a), (roads[0][3] - roads[0][2]) / 384, 3, out)
            scale = (roads[0][3] - roads[0][2]) / 384
            self.assertAlmostEqual(left / scale, a - car, 0, out)
            self.assertAlmostEqual(right / scale, b - car, 0, out)
        for _, _, left, right, rock in (roads[0], roads[1]):
            self.assertLess(rock / scale, left / scale - 208, "a rock at the left edge stands beside the road: " + out)
        least, most = next(list(map(float, l[1:])) for l in lines if l[0] == "pace")
        self.assertGreater(least, 0.5 * most, "the game steps every third frame; the drive does not: " + out)
        lanes = [float(v) / scale for v in next(l[1:] for l in lines if l[0] == "lanes")]
        covered = [x for x in lanes[:2] if x < 384 - 208] + lanes[2:]  # the right road lies on top of the left one
        edges = [-200, *sorted(covered), 384 + 200]
        gaps = [b - a for a, b in zip(edges, edges[1:])]
        self.assertEqual(len(gaps), 6, "two roads that have become one have six lanes: " + str(edges))
        self.assertLess(max(gaps) / min(gaps), 1.3, "all as wide as each other: " + str(edges))
        on, last, back, beside = next(list(map(float, l[1:])) for l in lines if l[0] == "overtaken")
        self.assertGreater(on, 5, "a lorry that is overtaken drives out of the picture, it does not vanish: " + out)
        self.assertLess(last, 125, "and is gone then: " + out)
        self.assertLess(back, 3.0, "evenly: " + out)
        self.assertGreater(beside, 0.5, "and goes by beside the camera, not through it: " + out)

    def test_the_land_stands_still_and_the_car_drives_through_it(self):
        out = self.run_host(1, "drive")[0]
        said = {l.split()[0]: list(map(float, l.split()[1:])) for l in out.splitlines() if l.split()[0] in ("rigid", "nose", "sun", "smoke", "thrown")}
        uneven, fastest, counted, bent, warp, tide, sight, late = said["rigid"]
        self.assertLess(uneven, 0.01 * fastest, "near or far, the road comes on at one speed: " + out)
        self.assertGreater(counted, 600, out)
        self.assertGreater(bent, 40, out)
        self.assertLess(warp, 0.0005, "a stretch of road has the same bend from its first sight until the car is there: " + out)
        self.assertLess(tide, 0.01, "the sea keeps its level: " + out)
        self.assertLess(sight, -150.0, "the road is there to the horizon: " + out)
        self.assertLess(late, -150.0, "nothing beside the road appears nearer than that: " + out)
        self.assertGreater(said["nose"][0], 0.0, "in a bend to the right the nose points to the right: " + out)
        leap, front = said["sun"]
        self.assertLess(leap, 0.02, "the light turns with the bends, it never jumps: " + out)
        self.assertGreater(front, 0.0, "and what lies ahead is never against the light: " + out)
        self.assertEqual(said["smoke"][0], 0.0, out)
        self.assertGreater(said["smoke"][1], 1000, "tyres that smoke in the game smoke here: " + out)
        self.assertEqual(said["thrown"], [0, 3, 3], "both are thrown out in an accident, and stay until it is over: " + out)
        maps = [tuple(map(int, l.split()[1:])) for l in out.splitlines() if l.startswith("map ")]
        self.assertEqual(maps, [(15, 1), (15, 2), (15, 3), (15, 4)], "fifteen stages, the way so far in red: " + out)

    def test_at_a_fork_the_way_goes_on_along_the_road_that_is_taken(self):
        forks = [list(map(float, l.split()[1:])) for l in self.run_host(1, "fork")[0].splitlines() if l.startswith("fork ")]
        self.assertEqual(len(forks), 3)
        self.assertLess(forks[2][6], 0.06, "who goes over late sees the way turn, not jump: " + str(forks))
        for side, own, other, _, uneven, swayed, _ in forks[:2]:
            self.assertLess(abs(own), 0.05, "it lies straight before the car: " + str(forks))
            self.assertGreater((other, -other)[int(side)], 0.1, "and the other one leads away from it: " + str(forks))
            self.assertGreater(swayed, 4.0, "the car goes from lane to lane: " + str(forks))
            self.assertLess(uneven, 0.2, "evenly, between the game's steps and where the roads part too: " + str(forks))
        self.assertNotEqual(forks[0][3], forks[1][3], "to another stage each: " + str(forks))

    def test_the_way_to_the_goal_is_level(self):
        slopes = [float(l.split()[1]) for l in self.run_host(1, "fork")[0].splitlines() if l.startswith("level ")]
        self.assertEqual(slopes, [0.0] * 3)

    def test_the_display_shows_the_gear(self):
        low, high = [list(map(int, l.split()[1:])) for l in self.run_host(1, "gear")[0].splitlines() if l.startswith("gear ")][0]
        self.assertGreater(low, 5)
        self.assertEqual(high, low + 1)

    def test_the_celebration_at_the_goal_has_all_who_are_there(self):
        out = self.run_host(1, "fork")[0]
        drawn, two, all_, nose, after, left = next(l.split()[1:] for l in out.splitlines() if l.startswith("celebration "))
        self.assertEqual((drawn, int(two), after, int(left)), ("1", 0b11, "1", 0), "the driver and his friend; nobody on the way there")
        self.assertEqual(int(all_), 0b10011111111, "he, she, six who throw him up, and a guest")
        self.assertLess(float(nose), -0.9, "the car stands across the road")

    def test_the_guest_at_the_goal_walks_in_without_a_jerk(self):
        out = self.run_host(1, "fork")[0]
        start, end, guest, friend = map(float, next(l.split()[1:] for l in out.splitlines() if l.startswith("walk ")))
        self.assertLess(start, -5.5, "from outside the picture: " + out)
        self.assertGreater(end, start + 1.5, out)
        self.assertLess(guest, 0.004, "the game moves her once in twelve frames; she does not stop in between: " + out)
        self.assertLess(friend, 0.004, out)

    def test_the_display_says_what_the_game_says(self):
        said = [l.split(" ", 3)[3] for l in self.run_host(1, "gear")[0].splitlines() if l.startswith("says ")]
        self.assertEqual(len(said), 6)
        laps = [s.split("|").count("LAP") for s in said]
        self.assertEqual(laps, [2, 4, 4, 2, 2, 2], "at a checkpoint the time of the stage too: " + str(said))
        self.assertEqual(["EXTENDED PLAY!" in s for s in said], [False, True, False, False, False, False], "the ribbon blinks: " + str(said))
        self.assertEqual(["BONUS POINTS" in s for s in said], [False] * 4 + [True] * 2, str(said))
        self.assertIn("11.7 SEC x 200000 PTS", said[4])
        self.assertIn("00.0 SEC x 200000 PTS", said[5], "down to nothing")

    def test_the_car_turns_as_the_game_shows_it(self):
        out = self.run_host(1, "gear")[0]
        self.assertIn("standing 1\n", out, "a car that stands in the race is drawn")
        turned = [float(l.split()[1]) for l in out.splitlines() if l.startswith("turned ")]
        self.assertGreater(turned.pop(0), 2.0, "not there while it is put back")
        for seen, want in zip(turned, (-0.71, -1.0, -0.71), strict=True):
            self.assertAlmostEqual(seen, want, delta=0.03, msg=str(turned))

    def test_each_stage_has_its_own_sky(self):
        skies = [tuple(l.split()[2:]) for l in self.run_host(1, "lands")[0].splitlines() if l.startswith("land ")]
        self.assertEqual(len(skies), 15)
        self.assertEqual(len({s[0] for s in skies}), 15, "each has a picture of its own: " + str(skies))
        self.assertEqual(len({s[1:] for s in skies}), 15, "and the air of that picture: " + str(skies))

    def test_what_stands_in_the_middle_goes_above_the_road_or_beside_it(self):
        lines = self.run_host(1, "lands")[0].splitlines()
        left, beam, right = next(tuple(map(float, l.split()[1:])) for l in lines if l.startswith("beam "))
        self.assertLess(left, right)
        self.assertAlmostEqual(beam, (left + right) / 2, 1, "a beam lies across, from pillar to pillar")
        seen = [tuple(map(int, l.split()[1:])) for l in lines if l.startswith("middle ")]
        self.assertEqual(seen, [(0, 1, 0), (1, 0, 0), (2, 1, 1), (4, 0, 0)], "a board at the left; leaves; a beam up high; crops")

    def test_each_stage_has_the_lines_and_kerbs_of_the_original(self):
        rows = [list(map(float, l.split()[1:])) for l in self.run_host(1, "lands")[0].splitlines() if l.startswith("marks ")]
        self.assertEqual(len(rows), 15)
        marks = [[tuple(r[i:i + 3]) for i in range(0, 15, 3)] for r in rows]  # lanes, line A, line B, side A, side B
        none = (0.0, 0.0, 0.0)
        for stage, (lanes, line_a, line_b, side_a, side_b) in enumerate(marks):
            self.assertEqual(lanes != none, stage not in (3, 6), f"stage {stage}: dunes and thorn land have no lanes")
            self.assertEqual(side_a != none, stage in (5, 6, 13), f"stage {stage}: strips at the side")
            if stage in (5, 13):
                self.assertGreater(side_a[0], 5 * side_a[1], "a red kerb")
                self.assertEqual((line_a, side_b), (none, none), "in turn with the line")
        self.assertGreater(marks[13][3][0], 1.5 * marks[5][3][0], "bright in the evening, dark at the cliffs")
        self.assertGreater(marks[6][3][1], 0.5 * marks[6][3][0], "yellow in thorn land")
        self.assertGreater(marks[7][0][0], 1.5 * marks[7][0][1], "amber at dusk")

    def test_nothing_at_the_side_stands_on_the_road(self):
        source = (ROOT / "voxel-drive/src/provider.c").read_text()
        body = source[source.index("static int model_of("):]
        kinds = sorted(set(re.findall(r"case 0x([0-9A-F]{6})U", body[:body.index("\n}\n")])))
        self.assertGreater(len(kinds), 40)
        out = self.run_host(1, "sides", *kinds)[0].splitlines()
        lit = float(next(l for l in out if l.startswith("lit ")).split()[1])
        self.assertTrue(0.0 < lit < 1.0, "the picture of a screen is before its board, near and far: " + str(lit))
        seen = [l.split()[1:] for l in out if l.startswith("edge ")]
        self.assertGreater(len({s[0] for s in seen}), 20)
        inside = set()
        for kind, side, *numbers in seen:
            left, right, lo, hi = map(float, numbers)
            half = 234 * (right - left) / 384
            clear = lo - (right + half) if side == "1" else left - half - hi
            if clear <= 0 and kind != "096eb0":  # a boat, on the water at the left
                inside.add((kind, side, round(clear, 2)))
        self.assertEqual({k for k, _, _ in inside}, {"05851e"}, "only the goal, which stands across it: " + str(inside))


if __name__ == "__main__":
    unittest.main()
