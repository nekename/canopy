# Desktop

`packages/desktop.toml` lists what the desktop image has beyond the server's. [boot.md](boot.md) describes the images, [graphics.md](graphics.md) the drivers for graphics, and [freebsd.md](freebsd.md) those for input and sound.

## COSMIC

The desktop is System76's [COSMIC](https://system76.com/cosmic). `upstream/cosmic-epoch` is its release, with each part as a submodule of its own (`git submodule update --init --recursive upstream/cosmic-epoch`), which the recipes in `packages/recipes/cosmic` build.

| Package | Purpose |
| --- | --- |
| cosmic-session | Starts the parts of the desktop and keeps them running |
| cosmic-comp | The compositor, which draws the windows |
| cosmic-panel, cosmic-applets, cosmic-app-library, cosmic-launcher, pop-launcher, cosmic-workspaces | Panel and dock with what is in them, and the overviews of programs and windows |
| cosmic-bg, cosmic-notifications, cosmic-osd, cosmic-idle, cosmic-randr, cosmic-settings-daemon | Wallpaper, notifications, dialogs, turning off the display, displays and settings |
| cosmic-edit, cosmic-files, cosmic-monitor, cosmic-player, cosmic-settings, cosmic-term, cosmic-viewer | Programs |
| cosmic-osk, cosmic-screenshot | On-screen keyboard and screenshots |
| xdg-desktop-portal, xdg-desktop-portal-cosmic | Let programs ask for files, screenshots and the like in the same way on every desktop |
| cosmic-greeter | Login and lock screens |
| greetd | The service that shows the login screen, checks the password and starts the session |
| login1 | Turns off and restarts the machine for members of `admin`, through the D-Bus interface of systemd's logind (Canopy's own) |
| settings1 | Changes the language, time zone, clock and name of the machine through the D-Bus interfaces of systemd's localed, timedated and hostnamed (Canopy's own) |
| networkmanager1 | Shows and changes the network connections through the D-Bus interface of NetworkManager, with [dhcpcd](network.md) and, for Wi-Fi, [wpa_supplicant](network.md#wi-fi) (Canopy's own) |
| bluez1 | Shows and pairs [Bluetooth](bluetooth.md) keyboards and mice through the D-Bus interface of BlueZ (Canopy's own) |
| dillo, xdg-utils | A small web browser without JavaScript, and `xdg-open`, which opens links and files |
| canopy-theme | Canopy's [colours, wallpaper and logo](design.md) for COSMIC |
| cosmic-icons, pop-icon-theme, hicolor-icon-theme, cosmic-wallpapers, cosmic-sound-theme, fonts | Icons, mouse cursors, wallpapers, sounds, and the fonts Open Sans, Noto Sans, Noto Sans Mono and, for Chinese, Japanese and Korean, Noto Sans CJK |

The lock screen is a program of the user, who cannot read their own password's hash, so the setuid program `check-password` checks it (see [accounts.md](accounts.md)). Programs find the sockets of their session in `/run/user/<uid>`, which `/etc/profile` creates at login.

Darwin has no virtual terminals, so the console is hidden while the login screen or desktop runs. The boot argument `serial=3` moves it to the serial port. Messages of the desktop are in `/run/uncaught-logs`.

### Defaults

COSMIC reads its defaults from `/usr/share/cosmic`, and what people change from `~/.config/cosmic`.

- **Themes:** `packages/recipes/cosmic/canopy-theme` has the few choices that make up the light and dark themes, and derives the other colours from them with COSMIC's own library at build time. The light one is the default. The active window has a line of one pixel around it. The dock, its menus and the overviews are of frosted glass, and windows are opaque.
- **Keyboard:** The layout is the US one, in the recipe of cosmic-comp.
- **Dock:** It is along the bottom, with programs on the left, and the state of the system and the clock on the right. There is no panel. The defaults are in the patch for cosmic-panel.
- **Wallpaper:** `/usr/share/backgrounds/canopy` is the default in the patch for cosmic-bg. COSMIC's own are there to choose from. The login screen shows Canopy's until somebody has logged in, and then theirs.

### Sound

[PipeWire](https://pipewire.org/) mixes the sound of programs. It starts with the session, and then starts WirePlumber, which decides which devices to use, and its server for programs that use PulseAudio. [pw-oss](https://github.com/shkhln/pw-oss) connects it to [FreeBSD's drivers](freebsd.md#sound), and follows devices that are plugged in through the kernel's events. The recipes are in `packages/recipes/sound`.

### Languages

COSMIC comes in the languages that its programs have been translated to. People choose theirs in the settings, which offer the ones in `locale -a`. `settings1` writes the choice to `/etc/locale.conf`, which `/etc/profile` reads, so it applies from the next login. iso-codes has the names of languages and countries.

### X11

Xwayland shows the windows of X11 programs, and cosmic-comp starts it. Its sockets are in `/tmp/.X11-unix`, which the service `x11-sockets` creates. `packages/recipes/x11` also has X.Org's libraries. OpenGL works through EGL, but not through GLX, as Mesa is built without X11.

## Libraries and services

[libraries.md](libraries.md) has the libraries that are there for programs in general.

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

Mesa treats Canopy like Linux with a different kernel, not like macOS: programs reach cards through `/dev/dri`, and draw in Wayland windows or directly on the display through GBM. It is built without X11, so there is no GLX.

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
| greetd, cosmic-greeter | Change groups through the C library, and do without locking memory and Linux's `prctl`. Use Canopy's wallpaper until somebody has logged in |
| dbus | Tell which process is at the other end, which the portals ask for |
| pipewire | Use epoll-shim, and Mach-O sections for lists of plugins |
| wireplumber | Do without Linux's thread numbers |
| pw-oss | Read the devices from `/dev/sndstat` and changes from the kernel's events, as there are no sysctls for devices and no devd |
| cosmic-settings-daemon | Run commands that Canopy has for shortcuts, and report the volume of a device once it is known |
| xdg-desktop-portal, xdg-desktop-portal-cosmic | Leave out what only Linux has, such as passing files into sandboxes through FUSE, and GVfs |
| cosmic-applets, pop-launcher, cosmic-files | Leave out GVfs and searches on the web, and programs that Canopy lacks from the dock |
| cosmic-app-library | Use Canopy's logo |
| cosmic-panel | Put sockets in the filesystem, as Darwin has no abstract ones, and have a dock in place of the panel |
| cosmic-settings | Use the light theme by default |
| cosmic-session, cosmic-idle | Start the lock screen when it is needed, as there is no logind to tell it |
| cosmic-session | Open all files that COSMIC's programs know in them by default, whatever else is installed |
| cosmic-comp | Prepare the software renderer for previews of windows, without which they end the compositor, and change the colours of title bars with every change of the theme. Not specific to Canopy |
| cosmic-workspaces-epoch | Share memory through `memfd_create`, and convert device numbers |
| cosmic-bg | Use Canopy's wallpaper |

Most changes that Canopy needs are in the crates that these share, see [packages.md](packages.md#rust-crates).

## Limitations

- There is no suspending, and Bluetooth is [only for keyboards, mice and the like](bluetooth.md#limitations).
- COSMIC's store and initial setup are not included.
- The media player does not play H.264 and HEVC, as in most MP4 files, see [libraries.md](libraries.md#limitations).
- The system monitor does not show disks and what programs read and write.
- Dillo has no JavaScript, so many websites do not work in it.
- Network settings turn wired connections on and off and choose Wi-Fi networks, but adding hidden networks, sharing and further options do not work. Wi-Fi is on again after a restart. Fixed addresses are set in `/etc/dhcpcd.conf`, see [network.md](network.md).
- libinput does not know the model of the computer, so its corrections for particular laptops do not apply.
- Programs that only use OpenGL through GLX do not work.
- Virtual machines have no Vulkan on the host's card, as VirtIOGPU cannot map its memory. They use lavapipe.
- libudev knows less about devices than on Linux, such as which driver they use.

Tested in QEMU: both of D-Bus's buses, also as an ordinary user, compiling a keyboard layout, and libinput with a PS/2 keyboard and mouse and a USB tablet, keyboard and mouse, including plugging them in and removing them while it runs.

COSMIC has been tested in QEMU, where it draws without acceleration: logging in and out, the wallpaper, dock and its menus, launcher, application library and overview of workspaces, the terminal, files and settings, tiling, both themes, locking and unlocking, also with a wrong password, and turning off. Wi-Fi was tested with [simulated cards](freebsd.md#wi-fi): choosing a network with a right and a wrong password, disconnecting, connecting to a saved network, forgetting it, and turning Wi-Fi off and on. Networks with user names (WPA-Enterprise) have not been tested.

Also tested there: playing and recording through PipeWire, the volume in the dock, its display and the settings, which is remembered; turning the wired network off and on; the whole desktop in Japanese; the on-screen keyboard; opening a website, a video and a picture with `xdg-open`; a screenshot through the portal; the image viewer, the system monitor, and the media player with MJPEG and FLAC; Dillo through Xwayland.

Mesa has been tested in QEMU with a program that draws a spinning cube on the display with OpenGL ES, through llvmpipe and, with QEMU's own OpenGL support, through virgl. Creating a device works with lavapipe. The drivers for real cards have only been built.
