"""Positive and negative fixtures for scripts/lint_layout.py: the platform/game/patch layout (no commercial data)."""
import copy, json, pathlib, shutil, sys, tempfile, unittest, zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import lint_layout

GOOD = {"package_format": 1, "platform": "genesis", "source_identity_kind": "cartridge-image-sha256", "bios_requirement": "none", "game": "Synthetic",
        "packages": [{"id": "synthetic-demo", "version": "1.0.0", "schema_version": 1, "package_file": "synthetic-demo.segapatch"},
                     {"id": "synthetic-native", "version": "1.2.0-rc.1", "schema_version": 2, "native_abi": 1,
                      "capabilities": ["frame.vdp"], "package_file": "synthetic-native.segapatch"}]}
MOD = '[mod]\nid = "%s"\nversion = "0.1.0"\nname = "Synthetic"\nlicense = "MIT"\n\n[target]\nplatform = "genesis"\n\n[[source]]\nkind = "native-c11"\npath = "src/provider.c"\n\n[abi]\nnative = 2\n'


class Layout(unittest.TestCase):
    def tree(self):
        root = pathlib.Path(tempfile.mkdtemp()); self.addCleanup(shutil.rmtree, root); (root / "patches").mkdir(); return root

    def legacy(self, root, platform="genesis", game="synthetic", patch="demo", release=None):
        """A generated, fabricated schema 1/2 patch; the fixtures are built, never copied from a game."""
        d = root / "patches" / platform / game / patch; (d / "source").mkdir(parents=True)
        (d / "README.md").write_text("# Synthetic\n"); (d / "package.json").write_text(json.dumps(copy.deepcopy(release or GOOD)))
        for n in ("synthetic-demo.bps", "synthetic-demo.manifest.json", "synthetic-native.bps", "synthetic-native.manifest.json", "provider.c"):
            (d / "source" / n).write_text("x")
        return d

    def mod(self, root, platform="genesis", game="synthetic", patch="mod-a", mid=None):
        d = root / "patches" / platform / game / patch; (d / "src").mkdir(parents=True)
        (d / "README.md").write_text("# Mod\n"); (d / "mod.toml").write_text(MOD % (mid or f"{game}-{patch}")); (d / "src/provider.c").write_text("/* x */\n")
        return d

    def project(self, **kw):
        root = self.tree(); return root, self.legacy(root, **kw)

    def errs(self, root):
        e = []; lint_layout.lint(root, e); return e

    def expect(self, root, fragment):
        e = self.errs(root); self.assertTrue(any(fragment in x for x in e), (fragment, e))

    # --- positive ---------------------------------------------------------------------------------------------------------------
    def test_positive_generated_project(self): self.assertEqual(self.errs(self.project()[0]), [])
    def test_positive_repository(self): self.assertEqual(self.errs(ROOT), [])

    def test_many_independent_patches_in_one_game_and_many_games(self):
        root = self.tree()
        self.mod(root, game="game-one", patch="alpha"); self.mod(root, game="game-one", patch="beta"); self.mod(root, game="game-one", patch="gamma")
        self.mod(root, game="game-two", patch="alpha")
        self.assertEqual(self.errs(root), [])

    def test_future_platform_uses_the_same_hierarchy(self):
        root = self.tree(); d = self.mod(root, platform="master-system", game="some-game", patch="widescreen", mid="sms-widescreen")
        (d / "mod.toml").write_text((d / "mod.toml").read_text().replace('platform = "genesis"', 'platform = "master-system"')); self.assertEqual(self.errs(root), [])

    # --- negative: structure ----------------------------------------------------------------------------------------------------
    def test_unknown_platform(self): self.expect(self.project(platform="dreamcast")[0], "unknown platform")
    def test_bad_game_slug(self): self.expect(self.project(game="Bad_Name")[0], "lowercase slug")
    def test_bad_patch_slug(self): self.expect(self.project(patch="Bad_Name")[0], "lowercase slug")
    def test_old_two_level_layout_is_rejected(self):
        root = self.tree(); g = root / "patches/genesis/old-style"; (g / "source").mkdir(parents=True); (g / "README.md").write_text("x"); (g / "package.json").write_text("{}")
        self.expect(root, "platform/game/patch")
    def test_old_two_level_mod_project_is_rejected(self):
        root = self.tree(); g = root / "patches/genesis/old-style"; g.mkdir(parents=True); (g / "mod.toml").write_text(MOD % "old-style"); self.expect(root, "platform/game/patch")
    def test_file_in_a_game_directory(self):
        root, d = self.project(); (d.parent / "notes.txt").write_text("x"); self.expect(root, "platform/game/patch")
    def test_file_beside_the_platform(self):
        root, d = self.project(); (root / "patches/genesis/stray.txt").write_text("x"); self.expect(root, "a game directory holds patch directories only")
    def test_nested_project_is_rejected(self):
        root = self.tree(); d = self.mod(root); inner = d / "src" / "deeper"; inner.mkdir(); (inner / "mod.toml").write_text("x")
        self.expect(root, "not a declared source file")
    def test_nested_legacy_project_is_rejected(self):
        root, d = self.project(); (d / "source" / "x").mkdir(); (d / "source" / "x" / "package.json").write_text("{}"); self.expect(root, "not a declared package file")
    def test_patch_dir_that_is_neither_legacy_nor_mod(self):
        root = self.tree(); (root / "patches/genesis/g/p").mkdir(parents=True); self.expect(root, "missing README.md")
    def test_release_json_is_retired(self):
        root, d = self.project(); (d / "release.json").write_text("{}"); self.expect(root, "release.json no longer exists")

    def test_duplicate_package_identity_across_patches(self):
        root = self.tree(); self.mod(root, game="g1", patch="a", mid="same-id"); self.mod(root, game="g2", patch="b", mid="same-id"); self.expect(root, "declared by both")
    def test_duplicate_identity_between_a_mod_and_a_legacy_package(self):
        root = self.tree(); self.legacy(root, patch="demo"); self.mod(root, game="synthetic", patch="other", mid="synthetic-demo"); self.expect(root, "declared by both")

    # --- Sega CD disc code patches (disc-extent-edit): fabricated payload bytes -----------------------------------------------
    def disc(self, payload=b"\x4e\x71" * 3, platform="sega-cd", path="disc/a.code", edits=1, **over):
        root = self.tree(); d = self.mod(root, platform=platform)
        f = {"kind": "disc-extent-edit", "path": path, "target": 0, "iso_file": "/STAGE.MMD;1", "start": 16, "original_sha256": "0" * 64,
             "code_cpu": "main", "load_address": "0x200010"}
        f.update(over)
        toml = (MOD % "synthetic-mod-a").replace('platform = "genesis"', f'platform = "{platform}"')
        for _ in range(edits): toml += "\n[[source]]\n" + "".join(f"{k} = {json.dumps(v)}\n" for k, v in f.items() if v is not None)
        (d / "mod.toml").write_text(toml); (d / path).parent.mkdir(exist_ok=True); (d / path).write_bytes(payload)
        return root

    def test_disc_extent_edit_accepted_for_sega_cd(self): self.assertEqual(self.errs(self.disc()), [])
    def test_disc_extent_edit_shared_payload_and_exact_length(self): self.assertEqual(self.errs(self.disc(edits=3, length=6)), [])
    def test_disc_extent_edit_other_platform(self): self.expect(self.disc(platform="genesis"), "only Sega CD projects")
    def test_disc_extent_edit_sub_cpu_address(self): self.expect(self.disc(code_cpu="sub"), "load_address is an even address")   # a main-CPU address
    def test_disc_extent_edit_z80(self): self.expect(self.disc(code_cpu="z80"), "only M68K code patches")
    def test_disc_extent_edit_plain_data(self): self.expect(self.disc(code_cpu=None, load_address=None), "only M68K code patches")
    def test_disc_extent_edit_needs_iso_file(self): self.expect(self.disc(iso_file=None), "iso_file names")
    def test_disc_extent_edit_needs_load_address(self): self.expect(self.disc(load_address=None), "load_address is an even address")
    def test_disc_extent_edit_load_address_outside_ram(self): self.expect(self.disc(load_address="0x000200"), "load_address is an even address")
    def test_disc_extent_edit_other_length(self): self.expect(self.disc(length=8), "exactly the length")
    def test_disc_extent_edit_bps_needs_a_bps_payload(self): self.expect(self.disc(replacement="bps"), "bps (a .bps delta)")

    @staticmethod
    def bps(length, actions, source=None, target=None, meta=0, crc=None):
        def num(v):
            out = bytearray()
            while True:
                x, v = v & 0x7F, v >> 7
                if v == 0: out.append(0x80 | x); return bytes(out)
                out.append(x); v -= 1
        body = b"BPS1" + num(length if source is None else source) + num(length if target is None else target) + num(meta) + bytes(meta)
        for mode, n, data in actions: body += num(((n - 1) << 2) | mode) + data
        body += bytes(8)
        return body + (zlib.crc32(body) if crc is None else crc).to_bytes(4, "little")

    def disc_bps(self, delta, length=64, **over): return self.disc(payload=delta, path="disc/a.bps", replacement="bps", length=length, **over)
    def good(self): return self.bps(64, [(0, 2, b""), (1, 4, b"\x4e\x71" * 2), (0, 58, b"")])

    def test_disc_bps_accepted(self): self.assertEqual(self.errs(self.disc_bps(self.good())), [])
    def test_disc_bps_bad_crc(self): self.expect(self.disc_bps(self.bps(64, [(1, 64, bytes(64))], crc=0)), "CRC")
    def test_disc_bps_copy_actions_refused(self):
        for mode in (2, 3): self.expect(self.disc_bps(self.bps(64, [(mode, 2, b"\x80"), (0, 62, b"")])), "only SourceRead and TargetRead")
    def test_disc_bps_sizes_and_coverage(self):
        self.expect(self.disc_bps(self.bps(64, [(0, 64, b"")], target=66)), "same size")
        self.expect(self.disc_bps(self.bps(64, [(1, 2, b"\x4e\x71")])), "do not cover")
        self.expect(self.disc_bps(self.good(), length=None), "states its length")
    def test_disc_bps_literals_are_words(self):
        self.expect(self.disc_bps(self.bps(64, [(0, 1, b""), (1, 2, b"ab"), (0, 61, b"")])), "instruction words")
    def test_disc_bps_literal_bound(self):
        self.expect(self.disc_bps(self.bps(80, [(1, 66, bytes(66)), (0, 14, b"")]), length=80), "new bytes")
        self.expect(self.disc_bps(self.bps(64, [(0, 64, b"")])), "new bytes")
    def test_disc_bps_malformed_deltas(self):
        good = self.good()
        def sealed(body): return body + zlib.crc32(body).to_bytes(4, "little")
        self.expect(self.disc_bps(sealed(b"BPS2" + good[4:-4])), "a BPS1 delta")
        self.expect(self.disc_bps(self.bps(600, [(1, 300, bytes(300)), (0, 300, b"")]), length=600), "at most 256 bytes")
        self.expect(self.disc_bps(self.bps(64, [(1, 4, b"\x4e\x71" * 2), (0, 60, b"")], meta=2)), "no metadata")
        self.expect(self.disc_bps(self.bps(64, [(1, 4, b"\x4e\x71")])), "instruction words")          # a literal run longer than the bytes left
        self.expect(self.disc_bps(self.bps(64, [(0, 66, b"")])), "inside the range")                  # an action past the range
        self.expect(self.disc_bps(sealed(good[:-16] + b"\x01" * 9 + bytes(8))), "malformed number")   # a number that never ends
    def test_disc_bps_length_bounds(self):
        for length in (63, 4098, 0): self.expect(self.disc_bps(self.good(), length=length), "states its length")
    def test_disc_bps_payload_only_under_disc(self):
        root = self.disc_bps(self.good()); [p] = root.rglob("mod.toml")
        p.write_text(p.read_text().replace('kind = "disc-extent-edit"', 'kind = "bps-image"')); self.expect(root, "bps/ holds the bps-image source and nothing else")
    def test_disc_bps_replacement_must_match_the_file(self):
        self.expect(self.disc(payload=self.good(), path="disc/a.bps", length=64), "replacement is inline")
        self.expect(self.disc(replacement="copy"), "replacement is inline")
    def test_disc_bps_project_cap_counts_literals(self):
        delta = self.bps(64, [(1, 64, bytes(64))])
        self.assertEqual(self.errs(self.disc_bps(delta, edits=64)), [])
        self.expect(self.disc_bps(delta, edits=65), "more than 4096")
    def saturn(self, delta=None, length=64, **over):
        over = {"code_cpu": None, "load_address": None, "iso_file": "/GAME.BIN;1", **over}
        return self.disc_bps(self.bps(64, [(0, 3, b""), (1, 5, b"texts"), (0, 56, b"")]) if delta is None else delta, length=length, platform="saturn", **over)
    def test_saturn_data_edit_accepted(self):
        self.assertEqual(self.errs(self.saturn()), [])
        big = self.bps(100000, [(1, 90001, bytes(90001)), (0, 9999, b"")]); self.assertEqual(self.errs(self.saturn(big, length=100000)), [])
    def test_text_directory_holds_plain_text(self):
        root = self.saturn(); d = next(root.rglob("mod.toml")).parent / "text"; d.mkdir(); (d / "a.txt").write_text("1a Hello\n"); self.assertEqual(self.errs(root), [])
        (d / "a.txt").write_text("1a \u3042\n", encoding="utf-8"); self.expect(root, "only plain ASCII")
        (d / "a.txt").unlink(); (d / "font.bin").write_bytes(b"x"); self.expect(root, "only plain ASCII")
    def test_saturn_data_edit_bounds(self):
        big = self.bps(600000, [(1, 600000, bytes(600000))])
        self.assertEqual(self.errs(self.saturn(big, length=600000)), [])
        self.expect(self.saturn(big, length=600000, edits=2), "more than 1048576")
        self.expect(self.saturn(length=4 * 1024 * 1024 + 1), "states its length"); self.expect(self.saturn(length=None), "states its length")
    def test_saturn_data_edit_is_a_delta_without_copies(self):
        for mode in (2, 3): self.expect(self.saturn(self.bps(64, [(mode, 2, b"\x80"), (0, 62, b"")])), "only SourceRead and TargetRead")
        self.expect(self.saturn(self.bps(64, [(0, 64, b"")])), "changes nothing")
        self.expect(self.disc(platform="saturn", code_cpu=None, load_address=None), "is a .bps delta")
    def test_saturn_data_edit_names_no_code_or_original(self):
        self.expect(self.saturn(code_cpu="main"), "code_cpu are not accepted"); self.expect(self.saturn(original="00"), "original are not accepted")
        self.expect(self.saturn(original_sha256=None), "original_sha256"); self.expect(self.saturn(iso_file=None), "iso_file names"); self.expect(self.saturn(start=-1), "non-negative")
    def test_disc_extent_edit_original_bytes_field(self): self.expect(self.disc(original="4e714e71"), "original are not accepted")
    def test_disc_extent_edit_needs_digest(self): self.expect(self.disc(original_sha256=None), "original_sha256")
    def test_disc_extent_edit_odd_payload(self): self.expect(self.disc(payload=b"\x4e\x71\x4e"), "whole number of instruction words")
    def test_disc_extent_edit_per_edit_cap(self):
        self.assertEqual(self.errs(self.disc(payload=b"\x4e\x71" * 32)), [])
        self.expect(self.disc(payload=b"\x4e\x71" * 33), "2 to 64 bytes")
    def test_disc_extent_edit_project_cap(self):
        self.assertEqual(self.errs(self.disc(payload=b"\x4e\x71" * 32, edits=64)), [])
        self.expect(self.disc(payload=b"\x4e\x71" * 32, edits=65), "more than 4096")
    def test_disc_extent_edit_one_directory(self):
        self.expect(self.disc(path="src/a.code"), "disc/ holds the disc-extent-edit sources")
        self.expect(self.disc(path="disc/a.bin"), "disallowed file type")
    def test_disc_directory_holds_nothing_else(self):
        root = self.disc(); d = root / "patches/sega-cd/synthetic/mod-a"; (d / "disc/extra.code").write_bytes(b"\x4e\x71"); self.expect(root, "not a declared source file")
    def test_disc_track_replace_stays_rejected(self): self.expect(self.disc(kind="disc-track-replace"), "is not accepted in a repository project")

    # --- negative: package.json -------------------------------------------------------------------------------------------------
    def test_stray_project_file(self):
        r, d = self.project(); (d / "notes.txt").write_text("x"); self.expect(r, "unexpected entry")
    def test_missing_readme(self):
        r, d = self.project(); (d / "README.md").unlink(); self.expect(r, "missing README.md")
    def test_missing_package_json(self):
        r, d = self.project(); (d / "package.json").unlink(); self.expect(r, "missing package.json")
    def test_missing_source(self):
        r, d = self.project(); shutil.rmtree(d / "source"); self.expect(r, "missing source")
    def test_undeclared_source_file(self):
        r, d = self.project(); (d / "source" / "extra.bin.txt").write_text("x"); self.expect(r, "not a declared package file")
    def test_provider_without_native_package(self):
        rel = copy.deepcopy(GOOD); rel["packages"] = rel["packages"][:1]; r, d = self.project(release=rel)
        (d / "source" / "synthetic-native.bps").unlink(); (d / "source" / "synthetic-native.manifest.json").unlink()
        self.expect(r, "provider.c")
    def test_non_semver(self):
        rel = copy.deepcopy(GOOD); rel["packages"][0]["version"] = "1.0"; self.expect(self.project(release=rel)[0], "not SemVer")
    def test_leading_zero_semver(self):
        rel = copy.deepcopy(GOOD); rel["packages"][0]["version"] = "01.0.0"; self.expect(self.project(release=rel)[0], "not SemVer")
    def test_unsupported_abi(self):
        rel = copy.deepcopy(GOOD); rel["packages"][1]["native_abi"] = 2; self.expect(self.project(release=rel)[0], "supported SDK ABI")
    def test_schema_3_needs_a_mod_project(self):
        rel = copy.deepcopy(GOOD); rel["packages"][0]["schema_version"] = 3; self.expect(self.project(release=rel)[0], "schema 3 needs mod.toml")
    def test_platform_mismatch(self):
        rel = copy.deepcopy(GOOD); rel["platform"] = "game-gear"; self.expect(self.project(release=rel)[0], "differs from directory")
    def test_package_file_name(self):
        rel = copy.deepcopy(GOOD); rel["packages"][0]["package_file"] = "other.segapatch"; self.expect(self.project(release=rel)[0], "package_file must be")
    def test_stray_test_file(self):
        r, d = self.project(); (d / "tests").mkdir(); (d / "tests/blob.bin.dat").write_bytes(b"x"); self.expect(r, "only synthetic")
    def test_invalid_json(self):
        r, d = self.project(); (d / "package.json").write_text("{"); self.expect(r, "not valid JSON")
    def test_mod_package_json_must_name_the_mod(self):
        root = self.tree(); d = self.mod(root); (d / "package.json").write_text(json.dumps({"packages": [{"id": "someone-else", "schema_version": 3}]})); self.expect(root, "differs from mod.toml id")


if __name__ == "__main__":
    unittest.main()
