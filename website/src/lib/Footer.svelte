<script>
	import { discord, puredarwin, releases, repository } from '#lib/site.js';
</script>

<footer>
	<div class="about">
		<img src="/leaf-white.svg" alt="" width="56" height="56" />
		<p>
			Canopy is an LLM-assisted project. Its own scripts and tools are under the MIT licence, and everything it builds on
			keeps the licence of its project. It is not affiliated with Apple or with any of the projects named here.
		</p>
	</div>
	<nav aria-label="Footer">
		<div>
			<a href="/guide">User guide</a>
			<a href="/docs/" rel="external">Documentation</a>
			<a href="/download">Download</a>
		</div>
		<div>
			<a href={repository}>Source code</a>
			<a href={releases}>Releases</a>
			<a href="{repository}/issues">Report a problem</a>
		</div>
		<div>
			<a href={discord}>Discord</a>
			<a href={puredarwin}>PureDarwin</a>
		</div>
	</nav>
</footer>

<style>
	footer {
		display: flex;
		flex-wrap: wrap;
		justify-content: space-between;
		gap: 36px 64px;
		padding: 56px var(--gutter);
		background: var(--night);
		border-top: 1px solid #1c3a29;
		color: #a9c2b1;
		font-size: 0.95rem;
	}
	.about {
		display: flex;
		flex: 1 1 360px;
		gap: 16px;
		max-width: 560px;
	}
	.about img {
		flex: none;
	}
	nav {
		display: flex;
		flex-wrap: wrap;
		gap: 24px 48px;
	}
	nav div {
		display: grid;
		align-content: start;
	}
	a {
		padding-block: 6px;
		color: var(--mist);
		text-decoration: none;
	}
	a:hover {
		color: var(--sunlit);
	}
</style>
