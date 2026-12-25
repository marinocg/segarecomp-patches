// The catalog_format 4 document, served unchanged at <site>/catalog/index-4.json: every format 3 entry plus its `presentation` (product ADR 0404). The format 2 and 3
// documents stay published unchanged for older launchers. Format: docs/catalog-format.md.
import { readFileSync } from 'node:fs';
import { CATALOG4_PATH, parsePresentation } from '../../lib/catalog.mjs';

export const GET = () => {
  const text = readFileSync(CATALOG4_PATH, 'utf8');
  parsePresentation(text, CATALOG4_PATH);
  return new Response(text, { headers: { 'Content-Type': 'application/json; charset=utf-8' } });
};
