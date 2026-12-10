"""Streets of Rage 2 Native Widescreen (patches/genesis/streets-of-rage-2/native-widescreen): the provider's fail-closed contract on FABRICATED work RAM, VRAM views and
ROM tables (no ROM, no game data), through the same mock ABI 2 host as test_castle_provider.py with the exact-frame view of test_beyond_oasis_enhanced.py (declared
ranges enforced; ROM reads only in render and only inside the declared ROM range). Needs SEGARECOMP_SDK_DIR and a C compiler; skipped otherwise, and CI
(SEGARECOMP_REQUIRE_EXEC=1) turns a skip into a failure."""
import os, pathlib, subprocess, sys, tempfile, unittest
try: import tomllib
except ImportError: tomllib = None

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_castle_provider as P
import test_beyond_oasis_enhanced as BO

ROOT = P.ROOT
PROJECT = ROOT / "patches/genesis/streets-of-rage-2/native-widescreen"
SDK, CC = P.SDK, P.CC
if os.environ.get("SEGARECOMP_REQUIRE_EXEC") == "1" and (not SDK or tomllib is None):
    raise RuntimeError("SEGARECOMP_REQUIRE_EXEC=1 but SEGARECOMP_SDK_DIR is not set or Python lacks tomllib: the Streets of Rage 2 tests would be skipped")

MODE, STAGE, AREA, GRID_W = 0xFC02, 0xFC42, 0xFC44, 0xFC2C
SCROLL_H, SCROLL_V, MARK_COL, MARK_ROW, NT = (0xFC1A, 0xFC22), (0xFC1E, 0xFC26), (0xFC80, 0xFC84), (0xFC82, 0xFC86), (0xFC78, 0xFC7C)
NT_C000, NT_E000 = 0x40000003, 0x60000003
LIMITS = 0x3996

# The mock host additions: the scenery decline and per-row generic answers print what they were given; ROM reads are served from a fabricated image only in render and only inside a declared
# ROM range (anything else faults the callback, as the product does); `readfail 1` makes every work-RAM read fail until `readfail 0` (the product disables the mod at
# its first failed read; the mock goes on, to check that the provider does not trust what it could not see); the frame view's requested components are settable; the provider state is saved to and loaded from a file (it is 32 KiB).
EXTRA = r'''
static uint8_t rom[65536]; static Range romr[8]; static int nromr; static uint32_t reqv = 7U;
static uint8_t kblob[70000]; static uint32_t klen; static uint32_t readfail;
static int in_rom(uint32_t off, uint32_t w) { int i; for (i = 0; i < nromr; ++i) if (off >= romr[i].off && off + w <= romr[i].off + romr[i].len) return 1; return 0; }
static int a_decline(uint32_t comp, uint32_t reason) { printf("decline %u %u\n", comp, reason); return 0; }
static int a_rows(uint32_t plane, const uint8_t *mask, uint32_t rows, uint32_t bytes) {
  uint32_t i, set = 0; if (mask == NULL || rows == 0U || rows > 448U || bytes != (rows + 7U) / 8U) { printf("BAD-ROWS\n"); return SEGA_MOD_E_RANGE; }
  for (i = 0; i < rows; ++i) set += (mask[i >> 3] >> (i & 7U)) & 1U;
  printf("rows %u %u %u\n", plane, rows, set); return 0; }
'''


