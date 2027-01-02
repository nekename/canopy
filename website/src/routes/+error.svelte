<script>
	import { page } from '$app/state';
</script>

<svelte:head><title>Canopy</title></svelte:head>

<section class="band">
	<h1>{page.status === 404 ? 'There is nothing here' : 'Something went wrong'}</h1>
	<p class="lead">
		The page may have moved. Try the <a href="/">start page</a>, the <a href="/guide">user guide</a> or the
		<a href="/docs/" rel="external">documentation</a>.
	</p>
</section>

<style>
	section {
		min-height: 55vh;
	}
</style>
