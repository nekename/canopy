# Shell and basic utilities

The shell and the basic utilities are [packages](packages.md), with their recipes in `packages/recipes/core`.

| Part | Source |
| --- | --- |
| Shell, also as `/bin/sh` | [Bash](https://www.gnu.org/software/bash/) |
| coreutils, findutils, diffutils, sed, grep | [uutils](https://uutils.org/) |
| Terminal library and database | [ncurses](https://invisible-island.net/ncurses/), which Bash uses |
| `sysctl` | Apple's system_cmds |
| `pkg` | Redox's pkgutils (see [packages.md](packages.md)) |

`/bin` is a link to `/usr/bin`. coreutils is a single program, to which the names of the utilities are links. `packages/base` has the accounts and the shell's settings.

Bash is licensed under the GPLv3, so images that include it have to be distributed with its source. Nothing else links with it.

## Patches

| Project | Purpose |
| --- | --- |
| ctrlc | Do not link the Objective-C runtime and Foundation, which it does not use |
| coreutils | Use the patched ctrlc |

## Limitations

- There are no passwords. The console starts a shell for root without asking for one (see [init.md](init.md)).
- `locate` and `updatedb` from findutils are left out, and uutils' grep has no `egrep` and `fgrep`.
- There is no awk, tar, ps, pager other than `more`, editor or manual, and nothing to compress files with.

Tested in QEMU: 28 checks of findutils, diffutils, sed and grep, and at the console editing a line, stopping and suspending programs, typing and printing UTF-8, sorting and formatting numbers by locale, time zones, and some of coreutils.
