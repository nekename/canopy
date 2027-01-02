<script>
	import { page } from '$app/state';
	import { discord, puredarwin, repository } from '#lib/site.js';

	const links = [
		['/guide', 'Guide'],
		['/docs/', 'Docs'],
		['/download', 'Download'],
		[discord, 'Discord'],
		[repository, 'GitHub']
	];
</script>

<!-- book/theme/header.hbs has the same for the documentation. -->
<div class="thanks">
	<span>Canopy wouldn't be possible without</span>
	<a href={puredarwin}><img src="/puredarwin.svg" alt="PureDarwin" width="127" height="26" /></a>
	<a class="address" href={puredarwin}>puredarwin.org</a>
</div>
<header>
	<a class="name" href="/"><img src="/leaf.svg" alt="" width="40" height="40" />Canopy</a>
	<nav aria-label="Main">
		{#each links as [href, name] (href)}
			<a {href} aria-current={page.url.pathname === href ? 'page' : undefined} rel={href === '/docs/' ? 'external' : undefined}>
				{name}
			</a>
		{/each}
	</nav>
</header>

<style>
	.thanks {
		display: flex;
		flex-wrap: wrap;
		align-items: center;
		justify-content: center;
		gap: 4px 12px;
		padding: 9px 20px;
		background: #000;
		color: #fff;
		font-size: 0.9rem;
	}
	.thanks a {
		color: #fff;
	}
	header {
		position: sticky;
		top: 0;
		z-index: 10;
		display: flex;
		flex-wrap: wrap;
		align-items: center;
		justify-content: space-between;
		gap: 0 24px;
		padding: 6px var(--gutter);
		background: var(--glass);
		border-bottom: 1px solid var(--line);
		backdrop-filter: blur(18px);
	}
	header a {
		color: var(--text);
		text-decoration: none;
	}
	.name {
		display: flex;
		align-items: center;
		gap: 4px;
		margin-left: -6px;
		font-size: 1.25rem;
		font-weight: 600;
	}
	nav {
		display: flex;
		gap: 2px;
		margin-right: -12px;
	}
	nav a {
		padding: 10px 12px;
		border-radius: 8px;
		font-size: 0.97rem;
	}
	nav a:hover,
	nav a[aria-current] {
		color: var(--link);
	}
	nav a[aria-current] {
		font-weight: 650;
	}
	@media (max-width: 600px) {
		.address {
			display: none;
		}
		header {
			padding-inline: 12px;
		}
		.name {
			margin-left: 0;
		}
		nav {
			width: 100%;
			margin: 0;
			justify-content: space-between;
		}
		nav a {
			padding: 6px 8px 10px;
		}
	}
</style>
