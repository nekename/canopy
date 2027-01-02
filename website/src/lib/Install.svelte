<script>
	// What pkg prints for a program from each source, shortened
	const programs = [
		{
			name: 'python',
			source: 'Canopy',
			text: 'The system itself, and common programs that need changes to run. Built for Canopy, with nothing in between.',
			output: `Fetch complete.

Packages to install:
  + python

  Download size:  21.5 MB
  Install size:   72.7 MB

Commit complete.`
		},
		{
			name: 'neovim',
			source: 'conda-forge',
			text: 'Command-line programs built for macOS that are known to run on Canopy’s kernel as they are.',
			output: `pkg: nvim from macos
(installed) nvim 0.13.0
└── exposed       + nvim`
		},
		{
			name: 'uv',
			source: 'Homebrew',
			text: 'Current releases of thousands of command-line programs, in their builds for Linux.',
			output: `pkg: uv from homebrew
==> Fetching downloads for: uv
==> Pouring uv--0.14.0.x86_64_linux.bottle.tar.gz
🍺  /home/linuxbrew/.linuxbrew/Cellar/uv/0.14.0: 17 files, 47.5MB`
		},
		{
			name: 'firefox-esr',
			source: 'Debian',
			text: 'Desktop programs for Linux. They turn up in the list of programs, with their icons.',
			output: `pkg: firefox-esr from debian
Reading package lists...
Building dependency tree...
Need to get 79.9 MB of archives.
Setting up firefox-esr (153.9.0esr-1~deb13u1) ...`
		}
	];
	let chosen = $state(0);
	const program = $derived(programs[chosen]);
</script>

<div class="install">
	<div class="names" role="group" aria-label="Program to install">
		{#each programs as { name, source }, index (name)}
			<button aria-pressed={index === chosen} onclick={() => (chosen = index)}>
				<strong>{name}</strong>
				<span>{source}</span>
			</button>
		{/each}
	</div>
	<div class="result" aria-live="polite">
		<pre><b>canopy</b> in <i>~</i>
<b>»</b> pkg install {program.name}
{program.output}</pre>
		<p>{program.text}</p>
	</div>
</div>

<style>
	.install {
		display: grid;
		grid-template-columns: 300px minmax(0, 1fr);
		gap: 20px;
		margin-top: 40px;
	}
	.names {
		display: grid;
		gap: 8px;
		align-content: start;
	}
	button {
		display: flex;
		align-items: baseline;
		justify-content: space-between;
		gap: 12px;
		min-height: 58px;
		padding: 14px 18px;
		border: 1px solid var(--line);
		border-radius: 12px;
		background: var(--surface);
		color: var(--text);
		font: inherit;
		text-align: left;
		cursor: pointer;
	}
	button:hover {
		border-color: var(--leaf);
	}
	button[aria-pressed='true'] {
		border-color: var(--blade);
		background: var(--blade);
		color: #fff;
	}
	strong {
		font-family: var(--mono);
		font-size: 0.95em;
		font-weight: 600;
	}
	button span {
		font-size: 0.92rem;
	}
	pre {
		min-height: 300px;
	}
	pre b {
		color: var(--sunlit);
	}
	pre i {
		color: #6fc7c2;
		font-style: normal;
	}
	.result p {
		margin-top: 14px;
		color: var(--muted);
	}
	@media (max-width: 760px) {
		.install {
			grid-template-columns: minmax(0, 1fr);
		}
		.names {
			grid-template-columns: 1fr 1fr;
		}
		button {
			display: grid;
			gap: 0;
			padding: 10px 14px;
		}
	}
</style>
