// The format 2 catalog, served unchanged at <site>/catalog/index.json (static file, application/json by extension on GitHub Pages): the document older launchers read.
// The HTML pages are generated from catalog/index-3.json; a malformed catalog throws and fails the build. Format: docs/catalog-format.md.
import { readFileSync } from 'node:fs';
import { CATALOG_PATH, parseCatalog } from '../../lib/catalog.mjs';

export const GET = () => {
  const text = readFileSync(CATALOG_PATH, 'utf8');
  parseCatalog(text, CATALOG_PATH);
  if (JSON.parse(text).catalog_format > 2) throw new Error(`${CATALOG_PATH}: /catalog/index.json is the format 2 document; older launchers refuse any other format`);
  return new Response(text, { headers: { 'Content-Type': 'application/json; charset=utf-8' } });
};
