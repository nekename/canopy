# Graphics

Canopy has two images. `make image` builds `out/boot.img`, a system for servers, from the packages in `packages/canopy.toml`. `make image IMAGE=desktop` builds `out/desktop.img`, which adds those in `packages/desktop.toml`. `make run IMAGE=desktop` starts it with 4 GB of memory and four processors, with its display at `vnc://localhost:5900`. The desktop's console is on the display, and the server's is on the serial port.

## Drivers

The drivers are Linux's, from release 6.14, on LinuxKPI, FreeBSD's implementation of Linux's kernel interfaces. PureDarwin ported both to XNU, on top of [PDFreeBSDKPI](freebsd.md).

| Extension | Purpose | Source |
| --- | --- | --- |
| PDLinuxKPI | Linux's kernel interfaces | FreeBSD, ported by PureDarwin |
| PDDRM | What the drivers share: displays, memory and scheduling | [drm-kmod](https://github.com/freebsd/drm-kmod), ported by PureDarwin |
| PDDRMDri | The devices for programs, `/dev/dri` | PureDarwin |
| PDDRMi915 | Intel, from Sandy Bridge to Arrow Lake and the Arc A series | drm-kmod |
| PDDRMamdgpu | AMD, from GCN 2 to RDNA 4 | drm-kmod |
| PDDRMradeon | AMD and ATI, from the Radeon 7000 to GCN 1 | drm-kmod |
| PDDRMnouveau | NVIDIA | [Linux](https://github.com/torvalds/linux) |
| VirtIOGPU | Virtual machines with virtio | Linux |
| FirmwareDisplay | Cards that no other driver supports. Keeps the mode that the firmware set, without acceleration | Canopy |

`upstream/drm-kmod`, `upstream/linux` and `upstream/umr` only record which commits to use. `packages/kexts/drm.sh` fetches the parts that are needed, removes files that are under the GPL or have no clear licence, applies PureDarwin's patches, and generates the lists of registers.

All drivers are offered each card, and the tables in Linux's drivers decide. Those for the hardware come first, amdgpu before radeon, and FirmwareDisplay last. When a driver starts, it sets the best mode of each display, and `Graphics/PDDRMFramebuffer.cpp` moves the kernel's console to the first one. The console returns when a graphical program ends.

`Graphics/virtio` connects Linux's virtio driver to FreeBSD's virtio bus. Linux's own virtio and helpers for buffers in ordinary memory are under the GPL, so `Graphics/virtio/linux` and `Graphics/shmem` replace what the driver uses of them. FirmwareDisplay shares the latter.

Most cards need firmware from [linux-firmware](https://gitlab.com/kernel-firmware/linux-firmware), which is in a `firmware-` package for each driver, in `/Library/Firmware`. It may be distributed, but not modified, and its licences are in `/usr/share/licenses`. Drivers that need it start once the root filesystem is mounted.

## Boot arguments

| Argument | Effect |
| --- | --- |
| `pdnouveau=2` | Also use nouveau with RTX cards (Turing and newer), one of which crashed for PureDarwin. They use FirmwareDisplay otherwise |
| `pdnouveau=0`, `pdamdgpu=0`, `pdradeon=0` | Leave the driver out |
| `pdfb_mode=19201080` | Use this mode for the console |
| `serial=3` | Send the console to the serial port only |
| `fbsdkpi_debug=1`, `drm_debug=<mask>` | Log more |

## Patches

| Project | Changes |
| --- | --- |
| Graphics (PureDarwin's drivers) | No dependency on IOGraphicsFamily, which nothing on Canopy uses, all cards offered to i915, radeon and nouveau rather than lists of them, more than four drivers in `/dev/dri`, no limit on how often its devices are looked up, devices that open with flags that Linux does not know, and messages when they come and go |
| PDFreeBSDKPI, for graphics | Devices on a bus that a driver provides shut down with it, the console returns after graphical programs, is off while nouveau starts, whose cards may keep it in memory that goes away, and drivers wait for their firmware without keeping those for disks from starting |

## Licences

The drivers are under the MIT licence, apart from LinuxKPI and FreeBSD's parts, which are under the BSD licence. Some of nouveau's files do not name a licence. Linux's commits b7019ac550eb and b0f84a84fff1 state that they are under the MIT licence like the rest of it.

## Limitations

- Only VirtIOGPU and FirmwareDisplay have been tested with a display. Radeon finds QEMU's emulated Radeon 7000, loads its firmware and reads the monitor's data, then stops because the emulation has no command processor. i915, amdgpu and nouveau have only been built.
- Intel graphics before Sandy Bridge lack the code to manage their memory, and those after Arrow Lake and the Arc B series need Linux's newer xe driver, which FreeBSD has not ported. They use FirmwareDisplay.
- Displays that are connected through DSI, as in some tablets, do not work.
- VirtIOGPU cannot let programs map the host's memory, which Vulkan needs, and limits the commands that a program sends at once to about 1 MB.
- With VirtIOGPU and FirmwareDisplay, a panic is not visible on the display, as the console has to be copied there.
