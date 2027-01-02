<script>
	import '@fontsource-variable/open-sans';
	import '@fontsource-variable/noto-sans-mono';
	import '../app.css';
	import Footer from '#lib/Footer.svelte';
	import Header from '#lib/Header.svelte';

	let { children } = $props();
</script>

<svelte:head>
	<link rel="icon" href="/leaf.svg" type="image/svg+xml" />
</svelte:head>

<Header />
<main>{@render children()}</main>
<Footer />
