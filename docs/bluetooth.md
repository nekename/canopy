# Bluetooth

Keyboards, mice and other input devices that use Bluetooth Low Energy can be paired in the desktop's settings, or by administrators in a terminal:

```
sudo btutil scan
sudo btutil pair aa:bb:cc:dd:ee:ff
sudo btutil list
```

A keyboard shows that it is the right one by typing the six digits that appear, and Enter. Devices reconnect by themselves when they are used, also after a restart.

| Part | Purpose | Source |
| --- | --- | --- |
| `pdbluetoothd` | Talks to the controller and devices, as the service `bluetooth` | PureDarwin, with [Apache NimBLE](https://github.com/apache/mynewt-nimble) for the protocol and [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) for the cryptography |
| `iwmbtfw`, `rtlbtfw` | Give Intel's and Realtek's controllers their firmware, from the packages `firmware-ibt` and `firmware-rtl-bt` | FreeBSD |
| `/dev/vhid` | Lets a program provide a HID device, which [FreeBSD's drivers](freebsd.md#input) then use like one on USB | Canopy's own, `vhid.c` in FreeBSDPeripherals |
| `btutil` | Controls `pdbluetoothd` through `/run/pdbluetoothd`, which only root may use | Canopy's own, in the recipe `bluetooth` |
| `bluez1` | Lets COSMIC control `pdbluetoothd`, through the D-Bus interface of BlueZ. Members of `admin` may use it | Canopy's own |

`pdbluetoothd` reaches controllers through [libusb](libraries.md), so they need no driver in the kernel. Each input device is in `/dev/input`, and for raw access in `/dev/hidraw*`. What is paired is in `/var/db/bluetooth`, which only root can read.

## Patches

| Project | Purpose |
| --- | --- |
| pdbluetoothd | 0001: use libusb and FreeBSD's tools for firmware instead of PureDarwin's driver. Events of a controller are handled before data that arrives with them, as the keys of a device are otherwise refused now and then |
| | 0002: turn Bluetooth off, disconnect devices, stop scanning, tell about changes, and say what kind of devices were found |

`bthid.c` and `ctl.c` in the recipe take the place of PureDarwin's files for I/O Kit and for the control socket.

## Limitations

- Headphones, speakers, file transfers and every other use than input do not work.
- Older keyboards and mice without Bluetooth Low Energy do not work.
- Only controllers on USB work, which includes those of most Wi-Fi cards in laptops, and only one at a time.
- Intel's newest controllers, whose firmware is in several files, do not work, as FreeBSD's tool does not know them. Those of Broadcom, MediaTek and Qualcomm only work if they need no firmware.
- No real controller or device has been tested, nor has loading firmware.

Tested in QEMU with an emulated controller, keyboard and mouse, from Google's [Bumble](https://github.com/google/bumble): pairing with a right and a wrong passkey and without one; moving, clicking, scrolling, typing, also on the text console, and the volume keys; removing, disconnecting and connecting; a device that goes away and comes back; unplugging the controller while it is used and plugging it in again; turning Bluetooth off and on, also across a restart of the service; starting without a controller; and restarting the system, after which both devices reconnected.

COSMIC's settings and the applet in the dock were tested in the same way: finding and pairing both devices, also with a wrong passkey, turning Bluetooth off and on, disconnecting, connecting, renaming and forgetting devices, and logging in with the keyboard after a restart.
