<script>
	import { screenshots } from '#lib/screenshots.js';

	let dialog;
	let current = $state(0);
	const shown = $derived(screenshots[current]);

	function open(index) {
		current = index;
		dialog.showModal();
	}
	const step = (by) => (current = (current + by + screenshots.length) % screenshots.length);
	function key(event) {
		if (event.key === 'ArrowRight') step(1);
		if (event.key === 'ArrowLeft') step(-1);
	}
</script>

<div class="grid">
	{#each screenshots as { name, caption, image }, index (name)}
		<figure>
			<button onclick={() => open(index)} aria-label="Enlarge: {caption}">
				<enhanced:img src={image} alt={caption} loading="lazy" sizes="(max-width: 700px) 92vw, {index < 2 ? 570 : 375}px" />
			</button>
			<figcaption>{caption}</figcaption>
		</figure>
	{/each}
</div>

<!-- svelte-ignore a11y_no_noninteractive_element_interactions, a11y_click_events_have_key_events -->
<dialog bind:this={dialog} onkeydown={key} onclick={(event) => event.target === dialog && dialog.close()} aria-label="Screenshot">
	{#key current}
		<enhanced:img src={shown.image} alt={shown.caption} loading="lazy" sizes="94vw" />
	{/key}
	<div class="bar">
		<p>{shown.caption}</p>
		<button class="button quiet" onclick={() => step(-1)}>Previous</button>
		<button class="button quiet" onclick={() => step(1)}>Next</button>
		<button class="button" onclick={() => dialog.close()}>Close</button>
	</div>
</dialog>

<style>
	.grid {
		display: grid;
		grid-template-columns: repeat(6, 1fr);
		gap: 32px 20px;
		margin-top: 44px;
	}
	figure {
		grid-column: span 2;
		margin: 0;
	}
	figure:nth-child(-n + 2) {
		grid-column: span 3;
	}
	figure button {
		display: block;
		width: 100%;
		padding: 0;
		border: 1px solid var(--line);
		border-radius: 12px;
		background: none;
		overflow: hidden;
		cursor: zoom-in;
	}
	figure button:hover {
		border-color: var(--leaf);
	}
	figure :global(img) {
		width: 100%;
	}
	figcaption {
		margin-top: 10px;
		color: var(--muted);
		font-size: 0.95rem;
		line-height: 1.45;
	}
	dialog {
		width: fit-content;
		max-width: 96vw;
		max-height: 96vh;
		padding: 0;
		border: 1px solid #1c3a29;
		border-radius: 16px;
		background: var(--night);
		color: var(--mist);
		overflow: hidden;
	}
	dialog::backdrop {
		background: rgb(4 20 12 / 0.8);
	}
	dialog :global(img) {
		width: auto;
		max-height: calc(96vh - 84px);
	}
	.bar {
		display: flex;
		flex-wrap: wrap;
		align-items: center;
		gap: 10px;
		padding: 14px 18px;
	}
	.bar p {
		flex: 1 1 240px;
	}
	@media (max-width: 700px) {
		figure,
		figure:nth-child(-n + 2) {
			grid-column: 1 / -1;
		}
		.bar p {
			flex-basis: 100%;
		}
		.bar .button {
			flex: 1;
			padding-inline: 10px;
		}
	}
</style>
