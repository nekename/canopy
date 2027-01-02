# Website

`website` is the site at https://canopy.amankhanna.me: a page about the project, the user guide, the downloads, and these notes. [SvelteKit](https://svelte.dev/docs/kit) turns every page into a static file, and [mdBook](https://rust-lang.github.io/mdBook/) renders `docs`, in the order of `docs/SUMMARY.md`.

`make website` builds it in a small container of its own (`website/Containerfile`) into `out/website`. To work on it, run `npm install` and then `npm run dev` in `website`, which needs Node, Python and mdBook 0.5.

| Part | Purpose |
| --- | --- |
| `src/routes` | The pages |
| `src/lib` | Their parts, such as the gallery and the downloads |
| `src/app.css` | [Canopy's colours and type](design.md) |
| `book` | mdBook's settings and theme. `theme/header.hbs` has the same bar as `src/lib/Header.svelte` |
| `prepare.js` | Copies the logo and draws the wallpapers from `branding` |
| `static/puredarwin.svg` | PureDarwin's logo, with its mark in the red of Hexley's hat in their icon |

The screenshots are those of the README, in `docs/screenshots`. They were taken in QEMU with the clock set to 10:08 on 1 January, most of them at 2560x1600 with a scale of 200%.

## Downloads

The page asks GitHub for the newest release that has images when somebody opens it, and says that there are none yet otherwise. It expects files whose names contain `desktop` or `server` and end in `.img`, or `.img.` and the kind of compression, such as `canopy-desktop.img.zst`.

## Publishing

`.github/workflows/website.yml` builds the site with every change to it on `main` and publishes it on Cloudflare with `make publish-website`. This needs an API token that can edit Workers, as the secret `CLOUDFLARE_API_TOKEN` of the repository.

`website/wrangler.jsonc` has the settings. The site is a Worker that has [only files and no script](https://developers.cloudflare.com/workers/static-assets/billing-and-limitations/), so requests are free and do not count towards the limits of the account.

The [package repository](packages.md#repositories) has the same host name, under `/pkg`, but another server. The route `canopy.amankhanna.me/pkg*`, which has no Worker, keeps those requests away from the site. Wrangler cannot describe such a route, so it was created with Cloudflare's API and has to exist before the site is published to a new zone.
