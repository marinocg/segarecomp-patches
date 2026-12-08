// The catalog_format 3 document, served unchanged at <site>/catalog/index-3.json (static file, application/json by extension on GitHub Pages): the document launchers
// from product ADR 0351 on read. catalog/index.json stays published unchanged for older launchers. A malformed document, or one of another format, throws and fails the
// build. Format: docs/catalog-format.md.
import { readFileSync } from 'node:fs';
import { CATALOG3_PATH, parseCatalog } from '../../lib/catalog.mjs';

export const GET = () => {
  const text = readFileSync(CATALOG3_PATH, 'utf8');
  parseCatalog(text, CATALOG3_PATH, 3);
  return new Response(text, { headers: { 'Content-Type': 'application/json; charset=utf-8' } });
};
