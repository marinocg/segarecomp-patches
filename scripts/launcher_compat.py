"""The publisher's half of the catalog compatibility rule (product ADR 0333): `catalog/index.json` must be accepted by the oldest launcher this repository supports,
and `catalog/index-3.json` (catalog_format 3, product ADR 0351) by the first launcher that reads format 3.

The launcher refuses the WHOLE document for one unknown field or one value beyond its limits, and keeps its saved copy. So a new field, a wider limit or a changed meaning takes a new
`catalog_format`, unless the supported launcher already accepts it. This module mirrors that launcher's reader (product `apps/segarecomp-launcher/catalog_client.cpp` and `json_lite.cpp`)
at SUPPORTED_LAUNCHER_REF. The first tagged product release with the online catalog is v0.10.0 (its parser files are identical to the ones at that revision), but the oldest supported launcher stays that `main` revision: the window changes only by an explicit decision.

It is a mirror, not the launcher. Two revisions are recorded, and they mean different things:

* SUPPORTED_LAUNCHER_REF is the **oldest** launcher this repository supports. It changes only by an explicit decision about the compatibility window, never because the documentation pin moved.
* PARSER_VERIFIED_AT_REF is the product revision at which the rules below were last verified equivalent to the parser. It moves with `scripts/PRODUCT_REF` (a test requires them to match), and moving it means re-reading the parser files first.

Format 3 is mirrored separately (`check3` / `errors3`), from FORMAT_3_PARSER_REF: the product revision that introduced it (ADR 0351). Its rules are the format-2 rules plus
an optional `minimum_product_version` (plain MAJOR.MINOR.PATCH, numeric parts of at most 9 digits without leading zeros, at most 32 bytes) and data-only schema 3 entries
(trust `data-only`, `executable_code` false, `native_abi` absent or null, `capabilities` absent or a possibly empty list). A format 1/2 document is read exactly as before.

Standard library only; no network.
"""
import json
import re

SUPPORTED_LAUNCHER_REF = "3daa429d9b8abb8336df382ab677917e8a48dec0"   # the first product revision with the online catalog
PARSER_VERIFIED_AT_REF = "073138ad04a28c0508c631dcd1a3fc053d8e6497"   # re-read at 073138ad (SEG-147-T013 merge): catalog_client.cpp/.hpp and json_lite.cpp/.hpp are byte-identical to 06bd8fa1; at 06bd8fa1 (SEG-153-T085): catalog_client.cpp/.hpp and json_lite.cpp/.hpp are byte-identical to v0.12.0 = de311e8; at v0.12.0: the format 1/2 rules are those at SUPPORTED_LAUNCHER_REF (ADR 0351 added format 3 without changing them, see check3); since FORMAT_3_PARSER_REF only SEG-153-T071 changed file handling (no parsing rule)
READABLE_FORMATS = (1, 2)
# The product revision whose launcher parser the format-3 rules mirror (catalog_client.cpp/.hpp of ADR 0351; json_lite.cpp unchanged): the merge commit of product PR #289
# (SEG-153-T065), whose parser files are identical to its reviewed implementation commit 48dbc3e. Moving it means re-reading the parser files first.
FORMAT_3_PARSER_REF = "8d45c00ac9f6a97ca71eb46d2c35dfbd402183da"
READABLE_FORMATS_3 = (1, 2, 3)
REPOSITORY = "https://github.com/marinocg/segarecomp-patches"
MAX_BYTES, MAX_ENTRIES, MAX_TEXT_BYTES, MAX_LIST_ITEMS, MAX_DEPTH = 1 << 20, 512, 4096, 64, 24
MAX_PACKAGE_BYTES = 32 << 20   # what the launcher can install; a larger package is listed as unsupported, which this repository never publishes

COMMON = {"id", "version", "name", "schema_version", "native_abi", "capabilities", "trust", "executable_code", "package_sha256", "package_size", "package_identity", "license", "evidence_tier",
          "gameplay", "supported_scope", "limitations", "superseded_by", "asset", "platform", "source_identity_kind", "bios_requirement", "game", "game_path", "release", "source_revision",
          "build", "source_path"}
LEGACY_ONLY = {"revision", "region", "source_image_sha256", "patched_image_sha256", "bps_sha256", "native_source_sha256", "default_widescreen", "default_side_style", "widescreen_width_max",
               "license_declared_in_package"}
FORMAT_3_FIELDS = {"minimum_product_version"}
SLUG = re.compile(r"[a-z0-9]+(-[a-z0-9]+)*")
NUMBER = r"(0|[1-9][0-9]{0,8})"
CORE = NUMBER + r"\." + NUMBER + r"\." + NUMBER
MAX_RELEASE_VERSION_BYTES = 32


class Refused(Exception):
    pass


def _pairs(pairs):
    out = {}
    for key, value in pairs:
        if key in out:
            raise Refused("duplicate member name")
        out[key] = value
    return out


def _depth(value, level=0):
    if level > MAX_DEPTH:
        raise Refused("nesting too deep")
    for item in value.values() if isinstance(value, dict) else value if isinstance(value, list) else ():
        _depth(item, level + 1)


