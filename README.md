<img src="branding/leaf.svg" alt="" width="112">

# Canopy

> [!NOTE]
> This is an LLM-assisted project.

**[Website](https://canopy.amankhanna.me)** · [User guide](https://canopy.amankhanna.me/guide) · [Documentation](docs/README.md) · [Discord](https://discord.gg/KrnXgdfYfA)

Canopy is a project that aims to produce a modern, versatile operating system by combining distinct open-source projects, among them Apple's Darwin, FreeBSD, Linux and Redox OS, to achieve 'the best of all worlds'. In particular, Canopy builds on

- the [XNU](https://github.com/apple-oss-distributions/xnu) kernel and [libSystem](https://github.com/apple-oss-distributions/Libsystem) of Apple's [Darwin](https://github.com/apple-oss-distributions) operating system, which blend microkernel modularity with monolithic-level performance and full POSIX compatibility, built and booted without macOS thanks to the work of [PureDarwin](https://puredarwin.org/),
- device drivers from [FreeBSD](https://www.freebsd.org/), including the graphics and Wi-Fi drivers that it takes from [Linux](https://www.kernel.org/), which run on PureDarwin's compatibility layer, itself based on those of [Haiku](https://www.haiku-os.org/) and FreeBSD, and cover a wide range of hardware (only drivers whose licences can be combined with the rest of the system are used; those that are only available under the GPL could be added in the future by running Linux in a process of its own through the [Linux Kernel Library](https://github.com/lkl/linux)),
- userspace utilities and the package manager from the [Redox OS](https://www.redox-os.org/) and [uutils](https://uutils.org/) projects, which provide clean implementations of essential system tools with strong memory safety,
- and other active projects that support the goals of broad compatibility and feature content, while integrating well with the above components, such as [GRUB](https://www.gnu.org/software/grub/), [s6](https://skarnet.org/software/s6/), [OpenZFS](https://openzfs.org/), [Bash](https://www.gnu.org/software/bash/)/[Fish](https://fishshell.com/), [Mesa](https://mesa3d.org/), and [COSMIC](https://system76.com/cosmic).

Canopy is not a fork of PureDarwin, but much of it builds on PureDarwin's work, including the platform driver, the layer that drivers run on, the ports of the graphics drivers and the translator for Linux programs. The documentation lists [what comes from PureDarwin and what Canopy adds](docs/puredarwin.md).

![A terminal and the file manager on the desktop](docs/screenshots/desktop.webp)

| | |
| --- | --- |
| ![Firefox and LibreOffice for Linux, next to each other](docs/screenshots/linux.webp) | ![Installing programs from several sources with pkg](docs/screenshots/packages.webp) |
| ![Tiled windows of the files, settings and htop, in the dark theme](docs/screenshots/tiling.webp) | ![Neovim, htop and fish in a terminal](docs/screenshots/terminal.webp) |
| ![Inkscape with Canopy's logo](docs/screenshots/inkscape.webp) | ![All programs](docs/screenshots/programs.webp) |
| ![The login screen](docs/screenshots/login.webp) | ![The kernel starting, with a logo and a progress bar over its messages](docs/screenshots/starting.webp) |

Canopy aims to be compatible with

- some command-line apps for macOS, built from source,
- most command-line and graphical apps for Linux, Redox OS and other POSIX systems, built from source,
- and existing Linux binaries, whose system calls PureDarwin's [elftrans](docs/linux.md) translates.

`pkg install <name>` finds a program among Canopy's own packages, builds for macOS that run on Canopy, Homebrew's builds for Linux and Debian's packages, so that nobody has to know where it comes from.

Many existing macOS builds of command-line apps also run unmodified, such as those of Node, Python and Neovim. This is a feature of Canopy, but not a goal.

Modifications to each upstream project are kept minimal and kept separately as patch files, allowing for changesets to be easily maintained and re-applied on newer upstream versions.

Canopy also avoids reliance on the proprietary macOS SDK, and ensures cross-platform builds by building the system within a containerised [Podman](https://podman.io/) environment.
