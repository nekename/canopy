# Desktop

`packages/desktop.toml` lists what the desktop image has beyond the server's. [graphics.md](graphics.md) describes the image and the drivers for graphics, and [freebsd.md](freebsd.md) those for input.

## Libraries and services

| Package | Purpose |
| --- | --- |
| wayland, wayland-protocols | The protocol between the compositor and programs |
| libinput, libevdev | Read input devices |
| libudev | libudev-devd, FreeBSD's stand-in for the library of Linux's udev, which finds graphics cards and input devices |
| seatd | Service through which members of the group `_seat` open graphics cards and input devices without being root, and its library, libseat |
| dbus | The buses through which programs talk to each other. The service runs the one for the system, and `dbus-run-session` starts one for a session |
| libxkbcommon, xkeyboard-config | Keyboard layouts |
| libdisplay-info, pixman | Read what monitors say about themselves, and draw images without a graphics card |
| epoll-shim, expat, libffi | Linux's epoll, timerfd and signalfd on top of kqueue, and what the others need besides |

## Patches

| Project | Changes |
| --- | --- |
| wayland, seatd | Use what Darwin has in place of flags for new sockets, and ask for the process at the other end of a socket separately. seatd has no virtual terminals to switch between, so `SEATD_VTBOUND=0` is set |
| libudev-devd | Learn about changes from the kernel's events, as there is no devd, and name devices without FreeBSD's `devname_r` |
| libevdev, libinput | Use the headers for FreeBSD's input drivers |
| epoll-shim | Define `itimerspec` |

## Limitations

- libinput does not know the model of the computer, so its corrections for particular laptops do not apply.
- libudev knows less about devices than on Linux, such as which driver they use.

Tested in QEMU: both of D-Bus's buses, also as an ordinary user, compiling a keyboard layout, and libinput with a PS/2 keyboard and mouse and a USB tablet, keyboard and mouse, including plugging them in and removing them while it runs. libdisplay-info, pixman and Wayland have only been built.
