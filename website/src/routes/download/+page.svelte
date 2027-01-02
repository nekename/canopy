<script>
	import Images from '#lib/Images.svelte';
	import Meta from '#lib/Meta.svelte';
	import { repository } from '#lib/site.js';
</script>

<Meta title="Download Canopy" description="Weekly images of Canopy for virtual machines and disks, and how to build one yourself." />

<section class="band">
	<h1>Download Canopy</h1>
	<p class="lead">
		An image is a complete, installed system. Start it in a virtual machine, or write it to a disk or USB drive.
	</p>
	<Images />
	<p class="note">
		Canopy is for trying out, not for anything that you depend on. It needs an x86-64 computer or virtual machine with UEFI
		and a processor from Intel or AMD. <a href="/guide#hardware">Check your hardware</a>, then <a href="/guide#start">follow the guide</a>.
	</p>
</section>

<section class="band rest">
	<div>
		<h2>One download is enough</h2>
		<p>
			Canopy has no versions to wait for. The images are snapshots of a system that changes all the time, and
			<code>pkg update</code> brings any of them up to date. You only need a newer image to start over.
		</p>
	</div>
	<div id="build">
		<h2>Build it yourself</h2>
		<p>
			You need Git, Make, <a href="https://podman.io/">Podman</a>, plenty of disk space and some patience, on any platform. The
			image ends up in <code>out/desktop.img</code>.
		</p>
		<pre>git clone {repository}
cd canopy
git submodule update --init
git submodule update --init --recursive upstream/cosmic-epoch upstream/glib upstream/pcre2
make image IMAGE=desktop
make run IMAGE=desktop</pre>
		<p>The last command starts it in QEMU, with its display at <code>vnc://localhost:5900</code>.</p>
	</div>
</section>

<style>
	.note {
		max-width: 46em;
		margin-top: 28px;
	}
	.rest {
		display: grid;
		grid-template-columns: 1fr 1.3fr;
		gap: 48px 64px;
		background: light-dark(#e2f0e5, #071c11);
	}
	.rest p,
	.rest pre {
		margin-top: 16px;
	}
	@media (max-width: 860px) {
		.rest {
			grid-template-columns: minmax(0, 1fr);
		}
	}
</style>
