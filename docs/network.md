# Network

Every network card is configured when it has a connection. Only [Wi-Fi](#wi-fi) needs settings. [freebsd.md](freebsd.md#network) lists the drivers.

| Service | Purpose | Source |
| --- | --- | --- |
| `loopback` | Gives `lo0` its addresses | `ifconfig`, from Apple's network_cmds |
| `dhcpcd` | Gets addresses, routes and name servers, over DHCP for IPv4 and from routers or DHCPv6 for IPv6 | [dhcpcd](https://roy.marples.name/projects/dhcpcd) |
| `chronyd` | Sets the clock from pool.ntp.org, or the servers in `/etc/chrony.conf` | [chrony](https://chrony-project.org/) |
| `mdnsd` | Looks up host names, over DNS and in the local network | Apple's mDNSResponder, in its variant for other systems |

dhcpcd writes the name servers to `/etc/resolv.conf` and then makes mdnsd read them, through `packages/init/root/usr/libexec/dhcpcd-hooks`.

Interfaces can come and go while dhcpcd runs. Darwin reports them as kernel events, which a plugin passes on to it (`packages/recipes/core/dhcpcd/darwin.c`).

libSystem asks mdnsd through the socket `/var/run/mDNSResponder`, as on macOS. Fixed addresses can be set in `/etc/dhcpcd.conf`. An address stays when dhcpcd is stopped.

On the desktop, `networkmanager1` shows the connections to COSMIC's settings and dock, and turns them on and off through dhcpcd. It adds, chooses and removes Wi-Fi networks through wpa_supplicant, which saves them, and looks for networks every 30 seconds while there is no connection.

The server for SSH is installed but does not run. `sudo touch /etc/s6/services/default/contents.d/sshd` and a restart turn it on. Its keys are created when it first starts.

`/etc/services` and `/etc/protocols` are FreeBSD's.

## Wi-Fi

[wpa_supplicant](https://w1.fi/wpa_supplicant/), in FreeBSD's version, connects every Wi-Fi card to the networks in `/etc/wpa_supplicant.conf`, and dhcpcd then configures it. Administrators can add networks in the desktop's settings, or with `wpa_cli`, which also saves them:

```
wpa_cli -i en1 scan
wpa_cli -i en1 scan_results
wpa_cli -i en1 add_network
wpa_cli -i en1 set_network 0 ssid '"name"'
wpa_cli -i en1 set_network 0 psk '"password"'
wpa_cli -i en1 enable_network 0
wpa_cli -i en1 save_config
```

For a network with only WPA3, use `key_mgmt SAE` and `ieee80211w 2`, and for one with both, `key_mgmt "WPA-PSK SAE"` and `ieee80211w 1`. The desktop's settings do this by themselves if the card supports it. A network that was added as WPA3 never falls back to WPA2. `wpa_cli -i en1 status` shows `key_mgmt=SAE` and `pmf` when WPA3 and protected management frames are in use.

## Patches

| Project | Purpose |
| --- | --- |
| dhcpcd | Send requests from interfaces without an address, attach IPv6 to them, and add their link-local address, which the kernel leaves to others |
| wpa_supplicant | Receive [net80211's events](freebsd.md#wi-fi), and those for cards that come and go, as Darwin's kernel events. Use protected management frames, which is FreeBSD's change, and SAE, for WPA3 |
| mDNSResponder | Build without AWDL, Apple's peer-to-peer Wi-Fi |

## Limitations

- [Many Wi-Fi cards](freebsd.md#wi-fi) do not work, and no real card has been tested, neither with WPA2 nor with WPA3.
- WPA3-Enterprise, and encrypted networks without a password (OWE), are not supported.
- Moving to another access point of the same network interrupts the connection, as Canopy connects anew.
- With several Wi-Fi cards, each only learns after a restart of networks that were added or removed for another one, and may overwrite them when it saves its own.
- Canopy does not provide access points. FreeBSD's code for them crashed the kernel once in a test with two copies of `hostapd`.
- A PCI Express card that is plugged in while the system runs is not found.
- OpenSSH does not confine the part of the server that talks to people who have not logged in, other than through its own user without rights.

Tested in QEMU, whose network has a DHCP server, an IPv6 router and a DNS server: addresses and routes for IPv4 and IPv6, looking up names, HTTP to a server on the internet, disconnecting and reconnecting the cable, restarting dhcpcd, starting without a card, three cards at once, [USB adapters](freebsd.md#usb-network-adapters) that are plugged in and removed, turning a connection off and on in the desktop's settings, setting the clock, `traceroute`, `tcpdump`, logging in and copying a file through SSH with a key, and [installing a package](packages.md#repositories). DHCPv6, fixed addresses and names in the local network have not been tested.
