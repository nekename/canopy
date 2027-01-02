<script>
	import Meta from '#lib/Meta.svelte';
	import { discord, repository } from '#lib/site.js';

	const contents = [
		['hardware', 'What you need'],
		['start', 'Start it'],
		['first', 'First steps'],
		['programs', 'What programs run'],
		['install', 'Install programs'],
		['update', 'Update'],
		['limits', 'Before you rely on it'],
		['help', 'Get help']
	];

	// COSMIC's defaults, each with Super
	const keys = [
		['', 'Search for programs and windows'],
		['A', 'Show all programs'],
		['T', 'Open a terminal'],
		['F', 'Open your files'],
		['Y', 'Arrange windows next to each other, or stop doing so'],
		['Q', 'Close the window'],
		['W', 'Show all workspaces'],
		['Esc', 'Lock the screen']
	];

	const kinds = [
		{
			title: 'Canopy’s own',
			what: 'The desktop and its programs, the command line, languages and common libraries, built from source for Canopy.',
			limits: 'None: full speed, and full access to the system. What is missing is whatever nobody has packaged yet.',
			use: 'Used first, whenever there is one.'
		},
		{
			title: 'Programs for Linux',
			what: 'Existing x86-64 programs, both for the command line and with windows: Firefox, Chromium, LibreOffice, GTK and KDE programs, and most of what Homebrew and Debian have.',
			limits:
				'No virtual machine is involved, but PureDarwin’s elftrans translates each system call, so programs that make many are slower. They only see your files in /Users, debuggers such as gdb cannot run programs, and OpenGL works through EGL but not GLX.',
			use: 'The way to run most graphical programs. The Linux system that they share takes about 400 MB.'
		},
		{
			title: 'Command-line programs for macOS',
			what: 'Many unmodified x86-64 builds, such as those of Neovim, GitHub’s gh and ripgrep.',
			limits:
				'A welcome extra rather than a goal. About 60% of the popular ones that we tried run. Many of the others need parts of macOS that Canopy does not have.',
			use: 'pkg only offers those that are known to run.'
		},
		{
			title: 'Apps for macOS with windows',
			what: 'These do not run, and are not planned.',
			limits: 'They need AppKit and the rest of Apple’s closed frameworks.',
			use: 'Look for the version for Linux instead.'
		}
	];
</script>

<Meta title="User guide – Canopy" description="Starting Canopy, which programs run on it and how well, and how to install and update them." />