def harness():
    h = BO.harness()
    h = h.replace("static uint32_t pad1, pad2, regs[32];", "static uint32_t pad1, pad2, regs[32];" + EXTRA)
    h = h.replace("  if (space != SEGA_GEN_SPACE_M68K_WORK_RAM || !in_range(off, w, 0)) { fault = 1; return SEGA_MOD_E_RANGE; }",
                  "  if (space == SEGA_GEN_SPACE_M68K_ROM) { if (host.phase != SEGA_MOD_PHASE_RENDER || !in_rom(off, w)) { fault = 1; return SEGA_MOD_E_RANGE; } for (i = 0; i < w; ++i) x = (x << 8) | rom[off + i]; *v = x; return 0; }\n"
                  "  if (readfail != 0U || space != SEGA_GEN_SPACE_M68K_WORK_RAM || !in_range(off, w, 0)) { fault = 1; return SEGA_MOD_E_RANGE; }", 1)
    h = h.replace("api.scenery_window = a_window;", "api.scenery_window = a_window; api.decline = a_decline; api.scenery_generic_rows = a_rows;")
    h = h.replace("view.side = sidev;", "view.side = sidev; view.requested = reqv;")
    h = h.replace('    else if (strncmp(line, "save", 4) == 0)', r'''    else if (sscanf(line, "romrange %x %u", &a, &b) == 2 && nromr < 8) { romr[nromr].off = a; romr[nromr].len = b; ++nromr; }
    else if (sscanf(line, "rom %x %x", &a, &b) == 2) { rom[a & 0xFFFFU] = (uint8_t)(b >> 8); rom[(a + 1U) & 0xFFFFU] = (uint8_t)b; }
    else if (sscanf(line, "req %u", &a) == 1) reqv = a;
    else if (sscanf(line, "readfail %u", &a) == 1) readfail = a;
    else if (strncmp(line, "savef ", 6) == 0) { FILE *f; char *e = line + 6; e[strcspn(e, "\n")] = 0; if (p->save_state(state, kblob, sizeof kblob, &klen) != 0) printf("SAVE-FAILED\n"); else if ((f = fopen(e, "wb")) != NULL) { fwrite(kblob, 1, klen, f); fclose(f); printf("saved %u\n", klen); } }
    else if (strncmp(line, "loadf ", 6) == 0) { FILE *f; char *e = line + 6; e[strcspn(e, "\n")] = 0; klen = 0; if ((f = fopen(e, "rb")) != NULL) { klen = (uint32_t)fread(kblob, 1, sizeof kblob, f); fclose(f); } printf("load %d\n", p->load_state(state, kblob, klen)); }
    else if (sscanf(line, "loadmut %u %x %u", &a, &b, &c) == 3) { kblob[a] = (uint8_t)b; printf("load %d\n", p->load_state(state, kblob, c)); }
    else if (strncmp(line, "save", 4) == 0)''')
    for probe in ("api.decline = a_decline", "view.requested = reqv", "romrange", "SEGA_GEN_SPACE_M68K_ROM) { if (host.phase"):
        assert probe in h, probe
    return h


