const files = import.meta.glob('../../../docs/screenshots/*.webp', {
	eager: true,
	import: 'default',
	query: { enhanced: true, w: '2560;1280;640' }
});
const file = (name) => files[`../../../docs/screenshots/${name}.webp`];

export const hero = file('desktop');

export const screenshots = [
	['linux', 'Firefox and LibreOffice in their builds for Linux, as ordinary windows on Canopy'],
	['packages', 'One command installs programs, wherever they come from'],
	['tiling', 'Windows that arrange themselves, in the dark theme'],
	['terminal', 'Neovim’s build for macOS, next to htop and fish in tmux'],
	['inkscape', 'Inkscape, with Canopy’s own logo'],
	['programs', 'Every program in one list'],
	['login', 'The login screen'],
	['boot-menu', 'The boot menu']
].map(([name, caption]) => ({ name, caption, image: file(name) }));