def _text(value, field):
    bad = not isinstance(value, str) or not value
    if not bad:
        try:
            bad = len(value.encode("utf-8")) > MAX_TEXT_BYTES
        except UnicodeEncodeError:   # a lone surrogate
            bad = True
    if bad or any(ord(c) < 0x20 or 0x7F <= ord(c) <= 0x9F or 0x202A <= ord(c) <= 0x202E or 0x2066 <= ord(c) <= 0x2069 for c in value):
        raise Refused(f"field '{field}' is not a bounded plain text")
    return value


class _Entry:
    def __init__(self, obj, allowed=None, what="entry"):
        if not isinstance(obj, dict):
            raise Refused(f"{what} is not an object")
        if allowed is not None:
            for key in obj:
                if key not in allowed:
                    raise Refused(f"unknown field '{key[:64]}'")
        self.obj = obj

    def need(self, key):
        if key not in self.obj:
            raise Refused(f"missing field '{key}'")
        return self.obj[key]

    def text(self, key):
        return _text(self.need(key), key)

    def one_of(self, key, *values):
        value = self.text(key)
        if value not in values:
            raise Refused(f"field '{key}' has an unknown value")
        return value

    def hex(self, key, length=64):
        value = self.text(key)
        if not re.fullmatch("[0-9a-f]{%d}" % length, value):
            raise Refused(f"field '{key}' is not a {length}-digit lower-case hex value")
        return value

    def integer(self, key, low, high):
        value = self.need(key)
        if type(value) is not int or not low <= value <= high:
            raise Refused(f"field '{key}' is not an integer in range")
        return value

    def boolean(self, key):
        value = self.need(key)
        if type(value) is not bool:
            raise Refused(f"field '{key}' is not a boolean")
        return value

    def texts(self, key):
        value = self.need(key)
        if not isinstance(value, list) or len(value) > MAX_LIST_ITEMS:
            raise Refused(f"field '{key}' is not a bounded list")
        return [_text(item, key) for item in value]


def _entry(obj, catalog_format):
    first = _Entry(obj)
    schema = first.integer("schema_version", 1, 3)
    mod = schema == 3
    if mod and catalog_format == 1:
        raise Refused("catalog_format 1 has no schema 3 entries")
    e = _Entry(obj, COMMON | ({"images"} if mod else LEGACY_ONLY) | (FORMAT_3_FIELDS if catalog_format >= 3 else set()))
    identifier, version = e.text("id"), e.text("version")
    for key in ("name", "game", "game_path", "gameplay", "supported_scope"):
        e.text(key)
    e.one_of("platform", "genesis", "master-system", "game-gear", "sega-cd")
    e.one_of("source_identity_kind", "cartridge-image-sha256", "disc-image-identity")
    e.one_of("bios_requirement", "none", "required", "optional")
    release = e.text("release")
    trust = e.one_of("trust", "data-only", "trusted-native-source")
    executable = e.boolean("executable_code")
    digest = e.hex("package_sha256")
    if e.integer("package_size", 1, 1 << 40) > MAX_PACKAGE_BYTES:
        raise Refused("the package is larger than the supported launcher installs")
    e.hex("package_identity")
    licence = e.one_of("license", "MIT", "MPL-2.0") if mod else e.one_of("license", "MIT", "MPL-2.0", "not applicable (data-only BPS)")
    e.one_of("evidence_tier", "synthetic-only", "maintainer-attested", "automated")
    e.texts("limitations")
    capabilities = e.texts("capabilities") if "capabilities" in obj else []
    native_abi = e.integer("native_abi", 1, 2) if obj.get("native_abi") is not None else 0
    superseded = e.text("superseded_by") if "superseded_by" in obj else ""
    minimum = e.text("minimum_product_version") if "minimum_product_version" in obj else None
    if "source_path" in obj or mod:
        e.text("source_path")
    if mod:
        images = e.need("images")
        if not isinstance(images, list) or not images or len(images) > MAX_LIST_ITEMS:
            raise Refused("'images' is not a bounded non-empty list")
        seen = set()
        for item in images:
            image = _Entry(item, {"label", "sha256"}, "an image")
            image.text("label")
            if image.hex("sha256") in seen:
                raise Refused("duplicate image digest")
            seen.add(item["sha256"])
    else:
        e.text("revision"), e.text("region"), e.hex("source_image_sha256"), e.hex("patched_image_sha256"), e.hex("bps_sha256")
        if obj.get("native_source_sha256") is not None:
            e.hex("native_source_sha256")
        for key in ("default_widescreen", "default_side_style"):
            if key in obj:
                e.text(key)
        if "widescreen_width_max" in obj:
            e.integer("widescreen_width_max", 0, 1000000)
        if "license_declared_in_package" in obj:
            e.boolean("license_declared_in_package")
    source = _Entry(e.need("source_revision"), {"repository", "commit", "tag", "tag_commit"}, "'source_revision'")
    repository = source.text("repository")
    source.hex("commit", 40)
    if "tag" in source.obj:
        source.text("tag")
    if "tag_commit" in source.obj:
        source.hex("tag_commit", 40)
    build = _Entry(e.need("build"), {"writer", "writer_ref", "deterministic"}, "'build'")
    build.text("writer"), build.hex("writer_ref", 40), build.boolean("deterministic")
    asset = _Entry(e.need("asset"), {"name", "url"}, "'asset'")
    asset_name, url = asset.text("name"), asset.text("url")
    if len(identifier) > 128 or not SLUG.fullmatch(identifier):
        raise Refused("'id' is not a package id")
    if len(version) > 64 or not re.fullmatch(CORE + r"(-(?!\.)(?!.*\.\.)[0-9A-Za-z.-]*[0-9A-Za-z-])?", version):
        raise Refused("'version' is not a version")
    if minimum is not None and (len(minimum) > MAX_RELEASE_VERSION_BYTES or not re.fullmatch(CORE, minimum)):
        raise Refused("'minimum_product_version' is not a plain release version (MAJOR.MINOR.PATCH)")
    if not re.fullmatch("v" + CORE, release):
        raise Refused("'release' is not a release tag")
    if repository != REPOSITORY:
        raise Refused("the entry names another repository than the official one")
    if asset_name != identifier + ".segapatch":
        raise Refused("the asset name is not '<id>.segapatch'")
    if url != f"{repository}/releases/download/{release}/{asset_name}":
        raise Refused("the asset URL is not the pinned release URL")
    native = trust == "trusted-native-source"
    if mod:
        data_only = catalog_format >= 3 and trust == "data-only" and not executable and native_abi == 0
        if not data_only and not (native and executable and native_abi == 2 and capabilities):
            raise Refused("a schema 3 entry is either trusted native source with native ABI 2 and its capabilities, or data-only without executable code or a native ABI"
                          if catalog_format >= 3 else "a schema 3 entry is trusted native source with native ABI 2 and its capabilities")
    else:
        if native != (schema == 2) or native != executable:
            raise Refused("trust, schema_version and executable_code disagree")
        if native != (native_abi != 0):
            raise Refused("native_abi disagrees with the trust class")
        if native and licence not in ("MIT", "MPL-2.0"):
            raise Refused("a native package needs an MIT or MPL-2.0 license")
    return identifier, version, digest, superseded


