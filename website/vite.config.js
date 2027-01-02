import adapter from '@sveltejs/adapter-static';
import { enhancedImages } from '@sveltejs/enhanced-img';
import { sveltekit } from '@sveltejs/kit/vite';
import { defineConfig } from 'vite';

export default defineConfig({
	plugins: [
		{
			// While developing, Vite does not look for the index of a folder, which Cloudflare does.
			name: 'docs-index',
			configureServer(server) {
				server.middlewares.use((request, response, next) => {
					if (request.url === '/docs/') request.url += 'index.html';
					next();
				});
			}
		},
		enhancedImages(),
		sveltekit({
			compilerOptions: { runes: ({ filename }) => (filename.includes('node_modules') ? undefined : true) },
			adapter: adapter({ pages: '../out/website', fallback: '404.html' })
		})
	],
	// The README shows the same screenshots.
	server: { fs: { allow: ['../docs/screenshots'] } }
});
