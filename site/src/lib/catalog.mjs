// Strict reader for catalog/index.json (catalog_format 1 or 2; 2 = 1 plus schema 3 mod entries) and catalog/index-3.json (catalog_format 3 = 2 plus an optional
// `minimum_product_version` and data-only schema 3 entries), and catalog/index-4.json (4 = 3 plus Luau and Saturn entries). Plain ESM so the Astro content collection and the Node tests share it.
// The pages are generated from this data only; a malformed entry throws and therefore fails `astro build`.
// The authoritative format contracts are catalog/schema/catalog-2.schema.json and catalog-3.schema.json (validated in CI by scripts/validate_catalog.py before the build);
// this schema asserts what the pages render, so a page can never show a missing digest or an unpinned source.
import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { z } from 'astro/zod';

const sha256 = z.string().regex(/^[0-9a-f]{64}$/);
const sha1 = z.string().regex(/^[0-9a-f]{40}$/);
const https = z.string().regex(/^https:\/\/\S+$/);
const releaseVersion = z.string().regex(/^(0|[1-9]\d{0,8})\.(0|[1-9]\d{0,8})\.(0|[1-9]\d{0,8})$/);   // plain MAJOR.MINOR.PATCH, as the launcher requires

const common = {
  id: z.string().regex(/^[a-z0-9]+(-[a-z0-9]+)*$/),
  version: z.string().regex(/^\d+\.\d+\.\d+(-[0-9A-Za-z.-]+)?$/),
  name: z.string().min(1),
  platform: z.enum(['genesis', 'master-system', 'game-gear', 'sega-cd', 'saturn']),   // saturn: catalog_format 4 only (checked in parseCatalog)
  game: z.string().min(1),
  game_path: z.string().min(1),
  source_path: z.string().min(1).optional(),   // where the sources were at source_revision.commit; absent on entries published before the per-patch layout (they were under game_path)
  release: z.string().regex(/^v\d+\.\d+\.\d+$/),
  source_identity_kind: z.enum(['cartridge-image-sha256', 'disc-image-identity']),
  bios_requirement: z.enum(['none', 'required', 'optional']),
  executable_code: z.boolean(),
  package_sha256: sha256,
  package_size: z.number().int().positive(),
  package_identity: sha256,
  evidence_tier: z.enum(['synthetic-only', 'maintainer-attested', 'automated']),
  gameplay: z.string().min(1),
  license: z.string().min(1),
  supported_scope: z.string().min(1),
  limitations: z.array(z.string()),
  superseded_by: z.string().optional(),
  minimum_product_version: releaseVersion.optional(),   // catalog_format 3 only (checked in parseCatalog)
  abi_status: z.literal('deprecated').optional(),
  source_revision: z.object({ repository: https, commit: sha1, tag: z.string().optional(), tag_commit: sha1.optional() }).strict(),
  build: z.object({ writer: z.string(), writer_ref: sha1, deterministic: z.boolean() }).strict(),
  asset: z.object({ name: z.string().min(1), url: https }).strict(),
};

/** A schema 1 or 2 package: a BPS delta against one exact image, optionally with native C11 source. */
export const patchEntrySchema = z.object({
  ...common,
  revision: z.string().min(1),
  region: z.string().min(1),
  schema_version: z.union([z.literal(1), z.literal(2)]),
  native_abi: z.number().int().nullish(),
  capabilities: z.array(z.string()).optional(),
  trust: z.enum(['data-only', 'trusted-native-source']),
  source_image_sha256: sha256,
  patched_image_sha256: sha256,
  bps_sha256: sha256,
  native_source_sha256: sha256.nullish(),
}).passthrough();

/** A schema 3 / native ABI 2 mod: source-based, no BPS delta and no patched image. `.strict()` so a fabricated BPS or ROM field fails the build. */
export const modEntrySchema = z.object({
  ...common,
  schema_version: z.literal(3),
  native_abi: z.literal(2),
  capabilities: z.array(z.string().min(1)).min(1),
  trust: z.literal('trusted-native-source'),
  images: z.array(z.object({ label: z.string().min(1), sha256 }).strict()).min(1),
}).strict();

/** A data-only schema 3 package (catalog_format 3 only): no executable code and no native ABI (absent or null, never fabricated); capabilities optional. */
export const dataModEntrySchema = z.object({
  ...common,
  schema_version: z.literal(3),
  native_abi: z.null().optional(),
  capabilities: z.array(z.string().min(1)).optional(),
  trust: z.literal('data-only'),
  executable_code: z.literal(false),
  license: z.enum(['MIT', 'MPL-2.0']),
  images: z.array(z.object({ label: z.string().min(1), sha256 }).strict()).min(1),
}).strict();