def _precedence(version):
    core, _, pre = version.partition("-")
    parts = [(0, int(p), "") if p.isdigit() else (1, 0, p) for p in pre.split(".")] if pre else []
    return [int(p) for p in core.split(".")], (0, parts) if pre else (1, [])


def check(raw, readable=READABLE_FORMATS):
    """Raises Refused with the first reason the supported launcher would refuse the document `raw` (bytes). `readable` = the formats that launcher reads."""
    if len(raw) > MAX_BYTES:
        raise Refused("the document is too large")
    try:
        document = json.loads(raw.decode("utf-8"), object_pairs_hook=_pairs, parse_constant=lambda name: (_ for _ in ()).throw(Refused("not JSON: " + name)))
    except (UnicodeDecodeError, ValueError, RecursionError) as error:
        raise Refused(f"it is not well-formed JSON ({error})") from None
    _depth(document)
    if not isinstance(document, dict) or len(document) != 2:
        raise Refused("it is not a catalog document")
    catalog_format = document.get("catalog_format")
    if type(catalog_format) is not int:
        raise Refused("it has no catalog_format")
    if catalog_format not in readable:
        raise Refused("its format is newer than the supported launcher reads")
    packages = document.get("packages")
    if not isinstance(packages, list) or len(packages) > MAX_ENTRIES:
        raise Refused("its package list is missing or too long")
    entries, versions, digests = {}, set(), set()
    for number, obj in enumerate(packages, 1):
        try:
            identifier, version, digest, superseded = _entry(obj, catalog_format)
        except Refused as error:
            raise Refused(f"entry {number}: {error}") from None
        key = f"{identifier}@{version}"
        if key in versions:
            raise Refused("a version is listed twice")
        if digest in digests:
            raise Refused("two entries share one package digest")
        versions.add(key), digests.add(digest)
        entries[key] = (identifier, version, superseded)
    for key, (identifier, version, superseded) in entries.items():
        current, hops = key, 0
        while entries[current][2]:
            following = entries[current][2]
            if following not in entries or following == current or hops > len(entries) or (entries[following][0] == entries[current][0] and _precedence(entries[following][1]) <= _precedence(entries[current][1])):
                raise Refused("a supersession pointer is invalid")
            current, hops = following, hops + 1


def check3(raw):
    """Raises Refused with the first reason the first format-3 launcher (FORMAT_3_PARSER_REF) would refuse the document `raw` (bytes)."""
    check(raw, READABLE_FORMATS_3)


def errors(raw):
    try:
        check(raw)
    except Refused as error:
        return [f"the supported launcher (product {SUPPORTED_LAUNCHER_REF[:7]}) would refuse the catalog: {error}"]
    return []


def errors3(raw):
    try:
        check3(raw)
    except Refused as error:
        return [f"the format-3 launcher (product {FORMAT_3_PARSER_REF[:7]}) would refuse the catalog: {error}"]
    return []
