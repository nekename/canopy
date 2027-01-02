<script>
	import { onMount } from 'svelte';
	import { releases, repository } from '#lib/site.js';

	const images = [
		{
			name: 'desktop',
			title: 'Desktop',
			text: 'The whole system with the COSMIC desktop, graphics drivers and sound. Choose this one if you are not sure.'
		},
		{
			name: 'server',
			title: 'Server',
			text: 'The same system without a desktop. Its console is on the serial port.'
		}
	];

	// The newest release with images, or null if there is none. Without an answer, the links lead to the list of releases.
	let release = $state();
	onMount(async () => {
		const response = await fetch(`https://api.github.com/repos/${new URL(repository).pathname.slice(1)}/releases?per_page=10`).catch(() => {});
		if (response?.ok) release = (await response.json()).find(({ assets }) => images.some(({ name }) => image(assets, name))) ?? null;
	});
	const image = (assets, name) => assets?.find((asset) => asset.name.includes(name) && /\.img(\.\w+)?$/.test(asset.name));
	const date = (value) => new Date(value).toLocaleDateString('en-GB', { day: 'numeric', month: 'long', year: 'numeric' });
</script>

<p class="state" aria-live="polite">
	{#if release}
		The newest images are from <a href={release.html_url}>{date(release.published_at)}</a>.
	{:else if release === null}
		The first images are not out yet. They will appear here as soon as they are. Until then, you can
		<a href="#build">build one yourself</a>.
	{:else}
		New images come out every week, on <a href={releases}>GitHub</a>.
	{/if}
</p>
<div class="images">
	{#each images as { name, title, text } (name)}
		{@const file = image(release?.assets, name)}
		<section>
			<h2>{title}</h2>
			<p>{text}</p>
			{#if release === null}
				<span class="button off">Coming soon</span>
			{:else}
				<a class="button" href={file?.browser_download_url ?? releases}>
					Download{file ? ` (${(file.size / 1e9).toFixed(1)} GB)` : ''}
				</a>
			{/if}
		</section>
	{/each}
</div>

<style>
	.state {
		margin-top: 28px;
		font-size: 1.1rem;
	}
	.images {
		display: grid;
		grid-template-columns: repeat(2, minmax(0, 1fr));
		gap: 20px;
		margin-top: 24px;
	}
	section {
		display: grid;
		gap: 14px;
		align-content: space-between;
		justify-items: start;
		padding: 30px;
		border-radius: 20px;
		background: var(--leaf);
		color: var(--night);
	}
	section + section {
		background: var(--understory);
		color: var(--mist);
	}
	h2 {
		color: inherit;
	}
	.button {
		margin-top: 8px;
		background: var(--night);
	}
	.button:hover {
		background: #0b2316;
	}
	section + section .button {
		background: var(--mist);
		color: var(--night);
	}
	.button.off {
		opacity: 0.75;
		cursor: default;
	}
	@media (max-width: 700px) {
		.images {
			grid-template-columns: minmax(0, 1fr);
		}
	}
</style>
