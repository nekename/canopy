<script>
	import { page } from '$app/state';

	let { title, description } = $props();
	const address = 'https://canopy.amankhanna.me';
</script>

<svelte:head>
	<title>{title}</title>
	<meta name="description" content={description} />
	<link rel="canonical" href={address + page.url.pathname} />
	<meta property="og:title" content={title} />
	<meta property="og:description" content={description} />
	<meta property="og:type" content="website" />
	<meta property="og:url" content={address + page.url.pathname} />
	<meta property="og:image" content="{address}/og.jpg" />
	<meta name="twitter:card" content="summary_large_image" />
</svelte:head>
