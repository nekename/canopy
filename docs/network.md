# Network

Every wired network card is configured when it has a connection, without any settings. [freebsd.md](freebsd.md#network) lists the drivers.

| Service | Purpose | Source |
| --- | --- | --- |
| `loopback` | Gives `lo0` its addresses | `ifconfig`, from Apple's network_cmds |
| `dhcpcd` | Gets addresses, routes and name servers, over DHCP for IPv4 and from routers or DHCPv6 for IPv6 | [dhcpcd](https://roy.marples.name/projects/dhcpcd) |
| `mdnsd` | Looks up host names, over DNS and in the local network | Apple's mDNSResponder, in its variant for other systems |

dhcpcd writes the name servers to `/etc/resolv.conf` and then makes mdnsd read them, through `packages/init/root/usr/libexec/dhcpcd-hooks`. libSystem asks mdnsd through the socket `/var/run/mDNSResponder`, as on macOS. Fixed addresses can be set in `/etc/dhcpcd.conf`. An address stays when dhcpcd is stopped.

`/etc/services` and `/etc/protocols` are FreeBSD's.

## Patches

| Project | Purpose |
| --- | --- |
| dhcpcd | Send requests from interfaces without an address, attach IPv6 to them, and add their link-local address, which the kernel leaves to others |
| mDNSResponder | Build without AWDL, Apple's peer-to-peer Wi-Fi |

## Limitations

- There is no Wi-Fi.
- A PCI Express card that is plugged in while the system runs is not found.
- Nothing sets the clock from the network.

Tested in QEMU, whose network has a DHCP server, an IPv6 router and a DNS server: addresses and routes for IPv4 and IPv6, looking up names, HTTP to a server on the internet, disconnecting and reconnecting the cable, restarting dhcpcd, starting without a card, and [installing a package](packages.md#repositories). DHCPv6, fixed addresses, several cards with dhcpcd, and names in the local network have not been tested.
