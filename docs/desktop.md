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
| mesa | OpenGL ES, OpenGL and Vulkan, see [below](#mesa) |
| vulkan-loader, vulkan-headers | Let programs use whichever of Mesa's Vulkan drivers suits the card |
| libdrm | Finds graphics cards and passes requests to their drivers |
| llvm, libelf, zlib | Compile shaders for the processor, read those for AMD's cards, and compress those that are kept |

## Mesa

Mesa has the half of each graphics driver that runs in programs. It is built with the drivers for all cards that Canopy's [kernel drivers](graphics.md) support:

| Cards | OpenGL | Vulkan |
| --- | --- | --- |
| Intel | crocus, iris | hasvk, anv |
| AMD | r300, r600, radeonsi | radv |
| NVIDIA | nouveau, zink | nvk |
| Virtual machines | virgl | |
| None, or without acceleration | llvmpipe, softpipe | lavapipe |

Mesa treats Canopy like Linux with a different kernel, not like macOS: programs reach cards through `/dev/dri`, and draw in Wayland windows or directly on the display through GBM. There is no X11, so no GLX.

AMD's drivers use Mesa's own compiler for shaders rather than LLVM. LLVM is only there for llvmpipe and lavapipe, so it only has the code for x86. The compiler that prepares the Intel and NVIDIA drivers' shaders runs at build time, from Debian's LLVM (`mesa-clc`).

nvk is partly written in Rust. Meson downloads the crates that it needs, and checks them against the hashes in Mesa's source.

## Patches

| Project | Changes |
| --- | --- |
| wayland, seatd | Use what Darwin has in place of flags for new sockets, and ask for the process at the other end of a socket separately. seatd has no virtual terminals to switch between, so `SEATD_VTBOUND=0` is set |
| libudev-devd | Learn about changes from the kernel's events, as there is no devd, and name devices without FreeBSD's `devname_r` |
| libevdev, libinput | Use the headers for FreeBSD's input drivers |
| epoll-shim | Define `itimerspec` |
| libdrm | Find cards through the sysctls of PureDarwin's driver for `/dev/dri` (from PureDarwin) |
| mesa | Take the paths for Linux instead of those for macOS, identify a build by its Mach-O UUID, wait with Darwin's `ulock` in place of futexes, and compare descriptors with the kernel's `F_PD_SAMEFILE` (partly from PureDarwin) |
| Vulkan-Loader | Offer Wayland windows |
| elftoolchain (libelf) | Use the names of elfutils that Mesa expects |

## Limitations

- libinput does not know the model of the computer, so its corrections for particular laptops do not apply.
- Programs that only use desktop OpenGL through GLX need X11, which Canopy does not have.
- Virtual machines have no Vulkan on the host's card, as VirtIOGPU cannot map its memory. They use lavapipe.
- libudev knows less about devices than on Linux, such as which driver they use.

Tested in QEMU: both of D-Bus's buses, also as an ordinary user, compiling a keyboard layout, and libinput with a PS/2 keyboard and mouse and a USB tablet, keyboard and mouse, including plugging them in and removing them while it runs. libdisplay-info, pixman and Wayland have only been built.

Mesa has been tested in QEMU with a program that draws a spinning cube on the display with OpenGL ES, through llvmpipe and, with QEMU's own OpenGL support, through virgl. Creating a device works with lavapipe. The drivers for real cards have only been built.
