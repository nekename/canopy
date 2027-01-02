# Linux programs

Canopy runs existing programs for Linux on x86-64 with PureDarwin's [elftrans](https://github.com/PureDarwin/PureDarwin/tree/main/src/Tools/elftrans), which translates their system calls. There is no virtual machine and no Linux kernel: they are ordinary processes of Canopy, next to its own.

elftrans, its scripts and PDEventFD are PureDarwin's work. Canopy adds the [patches](#patches) below, `elftrans-menu`, and installing programs for Linux with `pkg`.

`pkg install` [does all of this by itself](packages.md#programs-from-elsewhere) for programs that are only there for Linux. To use the system directly:

```
sudo elftrans-bootstrap       # downloads Debian 13 to /var/linux/debian
elftrans-shell                # opens a shell in it
elftrans-shell -s apt install python3
elftrans-shell python3 script.py
```

`elftrans-bootstrap` also takes the name of another distribution. It creates an account there for the user that runs it with `sudo`.

Programs see `/Users` under the same name, and start in the current folder if it is in there. Their own settings are in the home folder of the Linux system, `/var/linux/debian/home`. The rest of Canopy's files are hidden from them.

On the [desktop](desktop.md), programs show their windows through Wayland or X11, and play sound through PipeWire. Those that are installed appear in the list of programs with their icons, and open files and links. Files that Canopy's own programs know still open in those by default, except for web pages:

```
elftrans-shell -s apt install firefox-esr
```

| Part | Purpose |
| --- | --- |
| `elftrans` | Loads a program for Linux and carries out its system calls |
| `elfaot` | Replaces the system calls in a program with breakpoints, the first time that it runs. It finds them with [Capstone](https://www.capstone-engine.org/) |
| `elftrans-bootstrap`, `elftrans-shell` | Download a Linux system and run programs in it |
| `elftrans-menu` | Lists the programs of a Linux system on the desktop, in `/usr/local/share/applications`. `elftrans-shell` runs it after each command as root |
| PDEventFD | [Kernel extension](extensions.md) for event counters (`eventfd`) |

elftrans keeps the low 4 GB of memory free for programs, which the linker only does without chained fixups and with `-no_huge`. The [kernel](kernel.md) needs patches 0017 to 0019.

## Patches

| Patch | Purpose |
| --- | --- |
| 0001 | Read monotonic time as Canopy's libSystem does |
| 0002 | Check the download with `sha256sum`, as there is no `shasum` |
| 0003 | Save registers on a stack of elftrans's own. Go's stacks are too small for them |
| 0004 | Resolve links in `/proc/self/exe`, from which Java finds its files |
| 0005 | Keep a signal at the start of a system call from overwriting the program's registers, which made programs in Go crash |
| 0006 | Clear memory that programs give back (`MADV_DONTNEED`), which allocators rely on |
| 0007 | Report that there are no files without a name (`O_TMPFILE`), so that programs make one with a name |
| 0008 | Find the sockets for X11 in `/tmp`, and pass on the one for Wayland |
| 0009 | Run `elftrans-menu` after commands as root and for a new system |
| 0010 | Show `/Users` to programs, and start them in the current folder |

## Limitations

- There is no `ptrace`, so `gdb` and `strace` cannot run programs.
- Programs cannot choose their processors, change the size of pipes, set the clock or use UDP-Lite.
- `tcflush` on a pseudoterminal does not discard the same data as on Linux.
- Each system call costs a trap, so programs that make many are slower than on Linux.
- `/dev/tty` cannot be waited for with `poll`. The terminal itself can.
- A Linux system takes at least 400 MB, which both images have room for. For one with many programs, mount another file system on `/var/linux` first.
- Graphical programs have a D-Bus session of their own, so they do not reach Canopy's portals.
- Linux programs cannot open files outside of `/Users`, such as those in `/tmp`.
- If two Linux systems have the same program, the desktop only lists one of them.
- Programs that only use OpenGL through GLX do not work, as with [X11 programs of Canopy's own](desktop.md#limitations). Chromium draws without OpenGL by default.
- OpenGL and Vulkan have only been tried without acceleration, as QEMU has none to offer here.

## Tests

Tested in QEMU:

- elftrans's own test programs, except `hello-sud`, which is for macOS.
- On Debian 13: installing about 280 packages with apt, GCC and G++ with threads and exceptions, building zlib, Python with virtual environments, NumPy and HTTPS, Git, Perl, Node.js, Rust, and Java. Go compiled and ran a program 120 times in a row, and passes the tests of a larger project.
- As an ordinary user, also on the desktop image: a fresh Debian from `elftrans-bootstrap`.
- At the console: Bash with job control, vim, less, pipes and exit codes.
- Python's own tests: 426 of 442 files pass. Of the other 16, `test_ensurepip`, `test_posix` and `test_socket` also fail on Debian itself, though not always for the same reasons. Most of the rest is due to the limitations above.
- On the desktop: Firefox and Chromium with websites and H.264 video with sound (Chromium started 30 times in a row), LibreOffice Writer, GTK 3 and 4, KDE and GNOME programs, the terminal foot, xeyes, and EGL and Vulkan through Mesa's software renderers. A tone played with PulseAudio's tools comes out complete.
- In the desktop's list of programs: Firefox, LibreOffice Writer, KCalc, GNOME Calculator, foot and Vim start from it and have their own icons in the dock. Programs appear and disappear as apt installs and removes them, without logging in again, and `xdg-open` opens links in Firefox.
- From the file manager and with `xdg-open`: a document in LibreOffice Writer, also saving it, and a PDF in Evince. From the file manager: a web page in Firefox, while text and WebP still open in COSMIC's programs.
