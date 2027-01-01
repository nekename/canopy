# Libraries

These libraries are there so that existing programs can be built for Canopy and run on it. Most are [packages](packages.md) in `packages/recipes/libs`, and those for X11 are in `packages/recipes/x11`. The images only include the ones that something in them uses, and GTK on the desktop.

| Area | Libraries |
| --- | --- |
| Windows | [GTK](https://www.gtk.org/) 4, [FLTK](https://www.fltk.org/), and X.Org's libraries for X11 |
| Drawing and text | Cairo, Pango, HarfBuzz, FreeType, Fontconfig, FriBidi, graphene, libepoxy |
| Pictures | libpng, libjpeg-turbo, libwebp, libtiff, librsvg, gdk-pixbuf |
| Sound and video | [FFmpeg](https://ffmpeg.org/), libsndfile, dav1d |
| Data | GLib, JSON-GLib, libxml2, libxslt, SQLite, libxo |
| Compression | zlib, bzip2, xz, zstd, lz4, brotli, libarchive |
| Network | OpenSSL, curl, nghttp2, libevent, libpcap, libresolv |
| Languages | Lua, and Python, which is not in the images |

Programs should be built as for Linux or FreeBSD, not as for macOS, as Canopy has none of its frameworks for windows, sound and pictures. Libraries that decide this by `__APPLE__` are patched, or told otherwise by their recipe:

| Project | Purpose |
| --- | --- |
| glib | Find directories, the release file and programs as on other Unix systems |
| gtk | Use Wayland and X11 |
| libepoxy | Use EGL, from Mesa |

Tested in QEMU: GTK's gallery of widgets and its node editor, which draws with OpenGL, Vulkan and Cairo. Most of the other libraries have only been used by the programs in the image.

## Limitations

- FFmpeg comes without the decoders for H.264, HEVC, VVC and VC-1, and without encoders for them, as patents on them are still being licensed. WebM (VP8, VP9 and AV1), MPEG-1, MPEG-2 and MPEG-4 Part 2 play.
- libintl is a stand-in that returns every text as it is, so programs that use gettext are in English. COSMIC's are not affected.
- There is no Qt, GTK 3, WebKit, GObject introspection or ALSA.
- Graphics libraries have OpenGL ES and desktop OpenGL through EGL, but not through GLX, as Mesa is built without X11.
