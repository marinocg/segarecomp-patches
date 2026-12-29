"""OutRun Road Fix and OutRun Voxel Drive (patches/genesis/outrun) on FABRICATED memory: no game image and no data of one. The manifests and the shared edits, and the provider of Voxel Drive run against a
small canvas that checks every call. That part needs SEGARECOMP_SDK_DIR with segarecomp_mod_canvas.h (native ABI 2 minor 9) and a C compiler, and is skipped with an older product."""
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
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[65536], vram[65536];
static uint32_t mesh_rev[1025], tex_rev[257], shows, draws, instances, cams, envs, faults; static unsigned long long digest = 1469598103934665603ULL;
static void mix(const void *p, size_t n) { const uint8_t *b = p; while (n--) digest = (digest ^ *b++) * 1099511628211ULL; }
static int bad(const char *what) { if (faults++ < 5U) printf("FAULT %s\n", what); return 1; }
static int floats(const float *f, int n) { while (n--) { if (!(fabsf(*f) <= SEGA_MOD_CANVAS_REACH)) return 0; ++f; } return 1; }
static uint32_t revision_of(uint32_t kind, uint32_t id) { return kind ? tex_rev[id] : mesh_rev[id]; }
static int mesh(uint32_t id, uint32_t rev, const SegaModCanvasVertex *v, uint32_t n, const uint32_t *ix, uint32_t m, uint32_t flags) {
  uint32_t i; (void)flags;
  if (id < 1U || id > 1024U || rev == 0U || n == 0U || n > SEGA_MOD_CANVAS_MESH_VERTICES || m == 0U || m % 3U || m > SEGA_MOD_CANVAS_MESH_INDICES) return bad("mesh");
  for (i = 0; i < n; ++i) if (!floats(v[i].position, 8)) return bad("mesh number");
  for (i = 0; i < m; ++i) if (ix[i] >= n) return bad("mesh index");
  mesh_rev[id] = rev; mix(v, n * sizeof *v); return 0; }
static int texture(uint32_t id, uint32_t rev, uint32_t w, uint32_t h, const uint8_t *p) { if (id < 1U || id > 256U || rev == 0U || w == 0U || h == 0U || w > 2048U || h > 2048U) return bad("texture"); tex_rev[id] = rev; mix(p, w * h * 4U); return 0; }
static int option(uint32_t id, const char *l, const char *c, uint32_t i) { uint32_t n = 1; const char *p; for (p = c; *p; ++p) n += *p == '\n'; return id < 1U || id > 8U || !*l || n < 2U || n > 8U || i >= n ? bad("option") : 0; }
static int when(uint32_t o, uint32_t c) { mix(&o, 4); mix(&c, 4); return o > 8U && o != SEGA_MOD_CANVAS_DETAIL ? bad("when") : 0; }
static int show(void) { ++shows; return 0; }
static int camera(const SegaModCanvasCamera *c) { ++cams; mix(c, sizeof *c); return floats(c->eye, 15) && c->fov_y >= 10.0f && c->fov_y <= 120.0f && c->near_z > 0.0f && c->far_z > c->near_z ? 0 : bad("camera"); }
static float sky_seen[3]; static uint32_t painted;
static int environment(const SegaModCanvasEnvironment *e) { ++envs; mix(e, sizeof *e); if (envs == 1U) memcpy(sky_seen, e->sky_horizon, sizeof sky_seen); return floats((const float *)e, (int)(sizeof *e / 4U)) ? 0 : bad("environment"); }
static int lamp(const SegaModCanvasLamp *l) { return floats((const float *)l, (int)(sizeof *l / 4U)) ? 0 : bad("lamp"); }
static float road_x[2], rock_x, rock_y, slab_z[2]; static uint32_t slab_id; static int rock_seen;
static void look(const SegaModCanvasInstance *in) {   /* a stretch of road (0 the left one, 1 the right one) before the car, and the one thing beside it */
  const float z = in->transform[11];
  if (in->id >> 24U == 0x20U && in->id % 8U < 2U && z < -8.0f && z > -30.0f) road_x[in->id % 8U] = in->transform[3];
  if (in->id == slab_id) slab_z[1] = z;
  if (in->id >> 24U == 0x20U && in->id % 8U == 0U && slab_id == 0U && z < -60.0f && z > -90.0f) { slab_id = in->id; slab_z[0] = slab_z[1] = z; }
  if (in->id != 0U && in->id < 0x100000U && in->id % 8U == 1U && z < -20.0f) { rock_x = in->transform[3]; rock_y = in->transform[7]; rock_seen = 1; } }
static int draw(uint32_t m, uint32_t t, uint32_t f, const SegaModCanvasInstance *in, uint32_t n) {
  uint32_t i; if (f & SEGA_MOD_CANVAS_SKY) painted = t; if (m < 1U || m > 1024U || mesh_rev[m] == 0U) return bad("draw mesh"); if (t != 0U && t != SEGA_MOD_CANVAS_GAME && (t > 256U || tex_rev[t] == 0U)) return bad("draw texture");
  for (i = 0; i < n; ++i) if (!floats(in[i].transform, 18)) return bad("instance");
  for (i = 0; i < n; ++i) look(&in[i]);
  mix(in, n * sizeof *in); ++draws; instances += n; return draws > SEGA_MOD_CANVAS_DRAWS || instances > SEGA_MOD_CANVAS_INSTANCES ? bad("too much") : 0; }
