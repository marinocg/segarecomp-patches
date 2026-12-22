// Recompilation maps at stable URLs: <site>/maps/<platform>/index.json and <site>/maps/<platform>/<map sha256>.json, the documents the launcher reads.
// Served unchanged from maps/, so there is no second copy; a document that differs from its index entry fails the build. Format: docs/recompilation-maps.md.
import { createHash } from 'node:crypto';
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { REPO_ROOT } from '../../../lib/catalog.mjs';

const MAPS_DIR = resolve(REPO_ROOT, 'maps');

export const getStaticPaths = () =>
  (existsSync(MAPS_DIR) ? readdirSync(MAPS_DIR) : []).sort().flatMap((platform) => {
    const index = join(MAPS_DIR, platform, 'index.json');
    const maps: { map_sha256: string; path: string }[] = JSON.parse(readFileSync(index, 'utf8')).maps;
    return [
      { params: { platform, name: 'index' }, props: { file: index, sha256: '' } },
      ...maps.map((m) => ({ params: { platform, name: m.map_sha256 }, props: { file: join(REPO_ROOT, m.path), sha256: m.map_sha256 } })),
    ];
  });

export const GET = ({ props }: { props: { file: string; sha256: string } }) => {
  const text = readFileSync(props.file, 'utf8');
  JSON.parse(text);
  if (props.sha256 && createHash('sha256').update(text).digest('hex') !== props.sha256) throw new Error(`${props.file}: differs from maps/*/index.json`);
  return new Response(text, { headers: { 'Content-Type': 'application/json; charset=utf-8' } });
};
