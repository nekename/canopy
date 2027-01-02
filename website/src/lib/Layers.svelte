<script>
	// From the desktop down to the kernel, like the layers of a rainforest. Each has one of the design's greens.
	const layers = [
		{
			part: 'Desktop',
			title: 'COSMIC, from System76',
			text: 'A quick, modern desktop that tiles windows when you want it to. PipeWire plays the sound, Mesa draws the graphics, and windows speak Wayland or X11.',
			links: [
				['COSMIC', 'https://system76.com/cosmic'],
				['Mesa', 'https://mesa3d.org/'],
				['PipeWire', 'https://pipewire.org/']
			]
		},
		{
			part: 'Programs',
			title: 'Packages from Redox OS, and everybody else’s',
			text: 'The whole system is made of signed packages from Redox’s tools. The same command also reaches Homebrew, conda-forge and Debian, for everything that Canopy does not package itself. Programs for Linux run on PureDarwin’s elftrans, which translates their system calls.',
			links: [
				['Redox OS', 'https://www.redox-os.org/'],
				['Homebrew', 'https://brew.sh/'],
				['conda-forge', 'https://conda-forge.org/'],
				['Debian', 'https://www.debian.org/'],
				['elftrans', 'https://github.com/PureDarwin/PureDarwin/tree/main/src/Tools/elftrans']
			]
		},
		{
			part: 'Tools',
			title: 'uutils, Bash and fish',
			text: 'The everyday commands are memory-safe rewrites in Rust that behave like the ones you know. Services are started and supervised by s6, and files are on OpenZFS.',
			links: [
				['uutils', 'https://uutils.org/'],
				['fish', 'https://fishshell.com/'],
				['s6', 'https://skarnet.org/software/s6/'],
				['OpenZFS', 'https://openzfs.org/']
			]
		},
		{
			part: 'Drivers',
			title: 'FreeBSD’s, and some of Linux’s',
			text: 'FreeBSD’s drivers cover disks, wired networks, USB and sound, and Linux’s cover graphics and Wi-Fi, mostly by way of FreeBSD. They run on PureDarwin’s compatibility layer, which builds on Haiku’s, and most of the graphics drivers are PureDarwin’s ports. Canopy extends the layer to disks, USB, input and sound. Drivers that are only available under the GPL are left out.',
			links: [
				['FreeBSD', 'https://www.freebsd.org/'],
				['Linux', 'https://www.kernel.org/'],
				['PureDarwin', 'https://puredarwin.org'],
				['Haiku', 'https://www.haiku-os.org/']
			]
		},
		{
			part: 'Kernel',
			title: 'XNU, from Apple’s Darwin',
			text: 'A microkernel’s modularity at a monolithic kernel’s speed, with full POSIX compatibility underneath. It builds and boots without macOS because of PureDarwin’s work, which includes the platform driver and stand-ins for parts that Apple does not publish.',
			links: [
				['XNU', 'https://github.com/apple-oss-distributions/xnu'],
				['PureDarwin', 'https://puredarwin.org']
			]
		}
	];
</script>

<div class="layers">
	{#each layers as { part, title, text, links } (part)}
		<section>
			<p class="part">{part}</p>
			<div>
				<h3>{title}</h3>
				<p>{text}</p>
			</div>
			<ul>
				{#each links as [name, href] (name)}
					<li><a {href}>{name}</a></li>
				{/each}
			</ul>
		</section>
	{/each}
</div>

<style>
	section {
		--ground: var(--night);
		position: relative;
		display: grid;
		grid-template-columns: 200px minmax(0, 1fr) 210px;
		gap: 12px 40px;
		align-items: center;
		padding: 44px var(--gutter) 76px;
		margin-top: -32px;
		background: var(--ground);
		/* The lower edge has the slant of the logo's midrib. */
		border-radius: 0 0 46% 0 / 0 0 34px 0;
		color: var(--mist);
	}
	section:nth-child(1) {
		--ground: var(--sunlit);
		z-index: 5;
		margin-top: 0;
		color: var(--night);
	}
	section:nth-child(2) {
		--ground: var(--leaf);
		z-index: 4;
		color: var(--night);
	}
	section:nth-child(3) {
		--ground: var(--blade);
		z-index: 3;
		color: #fff;
	}
	section:nth-child(4) {
		--ground: var(--understory);
		z-index: 2;
	}
	section:nth-child(5) {
		z-index: 1;
		border-radius: 0;
		padding-bottom: 64px;
	}
	section:nth-child(n + 2) {
		padding-top: 72px;
	}
	.layers {
		isolation: isolate;
	}
	.part {
		font-size: clamp(1.7rem, 3vw, 2.2rem);
		font-weight: 650;
		letter-spacing: -0.02em;
		line-height: 1.1;
	}
	h3 {
		margin-bottom: 6px;
		color: inherit;
	}
	ul {
		display: flex;
		flex-wrap: wrap;
		gap: 2px 18px;
		margin: 0;
		padding: 0;
		list-style: none;
	}
	a {
		display: inline-block;
		padding-block: 4px;
		color: inherit;
		font-weight: 600;
	}
	@media (max-width: 860px) {
		section {
			grid-template-columns: minmax(0, 1fr);
		}
	}
</style>
