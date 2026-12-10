"""Streets of Rage 2 Native Widescreen: stream-tag soundness falsifiers. A ground-truth model of the two plane drivers (what the game's row and column streamers write
into each physical plane cell, independent of the provider) drives the provider through FABRICATED routes (seeded, deterministic; no ROM, no game data), and every
served frame is checked: each world cell the served band and picture show must be current in the plane at the latest AND the previous frame end (the host composes
either). The routes cover circular name-table reuse, uncertain camera positions (a frame end inside a scroll run), backward movement, ambiguous streaming events
(several runs per frame end, A-driver bursts) and tags that were valid and became invalid. Same mock host and skip/require rules as test_sor2_native_widescreen.py."""
import pathlib, random, re, sys, unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import test_sor2_native_widescreen as W

ROW_LEFT, ROW_RIGHT, ROW_CELLS, COL_AHEAD, COL_ORIG = 88, 32, 44, 0x1A0, 0x150
SIDE = 39
STAGE = 0   # stage 1: areas 0, 4 and 6 redraw both planes on entry, areas 1-3 and 5 do not


class Driver:
    """One plane driver as the game runs it: camera x, vertical scroll, the streamers' records and the plane memory (physical cell -> world cell)."""

    def __init__(self, cam, vs):
        self.cam, self.vs, self.mc, self.mr, self.area = cam, vs, -cam, vs, 0
        self.redraw()

    def redraw(self): self.plane = {(y, x): (x, y, self.area) for y in range(32) for x in range(64)}   # an area entry's redraw: world 0..63 x 0..31 of the area

    def put(self, wx, wy): self.plane[(wy % 32, wx % 64)] = (wx, wy, self.area)

    def enter(self, area, redraw):
        """The game changes area. A redraw rewrites the plane; otherwise the new area's layout continues the old one only where the original game had streamed for its
        camera (from the picture's first column to the original look-ahead column, the picture's rows): those cells now show the new area's world cell, the rest is the
        old area's (stale for the new one)."""
        self.area = area
        if redraw: self.redraw(); return
        x0, x1, y0, y1 = self.cam // 8, (self.cam + COL_ORIG) // 8, self.vs // 8, (self.vs + 223) // 8
        for k, (wx, wy, a) in list(self.plane.items()):
            if x0 <= wx <= x1 and y0 <= wy <= y1: self.plane[k] = (wx, wy, area)

    def row_pass(self, start, wy):
        for c in range(start // 8, start // 8 + ROW_CELLS): self.put(c, wy)

    def row_call(self, wy):   # the widened row streamer: a left and a right pass; left of world zero the original single pass
        if self.cam < 0: self.row_pass(self.cam, wy); return
        self.row_pass(max(0, self.cam - ROW_LEFT), wy)
        self.row_pass(min(self.cam + ROW_RIGHT, (self.cam & ~0xFF) + 0xF8), wy)

    def col_call(self):   # the widened column streamer: the look-ahead column, then the original one
        for off in (COL_AHEAD, COL_ORIG):
            for k in range(32): self.put((self.cam + off) // 8, self.vs // 8 + k)

    # the B driver's scroll routine, split so a frame end can fall inside it: vertical (row call) first, then horizontal (column call)
    def b_vertical(self):
        self.vs += 1
        if self.vs != self.mr: self.mr = self.vs; self.row_call((self.vs + 0xF0) // 8)

    def b_horizontal(self):
        self.cam += 1
        if -self.cam != self.mc: self.mc = -self.cam; self.col_call()

    def a_run(self, dx, dv):   # the A driver's routine: a scroll update by any amount, then the column and the row call
        self.cam += dx; self.vs += dv
        if -self.cam != self.mc: self.mc = -self.cam; self.col_call()
        if self.vs != self.mr:
            down = (self.vs & 0xFFFF) >= (self.mr & 0xFFFF); self.mr = self.vs; self.row_call((self.vs + (0xF0 if down else 0)) // 8)

    def ext(self, cam=None, vs=None):   # a writer that does not stream (set-up, the camera ease)
        if cam is not None: self.cam = cam
        if vs is not None: self.vs = vs

    def reset(self, cam, vs, draw=False):
        """The scene set-up's reset: scrolls to fixed values, records copied from them, nothing streamed. `draw`: the scene loader around it rewrites the cells of the
        picture's middle columns with content that is no world cell of the stream (what it draws is not established)."""
        self.cam, self.vs, self.mc, self.mr = cam, vs, -cam, vs
        if draw:
            for wy in range(vs // 8, (vs + 223) // 8 + 1):
                for wx in range((cam + 120) // 8, (cam + 200) // 8): self.plane[(wy % 32, wx % 64)] = ("loader", wx, wy)

    def snap(self): return dict(cam=self.cam, vs=self.vs, mc=self.mc, mr=self.mr, area=self.area, kind=getattr(self, "kind", 0), plane=dict(self.plane))


KIND = 0xFC18   # the word that selects the B camera of the scene set-up's reset


def ram_lines(A, B):
    L = ["ram %x 2 %x" % (KIND, B.get("kind", 0)), "ram %x 2 8014" % W.MODE, "ram %x 2 %x" % (W.STAGE, 2 * STAGE), "ram %x 2 %x" % (W.AREA, 2 * B["area"]), "ram %x 2 0" % W.GRID_W]
    for d, D in ((0, A), (1, B)):
        L += ["ram %x 2 %x" % (W.SCROLL_H[d], (-D["cam"]) & 0xFFFF), "ram %x 2 %x" % (W.SCROLL_V[d], D["vs"] & 0xFFFF),
              "ram %x 2 %x" % (W.MARK_COL[d], D["mc"] & 0xFFFF), "ram %x 2 %x" % (W.MARK_ROW[d], D["mr"] & 0xFFFF)]
    return L + ["ram %x 4 %x" % (W.NT[0], W.NT_C000), "ram %x 4 %x" % (W.NT[1], W.NT_E000)]


def stale(snap, x0, x1, cam, vs):
    for wy in range(vs // 8, (vs + 223) // 8 + 1):
        for wx in range((x0 + cam) // 8, (x1 - 1 + cam) // 8 + 1):
            if snap["plane"].get((wy % 32, wx % 64)) != (wx, wy, snap["area"]): return (wx, wy)
    return None


# ---- routes: lists of (A, B) snapshots after each frame end --------------------------------------------------------------------------------------------------------

def record(frames, A, B): frames.append((A.snap(), B.snap()))


def b_route(seed, frames=400, a_moves=False):
    """B-driver lag (two runs per frame end), frame ends inside a run, non-streaming camera jumps either way, vertical jumps; optionally an A driver walking."""
    R = random.Random(seed); A = Driver(100, 0); B = Driver(R.choice((40, 100, 180)), 0); out = []; pending = False
    for _ in range(frames):
        k = R.random()
        if pending: B.b_horizontal(); pending = False
        if k < 0.55:
            if R.random() < 0.2: B.b_vertical()
            if R.random() < 0.7: B.b_horizontal()
        elif k < 0.65:
            for _ in range(2):
                if R.random() < 0.3: B.b_vertical()
                B.b_horizontal()
        elif k < 0.75: B.b_vertical(); pending = True
        elif k < 0.80: B.ext(cam=max(-20, B.cam + R.randint(-300, 300)))
        elif k < 0.83: B.ext(vs=B.vs + R.randint(-64, 64))
        elif k < 0.88: B.ext(cam=max(-20, B.cam + R.randint(-40, 40))); B.b_vertical(); B.b_horizontal()
        if a_moves:
            q = R.random()
            if q < 0.5: A.a_run(R.choice((0, 1, 2)), R.choice((0, 0, 0, 1, -1)))
            elif q < 0.55: A.a_run(R.randint(-12, 12), R.randint(-3, 3))
        record(out, A, B)
    return out


def a_burst_route(seed, frames=300):
    """A driver: calm stretches with bursts of several runs per frame end (one direction per frame end), large steps either way, rows above and below."""
    R = random.Random(seed); A = Driver(R.choice((60, 100, 200)), R.choice((0, 16, 40))); B = Driver(100, 0); out = []
    for _ in range(frames):
        if R.random() < 0.75:
            if R.random() < 0.5: A.a_run(R.choice((0, 1, 2)), R.choice((0, 0, -1, 1)))
        else:
            sx, sv = R.choice((-1, 1)), R.choice((-1, 1))
            for _ in range(R.randint(1, 3)): A.a_run(sx * R.randint(0, 24), sv * R.randint(0, 3))
        record(out, A, B)
    return out


def a_step_route(seed, frames=300):
    """One run per frame end per driver, A steps up to 24 pixels either way (backward included), B walking with its row calls."""
    R = random.Random(seed); A = Driver(R.choice((60, 100, 200)), R.choice((0, 16, 40))); B = Driver(R.choice((60, 100)), 0); out = []
    for _ in range(frames):
        q = R.random()
        if q < 0.6: A.a_run(R.choice((0, 1, 2, -1)), R.choice((0, 0, -1, 1)))
        elif q < 0.75: A.a_run(R.randint(-24, 24), R.randint(-3, 3))
        if R.random() < 0.5:
            if R.random() < 0.2: B.b_vertical()
            B.b_horizontal()
        record(out, A, B)
    return out


@unittest.skipUnless(W.SDK, "set SEGARECOMP_SDK_DIR to the product's platforms directory")
class StreamTagFalsifiers(unittest.TestCase):
    setUpClass = classmethod(W.StreetsOfRage2.setUpClass.__func__)
    tearDownClass = classmethod(W.StreetsOfRage2.tearDownClass.__func__)
    run_script = W.StreetsOfRage2.run_script

    def check(self, frames):
        """Run the provider over the route (a fade frame end, then a frame end and a render per route frame); return (stale serves, served frames)."""
        L = ["init"] + W.StreetsOfRage2.limits()
        L += [l if not l.startswith("ram %x " % W.MODE) else "ram %x 2 8010" % W.MODE for l in ram_lines(*frames[0])] + ["frame 0", "phase frame-end"]
        for n, (A, B) in enumerate(frames, 1):
            L += ram_lines(A, B) + ["frame %d" % n, "phase frame-end",
                                    "hs 0 %d" % -A["cam"], "hs 1 %d" % -B["cam"], "vs 0 %d" % A["vs"], "vs 1 %d" % B["vs"], "side %d" % SIDE, "frameview", "phase render", "echo R%d" % n]
        res, cur = [], []
        for l in self.run_script(L):
            if l.startswith(("view_left", "decline", "FAULT", "BAD")): cur.append(l)
            elif re.fullmatch(r"R\d+", l): res.append(cur); cur = []
        self.assertEqual(len(res), len(frames))
        bad, served = [], 0
        self.served_frames = []
        for n, r in enumerate(res):
            self.assertFalse([l for l in r if l.startswith(("FAULT", "BAD"))], "frame %d" % (n + 1))
            vl = [l for l in r if l.startswith("view_left")]
            if not vl: continue
            served += 1; self.served_frames.append(n)
            left = int(vl[0].split()[1])
            for p in (0, 1):
                D = frames[n][p]
                for snap, which in ((D, "latest"), (frames[n - 1][p] if n else D, "previous")):
                    e = stale(snap, -left, 320 + 2 * SIDE - left, D["cam"], D["vs"])
                    if e: bad.append("frame %d: plane %d shows stale world cell %s in the %s plane (%s)" % (n + 1, p, e, which, vl[0])); break
        return bad, served

    def assert_route(self, frames, min_served):
        bad, served = self.check(frames)
        self.assertEqual(bad, [], "a served frame shows a cell the game has not written")
        self.assertGreaterEqual(served, min_served, "the route must still serve frames (the falsifier would otherwise prove nothing)")
        return served

    # ---- named scenarios ----------------------------------------------------------------------------------------------------------------------------------------

    def test_circular_name_table_reuse_on_a_long_walk(self):
        # the B driver walks 1200 pixels (more than twice the 512-pixel plane): every physical column is reused, so a tag survives only as the latest world column
        A, B, out = Driver(100, 0), Driver(100, 0), []
        for f in range(1200):
            B.b_horizontal()
            if f % 3 == 0: A.a_run(1, 0)
            if f % 97 == 0: B.b_vertical()
            record(out, A, B)
        self.assert_route(out, 1100)

    def test_frame_end_inside_a_run_and_lag(self):
        # the frame end falls after the B row call and before its step, and two runs land before one frame end: the camera each call used is uncertain
        A, B, out = Driver(100, 0), Driver(100, 0), []
        for f in range(300):
            if f % 5 == 0: B.b_vertical(); record(out, A, B); B.b_horizontal()
            elif f % 7 == 0: B.b_vertical(); B.b_horizontal(); B.b_vertical(); B.b_horizontal()
            else: B.b_horizontal()
            record(out, A, B)
        self.assert_route(out, 280)

    def test_backward_jumps_and_returns(self):
        # a non-streaming writer moves the camera back (and forward again): columns streamed long ago, still tagged, must not be trusted again unless current
        A, B, out = Driver(100, 0), Driver(100, 0), []
        for f in range(600):
            if f in (150, 400): B.ext(cam=B.cam - 120)
            elif f == 250: B.ext(cam=B.cam + 520)
            elif f == 480: A.ext(cam=A.cam - 200)
            else: B.b_horizontal()
            if f % 4 == 0: A.a_run(1, 0)
            record(out, A, B)
        self.assert_route(out, 160)

    def test_a_burst_that_overwrites_a_previously_valid_cell(self):
        # A at (200, 16), B at (100, 0); one calm frame end, then three A runs before one frame end (-5,-3), (-23,-3), (-21,-2) and one more (6,-3): an intermediate call
        # overwrites a physical cell whose tag was valid, with a world cell the frame ends do not reveal (a former provider served it stale on the last frame)
        A, B, out = Driver(200, 16), Driver(100, 0), []
        record(out, A, B); record(out, A, B)
        for dx, dv in ((-5, -3), (-23, -3), (-21, -2)): A.a_run(dx, dv)
        record(out, A, B)
        A.a_run(6, -3); record(out, A, B)
        for _ in range(4): record(out, A, B)
        bad, _ = self.check(out)
        self.assertEqual(bad, [])

    def test_a_row_direction_across_the_vertical_zero_step(self):
        # the A driver's row direction is an unsigned compare against its PREVIOUS CALL's record: -1 -> 1 (up, row 0) -> 9 (down, row 31) in one frame end; a provider
        # that takes the direction from the two frame ends claims row 1, which nothing wrote (found by the independent review)
        A, B, out = Driver(100, 0), Driver(100, 0), []
        record(out, A, B)
        for _ in range(24): A.a_run(0, 1); record(out, A, B)   # down to 24: physical rows 0 and 1 now hold world rows 32 and 33
        A.a_run(0, -25); record(out, A, B)                      # one up run to -1
        A.a_run(0, 2); A.a_run(0, 8); record(out, A, B)
        for _ in range(8): record(out, A, B)
        bad, _ = self.check(out)
        self.assertEqual(bad, [])

    def reset_route(self, a_cam, a_vs, b_cam, kind, step_after=False, back_from=140, a_from=100):
        """B walks right to `back_from` with A steady; the scene set-up resets both drivers to (a_cam, a_vs) and (b_cam, 0) and its loader draws over the picture;
        `step_after`: the B driver streams one step in the same frame end. Returns the route and the index of the reset's frame end."""
        A, B, out = Driver(a_from, 0), Driver(back_from - 80, 0), []
        B.kind = kind
        for _ in range(80): B.b_horizontal(); record(out, A, B)
        A.reset(a_cam, a_vs); B.reset(b_cam, 0, draw=True)
        if step_after: B.b_horizontal()
        record(out, A, B); at = len(out) - 1
        for _ in range(150): B.b_horizontal(); A.a_run(1, 0); record(out, A, B)   # both move on: a kept tag would now be served
        return out, at

    def test_scene_set_up_reset_signatures(self):
        # each fixed signature the set-up resets the records to (A column, A row, B column, B row: (0, 0, 0, 0); (0, 0, -96, 0) when the selector word is 2;
        # (-96, 0x400, -96, 0)) reached from a served steady state (A at 100, B walking): no tag survives it, so the loader's drawing is never served
        # the last case: B already stands at its reset camera, only A's records change (no backward B move to detect)
        for a_cam, a_vs, b_cam, kind, back_from in ((0, 0, 96, 2, 140), (96, 1024, 96, 0, 140), (0, 0, 0, 0, 140), (0, 0, 96, 2, 96)):
            out, at = self.reset_route(a_cam, a_vs, b_cam, kind, back_from=back_from)
            bad, _ = self.check(out)
            self.assertGreaterEqual(len([n for n in self.served_frames if n < at]), 40, "the route must be served before the reset")
            self.assertEqual(bad, [], (a_cam, a_vs, b_cam, kind, back_from))
            self.assertNotIn(at, self.served_frames); self.assertNotIn(at + 1, self.served_frames)
            self.assertFalse([n for n in self.served_frames if n > at], "no tag survives the reset: the picture must be streamed again first")

    def test_scene_set_up_reset_then_streaming_in_the_same_frame_end(self):
        # the reset and a B step before one frame end: the records are off the signature (B one pixel past it), but B's column record moved back to within reach
        # of a reset camera: a possible reset too
        for kind, b_cam, a_cam, a_vs in ((2, 96, 100, 0), (0, 0, 100, 0), (0, 96, 96, 1024)):   # the last: the third signature, whatever the selector word
            out, at = self.reset_route(a_cam, a_vs, b_cam, kind, step_after=True)
            bad, _ = self.check(out)
            self.assertEqual(bad, [], (kind, b_cam))

    def test_near_signature_streaming_keeps_the_tags(self):
        # walking past the reset camera 96 with the selector word 0 is ordinary streaming, not a reset: the provider keeps serving through it
        A, B, out = Driver(100, 0), Driver(60, 0), []
        for _ in range(120): B.b_horizontal(); record(out, A, B)
        served = self.assert_route(out, 1)
        self.assertTrue(all(n in self.served_frames for n in range(len(out) - 20, len(out))), "serving continues after camera 96 (%d served)" % served)

    def test_area_entry_with_and_without_redraw(self):
        # stage 1: area 0 -> 1 (no redraw: only the window the original streamed continues) with streaming before and after the change in the same frame end, then area
        # 1 -> 4 (redraw); cells streamed under the old area outside that window must never be served for the new one
        A, B, out = Driver(100, 0), Driver(100, 0), []
        for f in range(200): B.b_horizontal(); A.a_run(1, 0) if f % 2 == 0 else None; record(out, A, B)
        B.b_horizontal(); A.a_run(1, 0)
        for D in (A, B): D.enter(1, False)
        B.b_horizontal(); A.a_run(1, 0); record(out, A, B)
        for f in range(400): B.b_horizontal(); A.a_run(1, 0) if f % 2 == 0 else None; record(out, A, B)
        B.b_horizontal()
        for D in (A, B): D.enter(4, True)
        B.b_horizontal(); record(out, A, B)
        for f in range(300): B.b_horizontal(); record(out, A, B)
        self.assert_route(out, 300)

    def test_seeded_b_routes(self):
        total = 0
        for seed in range(17):   # seeds 13 and 16 falsify the provider of 982ff8c
            for a_moves in (False, True): total += self.assert_route(b_route(seed, 400, a_moves), 0)
        self.assertGreaterEqual(total, 420)

    def test_seeded_a_bursts(self):
        total = sum(self.assert_route(a_burst_route(seed), 0) for seed in range(16))   # seeds 8, 9, 11 and 14 falsify the provider of 982ff8c
        self.assertGreaterEqual(total, 85)

    def test_seeded_a_steps_either_way(self):
        total = sum(self.assert_route(a_step_route(seed), 0) for seed in range(16))   # seeds 8, 12 and 13 falsify the provider of 982ff8c
        self.assertGreaterEqual(total, 1440)


if __name__ == "__main__":
    unittest.main()