static int quad(const SegaModCanvasQuad *q, uint32_t n) { uint32_t i; for (i = 0; i < n; ++i) if (q[i].texture != 0U && q[i].texture != SEGA_MOD_CANVAS_GAME && tex_rev[q[i].texture] == 0U) return bad("quad"); mix(q, n * sizeof *q); return 0; }
static int text(float x, float y, float h, uint32_t a, uint32_t c, const char *s, uint32_t n) { (void)x; (void)y; (void)h; (void)a; (void)c; mix(s, n); return 0; }
static int rumble(uint32_t port, uint32_t low, uint32_t high, uint32_t ms) { return port < 1U || port > 2U || low > 65535U || high > 65535U || ms > 2000U ? bad("rumble") : 0; }
static void put(unsigned a, unsigned v) { ram[a] = (uint8_t)(v >> 8); ram[a + 1U] = (uint8_t)v; }
static void race(int mirror, int left, int right, int apart, int car, int pos, int things_pos) {
  unsigned a;
  put(0xF000U, 0x0800U); put(0xF00CU, 0x0800U); put(0xF002U, 0x8164U); put(0xF03EU, 200U); put(0xA004U, 0U); ram[0xF053U] = mirror ? 0x80U : 0U;
  put(0xF088U, (unsigned)(left + 0x8000)); put(0xF08AU, (unsigned)(right + 0x8000)); put(0xF08CU, (unsigned)(car + 0x8000)); put(0xF076U, (unsigned)apart); put(0xF066U, (unsigned)pos);
  for (a = 0; a < 128U; ++a) { put(0xB200U + 2U * a, 0U); put(0xB300U + 2U * a, 161U + a / 2U); }
  put(0xA040U, 0xA000U); put(0xA042U, 0x6000U); put(0xA044U, 0x0004U); put(0xA046U, 0xDAE4U); put(0xA04AU, 0U); put(0xA04EU, (unsigned)(things_pos % 250));   /* a rock at the left edge */
}
int main(int argc, char **argv) {
  static const SegaModCanvasApi canvas = {sizeof canvas, 0U, revision_of, mesh, texture, option, when, show, camera, environment, lamp, draw, quad, text, {0}};
  static SegaGenesisFrameView view; static SegaGenesisFeatures f; static SegaModHost host; void *state = NULL; const SegaModProvider *p = segarecomp_mod_provider(&state); unsigned long n, first = 0;
  view.work_ram = ram; view.vram = vram; f.size = sizeof f; f.frame = &view; f.canvas = &canvas; f.rumble = rumble;
  host.size = sizeof host; host.platform = SEGA_MOD_PLATFORM; host.platform_features = &f;
  if (p == NULL || p->init(state, &host) != 0) return 2;
  host.phase = SEGA_MOD_PHASE_RESET; p->phase(state, &host);
  for (n = 0; n < 2600UL; ++n) {
    const int race = n >= 2000UL;
    host.frame = n; draws = instances = cams = envs = 0U;
    put(0xF000U, race ? 0x0800U : 0x0400U); put(0xF00CU, race ? 0x0800U : 0x0400U); put(0xF002U, 0x8164U);
    if (race) { put(0xF03EU, (unsigned)((n - 2000UL) % 294UL)); put(0xA004U, n > 2300UL && n < 2420UL ? 4U : 0U); }
    if (race && n % 50UL == 0UL) { unsigned i; for (i = 0; i < 64U; ++i) ram[0x8000U + (unsigned)rand() % 0x3000U] = (uint8_t)rand(); put(0xA004U, 0U); }   /* nonsense must not hurt either */
    host.phase = SEGA_MOD_PHASE_FRAME_END; p->phase(state, &host);
    { const uint32_t before = shows; host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host);
      if (!race && shows != before) bad("shown outside the race");
      if (race && shows != before && first == 0UL) first = n;
      if (shows != before && (cams == 0U || envs == 0U || draws < 10U)) bad("an incomplete picture"); }
  }
  if (argc > 1 && argv[1][0] == 'c') {
    static const int C[4][5] = {{0, -256, 640, 384, 0}, {1, -688, 272, 448, 16}, {1, -240, 272, 512, 16}, {0, -32, 480, 544, 224}};   /* the other road right, left, left and right */
    int k, pos = 1000; float least = 1.0e9f, most = 0.0f;
    for (k = 0; k < 4; ++k) {
      memset(ram, 0, sizeof ram); host.frame = 10000UL + 1000UL * (unsigned long)k;
      for (n = 0; n < 30UL; ++n) { rock_seen = 0; draws = instances = 0U; ++host.frame; race(C[k][0], C[k][1], C[k][2], C[k][3], C[k][4], 1000, 180); host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host); }
      printf("road %d %d %.2f %.2f %.2f\n", k, rock_seen, (double)road_x[0], (double)road_x[1], (double)rock_x);
    }
    memset(ram, 0, sizeof ram); host.frame = 50000UL; slab_id = 0U;
    for (n = 0; n < 90UL; ++n) {   /* a step every third frame, the things a frame after the course */
      const float before = slab_z[1]; draws = instances = 0U;
      if (n % 3UL == 0UL) pos += 9;
      race(0, -256, 640, 384, 0, pos, pos - 1000 - (n % 3UL == 0UL ? 9 : 0)); if (n == 60UL) slab_id = 0U; if (n == 61UL) slab_z[0] = slab_z[1];
      ++host.frame; host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host);
      if (n > 62UL) { const float by = (slab_z[1] - before) / -before; if (by < least) least = by; if (by > most) most = by; }
    }
    printf("pace %.5f %.5f\n", (double)least, (double)most);
  }
  if (argc > 1 && argv[1][0] == 'l') {   /* each of the fifteen stages by its number */
    unsigned k;
    for (k = 0; k < 15U; ++k) {
      memset(ram, 0, sizeof ram); ram[0xF031U] = (uint8_t)k; host.frame = 100000UL + 1000UL * k;
      for (n = 0; n < 5UL; ++n) { draws = instances = envs = 0U; ++host.frame; race(0, -256, 640, 384, 0, 1000, 180); host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host); }
      printf("land %u %u %.2f %.2f %.2f\n", k, painted, (double)sky_seen[0], (double)sky_seen[1], (double)sky_seen[2]);
    }
    for (k = 0; k < 5U; k += k ? k : 1U) {   /* one picture, neither left nor right of the road: leaves above it, a beam over it, crops beside it */
      memset(ram, 0, sizeof ram); ram[0xF031U] = 8U; host.frame = 200000UL + 1000UL * k;
      for (n = 0; n < 5UL; ++n) { draws = instances = envs = 0U; rock_seen = 0; ++host.frame; race(0, -256, 640, 384, 0, 1000, 180); put(0xA044U, 0x000BU); put(0xA046U, 0x371AU); if (k) put(0xA040U, 0x8100U + k); host.phase = SEGA_MOD_PHASE_RENDER; p->phase(state, &host); }
      printf("middle %u %d %d\n", k, rock_seen, rock_seen && rock_y > 2.0f);
      if (k == 2U) printf("beam %.3f %.3f %.3f\n", (double)road_x[0], (double)rock_x, (double)road_x[1]);
    }
  }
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
        self.assertEqual(m["capabilities"], {"required": ["frame.vdp", "frame.work_ram", "render.canvas"], "optional": ["output.rumble"]}, "the mod reads; it has no way to write the game's memory")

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
            subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-ffp-contract=off", f"-I{ROOT / 'voxel-drive'}", *(f"-I{pathlib.Path(SDK) / d}" for d in ("sdk", "genesis/sdk", "genesis/runtime")),
                            tmp / "host.c", *sources, "-lm", "-o", tmp / "host"], check=True)
            return [subprocess.run([tmp / "host", *args], capture_output=True, text=True, timeout=120, check=True).stdout for _ in range(times)]

    def test_it_draws_the_race_only_breaks_no_rule_and_is_the_same_twice(self):
        one, two = self.run_host(2)
        self.assertEqual(one, two)
        words = one.split()
        self.assertEqual(words[words.index("faults") + 1], "0", one)
        self.assertEqual(words[words.index("first") + 1], "2000", "the models are ready before the race and the first frame of it is drawn: " + one)

    def test_the_roads_lie_where_the_game_has_them_and_the_drive_is_even(self):
        out = self.run_host(1, "course")[0]
        lines = [l.split() for l in out.splitlines()]
        roads = [list(map(float, l[1:])) for l in lines if l[0] == "road"]
        self.assertEqual(len(roads), 4, out)
        for (_, seen, left, right, rock), (car, a, b) in zip(roads, ((0, 0, 384), (16, -432, 16), (16, -496, 16), (224, 224, 768))):
            self.assertEqual(seen, 1, out)
            self.assertAlmostEqual((right - left) / (b - a), (roads[0][3] - roads[0][2]) / 384, 3, out)
            scale = (roads[0][3] - roads[0][2]) / 384
            self.assertAlmostEqual(left / scale, a - car, 0, out)
            self.assertAlmostEqual(right / scale, b - car, 0, out)
        for _, _, left, right, rock in (roads[0], roads[1]):
            self.assertLess(rock / scale, left / scale - 208, "a rock at the left edge stands beside the road: " + out)
        least, most = next(list(map(float, l[1:])) for l in lines if l[0] == "pace")
        self.assertGreater(least, 0.5 * most, "the game steps every third frame; the drive does not: " + out)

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


if __name__ == "__main__":
    unittest.main()
