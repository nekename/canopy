<script>
	import Gallery from '#lib/Gallery.svelte';
	import Install from '#lib/Install.svelte';
	import Layers from '#lib/Layers.svelte';
	import Meta from '#lib/Meta.svelte';
	import Status from '#lib/Status.svelte';
	import { hero } from '#lib/screenshots.js';
	import { discord, puredarwin, repository } from '#lib/site.js';
</script>

<Meta
	title="Canopy: built from the best of open source"
	description="An operating system built from the best of open source: Apple's XNU kernel, FreeBSD drivers, a userland from Redox OS and uutils, and the COSMIC desktop."
/>

<section class="hero">
	<div class="card">
		<h1>Built from the best of open source</h1>
		<p>
			An operating system with Apple’s XNU kernel, FreeBSD drivers, a userland from Redox OS and uutils, and the COSMIC
			desktop.
		</p>
		<div class="actions">
			<a class="button" href="/download">Download</a>
			<a class="button quiet" href="/guide">Read the guide</a>
		</div>
	</div>
	<div class="screen">
		<enhanced:img src={hero} alt="Canopy’s desktop, with a terminal and the file manager over a wallpaper of leaves" sizes="(max-width: 1100px) 92vw, 1040px" fetchpriority="high" />
	</div>
</section>

<section class="band goals">
	<h2>Why put a system together like this?</h2>
	<div>
		<p>
			Free operating systems have each got something very right. Darwin has a superb kernel, FreeBSD has drivers that
			anyone may reuse, Linux has the programs, Redox has clean and memory-safe tools. Usually, choosing one means giving
			up the others.
		</p>
		<p>
			Canopy tries not to choose. It aims to be a modern, versatile system for everyday use, where each part is there
			because it is the best one for its job, and where you never have to think about which project it came from.
		</p>
		<p>
			Much of this rests on <a href={puredarwin}>PureDarwin</a>, which made Darwin start without macOS and made its kernel
			run drivers from FreeBSD and Linux, as well as programs for Linux. Canopy is a separate system rather than a fork, and the
			documentation lists <a href="/docs/puredarwin.html" rel="external">what comes from PureDarwin and what
			Canopy adds</a>.
		</p>
	</div>
</section>

<Layers />

<section class="band">
	<h2>Ask for a program by its name</h2>
	<p class="lead">
		<code>pkg install</code> looks in four places and takes the program from the first that has it. Updating, searching and
		removing work the same way for all of them.
	</p>
	<Install />
</section>

<section class="band shots" id="screenshots">
	<h2>What it looks like</h2>
	<Gallery />
</section>

<section class="band">
	<h2>How far along it is</h2>
	<p class="lead">
		Canopy starts, runs a full desktop and installs programs. It is also young: so far, it has only been tested in virtual
		machines.
	</p>
	<Status />
</section>

<section class="band built">
	<h2>Made to be taken apart</h2>
	<dl>
		<div>
			<dt>Close to upstream</dt>
			<dd>
				Every project is used in its original form. Canopy’s changes are small patches next to it, each with its reason in the
				<a href="/docs/" rel="external">documentation</a>, so new versions are easy to follow.
			</dd>
		</div>
		<div>
			<dt>Built on any platform</dt>
			<dd>
				You need neither a Mac nor Apple’s SDK. Once you have the source, <code>make image</code> builds the
				whole system in a container. The <a href="/download#build">download page</a> has all the commands.
			</dd>
		</div>
		<div>
			<dt>Free to pass on</dt>
			<dd>
				Everything in an image may be distributed, and GPL-only code stays out of the kernel and its drivers.
			</dd>
		</div>
	</dl>
</section>

<section class="join">
	<div>
		<h2>Come and try it</h2>
		<p>Start it in a virtual machine, tell us what breaks, or help to get it running on your hardware.</p>
		<div class="actions">
			<a class="button" href="/download">Download Canopy</a>
			<a class="button quiet" href={discord}>Join the Discord</a>
			<a class="button quiet" href={repository}>See the code</a>
		</div>
	</div>
</section>

<style>
	.hero,
	.join {
		background: center top / cover;
		background-image: url('#lib/generated/day.webp');
	}
	@media (prefers-color-scheme: dark) {
		.hero,
		.join {
			background-image: url('#lib/generated/night.webp');
		}
	}
	.hero {
		display: grid;
		justify-items: center;
		gap: 40px;
		padding: clamp(36px, 6vw, 72px) 20px 0;
	}
	.card,
	.join div:first-child {
		max-width: 760px;
		padding: clamp(28px, 5vw, 52px);
		border-radius: 24px;
		background: var(--glass);
		backdrop-filter: blur(22px);
		text-align: center;
	}
	.card > p,
	.join div > p {
		text-wrap: balance;
		margin-top: 18px;
		font-size: 1.15rem;
	}
	.card .actions,
	.join .actions {
		justify-content: center;
		max-width: none;
		padding: 0;
		background: none;
		backdrop-filter: none;
	}
	.screen {
		width: min(1040px, 100%);
		margin-bottom: -90px;
		border: 1px solid rgb(4 20 12 / 0.35);
		border-radius: 16px;
		box-shadow: 0 24px 60px rgb(4 20 12 / 0.45);
		overflow: hidden;
	}
	.screen :global(img) {
		width: 100%;
	}
	.goals {
		display: grid;
		grid-template-columns: 1fr 1.5fr;
		gap: 24px 56px;
		padding-top: calc(90px + clamp(56px, 8vw, 104px));
	}
	.goals p {
		font-size: 1.15rem;
	}
	.goals p + p {
		margin-top: 18px;
	}
	.shots,
	.built {
		background: light-dark(#e2f0e5, #071c11);
	}
	dl {
		display: grid;
		grid-template-columns: repeat(3, minmax(0, 1fr));
		gap: 32px 48px;
		margin: 36px 0 0;
	}
	dt {
		color: var(--heading);
		font-size: 1.2rem;
		font-weight: 650;
	}
	dd {
		margin: 8px 0 0;
	}
	.join {
		display: grid;
		justify-items: center;
		padding: clamp(56px, 9vw, 120px) 20px;
		background-position: center bottom;
	}
	@media (max-width: 860px) {
		.goals,
		dl {
			grid-template-columns: minmax(0, 1fr);
		}
		.screen {
			margin-bottom: -48px;
		}
		.goals {
			padding-top: 104px;
		}
	}
</style>
