# Network

Every wired network card is configured when it has a connection, without any settings. [freebsd.md](freebsd.md#network) lists the drivers.

| Service | Purpose | Source |
| --- | --- | --- |
| `loopback` | Gives `lo0` its addresses | `ifconfig`, from Apple's network_cmds |
| `dhcpcd` | Gets addresses, routes and name servers, over DHCP for IPv4 and from routers or DHCPv6 for IPv6 | [dhcpcd](https://roy.marples.name/projects/dhcpcd) |
| `chronyd` | Sets the clock from pool.ntp.org, or the servers in `/etc/chrony.conf` | [chrony](https://chrony-project.org/) |
| `mdnsd` | Looks up host names, over DNS and in the local network | Apple's mDNSResponder, in its variant for other systems |

dhcpcd writes the name servers to `/etc/resolv.conf` and then makes mdnsd read them, through `packages/init/root/usr/libexec/dhcpcd-hooks`.

libSystem asks mdnsd through the socket `/var/run/mDNSResponder`, as on macOS. Fixed addresses can be set in `/etc/dhcpcd.conf`. An address stays when dhcpcd is stopped.

On the desktop, `networkmanager1` shows the connections to COSMIC's settings and dock, and turns them on and off through dhcpcd.

The server for SSH is installed but does not run. `sudo touch /etc/s6/services/default/contents.d/sshd` and a restart turn it on. Its keys are created when it first starts.

`/etc/services` and `/etc/protocols` are FreeBSD's.

## Patches

| Project | Purpose |
| --- | --- |
| dhcpcd | Send requests from interfaces without an address, attach IPv6 to them, and add their link-local address, which the kernel leaves to others |
| mDNSResponder | Build without AWDL, Apple's peer-to-peer Wi-Fi |

## Limitations

- There is no Wi-Fi.
- A PCI Express card that is plugged in while the system runs is not found.
- OpenSSH does not confine the part of the server that talks to people who have not logged in, other than through its own user without rights.

Tested in QEMU, whose network has a DHCP server, an IPv6 router and a DNS server: addresses and routes for IPv4 and IPv6, looking up names, HTTP to a server on the internet, disconnecting and reconnecting the cable, restarting dhcpcd, starting without a card, turning a connection off and on in the desktop's settings, setting the clock, `traceroute`, `tcpdump`, logging in and copying a file through SSH with a key, and [installing a package](packages.md#repositories). DHCPv6, fixed addresses, several cards with dhcpcd, and names in the local network have not been tested.
