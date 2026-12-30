// Catalog page tests against the synthetic example catalog (no commercial data, no network):
//  1. the strict reader accepts the example and rejects malformed entries;
//  2. two independent builds of the example produce byte-identical catalog pages (deterministic);
//  3. every generated page shows the package SHA-256 and the exact source revision;
//  4. a malformed catalog fails `astro build` (non-zero exit), so it can never be deployed;
//  5. the current-package view (scenarios A-F) on the published catalog and on SYNTHETIC successors added to a copy of it (nothing here is a real publication);
//  6. the catalog_format 3 document (catalog/index-3.json) is read strictly, served byte for byte, and lists every format-2 entry unchanged;
//  7. the pages are generated from the format 4 document: data-only and minimum-version packages are listed with their pages, downloads and requirement;
//  8. Luau and Saturn entries (catalog_format 4 only) are read strictly and get a page that says what they are.
import { execFileSync, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { mkdtempSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { currentPackages, onlyFormat3, onlyFormat4, parseCatalog, parseCatalog4, ref } from '../src/lib/catalog.mjs';

const site = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const example = path.resolve(site, '../catalog/examples/valid-catalog.json');
const example3 = path.resolve(site, '../catalog/examples/valid-catalog-3.json');
const doc3 = JSON.parse(readFileSync(example3, 'utf8'));
const doc = JSON.parse(readFileSync(example, 'utf8'));
let failed = 0;
const check = (ok, msg) => { console.log(`${ok ? 'ok  ' : 'FAIL'} ${msg}`); if (!ok) failed++; };
const clone = () => structuredClone(doc);
const rejects = (mutate) => { const d = clone(); mutate(d); try { parseCatalog(JSON.stringify(d)); return false; } catch { return true; } };

check(parseCatalog(JSON.stringify(doc)).length === 3, 'reader accepts the example catalog (two BPS packages and one schema 3 mod)');
check(parseCatalog(readFileSync(path.resolve(site, '../catalog/examples/valid-catalog-1.json'), 'utf8')).length === 2, 'reader still accepts a catalog_format 1 document');
check(rejects((d) => delete d.packages[0].package_sha256), 'reader rejects a missing SHA-256');
check(rejects((d) => { d.packages[0].source_revision.commit = 'abc'; }), 'reader rejects an unpinned source revision');
check(rejects((d) => { d.packages[0].asset.url = 'http://example.com/x'; }), 'reader rejects a non-HTTPS asset URL');
check(rejects((d) => { d.packages[1] = d.packages[0]; }), 'reader rejects a duplicate (id, version)');
check(rejects((d) => { d.catalog_format = 5; }), 'reader rejects an unknown catalog_format');
const MODI = 2;
check(rejects((d) => { d.packages[MODI].bps_sha256 = 'a'.repeat(64); }), 'reader rejects a fabricated BPS digest on a schema 3 mod');
check(rejects((d) => { d.packages[MODI].patched_image_sha256 = 'a'.repeat(64); }), 'reader rejects a fabricated patched-image digest on a schema 3 mod');
check(rejects((d) => { d.packages[MODI].native_abi = 1; }), 'reader rejects a schema 3 mod with the wrong ABI');
check(rejects((d) => { d.packages[MODI].capabilities = []; }), 'reader rejects a schema 3 mod without capabilities');
check(rejects((d) => { delete d.packages[MODI].images; }), 'reader rejects a schema 3 mod without its target images');

// catalog_format 3 (docs/catalog-format.md): format 2 plus `minimum_product_version` and data-only schema 3 entries; neither may appear in a format 1/2 document.
const rejects3 = (mutate) => { const d = structuredClone(doc3); mutate(d); try { parseCatalog(JSON.stringify(d), 'catalog', 3); return false; } catch { return true; } };
const DATA = doc3.packages.findIndex((p) => p.trust === 'data-only' && p.schema_version === 3), LATE = doc3.packages.findIndex((p) => p.minimum_product_version && p.trust !== 'data-only');
check(parseCatalog(JSON.stringify(doc3), 'catalog', 3).length === doc.packages.length + 2, 'reader accepts the format 3 example (the format 2 entries, one minimum_product_version entry and one data-only schema 3 entry)');
check(JSON.stringify(doc3.packages.slice(0, doc.packages.length)) === JSON.stringify(doc.packages), 'the format 3 example lists every format 2 entry unchanged');
check(rejects((d) => { d.packages[MODI].minimum_product_version = '0.11.0'; }), 'reader rejects minimum_product_version in a format 2 document');
check(rejects((d) => { d.packages.push(structuredClone(doc3.packages[DATA])); }), 'reader rejects a data-only schema 3 entry in a format 2 document');
check(rejects3((d) => { d.catalog_format = 2; }), 'the format 3 endpoint refuses a document of another format');
for (const bad of ['v0.11.0', '0.11', '0.11.0-rc.1', '0.11.0+build', '01.0.0', '>=0.11.0', '1234567890.0.0', ''])
  check(rejects3((d) => { d.packages[LATE].minimum_product_version = bad; }), `reader rejects minimum_product_version ${JSON.stringify(bad)}`);
check(rejects3((d) => { d.packages[DATA].native_abi = 2; }), 'reader rejects a data-only schema 3 entry with a native ABI');
check(rejects3((d) => { d.packages[DATA].executable_code = true; }), 'reader rejects a data-only schema 3 entry with executable code');
check(rejects3((d) => { d.packages[DATA].license = 'not applicable (data-only BPS)'; }), 'reader rejects a data-only schema 3 entry without an MIT or MPL-2.0 license');
check(!rejects3((d) => { d.packages[DATA].native_abi = null; d.packages[DATA].capabilities = []; }), 'reader accepts a data-only schema 3 entry with a null native ABI and empty capabilities');

// catalog_format 4: format 3 plus `presentation`, Luau packages and Saturn packages. SYNTHETIC entry.
const luau = { ...structuredClone(doc3.packages[MODI]), id: 'synthetic-luau-mod', version: '1.0.0', platform: 'saturn', game: 'Synthetic Saturn Example', game_path: 'patches/saturn/synthetic-example', source_path: 'patches/saturn/synthetic-example/hud', source_identity_kind: 'disc-image-identity', bios_requirement: 'required', trust: 'trusted-luau-source',
  capabilities: ['drawing.edit', 'drawing.read'], images: [{ label: 'disc', sha256: '7'.repeat(64) }], package_sha256: '8'.repeat(64), package_identity: '9'.repeat(64) };
delete luau.native_abi; delete luau.superseded_by;
luau.asset = { name: 'synthetic-luau-mod.segapatch', url: luau.asset.url.replace(/[^/]+$/, 'synthetic-luau-mod.segapatch') };
const doc4 = { catalog_format: 4, packages: [...doc3.packages, luau] };
const rejects4 = (mutate) => { const d = structuredClone(doc4); mutate(d.packages.at(-1), d); try { parseCatalog4(JSON.stringify(d)); return false; } catch { return true; } };
check(!rejects4(() => {}) && onlyFormat4(luau) && onlyFormat3(luau), 'reader accepts a Luau package of a Saturn disc in format 4');
check(rejects4((e, d) => { d.catalog_format = 3; }), 'the format 4 endpoint refuses a document of another format');
check(rejects3((d) => { d.packages.push(structuredClone(luau)); }), 'reader rejects a Luau entry in a format 3 document');
check(rejects3((d) => { d.packages[MODI].platform = 'saturn'; }), 'reader rejects a Saturn entry in a format 3 document');
check(rejects4((e) => { e.native_abi = 2; }), 'reader rejects a Luau entry with a native ABI');
check(rejects4((e) => { e.executable_code = false; }), 'reader rejects a Luau entry that claims to carry no code');
check(rejects4((e) => { e.capabilities = []; }), 'reader rejects a Luau entry without capabilities');

const tmp = mkdtempSync(path.join(tmpdir(), 'catalog-test-'));
const tree = (dir) => readdirSync(dir, { recursive: true }).filter((f) => statSync(path.join(dir, f)).isFile()).sort();
const digest = (dir) => createHash('sha256').update(tree(dir).map((f) => f + '\0' + createHash('sha256').update(readFileSync(path.join(dir, f))).digest('hex')).join('\n')).digest('hex');
// The pages come from the format 4 document. A fixture's is its format 3 one, with the live presentation of the packages it still has.
const livePresentation = new Map(JSON.parse(readFileSync(path.resolve(site, '../catalog/index-4.json'), 'utf8')).packages.map((p) => [ref(p), p.presentation]));
const build = (out, catalog, catalog3 = example3, extra = []) => {
  const catalog4 = `${out}-4.json`;
  let text = readFileSync(catalog3, 'utf8');
  try { text = JSON.stringify({ catalog_format: 4, packages: [...JSON.parse(text).packages.map((p) => (livePresentation.get(ref(p)) ? { ...p, presentation: livePresentation.get(ref(p)) } : p)), ...extra] }); } catch { /* a malformed fixture is passed on as it is */ }
  writeFileSync(catalog4, text);
  return spawnSync('npx', ['astro', 'build', '--outDir', out], { cwd: site, env: { ...process.env, CATALOG_PATH: catalog, CATALOG3_PATH: catalog3, CATALOG4_PATH: catalog4 }, encoding: 'utf8' });
};
try {
  const a = path.join(tmp, 'a'), b = path.join(tmp, 'b');
  const ra = build(a, example, example3, [luau]), rb = build(b, example, example3, [luau]);
  check(ra.status === 0 && rb.status === 0, 'example catalog builds');
  if (ra.status === 0 && rb.status === 0) {
    check(digest(path.join(a, 'catalog')) === digest(path.join(b, 'catalog')), 'catalog pages are byte-identical across two builds');
    for (const p of doc3.packages) {
      const html = readFileSync(path.join(a, 'catalog', p.id, p.version, 'index.html'), 'utf8');
      check(html.includes(p.package_sha256) && html.includes(p.source_revision.commit), `${p.id}@${p.version} page shows SHA-256 and exact source commit`);
      const buttons = [...html.matchAll(/<a [^>]*class="[^"]*download-button[^"]*"[^>]*>/g)].map((m) => m[0]);
      check(buttons.length >= 2 && buttons.every((b) => b.includes(`href="${p.asset.url}"`) && b.includes('data-patch-download') && b.includes(`data-patch-id="${p.id}"`) && b.includes(`data-patch-version="${p.version}"`)), `${p.id}@${p.version} page has prominent download buttons that link to the release asset and carry the event data`);
      if (p.schema_version === 3) {
        check(p.images.every((i) => html.includes(i.sha256)) && (p.capabilities ?? []).every((c) => html.includes(c)), `${p.id}@${p.version} page lists the target images and capabilities`);
        if (p.trust === 'data-only') check(html.includes('data-only schema 3 mod package') && html.includes('no native code and no script') && !html.includes('native ABI 2') && !html.includes('Trusted native source') && !html.includes('a BPS delta and a manifest'), `${p.id}@${p.version} page describes a data-only mod truthfully`);
        check(!/BPS SHA-256|Patched image SHA-256|Source image SHA-256|Native source SHA-256/.test(html), `${p.id}@${p.version} page shows no fictitious BPS or patched-image fields`);
        check(html.includes(`${p.source_path}`) , `${p.id}@${p.version} page links its source directory`);
      } else check(html.includes('BPS SHA-256') && html.includes(p.patched_image_sha256), `${p.id}@${p.version} legacy page still shows the BPS and patched-image digests`);
      check(p.minimum_product_version ? html.includes(`Requires Segarecomp ${p.minimum_product_version} or newer.`) : !html.includes('Requires Segarecomp'), `${p.id}@${p.version} page shows a minimum product version exactly when the entry declares one`);
    }
    const scripted = readFileSync(path.join(a, 'catalog', luau.id, luau.version, 'index.html'), 'utf8');
    check(scripted.includes(luau.package_sha256) && scripted.includes('Trusted Luau source') && scripted.includes('mod package with Luau scripts') && scripted.includes('catalog/index-4.json') && !scripted.includes('native ABI 2')
      && !scripted.includes('no script'), 'the page of a Luau package says that it carries scripts and where it is listed');
    // The public machine-readable catalog is the validated input, byte for byte, and the schemas are served at their `$id` URLs.
    check(readFileSync(path.join(a, 'catalog', 'index.json'), 'utf8') === readFileSync(example, 'utf8'), 'public /catalog/index.json equals the validated catalog');
    check(readFileSync(path.join(a, 'catalog', 'index-3.json'), 'utf8') === readFileSync(example3, 'utf8'), 'public /catalog/index-3.json equals the validated format 3 catalog');
    for (const n of ['catalog-1', 'catalog-2', 'catalog-3', 'catalog-4', 'release-1', 'release-2', 'package-1']) {
      const s = JSON.parse(readFileSync(path.join(a, 'schema', `${n}.schema.json`), 'utf8'));
      check(s.$id.endsWith(`/schema/${n}.schema.json`), `schema ${n} is served at its $id`);
    }
    const idx = readFileSync(path.join(a, 'catalog', 'index.html'), 'utf8');
    check(doc3.packages.every((p) => idx.includes(`/catalog/${p.id}/${p.version}/`)), 'index links every package of the format 3 catalog (current in the list, superseded in the collapsed history)');
    check((idx.match(/<a [^>]*data-patch-download/g) ?? []).length === currentPackages(parseCatalog(JSON.stringify(doc3))).length + 1, 'the catalog list has one download button per current package');
    execFileSync('python3', [path.resolve(site, '../scripts/check_site_a11y.py'), a, '--only', 'catalog/']);
    check(true, 'catalog pages pass the accessibility checks');
    try { execFileSync('python3', [path.resolve(site, '../scripts/check_site_seo.py'), a], { stdio: 'pipe' }); check(true, 'fixture site passes the SEO, JSON-LD, sitemap, robots and public-catalog checks'); }
    catch (e) { check(false, `fixture site SEO checks: ${e.stderr}`); }
  }
  // ---- current-package view -------------------------------------------------------------------------------------------------------------
  // The file carries no `abi_status` (the launcher refuses unknown fields); the site's reader derives it, so the live view goes through the reader.
  const liveText = readFileSync(path.resolve(site, '../catalog/index.json'), 'utf8');
  const live2 = JSON.parse(liveText);
  // The live format 3 document: valid, and every live format 2 entry appears in it unchanged (docs/catalog-format.md). The one difference allowed is a
  // `superseded_by` that index.json leaves out because it names an entry only format 3 can list.
  const live3Path = path.resolve(site, '../catalog/index-3.json'), live3 = JSON.parse(readFileSync(live3Path, 'utf8'));
  check(parseCatalog(readFileSync(live3Path, 'utf8'), live3Path, 3).length === live3.packages.length, 'the published catalog/index-3.json is a valid format 3 document');
  const omitted3 = new Set(live3.packages.filter(onlyFormat3).map(ref));
  const byRef3 = new Map(live3.packages.map((p) => { const { superseded_by, ...rest } = p; return [ref(p), JSON.stringify(omitted3.has(superseded_by) ? rest : p)]; }));
  check(live2.packages.every((p) => byRef3.get(ref(p)) === JSON.stringify(p)), 'every catalog/index.json entry appears unchanged in catalog/index-3.json');
  const live = { ...live3, packages: parseCatalog(readFileSync(live3Path, 'utf8')) };
  const S1 = 'sonic1-native-widescreen@2.0.1', S2 = 'sonic2-native-widescreen@3.0.1', S2R = 'sonic2-native-widescreen-rev01@3.0.1', S3 = 'sonic3k-native-widescreen@1.0.1';
  const CASTLE = ['16x9', '21x9', '32x9'].map((r) => `castle-of-illusion-activation-${r}@0.1.0`);
  const ABI1 = [S1, S2, S2R, S3];
  const of = (d, r) => d.packages.find((p) => ref(p) === r);
  const current = (d) => currentPackages(parseCatalog(JSON.stringify(d))).map(ref).sort();
  let digestSeed = 0;
  /** A SYNTHETIC schema 3 successor of `oldRef` (same platform, game directory and image) added to `d`; `point` records the pointer on the old entry. */
  const succeed = (d, oldRef, id, version, point = true) => {
    const old = of(d, oldRef), fake = () => createHash('sha256').update(`synthetic-${++digestSeed}`).digest('hex');
    const e = { ...structuredClone(of(d, CASTLE[0])), id, version, name: `SYNTHETIC successor ${id} ${version}`, game: old.game, game_path: old.game_path, source_path: `${old.game_path}/synthetic`,
      supported_scope: `SYNTHETIC test entry ${id} ${version}.`, package_sha256: fake(), package_identity: fake(),
      images: old.schema_version === 3 ? structuredClone(old.images) : [{ label: 'synthetic', sha256: old.source_image_sha256 }],
      asset: { name: `${id}.segapatch`, url: `https://github.com/marinocg/segarecomp-patches/releases/download/v0.3.0/${id}.segapatch` } };
    delete e.superseded_by;
    d.packages.push(e);
    if (point) old.superseded_by = ref(e);
    return ref(e);
  };
  const format2 = (d) => {   // catalog/index.json of a format 3 document (scripts/build_catalog.py `format_2_view`)
    const omitted = new Set(d.packages.filter(onlyFormat3).map(ref));
    return { catalog_format: 2, packages: d.packages.filter((p) => !onlyFormat3(p)).map((p) => { if (!omitted.has(p.superseded_by)) return p; const { superseded_by, ...rest } = p; return rest; }) };
  };
  const examples = new Set(JSON.parse(readFileSync(path.resolve(site, '../catalog/index-4.json'), 'utf8')).packages.filter((p) => p.presentation?.example).map(ref));
  const buildFixture = (name, d) => {
    const file = path.join(tmp, `${name}.json`), file3 = path.join(tmp, `${name}-3.json`), out = path.join(tmp, name);
    writeFileSync(file, JSON.stringify(format2(d), null, 2) + '\n'); writeFileSync(file3, JSON.stringify(d, null, 2) + '\n');
    const r = build(out, file, file3);
    check(r.status === 0, `${name}: the site builds`);
    if (r.status !== 0) { console.log(r.stdout + r.stderr); return null; }
    for (const [script, what] of [['check_site_links.py', 'link'], ['check_site_a11y.py', 'accessibility'], ['check_site_seo.py', 'SEO']]) {
      const c = spawnSync('python3', [path.resolve(site, '../scripts', script), out], { encoding: 'utf8' });
      check(c.status === 0, `${name}: ${what} checks pass${c.status ? ': ' + c.stderr : ''}`);
    }
    const index = readFileSync(path.join(out, 'catalog', 'index.html'), 'utf8');
    const [main, history = ''] = index.split(/<summary[^>]*>\s*Superseded packages/);
    const refs = (html) => [...html.matchAll(/<h3[^>]*>\s*<a href="[^"]*\/catalog\/([^/"]+)\/([^/"]+)\/"/g)].map((m) => `${m[1]}@${m[2]}`).sort();
    const buttons = [...index.matchAll(/<a [^>]*data-patch-download[^>]*>/g)].map((m) => `${m[0].match(/data-patch-id="([^"]+)"/)[1]}@${m[0].match(/data-patch-version="([^"]+)"/)[1]}`).sort();
    const page = (r) => readFileSync(path.join(out, 'catalog', ...r.split('@'), 'index.html'), 'utf8');
    const listed = current(d).filter((r) => !examples.has(r)), apart = current(d).filter((r) => examples.has(r));   // the packages that only show how to write a mod
    const [, appendix = ''] = index.split(/<summary[^>]*>\s*Example packages/);
    check(JSON.stringify(refs(main)) === JSON.stringify(listed) && JSON.stringify(buttons) === JSON.stringify(listed), `${name}: the browse list and its download buttons are exactly the current packages`);
    check(apart.every((r) => appendix.includes(`/catalog/${r.replace('@', '/')}/`)), `${name}: every current example package is linked in the section for mod authors`);
    check(d.packages.every((p) => page(ref(p)).includes(`href="${p.asset.url}"`)), `${name}: every published version keeps its detail page and download`);
    check(readFileSync(path.join(out, 'catalog', 'index.json'), 'utf8') === readFileSync(file, 'utf8'), `${name}: the public format 2 catalog is served unchanged`);
    check(readFileSync(path.join(out, 'catalog', 'index-3.json'), 'utf8') === readFileSync(file3, 'utf8'), `${name}: the public format 3 catalog is served unchanged and holds every published version`);
    return { main, history, page };
  };
  const NOTICE = 'Deprecated ABI 1 — supported; replacement not yet published.';
  const count = (html, text) => html.split(text).length - 1;
  const link = (r) => `/catalog/${r.split('@').join('/')}/`;

  // A. the published state
  check(live.packages.length >= 8 && ABI1.every((r) => of(live, r)?.abi_status === 'deprecated'), 'A: the published catalog holds the four ABI 1 entries, marked deprecated');
  if (live.packages.every((p) => !p.superseded_by)) {
    const A = buildFixture('A-published', live);
    if (A) {
      check(current(live).length === live.packages.length && count(A.main, NOTICE) === 4 && A.history === '', 'A: every package is listed, the four ABI 1 ones say the replacement is not published, and there is no history list');
      check(ABI1.every((r) => A.page(r).includes(NOTICE) && !A.page(r).includes('aria-label="Superseded"')), 'A: ABI 1 pages show the deprecation and no successor');
      check(live.packages.filter((p) => !p.abi_status).every((p) => !A.page(ref(p)).includes('Deprecated ABI 1')), 'A: no other page claims a deprecation');
    }
  }
  // The scenarios model the publication of a successor themselves, so they start from a state with no replacement: the real successors the live catalog holds are left out, and so are the pointers to them.
  const base = structuredClone(live); const replaced = new Set(base.packages.map((p) => p.superseded_by).filter(Boolean));
  base.packages = base.packages.filter((p) => !replaced.has(ref(p)) && !p.id.startsWith('sonic2-native-widescreen-abi2-')); for (const p of base.packages) delete p.superseded_by;

  // B. Sonic 1 migrates
  const b1 = structuredClone(base); const n1 = succeed(b1, S1, 'synthetic-sonic1-abi2', '1.0.0');
  const B = buildFixture('B-sonic1', b1);
  if (B) {
    check(current(b1).includes(n1) && !current(b1).includes(S1) && current(b1).length === base.packages.length, 'B: exactly one current Sonic 1 package, the ABI 2 successor');
    check(count(B.main, NOTICE) === 3, 'B: the three unreplaced ABI 1 packages keep their notice');
    check(B.history.includes(link(S1)) && !B.main.includes(link(S1)), 'B: the old package is linked from the history list only');
    const old = B.page(S1);
    check(old.includes('aria-label="Superseded"') && old.includes(link(n1)) && old.includes('Deprecated ABI 1 — supported.') && old.includes('retention policy') && !old.includes(NOTICE), 'B: the old page shows the deprecation, the successor link and the retention policy');
  }
  const unpointed = structuredClone(base); const loose = succeed(unpointed, S1, 'synthetic-sonic1-abi2', '9.0.0', false);
  check(current(unpointed).includes(S1) && current(unpointed).includes(loose), 'B: a newer published package of another id hides nothing without a pointer');

  // C, D, E: both Sonic 2 revisions independently, a two-step chain, and the aspect-ratio variants
  const m = structuredClone(base);
  const r0 = succeed(m, S2, 'synthetic-sonic2-abi2-rev00', '1.0.0'), r1 = succeed(m, S2R, 'synthetic-sonic2-abi2-rev01', '1.0.0');
  const v1 = succeed(m, S1, 'synthetic-sonic1-abi2', '1.0.0'), v2 = succeed(m, v1, 'synthetic-sonic1-abi2', '2.0.0');
  const M = buildFixture('CDE-migrated', m);
  if (M) {
    const sonic2 = current(m).filter((r) => of(m, r).game_path.endsWith('/sonic-2'));
    check(JSON.stringify(sonic2) === JSON.stringify([r0, r1].sort()) && of(m, r0).images[0].sha256 !== of(m, r1).images[0].sha256, 'C: exactly one current Sonic 2 package per ROM revision, no ABI 1 duplicate');
    check(M.page(S2).includes(link(r0)) && !M.page(S2).includes(link(r1)) && M.page(S2R).includes(link(r1)) && !M.page(S2R).includes(link(r0)), 'C: each revision points only at its own successor');
    check(CASTLE.every((r) => current(m).includes(r) && M.main.includes(link(r))), 'D: all three Castle of Illusion aspect-ratio packages stay listed');
    check(current(m).includes('sor2-widescreen@1.0.0') && current(m).includes(S3) && count(M.main, NOTICE) === 1, 'D: independent packages stay; only the unreplaced ABI 1 package keeps the notice');
    const sonic1 = current(m).filter((r) => of(m, r).game_path.endsWith('/sonic-1'));
    check(JSON.stringify(sonic1) === JSON.stringify([v2]), 'E: a chain ABI 1 -> v1 -> v2 lists only v2');
    check(M.page(S1).includes(link(v1)) && M.page(S1).includes(link(v2)) && M.page(v1).includes(link(v2)) && M.history.includes(link(v1)) && M.history.includes(link(S1)), 'E: the intermediate and original pages stay linked, and the original also names the current package');
    check(!M.page(v1).includes('retention policy'), 'E: the ABI 1 retention statement is not applied to a superseded ABI 2 package');
  }

  // G. entries only the format 3 catalog lists: a data-only successor of a format 2 entry, a native successor with a minimum version, a standalone data-only one.
  const g = structuredClone(base);
  const asData = (r, minimum) => { const e = of(g, r); delete e.native_abi; Object.assign(e, { trust: 'data-only', executable_code: false, capabilities: [] }); if (minimum) e.minimum_product_version = minimum; return r; };
  const dataNext = asData(succeed(g, S1, 'synthetic-sonic1-data', '1.0.0'));
  const lateNext = succeed(g, S3, 'synthetic-sonic3k-late', '1.0.0'); of(g, lateNext).minimum_product_version = '0.11.0';
  const lone = succeed(g, S2, 'synthetic-sonic2-data', '1.0.0', false); asData(lone, '0.12.0');
  const G = buildFixture('G-format3-only', g);
  if (G) {
    const two = format2(g);
    check([dataNext, lateNext, lone].every((r) => !of(two, r) && of(g, r)) && of(two, S1) && !of(two, S1).superseded_by && !of(two, S3).superseded_by, 'G: format 2 omits the three entries and keeps their predecessors current');
    check([dataNext, lateNext, lone].every((r) => G.main.includes(link(r)) && G.page(r).includes(`href="${of(g, r).asset.url}"`)), 'G: each format-3-only package is listed with its page and download');
    check([S1, S3].every((r) => !G.main.includes(link(r)) && G.history.includes(link(r))), 'G: a format 2 entry superseded by a format-3-only one moves to the history on the site');
    check(G.page(S1).includes(link(dataNext)) && G.page(S3).includes(link(lateNext)) && G.page(S3).includes('The current package requires Segarecomp 0.11.0 or newer.'), 'G: the predecessor pages name the successor and its minimum version');
    check(G.page(lateNext).includes('aria-label="Minimum Segarecomp version"') && G.page(lateNext).indexOf('Requires Segarecomp 0.11.0 or newer.') < G.page(lateNext).indexOf('download-button') && G.page(lone).includes('Requires Segarecomp 0.12.0 or newer.'), 'G: the minimum version is shown above the first download button');
    const already = (v) => base.packages.filter((p) => p.minimum_product_version === v && !p.superseded_by).length;   // published entries that already declare it (patches v0.7.0 onwards)
    check(count(G.main, 'Requires Segarecomp 0.11.0 or newer.') === 1 + already('0.11.0') && count(G.main, 'Requires Segarecomp 0.12.0 or newer.') === 1 + already('0.12.0') && !G.page(dataNext).includes('Requires Segarecomp'), 'G: the list shows each requirement once and none where there is none');
    check(G.page(dataNext).includes('none declared') && G.page(dataNext).includes('Listed only in'), 'G: a data-only page says it declares no capability and that older launchers do not list it');
    check(base.packages.every((p) => G.page(ref(p)).length > 0), 'G: every previously published package keeps its page URL');
  }

  // F. invalid supersession metadata is refused by the reader (and therefore fails the build)
  const invalid = (name, mutate, expected) => {
    const d = structuredClone(m); mutate(d);
    let msg = ''; try { parseCatalog(JSON.stringify(d)); } catch (e) { msg = String(e); }
    check(msg.includes(expected), `F: ${name} is rejected`);
    const py = path.join(tmp, 'invalid.json'); writeFileSync(py, JSON.stringify(d));
    const r = spawnSync('python3', [path.resolve(site, '../scripts/validate_catalog.py'), '--catalog', py], { encoding: 'utf8' });
    check(r.status === 1 && r.stderr.includes(expected), `F: ${name} is also rejected by validate_catalog.py`);
    return d;
  };
  const missing = invalid('a missing successor', (d) => { of(d, S3).superseded_by = 'nothing@9.9.9'; }, 'is not in this catalog');
  invalid('a self reference', (d) => { of(d, S3).superseded_by = S3; }, 'supersedes itself');
  invalid('a cycle', (d) => { of(d, v2).superseded_by = S1; }, 'supersession cycle');
  invalid('a lower version of the same id', (d) => { of(d, v2).superseded_by = v1; }, 'must name a higher version');
  invalid('a REV00 package replaced by the REV01 successor', (d) => { of(d, S2).superseded_by = r1; }, 'does not target every image');
  invalid('a successor of another game', (d) => { of(d, S3).superseded_by = CASTLE[0]; }, 'another platform or game directory');
  let threw = false; try { currentPackages(missing.packages); } catch { threw = true; }
  check(threw, 'F: the selection helper itself never recommends from invalid metadata');
  const missingPath = path.join(tmp, 'missing.json'); writeFileSync(missingPath, JSON.stringify(missing));
  const rm = build(path.join(tmp, 'f'), example, missingPath);
  check(rm.status !== 0 && /malformed catalog/.test(rm.stdout + rm.stderr), 'F: invalid supersession metadata fails the site build');

  const bad = clone(); delete bad.packages[1].package_identity; const badPath = path.join(tmp, 'bad.json'); writeFileSync(badPath, JSON.stringify(bad));
  const rbad = build(path.join(tmp, 'c'), badPath);
  check(rbad.status !== 0 && /malformed catalog/.test(rbad.stdout + rbad.stderr), 'a malformed catalog entry fails the build');
  const rswap = build(path.join(tmp, 'd'), example3, example3);
  check(rswap.status !== 0 && /format 2 document/.test(rswap.stdout + rswap.stderr), 'a format 3 document can never be served as /catalog/index.json');
} finally { rmSync(tmp, { recursive: true, force: true }); }
process.exit(failed ? 1 : 0);