/** A Luau package (catalog_format 4 only): its scripts are executable code, and it has no native ABI. */
export const luauModEntrySchema = modEntrySchema.extend({
  native_abi: z.null().optional(),
  trust: z.literal('trusted-luau-source'),
  executable_code: z.literal(true),
  license: z.enum(['MIT', 'MPL-2.0']),
}).strict();

export const isMod = (e) => e.schema_version === 3;
export const isDataMod = (e) => e && typeof e === 'object' && e.schema_version === 3 && e.trust === 'data-only';
export const isLuauMod = (e) => e && typeof e === 'object' && e.schema_version === 3 && e.trust === 'trusted-luau-source';
/** Whether only catalog/index-4.json lists this entry (scripts/build_catalog.py `needs_format_4`). */
export const onlyFormat4 = (e) => isLuauMod(e) || e.platform === 'saturn';
/** Whether catalog/index.json (format 2) omits this entry, so only a reader of a later document sees it (scripts/build_catalog.py `needs_format_3`). */
export const onlyFormat3 = (e) => onlyFormat4(e) || isDataMod(e) || e.minimum_product_version !== undefined;

// One entry shape per package schema; the error names the real problem instead of "no alternative matched".
export const entrySchema = z.unknown().transform((v, ctx) => {
  const r = (isDataMod(v) ? dataModEntrySchema : isLuauMod(v) ? luauModEntrySchema : v && typeof v === 'object' && v.schema_version === 3 ? modEntrySchema : patchEntrySchema).safeParse(v);
  if (r.success) return r.data;
  for (const i of r.error.issues) ctx.addIssue({ code: 'custom', message: i.message, path: i.path });
  return z.NEVER;
});

export const catalogSchema = z.object({ catalog_format: z.union([z.literal(1), z.literal(2), z.literal(3), z.literal(4)]), packages: z.array(entrySchema) }).strict();

/** Parse and validate; duplicates of (id, version) are refused. Returns the entries sorted by game, id, version. `format`: the only catalog_format accepted (optional). */
export function parseCatalog(text, where = 'catalog', format = undefined) {
  const r = catalogSchema.safeParse(JSON.parse(text));
  if (!r.success) {
    const msg = r.error.issues.map((i) => `${i.path.join('.')}: ${i.message}`).join('; ');
    throw new Error(`${where}: malformed catalog: ${msg}`);
  }
  if (format !== undefined && r.data.catalog_format !== format) throw new Error(`${where}: malformed catalog: catalog_format ${r.data.catalog_format} where ${format} is required`);
  if (r.data.catalog_format < 3) {
    // A format 1/2 reader (every released launcher) refuses these, so the legacy document never carries them: they are listed only in catalog/index-3.json.
    const late = r.data.packages.filter((p) => p.minimum_product_version !== undefined || isDataMod(p)).map(ref);
    if (late.length) throw new Error(`${where}: malformed catalog: ${late.join(', ')}: minimum_product_version and data-only schema 3 entries need catalog_format 3`);
  }
  if (r.data.catalog_format < 4) {
    const late = r.data.packages.filter(onlyFormat4).map(ref);
    if (late.length) throw new Error(`${where}: malformed catalog: ${late.join(', ')}: Luau and Saturn entries need catalog_format 4`);
  }
  const seen = new Set();
  for (const p of r.data.packages) {
    const k = `${p.id}@${p.version}`;
    if (seen.has(k)) throw new Error(`${where}: duplicate catalog entry ${k}`);
    seen.add(k);
  }
  const bad = supersessionErrors(r.data.packages);
  if (bad.length) throw new Error(`${where}: malformed catalog: ${bad.join('; ')}`);
  // `abi_status` is derived here, never stored: the launcher reads catalog/index.json and refuses an unknown field (product ADR 0333). A native ABI 1 package is deprecated but supported (docs/abi1-retention.md).
  const withStatus = r.data.packages.map((p) => (p.native_abi === 1 ? { ...p, abi_status: 'deprecated' } : p));
  return withStatus.sort((a, b) => (a.platform + a.game + a.id + a.version).localeCompare(b.platform + b.game + b.id + b.version));
}

const presentationSchema = z.object({
  title: z.string().min(1), summary: z.string().min(1),
  screenshot: z.object({ url: https, sha256, size: z.number().int().positive() }).strict().optional(),
  group: z.string().optional(), choice: z.string().optional(), example: z.boolean().optional(),
  images: z.array(z.object({ sha256, name: z.string().min(1), size: z.number().int().positive().optional() }).strict()).min(1),
}).strict();

