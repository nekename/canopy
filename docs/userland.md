# Shell and basic utilities

The shell and the basic utilities are [packages](packages.md), with their recipes in `packages/recipes/core`.

| Part | Source |
| --- | --- |
| Shell, also as `/bin/sh` | [Bash](https://www.gnu.org/software/bash/) |
| fish, as an alternative | [fish](https://fishshell.com/) |
| Prompt of both | [Starship](https://starship.rs/) |
| `fastfetch` | [fastfetch](https://github.com/fastfetch-cli/fastfetch) |
| coreutils, findutils, diffutils, sed, grep | [uutils](https://uutils.org/) |
| Terminal library and database | [ncurses](https://invisible-island.net/ncurses/), which Bash uses |
| `sysctl`, `dmesg`, `vm_stat`, `getconf`, `vipw`, `arch` and others | Apple's system_cmds |
| `ps`, `pkill`, `pgrep`, `last`, `locale`, `finger`, `whois` | Apple's adv_cmds |
| `which`, `hexdump`, `script`, `killall`, `time`, `w` and others | Apple's shell_cmds |
| `column`, `ed`, `rev`, `vis` and others | Apple's text_cmds |
| `gzip`, `compress`, `pax`, `chflags`, `xattr` | Apple's file_cmds |
| `patch`, `awk`, `bc` and `dc` | Apple's, which are FreeBSD's `patch`, the original awk, and Gavin Howard's bc |
| `tar`, `cpio`, `unzip` | [libarchive](https://libarchive.org/), which also writes and reads zip, 7z and others |
| `bzip2`, `xz`, `zstd`, `lz4` | Their own projects |
| `less`, `man`, `nano`, `file`, `tree`, `htop`, `tmux`, `jq`, `rg` | [less](https://www.greenwoodsoftware.com/less/), [mandoc](https://mandoc.bsd.lv/), [nano](https://www.nano-editor.org/), [file](https://www.darwinsys.com/file/), [tree](https://oldmanprogrammer.net/source.php?dir=projects/tree), [htop](https://htop.dev/), [tmux](https://tmux.github.io/), [jq](https://jqlang.org/), [ripgrep](https://github.com/BurntSushi/ripgrep) |
| `git`, `curl`, `ssh`, `rsync` | [Git](https://git-scm.com/), [curl](https://curl.se/), [OpenSSH](https://www.openssh.org/), [rsync](https://rsync.samba.org/) |
| `nc`, `traceroute`, `tcpdump` | See [network.md](network.md) |
| `pw` | FreeBSD's, see [accounts.md](accounts.md) |
| `zpool`, `zfs`, `zdb` | OpenZFS, see [zfs.md](zfs.md) |
| `login`, `passwd`, `su`, `sudo` | See [accounts.md](accounts.md) |
| `ioreg` | Apple's IOKitTools |
| `ifconfig`, `route`, `ping`, `ping6`, `arp`, `ndp`, `netstat` | Apple's network_cmds |
| `mount`, `umount` | Apple's diskdev_cmds |
| `mount_msdos`, `newfs_msdos`, `fsck_msdos` | Apple's msdosfs, as the [driver](extensions.md) |
| IOKit, which finds devices, and libutil | Apple's IOKitUser and libutil, which the FAT tools use |
| `pkg` | Canopy's, on top of Redox's pkgutils, pixi, Homebrew and APT (see [packages.md](packages.md)) |
| `codesign_allocate`, `codesign` | Apple's cctools, and a [stand-in](code-signing.md) |
| `elftrans`, `elftrans-bootstrap`, `elftrans-shell` | PureDarwin's, which run [programs for Linux](linux.md) |

`/bin` is a link to `/usr/bin`. coreutils is a single program, to which the names of the utilities are links. `packages/base` has the [accounts](accounts.md), the shell's settings and `/etc/hosts`.

`/etc/bash.bashrc` and `/etc/fish/conf.d` start Starship. Its settings are in `/etc/starship.toml`, unless there is a `~/.config/starship.toml`. To log in to fish, run `sudo pw usermod <name> -s /bin/fish`. `EDITOR` is nano.

Apple's collections have no usable makefiles, so `packages/recipes/core/apple.sh` compiles the tools that are missing elsewhere one by one. Python is a package, but not in the image.

fastfetch finds out about the processor and memory as on macOS, and about windows and graphics cards as on Linux. Its logo for Canopy is the [leaf](design.md) in block characters.

Bash and nano are licensed under the GPLv3, as is rsync, and fish, Git, htop and tree under the GPLv2, so images that include them have to be distributed with their source. Nothing else links with them.

## Patches

| Project | Purpose |
| --- | --- |
| ctrlc | Do not link the Objective-C runtime and Foundation, which it does not use |
| coreutils | Use the patched ctrlc |
| sed | Let `^` and `$` anchor within groups, as in `\(^a\)` |
| curl | Do not ask [SystemConfiguration](libraries.md) for proxies, as it never has any |
| htop | Do without batteries |
| fish-shell | Watch for changes of universal variables with kqueue, as there is no notifyd |
| fastfetch | Support Canopy, which lacks most of Apple's frameworks, and add its logo |

## Limitations

- Starship does not show batteries or notify, which needs more of macOS.
- fish comes without its manual, and warns when it starts on a terminal that does not answer its questions.
- There are no manual pages for uutils' programs, which explain themselves with `--help`.
- `locate` and `updatedb` from findutils are left out.
- `mount` needs the type of the file system (`-t msdos`), and there is no `/etc/fstab`.
- Only the core of IOKit is there, without the parts for kinds of devices such as USB and power sources.
- The network tools cannot show IPsec settings, except `netstat`.
- `iostat` and `top` are left out, as they need more of IOKit and CoreFoundation than there is. `htop` shows processes.
- Git has no mail, Subversion and graphical commands, which need Perl and Tcl.
- libutil has no `tzlink`, which needs XPC.

Tested in QEMU: 28 checks of findutils, diffutils, sed and grep, and at the console editing a line, stopping and suspending programs, typing and printing UTF-8, sorting and formatting numbers by locale, time zones, some of coreutils, fish, Starship in both shells, and fastfetch. Of the other tools, each has been run at least once, such as packing and unpacking with every format, cloning a repository with Git, and copying with rsync.

The FAT tools and driver were tested in QEMU on a FAT32 partition: reading and writing large files and many small ones, long names, renaming, read-only mounts, checking and formatting. Linux's `fsck.vfat` finds no errors in the result.
