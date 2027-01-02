# Libraries

These libraries are [packages](packages.md) in `packages/recipes/libs`, and those for sound and X11 are in `packages/recipes/sound` and `packages/recipes/x11`.

## Libraries of macOS

Programs for macOS expect these in every installation, so they are in every image, under the same names. [libSystem, libc++ and libobjc](libsystem.md) and [CoreFoundation, Foundation, libicucore and libiconv](corefoundation.md) have their own notes.

| Library | Source |
| --- | --- |
| `libncurses.5.4`, `libpanel.5.4`, `libform.5.4`, `libmenu.5.4` | Apple's ncurses. Canopy's own programs use the current [ncurses](https://invisible-island.net/ncurses/), and both use its database of terminals, which is laid out and limited in size as Apple's version needs |
| `libedit.3`, also as `libreadline` | Apple's libedit |
| `libxml2.2` | Apple's libxml2, patched to have its file name and version on macOS |
| `libbsm.0` | Apple's OpenBSM |
| `libresolv.9`, `libutil` | Apple's libresolv and libutil |
| `libarchive.2`, `libbz2.1.0`, `libcurl.4`, `libexpat.1`, `libffi`, `liblzma.5`, `libpam.2`, `libpcap.A`, `libsqlite3`, `libxslt.1`, `libz.1` | Their own projects, with links where macOS has another name |
| `libcompression` | PureDarwin. It only has DEFLATE, and reports an error for the other formats |
| CoreServices, CFNetwork | PureDarwin |
| SystemConfiguration | The keys from Apple's configd, connection checks from PureDarwin, and `store.c`. Apple's own needs configd, which Canopy does not have, so programs find no proxies and are not told of changes to the network |
| Kerberos | Apple's MITKerberosShim, which gives [Heimdal](https://github.com/heimdal/heimdal) the interface of MIT's Kerberos. Heimdal is in `/usr/lib/heimdal`, and its `kinit`, `klist`, `kdestroy`, `kswitch` and `kpasswd` are the commands for it |
| GSS | Heimdal's GSS-API |
| Security | `security.c`, which checks certificates with OpenSSL and the authorities in `/etc/ssl/cert.pem`, and PureDarwin's SecureTransport and import of PKCS #12 files, which also use OpenSSL. It has no keychain or code signing, and keys only to identify a program in a TLS connection, and only RSA. It does not check whether a certificate was revoked. Functions for the keychain report that there is none |

Programs find the version of macOS that Canopy corresponds to in `/System/Library/CoreServices/SystemVersion.plist`, or `SystemVersionCompat.plist` for those built with an old SDK, to which libSystem redirects them.

Unmodified macOS builds of GitHub's `gh`, age, Node, Neovim and Python run with them in QEMU. `gh` refuses certificates that are expired, self-signed, signed with SHA-1, or for another authority or host. Most of CoreServices and CFNetwork has not been tested.

Heimdal is patched to link its libraries with everything they use, and the shim to work with the original Heimdal instead of Apple's, with tickets in files.

Kerberos was tested in QEMU with the server and the commands from conda-forge's MIT Kerberos: getting tickets with a right and a wrong password, for a user and a service, and reading and removing them with either implementation. GSS has only been loaded.

SecureTransport was tested with conda-forge's aria2, which downloads a file intact and refuses certificates that are expired, self-signed, or for another authority or host. Importing PKCS #12 files has not been tested.

## Libraries for other programs

These are there so that existing programs can be built for Canopy. The images only include the ones that something in them uses, and GTK and SDL on the desktop.

| Area | Libraries |
| --- | --- |
| Windows | [GTK](https://www.gtk.org/) 4, [SDL](https://www.libsdl.org/) 3 and, through sdl2-compat, SDL 2, [FLTK](https://www.fltk.org/), and X.Org's libraries for X11 |
| Drawing and text | Cairo, Pango, HarfBuzz, FreeType, Fontconfig, FriBidi, graphene, libepoxy |
| Pictures | libpng, libjpeg-turbo, libwebp, libtiff, librsvg, gdk-pixbuf |
| Sound and video | [FFmpeg](https://ffmpeg.org/), [GStreamer](https://gstreamer.freedesktop.org/), libsndfile, dav1d, PipeWire's library, and PulseAudio's, which talks to PipeWire |
| Data | GLib, JSON-GLib, libxo |
| Compression | zstd, lz4, brotli |
| Network | OpenSSL, nghttp2, libevent |
| Devices | FreeBSD's libusb, and [HIDAPI](https://github.com/libusb/hidapi) for raw HID devices, which uses its backend for FreeBSD |
| Languages | Lua, and Python, which is not in the images |

Programs should be built as for Linux or FreeBSD, not as for macOS, as Canopy has none of its frameworks for windows, sound and pictures. Libraries that decide this by `__APPLE__` are patched, or told otherwise by their recipe:

| Project | Purpose |
| --- | --- |
| glib | Find directories, the release file and programs as on other Unix systems |
| gtk, SDL, sdl2-compat | Use Wayland and X11. SDL prefers Wayland and uses EGL with both |
| libepoxy | Use EGL, from Mesa |
| gstreamer | Run programs without Cocoa's event loop |
| hidapi | Find devices through XNU's sysctls |

Tested in QEMU: GTK's gallery of widgets and its node editor, which draws with OpenGL, Vulkan and Cairo, and small programs for SDL 3 and SDL 2 on Wayland, with OpenGL and PipeWire, and on X11. Most of the other libraries have only been used by the programs in the image.

## Limitations

- Programs that look up names with c-ares, such as aria2, find no DNS servers, as they ask a part of macOS that is closed source.
- Kerberos tickets are in files, as `/etc/krb5.conf` says, since there is no service like Apple's that keeps them. Programs with MIT's Kerberos can open a cache such as `API:work`, but not `API:` without a name. The functions for Kerberos 4 are missing.
- FFmpeg comes without the decoders for H.264, HEVC, VVC and VC-1, and without encoders for them, as patents on them are still being licensed. WebM (VP8, VP9 and AV1), MPEG-1, MPEG-2 and MPEG-4 Part 2 play.
- libintl is a stand-in that returns every text as it is, so programs that use gettext are in English. COSMIC's are not affected.
- There is no Qt, GTK 3, WebKit, GObject introspection or ALSA.
- Graphics libraries have OpenGL ES and desktop OpenGL through EGL, but not through GLX, as Mesa is built without X11.