/** A catalog_format 4 document: its entries (validated without their `presentation`), and each `presentation` by `<id>@<version>`. */
export function parseCatalog4(text, where = 'catalog') {
  const doc = JSON.parse(text), out = new Map();
  if (doc.catalog_format !== 4) throw new Error(`${where}: malformed catalog: catalog_format ${doc.catalog_format} where 4 is required`);
  const packages = doc.packages.map(({ presentation, ...entry }) => {
    if (presentation) out.set(ref(entry), presentationSchema.parse(presentation));
    return entry;
  });
  return { entries: parseCatalog(JSON.stringify({ catalog_format: 4, packages }), where, 4), presentation: out };
}
export const parsePresentation = (text, where = 'catalog') => parseCatalog4(text, where).presentation;

export const ref = (e) => `${e.id}@${e.version}`;
const imagesOf = (e) => (isMod(e) ? e.images.map((i) => i.sha256) : [e.source_image_sha256]);
const compareVersions = (a, b) => { const [x, y] = [a, b].map((v) => v.match(/^(\d+)\.(\d+)\.(\d+)/).slice(1).map(Number)); return (x[0] - y[0]) || (x[1] - y[1]) || (x[2] - y[2]); };

/** Why any `superseded_by` of these entries cannot be trusted to hide its predecessor (the same rules as scripts/validate_catalog.py `supersession_errors`). */
export function supersessionErrors(entries) {
  const by = new Map(entries.map((e) => [ref(e), e]));
  const errs = [];
  for (const e of entries) {
    if (!e.superseded_by) continue;
    const n = ref(e), next = by.get(e.superseded_by);
    if (e.superseded_by === n) { errs.push(`${n}: supersedes itself`); continue; }
    if (!next) { errs.push(`${n}: superseded_by ${e.superseded_by} is not in this catalog`); continue; }
    if (next.id === e.id && compareVersions(next.version, e.version) <= 0) errs.push(`${n}: superseded_by must name a higher version`);
    if (next.platform !== e.platform || next.game_path !== e.game_path) errs.push(`${n}: successor ${ref(next)} is for another platform or game directory`);
    const covered = new Set(imagesOf(next));
    if (!imagesOf(e).every((d) => covered.has(d))) errs.push(`${n}: successor ${ref(next)} does not target every image of the package it replaces`);
    const seen = new Set([n]);   // bounded by the number of entries: every step adds a new one
    for (let cur = next; cur; cur = by.get(cur.superseded_by)) {
      if (seen.has(ref(cur))) { errs.push(`${n}: supersession cycle`); break; }
      seen.add(ref(cur));
    }
  }
  return errs;
}

/**
 * The current-package browsing view: the published entries that have no published successor, in the order given. The explicit `superseded_by` pointer is the ONLY
 * signal (never versions across ids, game titles or deprecation). A chain A -> B -> C therefore leaves only C. Throws on invalid supersession metadata.
 * `entries` must be the whole published catalog.
 */
export function currentPackages(entries) {
  const bad = supersessionErrors(entries);
  if (bad.length) throw new Error(`invalid supersession: ${bad.join('; ')}`);
  return entries.filter((e) => !e.superseded_by);
}

export const slug = (e) => `${e.id}/${e.version}`;
export const shortSha = (s) => s.slice(0, 12);
export const kib = (n) => (n < 1024 ? `${n} B` : `${(n / 1024).toFixed(1)} KiB`);

// The one place the catalog locations are decided (the environment variables are only for the fixture tests). The content collection and the HTML pages are
// generated from the format 4 document, which lists every published package (loadPublished); /catalog/index.json serves the format 2 document unchanged for older launchers.
// Astro (and its bundled endpoints) always run with the site/ directory as cwd, so the repository root is its parent.
export const REPO_ROOT = resolve(process.cwd(), '..');
export const CATALOG_PATH = process.env.CATALOG_PATH ?? resolve(REPO_ROOT, 'catalog/index.json');
// The format-3 document, served unchanged at <site>/catalog/index-3.json.
export const CATALOG3_PATH = process.env.CATALOG3_PATH ?? resolve(REPO_ROOT, 'catalog/index-3.json');
// The format-4 document: format 3 plus how each package is presented (title, summary, screenshot, readable image names).
export const CATALOG4_PATH = process.env.CATALOG4_PATH ?? resolve(REPO_ROOT, 'catalog/index-4.json');
/** Every published package, for the pages. */
export const loadPublished = () => parseCatalog4(readFileSync(CATALOG4_PATH, 'utf8'), CATALOG4_PATH).entries;
export const SCREENSHOT_DIR = resolve(REPO_ROOT, 'catalog/screenshots');
export const SCHEMA_DIR = resolve(REPO_ROOT, 'catalog/schema');