@unittest.skipUnless(SDK, "set SEGARECOMP_SDK_DIR to the product's platforms directory")
class StreetsOfRage2(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = pathlib.Path(tempfile.mkdtemp())
        (cls.tmp / "harness.c").write_text(harness())
        inc = ["-I", str(pathlib.Path(SDK) / "genesis/sdk"), "-I", str(pathlib.Path(SDK) / "sdk")]
        flags = ["-std=c11", "-Wall", "-Wextra", "-pedantic", "-Werror", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U"] + inc
        r = subprocess.run([CC, *flags, "-DSEGA_MOD_TARGET_ABI_MINOR=2U", "-c", "-o", str(cls.tmp / "provider.o"), str(PROJECT / "src/provider.c")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the provider does not compile as strict C11:\n" + r.stderr)
        r = subprocess.run([CC, "-std=c11", "-DSEGA_MOD_TARGET_PLATFORM=1", "-DSEGA_MOD_TARGET_ABI_MAJOR=2U", *inc, "-o", str(cls.tmp / "t"), str(cls.tmp / "harness.c"), str(cls.tmp / "provider.o")], capture_output=True, text=True)
        if r.returncode != 0: raise AssertionError("the harness does not build:\n" + r.stderr)

    @classmethod
    def tearDownClass(cls):
        import shutil; shutil.rmtree(cls.tmp, ignore_errors=True)

    def run_script(self, lines, ranges=True, rom_ranges=True):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        head = []
        for x in m["memory"]:
            if x["space"] == "m68k.work_ram" and ranges: head.append("range %x %d 0" % (x["offset"], x["length"]))
            if x["space"] == "m68k.rom" and rom_ranges: head.append("romrange %x %d" % (x["offset"], x["length"]))
        r = subprocess.run([str(self.tmp / "t")], input="\n".join(head + lines) + "\n", capture_output=True, text=True, timeout=120)
        self.assertEqual(r.returncode, 0, r.stderr)
        return r.stdout.splitlines()

    # ---- fabricated game state -------------------------------------------------------------------------------------------------------------------------------
    @staticmethod
    def limits(cam_max=2000):
        """A fabricated camera-limit table: stage s's areas at 0x39A8 + 0x40 * s, every area's limit -cam_max (not the game's values)."""
        L = []
        for s in range(8):
            table = 0x39A8 + 0x40 * s
            L.append("rom %x %x" % (LIMITS + 2 * s, (table - (LIMITS + 2 * s)) & 0xFFFF))
            L += ["rom %x %x" % (table + 8 * a, (-cam_max) & 0xFFFF) for a in range(8 if s == 7 else 12) if table + 8 * a + 2 <= 0x3BA0]
        return L

    @staticmethod
    def ram(stage=0, area=0, cam=(100, 100), vcam=(0, 0), mark=None, mode=0x8014, swap=False, grid=0):
        """Work RAM of a running stage: mode, stage, area, both drivers' scrolls (-camera), name-table commands and the streamers' records (default: equal to the scrolls)."""
        mark = mark or {}
        L = ["ram %x 2 %x" % (MODE, mode), "ram %x 2 %x" % (STAGE, 2 * stage), "ram %x 2 %x" % (AREA, 2 * area), "ram %x 2 %x" % (GRID_W, grid)]
        for d in range(2):
            L += ["ram %x 2 %x" % (SCROLL_H[d], (-cam[d]) & 0xFFFF), "ram %x 2 %x" % (SCROLL_V[d], vcam[d] & 0xFFFF),
                  "ram %x 2 %x" % (MARK_COL[d], mark.get(("c", d), -cam[d]) & 0xFFFF), "ram %x 2 %x" % (MARK_ROW[d], mark.get(("r", d), vcam[d]) & 0xFFFF)]
        a, b = (NT_E000, NT_C000) if swap else (NT_C000, NT_E000)
        return L + ["ram %x 4 %x" % (NT[0], a), "ram %x 4 %x" % (NT[1], b)]

    @staticmethod
    def frame_end(n, ram):
        return list(ram) + ["frame %d" % n, "phase frame-end"]

    @staticmethod
    def render(ram, hs=(-100, -100), vs=(0, 0), side=39, extra=()):
        """The produced frame: its work-RAM copy, the per-plane scroll the VDP helpers return for VDP planes A (0) and B (1), the planned margin."""
        return list(ram) + ["hs 0 %d" % hs[0], "hs 1 %d" % hs[1], "vs 0 %d" % vs[0], "vs 1 %d" % vs[1], "side %d" % side, *extra, "frameview", "phase render"]

    def served(self, out):
        return [l for l in out if l.startswith(("scene", "view_left", "rows", "window", "decline", "FAULT", "BAD"))]

    def start(self, ram, **kw):
        """init and a fade frame end (mode 0x8010) with the scrolls and records of `ram`: the game enters a stage from a fade, so its first stage frame end sees no record change"""
        fade = [l if not l.startswith("ram %x " % MODE) else "ram %x 2 8010" % MODE for l in ram]
        return ["init"] + self.limits(**kw) + self.frame_end(0, fade)

    def steady(self, frames=2, **kw):
        """init, a fade frame end with the same scrolls and records (the game enters a stage from a fade), then `frames` frame ends in one area (the area entry
        redraws both planes for stage 1 area 1)."""
        ram = self.ram(**kw)
        L = ["init"] + self.limits() + self.frame_end(0, self.ram(**dict(kw, mode=0x8010)))
        for n in range(1, frames + 1): L += self.frame_end(n, ram)
        return L, ram

    # ---- tests -----------------------------------------------------------------------------------------------------------------------------------------------
    def test_manifest_is_16_9_comfort_exact_frame(self):
        m = tomllib.loads((PROJECT / "mod.toml").read_text())
        self.assertEqual(m["geometry"]["aspect_max"], "16:9", "16:9 is the widest view verified; 2:1 and wider are not declared")
        self.assertEqual(m["presentation"]["side_style"], "comfort", "a declined frame must fall back to the fill, not to the planes' unverified cells")
        self.assertEqual(m["abi"]["minor"], 2)
        for cap in ("frame.vdp", "frame.work_ram", "memory.read.m68k.rom", "scenery.words", "state.mod"): self.assertIn(cap, m["capabilities"]["required"])
        self.assertNotIn("memory.write.m68k.work_ram", m["capabilities"]["required"], "the provider never writes guest memory")
        self.assertTrue(all(x["access"] == "read" for x in m["memory"]))

    def test_serves_a_current_frame_centred(self):
        L, ram = self.steady()
        out = self.served(self.run_script(L + self.render(ram)))
        self.assertEqual(out, ["scene stage-1", "view_left 39 39", "rows 0 224 224", "rows 1 224 224"])

    def test_nothing_without_a_side_or_without_scenery_requested(self):
        L, ram = self.steady()
        self.assertEqual(self.served(self.run_script(L + self.render(ram, side=0))), [], "Original or exact 4:3")
        self.assertEqual(self.served(self.run_script(L + ["req 5"] + self.render(ram))), [], "scenery not requested: nothing staged, nothing declined")

    def test_wider_than_16_9_is_declined(self):
        L, ram = self.steady()
        self.assertEqual(self.served(self.run_script(L + self.render(ram, side=64))), ["decline 2 3"])

    def test_invalid_mode_stage_and_area_decline_without_fault(self):
        for kw in ({"mode": 0x8010}, {"stage": 8}, {"area": 7}, {"stage": 7, "area": 6}):
            L, ram = self.steady(**kw)
            self.assertEqual(self.served(self.run_script(L + self.render(ram))), ["decline 2 2"], kw)
        L, ram = self.steady()
        odd = [l if not l.startswith("ram %x " % STAGE) else "ram %x 2 1" % STAGE for l in ram]
        self.assertEqual(self.served(self.run_script(L + self.render(odd))), ["decline 2 2"], "an odd stage word")

    def test_area_entry_waits_for_two_frame_ends(self):
        ram = self.ram()
        one = self.start(ram) + self.frame_end(1, ram)
        self.assertEqual(self.served(self.run_script(one + self.render(ram))), ["decline 2 3"], "one frame end in the area: not steady")
        other = self.ram(area=1)
        L, _ = self.steady()
        self.assertEqual(self.served(self.run_script(L + self.render(other))), ["decline 2 3"], "the frame shows another area than the frame ends described")

    def test_failed_reads_serve_nothing(self):
        L, ram = self.steady()
        out = self.run_script(L + self.render(ram), ranges=False)
        self.assertIn("FAULT", out, "an undeclared read faults the callback (the mock host's rule)")
        self.assertFalse([l for l in out if l.startswith(("scene", "view_left", "rows"))])
        out = self.served(self.run_script(L + self.render(ram), rom_ranges=False))
        self.assertEqual(out, ["decline 2 3", "FAULT"], "the area's camera limit cannot be read: declined, never served without the bound")

    def test_no_inference_across_a_failed_read(self):
        """A frame end whose reads fail hides what happened since the previous one (an area change, a redraw, a reset, streaming calls). Recovering in the same stage and
        area must not be taken for an area entry and its redraw: nothing is tagged until the game streams it again, so the steady picture is declined."""
        L, ram = self.steady()
        self.assertEqual(self.served(self.run_script(L + self.render(ram)))[0], "scene stage-1", "served before the failure")
        L2 = L + ["readfail 1"] + self.frame_end(3, ram) + ["readfail 0"] + self.frame_end(4, ram) + self.frame_end(5, ram)
        out = self.served(self.run_script(L2 + self.render(ram)))
        self.assertFalse([l for l in out if l.startswith(("scene", "view_left", "rows"))], out)
        self.assertTrue(any(l.startswith("decline 2 ") for l in out), out)

    def test_area_start_left_of_world_zero(self):
        for cam, want in ((10, ["decline 2 6"]), (14, ["scene stage-1", "view_left 14 39"]), (20, ["scene stage-1", "view_left 20 39"])):
            L, ram = self.steady(cam=(cam, cam))
            out = [l for l in self.served(self.run_script(L + self.render(ram, hs=(-cam, -cam)))) if not l.startswith("rows")]
            self.assertEqual(out, want, cam)

    def test_area_end_bounds_the_right_side(self):
        L, ram = self.steady()
        L = ["init"] + self.limits(cam_max=110) + L[1 + len(self.limits()):]
        out = self.served(self.run_script(L + self.render(ram)))
        self.assertEqual(out[:2], ["scene stage-1", "view_left 68 39"], "10 pixels of world right of the picture at the area's largest camera x")
        L2 = ["init"] + self.limits(cam_max=100) + L[1 + len(self.limits()):]
        self.assertEqual(self.served(self.run_script(L2 + self.render(ram)))[:2], ["scene stage-1", "view_left 78 39"])

    def test_stale_column_in_the_margin_moves_the_picture(self):
        L, ram = self.steady()
        # a column event for a recorded camera of 168: the B driver's two calls wrote world columns 73 and 63 into plane columns 9 and 63, so world column 9 (screen x -28..-21
        # at camera 100) is stale; world column 63 (x 504) lies beyond the right side. The left side stops at the stale column (20 pixels)
        moved = self.ram(mark={("c", 1): -168})
        L += self.frame_end(3, moved) + self.frame_end(4, moved)
        out = self.served(self.run_script(L + self.render(moved)))
        self.assertEqual(out[:2], ["scene stage-1", "view_left 20 39"], "the left side stops at the stale column (20 pixels)")

    def test_a_cell_written_at_the_latest_frame_end_waits_one_frame(self):
        L, ram = self.steady()
        moved = self.ram(mark={("c", 1): -168})
        out = self.served(self.run_script(L + self.frame_end(3, moved) + self.render(moved)))
        self.assertEqual(out[:2], ["scene stage-1", "view_left 20 39"], "the stale cell is excluded at once (it changed in the latest tags)")
        # a column that becomes CURRENT at the latest frame end is served only once both tag sets agree: world column 64 (written for a recorded camera of 96) at camera 170
        # (vertical scroll 24: a record moving back to camera 96 at vertical 0 would read as the scene set-up's reset)
        L, ram = self.steady(cam=(170, 170), vcam=(24, 24))
        fwd = self.ram(cam=(170, 170), vcam=(24, 24), mark={("c", 0): -96, ("c", 1): -96})
        out1 = self.served(self.run_script(L + self.frame_end(3, fwd) + self.render(fwd, hs=(-170, -170), vs=(24, 24))))
        out2 = self.served(self.run_script(L + self.frame_end(3, fwd) + self.frame_end(4, fwd) + self.render(fwd, hs=(-170, -170), vs=(24, 24))))
        self.assertEqual(out1[:2], ["scene stage-1", "view_left 56 39"], "22 pixels right of the picture: world column 64 is current in the latest tags only")
        self.assertEqual(out2[:2], ["scene stage-1", "view_left 48 39"], "30 pixels once both tag sets hold it")

    def test_backward_camera_declines(self):
        L, ram = self.steady(cam=(100, 90))
        n = 3
        for cam in range(98, 202, 8):   # contiguous forward streaming: world columns 64..76 overwrite plane columns 0..12
            fwd = self.ram(cam=(100, cam))
            L += self.frame_end(n, fwd); n += 1
        fwd = self.ram(cam=(100, 200)); L += self.frame_end(n, fwd) + self.frame_end(n + 1, fwd)
        ok = self.served(self.run_script(L + self.render(fwd, hs=(-100, -200))))
        self.assertEqual(ok[:2], ["scene stage-1", "view_left 39 39"], "forward: the band behind the camera is still current")
        back = self.ram(cam=(100, 40), mark={("c", 1): -200, ("r", 1): 0})
        out = self.served(self.run_script(L + self.render(back, hs=(-100, -40))))
        self.assertEqual(out, ["decline 2 6"], "the camera went back over columns the streamer has overwritten")

    def test_transition_out_of_the_stage_clears(self):
        L, ram = self.steady()
        fade = self.ram(mode=0x8010)
        back = L + self.frame_end(3, fade) + self.frame_end(4, ram) + self.frame_end(5, ram)
        out = self.served(self.run_script(back + self.render(ram)))
        self.assertEqual(out, ["scene stage-1", "view_left 39 39", "rows 0 224 224", "rows 1 224 224"], "stage 1 area 1 is redrawn on entry")
        L, ram = self.steady(stage=0, area=1)   # an area whose entry does not redraw the planes
        back = L + self.frame_end(3, self.ram(stage=0, area=1, mode=0x8010)) + self.frame_end(4, ram) + self.frame_end(5, ram)
        self.assertEqual(self.served(self.run_script(back + self.render(ram))), ["decline 2 6"], "after leaving the stage, nothing is known current until the game redraws or streams it")

    def test_vertical_row_stream(self):
        L, ram = self.steady()
        # the B driver streams the row below: plane row (8 + 240) / 8 = 31 -> world row 31 rewritten for world x [12, 364) and [132, 484) at camera 100
        down = self.ram(vcam=(0, 8), mark={("r", 1): 8})
        L += self.frame_end(3, down) + self.frame_end(4, down)
        out = self.served(self.run_script(L + self.render(down, vs=(0, 8))))
        self.assertEqual(out[:2], ["scene stage-1", "view_left 39 39"], "the row is rewritten across the whole band")
        far = self.ram(cam=(100, 100), vcam=(0, 8 + 256), mark={("r", 1): 8 + 256})
        out = self.served(self.run_script(L + self.frame_end(5, far) + self.frame_end(6, far) + self.render(far, vs=(0, 8 + 256))))
        self.assertEqual(out, ["decline 2 6"], "a vertical scroll whose rows the game has not streamed")

    def test_row_claim_survives_camera_motion_between_the_call_and_the_frame_end(self):
        # The row streamer computes its starts from the camera when it runs; the frame end sees only the recorded vertical scroll. A row is claimed only where it is
        # written for every camera the two frame ends bracket (one pixel lower: the B row call precedes its step). The B driver streams rows 31 and 32 (vertical
        # scroll 8 and 16), which the picture shows at vertical scroll 40.
        def run(cams):
            L, _ = self.steady(cam=(cams[0], cams[0]))
            for n, v in enumerate((8, 16, 24, 32, 40)):
                c = cams[min(n, len(cams) - 1)]
                L += self.frame_end(3 + n, self.ram(cam=(c, c), vcam=(0, v), mark={("r", 1): v}))
            c = cams[-1]
            ram = self.ram(cam=(c, c), vcam=(0, 40), mark={("r", 1): 40})
            return self.served(self.run_script(L + self.frame_end(9, ram) + self.render(ram, hs=(-c, -c), vs=(0, 40))))
        # a still camera at 20: both passes are known to the pixel (calls at 19 or 20) and reach world x 400, so the picture is served at the world's left end
        self.assertEqual(run([20])[:2], ["scene stage-1", "view_left 20 39"])
        # the camera moves 20 pixels between the frame ends around row 32's call: wider than ROW_SLACK, so the row is unknown and the picture's bottom row is not explained
        self.assertEqual(run([20, 40]), ["decline 2 6"])
        # 15 pixels (an interval of 16 with the pixel below): still claimed where every camera from 19 to 35 writes it
        self.assertEqual(run([20, 35])[:2], ["scene stage-1", "view_left 35 39"])

    def test_name_table_swap_follows_the_driver(self):
        # driver A at camera 80, driver B at camera 100; the B driver has a stale world column 9 (screen x -28 at camera 100)
        def script(swap):
            ram = self.ram(cam=(80, 100), swap=swap)
            L = self.start(ram) + self.frame_end(1, ram) + self.frame_end(2, ram)
            moved = self.ram(cam=(80, 100), swap=swap, mark={("c", 1): -168})
            L += self.frame_end(3, moved) + self.frame_end(4, moved)
            hs = (-100, -80) if swap else (-80, -100)   # the VDP plane that shows the B driver's name table scrolls with it
            return self.served(self.run_script(L + self.render(moved, hs=hs)))[:2]
        self.assertEqual(script(False), ["scene stage-1", "view_left 20 39"])
        self.assertEqual(script(True), ["scene stage-1", "view_left 20 39"], "swapped name tables: VDP plane A is checked against the B driver")
        L, ram = self.steady()
        odd = [l if not l.startswith("ram %x " % NT[0]) else "ram %x 4 %x" % (NT[0], NT_E000) for l in ram]
        self.assertEqual(self.served(self.run_script(L + self.render(odd))), ["decline 2 3"], "both drivers on one name table")

    def test_per_line_scroll_is_checked_per_line(self):
        L, ram = self.steady(cam=(40, 40))
        base = self.served(self.run_script(L + self.render(ram, hs=(-40, -40))))
        self.assertEqual(base[:2], ["scene stage-1", "view_left 39 39"])
        out = self.served(self.run_script(L + self.render(ram, hs=(-40, -40), extra=["perline 100"])))
        self.assertEqual(out[:2], ["scene stage-1", "view_left 32 39"], "one line scrolled 8 pixels right: its left cells reach world x 0 sooner")

    def test_raster_layout_change_or_other_plane_size_declines(self):
        L, ram = self.steady()
        self.assertEqual(self.served(self.run_script(L + self.render(ram, extra=["lreg 50 2 28"]))), ["decline 2 4"])
        self.assertEqual(self.served(self.run_script(L + self.render(ram, extra=["lreg 112 16 11"] + ["lreg %d 16 11" % l for l in (0, 223)]))), ["decline 2 4"], "a 64 x 64 plane")

    def test_grid_width_bounds_the_world(self):
        L, ram = self.steady(cam=(100, 100), grid=1)   # a one-chunk-wide grid: world x < 256, narrower than the picture
        self.assertEqual(self.served(self.run_script(L + self.render(ram))), ["decline 2 6"], "a picture past the grid's last column is not explained by the layout")
        L, ram = self.steady(cam=(180, 180), grid=2)   # world x < 512: 12 pixels right of the picture
        out = self.served(self.run_script(L + self.render(ram, hs=(-180, -180))))
        self.assertEqual(out[:2], ["scene stage-1", "view_left 66 39"], "nothing right of the grid's last column is served")
        L, ram = self.steady(cam=(100, 100), grid=0)
        self.assertEqual(self.served(self.run_script(L + self.render(ram)))[:2], ["scene stage-1", "view_left 39 39"], "a one-row layout has no grid bound")

    def test_fixed_arena_at_world_zero_declines(self):
        L, ram = self.steady(stage=3, area=2, cam=(0, 0))   # a camera that stays at world x 0: nothing left of the picture exists
        self.assertEqual(self.served(self.run_script(L + self.render(ram, hs=(0, 0)))), ["decline 2 6"], "16:9 needs 14 pixels on the left; the plane's wrapped right end is never shown as world")

    def test_picture_not_explained_by_the_tags_declines(self):
        L, ram = self.steady(cam=(448, 448))   # an area entry redraws world 0..511, but the camera still shows x 448..767: the picture wraps (a transition)
        self.assertEqual(self.served(self.run_script(L + self.render(ram, hs=(-448, -448)))), ["decline 2 6"])

    def test_area_change_without_redraw_keeps_only_what_the_original_streamed(self):
        # stage 6 area 5 (the boss arena) redraws only the A driver's plane on entry; the B driver keeps what it streamed under area 2 only in the columns the original game
        # had streamed for its camera (world x 100 .. 100 + 0x150): in this fixed arena its margins are never current again and every frame is declined
        prev = self.ram(stage=5, area=2, cam=(0, 100))
        ram = self.ram(stage=5, area=5, cam=(0, 100))
        L = self.start(prev) + self.frame_end(1, prev) + self.frame_end(2, prev) + self.frame_end(3, ram) + self.frame_end(4, ram)
        self.assertEqual(self.served(self.run_script(L + self.render(ram, hs=(0, -100)))), ["decline 2 6"], "the fixed arena keeps the original presentation")
        # a continuous change, stage 2 area 0 -> 1 (neither plane redrawn): at camera 100 the picture's columns 12..54 are kept and nothing left of them, so the left side is
        # empty and the frame is declined; after the camera moves on to 160, the kept columns 12..19 give 64 pixels on the left, and the columns streamed again under the
        # new area (55..62 by the original calls, 65..72 by the lookahead calls) give 24 pixels on the right (column 63 is not streamed yet): left = 78 - 24 = 54
        prev = self.ram(stage=1, area=0)
        nxt = self.ram(stage=1, area=1)
        L = self.start(prev) + self.frame_end(1, prev) + self.frame_end(2, prev) + self.frame_end(3, nxt) + self.frame_end(4, nxt)
        self.assertEqual(self.served(self.run_script(L + self.render(nxt))), ["decline 2 6"], "nothing left of the camera is kept across the change")
        n = 5
        for cam in range(108, 168, 8):
            L += self.frame_end(n, self.ram(stage=1, area=1, cam=(cam, cam))); n += 1
        mv = self.ram(stage=1, area=1, cam=(160, 160)); L += self.frame_end(n, mv) + self.frame_end(n + 1, mv)
        out = self.served(self.run_script(L + self.render(mv, hs=(-160, -160))))
        self.assertEqual(out[:2], ["scene stage-2", "view_left 54 39"])

    def test_reset_clears(self):
        L, ram = self.steady()
        out = self.served(self.run_script(L + ["phase reset"] + self.render(ram)))
        self.assertEqual(out, ["decline 2 3"])

    def test_save_restore_equals_uninterrupted(self):
        L, ram = self.steady()
        moved = self.ram(mark={("c", 1): -536})
        path = self.tmp / "state.bin"
        tail = self.frame_end(3, moved) + self.frame_end(4, moved) + self.render(moved)
        straight = self.served(self.run_script(L + tail))
        saved = self.run_script(L + ["savef %s" % path])
        self.assertIn("saved 32792", saved)
        restored = self.served(self.run_script(["init"] + self.limits() + ["loadf %s" % path] + tail))
        self.assertEqual(restored, straight, "a new process restored from the state serves exactly what the uninterrupted run serves")
        # rewind: restore an OLDER state into a process that has moved on (the camera went back with it)
        later = self.run_script(L + tail + ["loadf %s" % path] + self.render(ram))
        self.assertEqual(self.served(later)[-4:], ["scene stage-1", "view_left 39 39", "rows 0 224 224", "rows 1 224 224"])
        self.assertIn("load 0", later)

    def test_load_rejects_a_state_of_another_shape(self):
        L, ram = self.steady()
        path = self.tmp / "state2.bin"
        out = self.run_script(L + ["savef %s" % path, "loadf %s" % path, "loadmut 0 0 100", "loadmut 15 3 32792", "loadmut 15 2 32792", "loadmut 13 0 32792", "loadmut 13 1 32792",
                                   "loadmut 3 1 32792", "loadmut 3 0 32792", "loadmut 15 0 32792"])
        loads = [l for l in out if l.startswith("load ")]
        self.assertEqual(loads, ["load 0", "load 1", "load 1", "load 0", "load 1", "load 0", "load 1", "load 0", "load 1"],
                         "saved; truncated; steady 3; restored; out of the stage with a steady count; restored; odd area word; restored; in the stage with no frame end")


    def test_lost_state_round_trip_and_foreign_tags(self):
        """A state saved after a failed read (lost) loads and serves nothing until the game streams again; a state out of a stage or lost that carries current tags is not one
        the provider writes (it clears them in both cases) and is refused."""
        L, ram = self.steady()
        path = self.tmp / "lost.bin"
        lost = L + ["readfail 1"] + self.frame_end(3, ram) + ["readfail 0", "savef %s" % path]
        self.assertIn("saved %d" % (24 + 4 * 2 * 2 * 64 * 32), self.run_script(lost))
        out = self.run_script(["init", "loadf %s" % path] + self.frame_end(4, ram) + self.frame_end(5, ram) + self.render(ram))
        self.assertIn("load 0", out)
        self.assertFalse([l for l in self.served(out) if l.startswith(("scene", "view_left", "rows"))], out)
        good = self.tmp / "good.bin"
        out = self.run_script(L + ["savef %s" % good, "loadf %s" % good, "loadmut 15 0 32792", "loadmut 13 2 32792", "loadmut 13 0 32792", "loadmut 13 1 32792", "loadmut 15 2 32792"])
        self.assertEqual([l for l in out if l.startswith("load ")], ["load 0", "load 1", "load 1", "load 1", "load 1", "load 0"],
                         "saved; in the stage with no frame end; lost with current tags; out of the stage with current tags; steady 0 again; restored")


if __name__ == "__main__":
    unittest.main()
