// The mods' screenshots at stable URLs, <site>/catalog/screenshots/<name>.png, served unchanged from catalog/screenshots/: the launcher checks their digests.
import { readdirSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { SCREENSHOT_DIR } from '../../../lib/catalog.mjs';

export const getStaticPaths = () => readdirSync(SCREENSHOT_DIR).filter((f) => /^[a-z0-9-]+\.png$/.test(f)).sort().map((f) => ({ params: { name: f.slice(0, -4) }, props: { file: f } }));

export const GET = ({ props }: { props: { file: string } }) => new Response(readFileSync(join(SCREENSHOT_DIR, props.file)), { headers: { 'Content-Type': 'image/png' } });
