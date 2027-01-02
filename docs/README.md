# Canopy's documentation

These notes describe how Canopy is put together: what it takes from each project, what it changes there and why, what does not work, and what has been tested. They are for people who want to know how it works or to work on it.

To install and use Canopy, start with the [user guide](https://canopy.amankhanna.me/guide).

| To find out about | Read |
| --- | --- |
| The images, and starting them | [Images and boot loader](boot.md) |
| Where programs come from, and how packages are built | [Packages](packages.md) |
| Whether your hardware is supported | [Kernel](kernel.md#cpu-support), [graphics](graphics.md) and [FreeBSD's drivers](freebsd.md) |
| What comes from PureDarwin, and what Canopy adds | [PureDarwin](puredarwin.md) |
| Running programs for Linux | [Linux programs](linux.md) |
| Security | [Code signing](code-signing.md) and [corecrypto](corecrypto.md) |
| Building Canopy | [Toolchain](toolchain.md) and [packages](packages.md) |

Everything is built in a container with Podman, on any platform: `make image IMAGE=desktop` builds the desktop image, and `make run IMAGE=desktop` starts it.

Each upstream project is a submodule in `upstream`, and Canopy's changes to it are patches in `patches`. They are listed in the notes on the part that they belong to.
