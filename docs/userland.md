# Shell and basic utilities

The shell and the basic utilities are [packages](packages.md), with their recipes in `packages/recipes/core`.

| Part | Source |
| --- | --- |
| Shell, also as `/bin/sh` | [Bash](https://www.gnu.org/software/bash/) |
| coreutils, findutils, diffutils, sed, grep | [uutils](https://uutils.org/) |
| Terminal library and database | [ncurses](https://invisible-island.net/ncurses/), which Bash uses |
| `sysctl` | Apple's system_cmds |
| `ioreg` | Apple's IOKitTools |
| `ifconfig`, `route`, `ping`, `ping6`, `arp`, `ndp`, `netstat` | Apple's network_cmds |
| `mount`, `umount` | Apple's diskdev_cmds |
| `mount_msdos`, `newfs_msdos`, `fsck_msdos` | Apple's msdosfs, as the [driver](extensions.md) |
| IOKit, which finds devices, and libutil | Apple's IOKitUser and libutil, which the FAT tools use |
| `pkg` | Redox's pkgutils (see [packages.md](packages.md)) |

`/bin` is a link to `/usr/bin`. coreutils is a single program, to which the names of the utilities are links. `packages/base` has the accounts, the shell's settings and `/etc/hosts`.

Bash is licensed under the GPLv3, so images that include it have to be distributed with its source. Nothing else links with it.

## Patches

| Project | Purpose |
| --- | --- |
| ctrlc | Do not link the Objective-C runtime and Foundation, which it does not use |
| coreutils | Use the patched ctrlc |

## Limitations

- There are no passwords. The console starts a shell for root without asking for one (see [init.md](init.md)).
- `locate` and `updatedb` from findutils are left out, and uutils' grep has no `egrep` and `fgrep`.
- `mount` needs the type of the file system (`-t msdos`), and there is no `/etc/fstab`.
- Only the core of IOKit is there, without the parts for kinds of devices such as USB and power sources.
- `traceroute` is left out, as it needs libpcap, and the network tools cannot show IPsec settings, except `netstat`.
- libutil has no `tzlink`, which needs XPC.
- There is no awk, tar, ps, pager other than `more`, editor or manual, and nothing to compress files with.

Tested in QEMU: 28 checks of findutils, diffutils, sed and grep, and at the console editing a line, stopping and suspending programs, typing and printing UTF-8, sorting and formatting numbers by locale, time zones, and some of coreutils.

The FAT tools and driver were tested in QEMU on a FAT32 partition: reading and writing large files and many small ones, long names, renaming, read-only mounts, checking and formatting. Linux's `fsck.vfat` finds no errors in the result.
