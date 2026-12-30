# Packages

Everything above the kernel is a package, built and managed with [Redox](https://www.redox-os.org/)'s tools. The kernel and its extensions are not packages: `boot/build.sh` puts them in the image.

| Tool | Part |
| --- | --- |
| [cookbook](https://gitlab.redox-os.org/redox-os/redox) (`repo`), with [redoxer](https://gitlab.redox-os.org/redox-os/redoxer) | Builds recipes into signed packages (`.pkgar`) and a repository |
| [installer](https://gitlab.redox-os.org/redox-os/installer) | Creates the root filesystem from the packages that `packages/canopy.toml` lists |
| [pkgutils](https://gitlab.redox-os.org/redox-os/pkgutils) (`pkg`) | Installs, updates and removes packages on Canopy |

`packages/build.sh` builds the tools and then the packages. `make packages` builds all that have changed, `make packages PACKAGES="bash sed"` only some, along with what they need. The cookbook works in `/build/cookbook`, where `build/logs` has the output of each recipe, and the repository is copied to `out/repo`.

## Recipes

`packages/recipes/<category>/<name>/recipe.toml` describes a package in the [format of Redox](https://doc.redox-os.org/book/porting-applications.html).

- **Source:** Sources are submodules as everywhere else, not downloads. A `path` of `/build/src/<project>` is a submodule with its patches applied.
- **Compilers:** Recipes that call `DYNAMIC_INIT`, as the templates do, get the options for the packages they depend on. The SDK of libSystem is always there, like relibc is for Redox.
- **Dependencies:** Packages that provide a library that a program links with are added automatically, except libSystem. Programs that a package runs have to be listed.
- **Development files:** Headers and static libraries go to an optional package, such as `ncurses.dev`, which other recipes depend on to build.
- **Build machine:** `host:` in front of a dependency builds it for the build machine, as for the compiler of s6-rc's database.
- **Version:** It is only shown to the user. `pkg` compares the contents.

`libsystem` and `locales` only pack what the scripts in `libsystem` have built, as every other package needs the SDK first.

## Repositories

Files in `/etc/pkg.d` list the URLs of repositories, one per line. There are none yet, so nothing can be installed until one is added. `out/repo` can be served as it is over HTTP, or copied to the machine and used with `file:///path`. An update keeps files that have been changed locally.

The first build creates the key that signs the packages, `/build/cookbook/build/id_ed25519.toml`. `make clean` deletes it, after which installed systems do not accept newer packages. Keep a copy of the key before publishing a repository.

## Patches

| Project | Purpose |
| --- | --- |
| redox | Build for Darwin: use options that Apple's linker has, find dependencies of Mach-O files, keep links when copying a source, use the patched redoxer |
| redoxer | Accept Darwin as a target |
| pkgutils | Manage the running system on Darwin as on Redox, and support repositories in directories |

## Limitations

- Updates are not atomic. Each file is replaced in one step, but an interrupted update can leave a mix of old and new files.
- Packages contain only files and links. Empty directories are in `packages/canopy.toml`, so a package cannot add one.
- `pkg` exits with 0 even if it fails, and does not say so when it refuses to remove a protected package.
- A new release of libSystem does not rebuild the packages that use it.
- Installing over the network has not been tested, as there are no network drivers yet.

Tested in QEMU: listing, searching, removing, installing and updating packages from a repository in a directory, including files that were added, removed and changed locally.
