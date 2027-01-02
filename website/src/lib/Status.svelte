<script>
	const columns = [
		{
			title: 'Works',
			note: 'Tested in virtual machines',
			items: [
				'The COSMIC desktop, in many languages',
				'Sound, wired networks and USB devices',
				'Firefox, Chromium and LibreOffice for Linux',
				'Python, Node.js, Go, Rust and Java for Linux',
				'Updating everything, including the kernel, with pkg'
			]
		},
		{
			title: 'Needs testers',
			note: 'Built, but not yet tried on real hardware',
			items: [
				'AMD processors since 2011',
				'Graphics cards from Intel, AMD and NVIDIA',
				'Wi-Fi cards from Intel and Realtek',
				'Most wired network cards',
				'USB touchpads, touchscreens and game controllers',
				'Starting on a real computer'
			]
		},
		{
			title: 'Not there yet',
			note: 'Do not count on these',
			items: [
				'Intel’s newer Atoms',
				'Bluetooth, suspending and WPA3',
				'Touchpads connected through I2C, as in most recent laptops',
				'An installer',
				'Secure cryptography in the kernel'
			]
		}
	];
</script>

<div class="columns">
	{#each columns as { title, note, items } (title)}
		<section>
			<h3>{title}</h3>
			<p>{note}</p>
			<ul>
				{#each items as item (item)}<li>{item}</li>{/each}
			</ul>
		</section>
	{/each}
</div>
<p class="more">The <a href="/docs/" rel="external">documentation</a> lists what was tested and what is missing for every part.</p>

<style>
	.columns {
		display: grid;
		grid-template-columns: repeat(3, minmax(0, 1fr));
		gap: 20px;
		margin-top: 40px;
	}
	section {
		padding: 26px 26px 30px;
		border-radius: 16px;
		background: var(--understory);
		color: var(--mist);
	}
	section:nth-child(1) {
		background: var(--leaf);
		color: var(--night);
	}
	section:nth-child(2) {
		background: var(--blade);
		color: #fff;
	}
	h3 {
		color: inherit;
		font-size: 1.5rem;
	}
	ul {
		display: grid;
		gap: 10px;
		margin: 20px 0 0;
		padding-left: 1.1em;
		line-height: 1.45;
	}
	.more {
		margin-top: 20px;
		color: var(--muted);
	}
	@media (max-width: 860px) {
		.columns {
			grid-template-columns: minmax(0, 1fr);
		}
	}
</style>
