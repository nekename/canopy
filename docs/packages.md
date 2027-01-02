# Packages

Everything is a package, built and managed with [Redox](https://www.redox-os.org/)'s tools.

| Tool | Part |
| --- | --- |
| [cookbook](https://gitlab.redox-os.org/redox-os/redox) (`repo`), with [redoxer](https://gitlab.redox-os.org/redox-os/redoxer) | Builds recipes into signed packages (`.pkgar`) and a repository |
| [installer](https://gitlab.redox-os.org/redox-os/installer) | Creates the root filesystem from the packages that `packages/server.toml` lists, or `packages/desktop.toml` for the [desktop image](boot.md) |
| [pkgutils](https://gitlab.redox-os.org/redox-os/pkgutils) | Installs, updates and removes packages on Canopy, as `/usr/libexec/pkg`. `pkg` uses it and [other sources](#programs-from-elsewhere) |

`packages/build.sh` builds the tools and then the packages. `make packages` builds all that have changed, `make packages PACKAGES="bash sed"` only some, along with what they need. A package that has changed is built from scratch. The cookbook works in `/build/cookbook`, where `build/logs` has the output of each recipe, and the repository is copied to `out/repo`.

## Recipes

`packages/recipes/<category>/<name>/recipe.toml` describes a package in the [format of Redox](https://doc.redox-os.org/book/porting-applications.html). The other directories in `packages` hold Canopy's own parts of the packages: `base`, `bootloader`, `init`, `kernel`, `kexts` and `libsystem`.

- **Source:** Sources are submodules as everywhere else, not downloads. A `path` of `/build/src/<project>` is a submodule with its patches applied. If `patches/<project>/sparse` exists, the submodule only records a commit, and `patches/fetch.sh` fetches the parts that this file lists.
- **Compilers:** Recipes that call `DYNAMIC_INIT`, as the templates do, get the options for the packages they depend on. The SDK of libSystem is always there, like relibc is for Redox.
- **Dependencies:** Packages that provide a library that a program links with are added automatically, except libSystem. Programs that a package runs have to be listed, and so do libraries that it needs to build, such as `libiconv` for Rust programs that use the `libc` crate.
- **Development files:** Headers and static libraries go to an optional package, such as `ncurses.dev`, which other recipes depend on to build.
- **Build machine:** `host:` in front of a dependency builds it for the build machine, as for the compiler of Wayland's protocols.
- **Version:** It is only shown to the user. `pkg` compares the contents.

`libsystem` and `locales` only pack what the scripts in `packages/libsystem` have built, as every other package needs the SDK first. In the same way, `kernel` and the `kext-` packages pack the results of `packages/kernel/build.sh` and `packages/kexts/build.sh`.

## Rust crates

COSMIC and the projects around it, Starship and librsvg share hundreds of crates, some of which Cargo downloads from Git. `packages/recipes/cosmic/cosmic.sh`, which their recipes call, downloads the ones that a project's lock file names with `patches/crates.sh` and changes them before it builds:

- Most crates with parts for macOS expect its frameworks there, such as AppKit and Metal, and Wayland and D-Bus on other systems. `patches/crates/unix` lists the ones that should treat Canopy like one of those, by changing the names of systems in their conditions.
- Libraries that are loaded by name get the names that they have on Darwin.
- `patches/crates/<crate>-<version>` has patches for one crate. They have to be renewed when a project moves to another version. The one for notify keeps it from missing changes of files, which COSMIC's settings depend on.

A change to any of these rebuilds the projects that use it. COSMIC's wallpapers are in Git LFS, from which the recipe downloads them.

## Kernel

XNU starts from a single file, the kernel collection, which contains the kernel and its extensions. Packages cannot contain it, as it depends on which extensions are installed, so it is linked on the machine:

- `kernel` has the kernel and the extensions that no machine starts without. Every other extension is in a package of its own that depends on it.
- `kernel` has a trigger, which `pkg` runs after installing, updating or removing it or a package that depends on it. It runs `/usr/libexec/link-kernel`, which links a new collection with `kc-builder` and puts it on the EFI system partition as `/kernel`. It is used from the next start.
- The collection that is running is kept as `/kernel.old`, which the boot menu offers as well (see [boot.md](boot.md)). Linking again before restarting replaces only `/kernel`, and so does linking while running the previous kernel.
- If linking fails, for example because an extension is damaged, nothing on the partition changes. `pkg` reports the error and tries again the next time it runs.

`image/build.sh` links the collection of the image with the same script.

## Repositories

Files in `/etc/pkg.d` list the URLs of repositories, one per line. Canopy's own is https://canopy.amankhanna.me/pkg. `out/repo` can also be served over HTTP as it is, or copied to the machine and used with `file:///path`. An update keeps files that have been changed locally.

`make publish PUBLISH=host:folder` copies `out/repo` to the folder that the web server serves. Before that, push the commit that it was built from: the packages include programs under the GPL, whose source is this repository with its submodules and patches.

The first build creates the key that signs the packages, in the volume `canopy-keys`, which `make clean` keeps. Without it, installed systems do not accept newer packages, so keep a copy of `id_ed25519.toml` somewhere safe and secret.

## Programs from elsewhere

`pkg install <name>` gets a program from the first place that has it, so that nobody has to know which one that is:

| Source | Programs | Installed in |
| --- | --- | --- |
| `canopy` | Canopy's own packages: the system, and common programs that need changes to run | `/usr` |
| `macos` | [conda-forge](https://conda-forge.org/)'s builds for macOS, through [pixi](https://pixi.sh/), if they are known to run | `/opt/pixi` |
| `homebrew` | [Homebrew](https://brew.sh/)'s builds for Linux, through [elftrans](linux.md) | `/var/linux/default/home/linuxbrew` |
| `debian` | Debian's packages, through elftrans. Most are graphical programs | `/var/linux/default` |

`pkg update`, `remove`, `list`, `search` and `info` cover all of them. A name can start with the source, as in `pkg install debian:vim`. pixi, the Linux system and Homebrew are downloaded when something first needs them. Commands of Linux programs get a script in `/usr/local/bin`.

Homebrew no longer makes builds for macOS on Intel processors, which is why native programs come from conda-forge.

`pkg-names` has the list of names. `names.py` makes it from those of Homebrew and its commands, and Debian's. `macos` lists the programs whose builds for macOS run. To add more:

```
names.py --candidates 1000 > candidates   # anywhere with Python and zstd
test-macos < candidates                   # on Canopy as root, after installing something with macos:
```

Of the 1,000 most popular programs of Homebrew, conda-forge has 437 that Canopy does not package itself, and 304 of them run. Another 58 are libraries or packages without commands. More than half of the 75 that fail need frameworks that Canopy does not have, such as AppKit, CoreGraphics and Accelerate. Two crash. The others mostly lack a program or module, or have no option that `test-macos` could try. aria2 and R start, but are not in the list: aria2 finds no DNS servers, and R cannot load its standard packages without AppKit.

`test-macos` only starts each command and reads its version or help, so a program in the list can still fail later. If one does, remove its line, and `pkg` takes the build for Linux.

A program belongs in Canopy's repository if many people use it, and neither build will do: it needs speed or access to the system that programs for Linux do not have, and the build for macOS does not run.

## Patches

| Project | Purpose |
| --- | --- |
| redox | Build for Darwin: use options that Apple's linker has, find dependencies of Mach-O files, keep links when copying a source, use the patched redoxer, describe Darwin to CMake, and keep the build machine's libraries apart in Meson |
| redoxer | Accept Darwin as a target |
| kc-tools | Put extensions in order, allow more than 64, and fail instead of leaving one out |
| pkgutils | Manage the running system on Darwin as on Redox, support repositories in directories, keep setuid bits, which Linux clears when a file is written without full root rights, as in the container, exit with 1 after an error, and when removing a package, keep what others still use |
| installer | Use the patched pkgutils |

## Limitations

- Updates are not atomic. Each file is replaced in one step, but an interrupted update can leave a mix of old and new files.
- Packages contain only files and links. Empty directories are in `packages/server.toml`, so a package cannot add one. `pkg` leaves empty directories behind when it removes a package.
- A new release of libSystem does not rebuild the packages that use it, nor does a change to `branding` rebuild the boot loader.
- The cookbook rebuilds packages by the dates of files, and Git gives a new worktree new dates.
- Programs from elsewhere have no signature of Canopy's. They are as trustworthy as Homebrew, conda-forge and Debian.
- `names` is as old as the package `pkg-names`. Homebrew and conda-forge install the current version of a program regardless.
- Without a connection to Canopy's repository, `pkg install` only takes names with their source, as in `homebrew:uv`. It could otherwise install the wrong build.
- A program from Linux or macOS does not replace a command that Canopy already has.

Tested in QEMU: installing, updating and removing programs from each source as an ordinary user, such as ripgrep, Neovim, uv and, on the desktop, the graphical editor Mousepad, which also starts from the list of programs. Updating the boot loader, and starting with the result. Installing a package over HTTP, and listing, searching, removing, installing and updating packages from a repository in a directory, including files that were added, removed and changed locally. Setuid programs keep their mode in the image and when `pkg` installs them. For the kernel: linking directly and through `pkg`, which gives the same file as the build machine, starting the result, a damaged extension, a kernel that cannot be loaded, and linking while running the previous one.
