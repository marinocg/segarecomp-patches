// @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';
import tailwindcss from '@tailwindcss/vite';

// GitHub Pages project site: https://marinocg.github.io/segarecomp-patches/ . SITE_BASE overrides the path prefix (the tools in
// scripts/ read the same variable, default included). Site-absolute links written in Markdown ("/security/") are prefixed by the
// rehype plugin below, so content never hard-codes the deployment path.
const SITE = process.env.SITE_URL ?? 'https://marinocg.github.io';
const BASE = (process.env.SITE_BASE ?? '/segarecomp-patches').replace(/\/+$/, '');

/** Prefix site-absolute hrefs with the base path (Starlight already does this for its own navigation and assets). */
function rehypeBaseLinks() {
  const walk = (node) => {
    if (node.type === 'element' && node.tagName === 'a' && typeof node.properties?.href === 'string') {
      const h = node.properties.href;
      if (BASE && h.startsWith('/') && !h.startsWith('//') && h !== BASE && !h.startsWith(BASE + '/')) node.properties.href = BASE + h;
    }
    (node.children ?? []).forEach(walk);
  };
  return walk;
}

// Static output only: `npm run build` writes dist/ (HTML, CSS, JS and the Pagefind search index).
// No server, no runtime backend and no network fetch at runtime.
export default defineConfig({
  site: SITE,
  base: BASE || '/',
  markdown: { rehypePlugins: [rehypeBaseLinks] },
  vite: { plugins: [tailwindcss()] },
  integrations: [
    starlight({
      title: 'segarecomp patches',
      description: 'Reviewed widescreen and game patches for Sega Genesis / Mega Drive games recompiled by segarecomp, a static recompiler, plus the .segapatch package format, native patch SDK and security documentation.',
      social: [{ icon: 'github', label: 'GitHub', href: 'https://github.com/marinocg/segarecomp-patches' }],
      lastUpdated: false,
      routeMiddleware: './src/routeData.ts',
      // No sharing image exists, so the card is the plain summary card (Starlight's default would announce a large image that is not there).
      head: [{ tag: 'meta', attrs: { name: 'twitter:card', content: 'summary' } }],
      customCss: ['./src/styles/global.css'],
      components: { Hero: './src/components/Hero.astro', Footer: './src/components/Footer.astro' },
      sidebar: [
        {
          label: 'Start here',
          items: [
            { slug: 'modding' },
            { slug: 'modding/availability' },
            { slug: 'modding/concepts' },
            { slug: 'modding/first-mod' },
            { slug: 'security' },
            { slug: 'support' },
          ],
        },
        { label: 'Catalog', items: [{ label: 'All packages', link: '/catalog/' }] },
        {
          label: 'Modding guides',
          items: [
            { slug: 'modding/data-mods' },
            { slug: 'modding/luau' },
            { slug: 'modding/native' },
            { slug: 'modding/memory-input-state' },
            { slug: 'modding/hooks' },
            { slug: 'modding/graphics' },
            { slug: 'modding/audio' },
            { slug: 'modding/composition' },
            { slug: 'modding/testing' },
            { slug: 'modding/distributing' },
            { slug: 'product/sdk-stability' },
            { slug: 'product/migration-schema-2-to-3' },
            { slug: 'modding/troubleshooting' },
          ],
        },
        {
          label: 'Platforms',
          items: [
            { slug: 'modding/platform-genesis' },
            { slug: 'modding/platform-master-system' },
            { slug: 'modding/platform-sega-cd' },
          ],
        },
        {
          label: 'Examples',
          items: [
            { slug: 'modding/examples' },
            { slug: 'modding/examples-genesis' },
            { slug: 'modding/examples-master-system' },
            { slug: 'modding/examples-sega-cd' },
            { slug: 'modding/examples-audio' },
            { slug: 'modding/hosted-validation' },
          ],
        },
        {
          label: 'Reference',
          items: [
            { slug: 'modding/reference/capabilities' },
            { slug: 'modding/reference/cli' },
            { slug: 'product/luau-api' },
            { slug: 'product/mod-support-matrix' },
          ],
        },
        {
          label: 'Product guides (imported)',
          collapsed: true,
          items: [
            { slug: 'product/mod-projects' },
            { slug: 'product/luau-scripting' },
            { slug: 'product/gameplay-example' },
            { slug: 'product/master-system-mods' },
            { slug: 'product/sega-cd-mods' },
            { slug: 'product/audio-mods' },
            { slug: 'product/genesis-sound-mods' },
            { slug: 'product/mod-sets' },
            { slug: 'product/widescreen-and-patches' },
            { slug: 'product/save-states' },
            { slug: 'product/session-recording' },
            { slug: 'product/compatibility-ledger' },
            { slug: 'product/mod-ci-platforms' },
            { slug: 'product/native-abi-migration' },
          ],
        },
        {
          label: 'Contracts (imported)',
          collapsed: true,
          items: [
            { slug: 'product/segapatch-schema-3' },
            { slug: 'product/mod-platform-adapters' },
            { slug: 'product/mod-execution-phases' },
            { slug: 'product/native-sdk-abi-2' },
            { slug: 'product/sega-cd-mod-sources' },
            { slug: 'product/luau-trust-policy' },
            { slug: 'product/modding-audio-architecture' },
          ],
        },
        {
          label: 'Legacy patches (schema 1 and 2)',
          collapsed: true,
          items: [
            { slug: 'getting-started' },
            { slug: 'product/patch-packages' },
            { slug: 'product/native-patch-sdk' },
          ],
        },
        { label: 'This repository', items: [{ slug: 'repository' }, { slug: 'privacy' }] },
      ],
    }),
  ],
});