<div class="guide">
	<nav aria-label="On this page">
		{#each contents as [id, name] (id)}<a href="#{id}">{name}</a>{/each}
	</nav>

	<article>
		<h1>User guide</h1>
		<p class="lead">
			What you need to start Canopy and find your way around. The <a href="/docs/" rel="external">documentation</a> has the
			details.
		</p>

		<h2 id="hardware">What you need</h2>
		<p>
			A virtual machine is the best way to try Canopy, as that is where it has been tested. It should also start on a real
			computer, but nobody has tried yet, so use one whose disk you can do without.
		</p>
		<ul>
			<li><strong>Processor:</strong> a 64-bit one from Intel since 2008, or from AMD since Bulldozer and Jaguar (2011). Nobody has
				tried one from AMD or a newer Atom yet.</li>
			<li><strong>Firmware:</strong> UEFI, with Secure Boot turned off.</li>
			<li><strong>Memory:</strong> 4 GB for the desktop, 2 GB for a server.</li>
			<li><strong>Disk:</strong> at least 8 GB for the desktop, 4 GB for a server.</li>
			<li>
				<strong>Graphics:</strong> any card shows a picture. Acceleration needs one from
				<a href="/docs/graphics.html" rel="external">Intel, AMD or NVIDIA with a driver</a>.
			</li>
			<li>
				<strong>Network:</strong> most <a href="/docs/freebsd.html#network" rel="external">wired cards and USB adapters</a>, and
				some <a href="/docs/freebsd.html#wi-fi" rel="external">Wi-Fi cards from Intel and Realtek</a>.
			</li>
		</ul>

		<h2 id="start">Start it</h2>
		<p>
			<a href="/download">Download an image</a> and unpack it if it is compressed. It is an installed system already, so there
			is no installer to go through. The commands below call it <code>desktop.img</code>.
		</p>
		<h3>In a virtual machine</h3>
		<p>
			With <a href="https://www.qemu.org/">QEMU</a> on Linux, this starts the desktop in a window. The two files for the firmware are
			part of OVMF, and other distributions than Debian and Ubuntu keep them elsewhere.
		</p>
		<pre>cp /usr/share/OVMF/OVMF_VARS_4M.fd vars.fd
qemu-system-x86_64 -machine q35,accel=kvm -cpu Skylake-Client,-hle,-rtm \
    -m 4G -smp 4 -vga none -device virtio-vga \
    -device qemu-xhci -device usb-tablet \
    -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd \
    -drive if=pflash,format=raw,file=vars.fd \
    -drive format=raw,file=desktop.img</pre>
		<h3>On a computer</h3>
		<p>
			Write the image to a USB drive or a disk, and choose it in the firmware’s boot menu. <strong>This erases everything on
			that disk</strong>, so check its name with <code>lsblk</code> first. Canopy uses as much space as the image has, even if the disk
			is larger.
		</p>
		<pre>sudo dd if=desktop.img of=/dev/sdX bs=4M conv=fsync status=progress</pre>

		<h2 id="first">First steps</h2>
		<p>
			Log in as <code>canopy</code> with the password <code>canopy</code>. Everybody knows that password, so change it before you do
			anything else. Open a terminal and run:
		</p>
		<pre>passwd
sudo passwd root</pre>
		<p>
			The network works by itself when a cable is connected, and Wi-Fi networks are in the settings, as are
			Bluetooth keyboards and mice. These keys help on the
			desktop, where Super is the Windows key:
		</p>
		<dl class="keys">
			{#each keys as [key, action] (key)}
				<dt><kbd>Super</kbd>{#if key}&nbsp;<kbd>{key}</kbd>{/if}</dt>
				<dd>{action}</dd>
			{/each}
		</dl>
		<p>
			To log in from another computer, turn on the SSH server with
			<code>sudo touch /etc/s6/services/default/contents.d/sshd</code> and restart.
		</p>

		<h2 id="programs">What programs run</h2>
		<p>Canopy runs programs of several kinds side by side. Where one comes from decides how well it fits in.</p>
		{#each kinds as { title, what, limits, use } (title)}
			<section>
				<h3>{title}</h3>
				<dl>
					<dt>What</dt>
					<dd>{what}</dd>
					<dt>Limits</dt>
					<dd>{limits}</dd>
					<dt>Advice</dt>
					<dd>{use}</dd>
				</dl>
			</section>
		{/each}
		<p>
			Programs for Linux, FreeBSD and Redox OS that come with their source can often be
			<a href="/docs/libraries.html" rel="external">built for Canopy</a> as well.
		</p>

		<h2 id="install">Install programs</h2>
		<p><code>pkg</code> finds programs by their name, wherever they come from:</p>
		<pre>pkg search editor         # look for something
pkg install neovim        # install it
pkg list                  # see what is installed
pkg remove neovim         # remove it</pre>
		<p>
			It takes each program from the first place that has it: Canopy’s own packages, builds for macOS that are known to run,
			Homebrew, then Debian. To choose yourself, put the source in front, as in <code>pkg install debian:vim</code>. Programs with
			windows then appear in the desktop’s list of programs.
		</p>

		<h2 id="update">Update</h2>
		<p>Canopy changes all the time instead of having versions. One command updates the system and all programs:</p>
		<pre>pkg update</pre>
		<p>
			Files that you have changed are kept. Restart after an update of the kernel. If the new one does not start, choose
			<em>Canopy with the previous kernel</em> in the boot menu.
		</p>
		<p>
			Do not turn the computer off in the middle of an update, as that can leave a mix of old and new files behind. The weekly
			images are only for new installations.
		</p>

		<h2 id="limits">Before you rely on it</h2>
		<ul>
			<li>
				<strong>It is not secure yet.</strong> The kernel’s cryptography <a href="/docs/corecrypto.html" rel="external">has not been
				reviewed</a>, and the signatures of programs <a href="/docs/code-signing.html" rel="external">are not checked</a>. Keep
				secrets off it.
			</li>
			<li><strong>Keep backups.</strong> This is an early system with its own kernel and drivers.</li>
			<li><strong>Laptops</strong> cannot sleep, and their touchpads have not been tried on real hardware. Bluetooth is only for
				keyboards and mice.</li>
			<li>
				<strong>Videos</strong> in H.264 and HEVC, as in most MP4 files, do not play in Canopy’s own player because of patents.
				Firefox plays H.264.
			</li>
			<li><strong>Web pages</strong> need a browser such as Firefox. The small one that is included has no JavaScript.</li>
		</ul>

		<h2 id="help">Get help</h2>
		<p>
			Ask on <a href={discord}>Discord</a>, or <a href="{repository}/issues">report a problem on GitHub</a>. Reports from real hardware
			are especially welcome, including those that say that everything works.
		</p>
	</article>
</div>

<style>
	.guide {
		display: grid;
		grid-template-columns: 220px minmax(0, 1fr);
		gap: 72px;
		padding: clamp(40px, 6vw, 72px) var(--gutter) 104px;
	}
	nav {
		position: sticky;
		top: 96px;
		display: grid;
		align-self: start;
	}
	nav a {
		padding: 7px 0;
		color: var(--muted);
		text-decoration: none;
	}
	nav a:hover {
		color: var(--link);
	}
	article {
		max-width: 780px;
	}
	article > :global(p),
	article > ul,
	article > pre {
		margin-top: 16px;
	}
	h2 {
		margin-top: 72px;
	}
	article > h3 {
		margin-top: 32px;
	}
	ul {
		display: grid;
		gap: 10px;
		padding-left: 1.2em;
	}
	section {
		margin-top: 16px;
		padding: 24px 26px;
		border: 1px solid var(--line);
		border-radius: 16px;
		background: var(--surface);
	}
	dl {
		display: grid;
		grid-template-columns: 76px minmax(0, 1fr);
		gap: 8px 16px;
		margin: 14px 0 0;
	}
	dt {
		color: var(--link);
		font-weight: 650;
	}
	dd {
		margin: 0;
	}
	.keys {
		grid-template-columns: 130px minmax(0, 1fr);
		margin-top: 16px;
	}
	kbd {
		padding: 3px 9px;
		border: 1px solid var(--line);
		border-bottom-width: 2px;
		border-radius: 7px;
		background: var(--surface);
		color: var(--text);
		font: 600 0.85rem 'Open Sans Variable', sans-serif;
	}
	@media (max-width: 860px) {
		.guide {
			grid-template-columns: minmax(0, 1fr);
			gap: 36px;
		}
		nav {
			position: static;
			grid-template-columns: 1fr 1fr;
			column-gap: 20px;
		}
		h2 {
			margin-top: 56px;
		}
	}
	@media (max-width: 520px) {
		section dl {
			grid-template-columns: minmax(0, 1fr);
			gap: 2px;
		}
		section dd {
			margin-bottom: 10px;
		}
	}
</style>
