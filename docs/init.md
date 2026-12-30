# Init system

[s6](https://skarnet.org/software/s6/) starts and supervises everything that runs on Canopy. `init/build.sh` builds it, compiles the services and puts both in `/build/init`, which becomes part of the root filesystem.

- **Process 1:** The kernel always starts `/sbin/launchd`. Here it is a short script that makes the root filesystem writable, sets the hostname, prepares `/run` and becomes `s6-svscan`, which restarts services that exit.
- **Services:** s6-rc starts the services in `init/services`, in the order of their dependencies. The `default` bundle lists what starts at boot. The database is compiled during the build, by a copy of s6-rc for the build machine.
- **Console:** The `console` service runs a login shell for root on `/dev/console` (see [userland.md](userland.md)). The first service to open the console gets it as its terminal, so others only write to it from a child process.
- **Logs:** What services without a log of their own print goes to `/run/uncaught-logs`.
- **Shutdown:** `/sbin/reboot` and `/sbin/halt` stop the services, then leave the rest to the kernel, which ends the remaining processes, unmounts the filesystems and restarts the machine or turns it off.
- **Failure:** If `s6-svscan` cannot go on, it shows the last log messages on the console and restarts the machine.

The scripts are written in execline, which comes with s6, so that starting the system does not depend on a shell.

## Differences from Linux

- s6-linux-init is not used, as it depends on Linux.
- Processes cannot send signals to process 1, not even as root. s6 is controlled through a named pipe instead.
- The kernel sends process 1 SIGTERM while shutting down and panics if it exits, so s6-svscan ignores the signal.
- `/run` is on the root filesystem and is emptied at boot, as there is no tmpfs.

## Patches

| Project | Purpose |
| --- | --- |
| skalibs | Do not report readable files as hung up, which stops s6-svscan on Apple's systems |

## Limitations

- Anyone at the console is root, as there is no login yet. Apple's system_cmds has one.
- Nothing plays launchd's other part, the Mach bootstrap server through which programs find services such as notifyd and configd. It does not need to be process 1, as processes inherit its port from their parent.
- `init/remount-root.c` stands in for the tools of OpenZFS.

Tested in QEMU: starting services in order, restarting one that exits, restarting the machine and turning it off, and what happens when s6-svscan fails. `check-libsystem` and `check-corefoundation` are services that check these libraries at every boot.
