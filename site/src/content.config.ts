import { defineCollection } from 'astro:content';
import { docsLoader } from '@astrojs/starlight/loaders';
import { docsSchema } from '@astrojs/starlight/schema';
import { loadPublished, slug } from './lib/catalog.mjs';

// The catalog collection is generated from catalog/index-4.json (or CATALOG4_PATH, used by the fixture tests), the document that lists every published package,
// and nothing else: there is no hand-maintained copy of any package fact. A malformed entry throws here, so the build fails.

export const collections = {
  docs: defineCollection({ loader: docsLoader(), schema: docsSchema() }),
  catalog: defineCollection({
    loader: {
      name: 'catalog-loader',
      load: async ({ store, generateDigest }) => {
        store.clear();
        for (const e of loadPublished()) {
          const id = slug(e);
          store.set({ id, data: e, digest: generateDigest(e) });
        }
      },
    },
  }),
};
