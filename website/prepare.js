// Gets the pictures that the site takes from Canopy's design: the logo, the wallpapers, and the card that shows up with links.
import { execFileSync } from 'node:child_process';
import { copyFileSync, mkdirSync, readFileSync } from 'node:fs';
import sharp from 'sharp';

const wallpaper = (...args) =>
	sharp(execFileSync('python3', ['../branding/wallpaper.py', ...args], { maxBuffer: 1 << 26 }), { unlimited: true });

for (const name of ['leaf', 'leaf-white']) copyFileSync(`../branding/${name}.svg`, `static/${name}.svg`);
copyFileSync('../branding/leaf.svg', 'book/theme/favicon.svg');

mkdirSync('src/lib/generated', { recursive: true });
await wallpaper().resize(2400).webp({ quality: 72 }).toFile('src/lib/generated/day.webp');
await wallpaper('--dark').resize(2400).webp({ quality: 72 }).toFile('src/lib/generated/night.webp');

const leaf = readFileSync('../branding/leaf.svg', 'utf8').replace('<svg ', '<svg x="120" y="150" width="330" height="330" ');
const card = `<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="630">
	<rect x="80" y="125" width="1040" height="380" rx="32" fill="#f1f8f2" fill-opacity=".9"/>
	${leaf}
	<g font-family="Open Sans" fill="#04140c">
		<text x="480" y="315" font-size="112" font-weight="600">Canopy</text>
		<text x="484" y="385" font-size="31">Built from the best of open source</text>
	</g>
</svg>`;
await wallpaper().resize(1200, 630).composite([{ input: Buffer.from(card) }]).jpeg({ quality: 82 }).toFile('static/og.jpg');
