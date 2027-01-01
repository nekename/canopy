# Accounts

> [!WARNING]
> The password of both preset accounts is `canopy`, and it is public. Change it with `passwd` before others can reach the machine.

| Account | Purpose |
| --- | --- |
| `canopy` | Everyday use. It is in the `admin` group, whose members may run programs as root with `sudo` or `su` |
| `root` | Administration |
| `cosmic-greeter` | Runs the desktop's login screen. It has no password |

`sudo pw useradd <name> -m` creates an account, `pw usermod` and `pw userdel` change and remove it, and `sudo passwd <name>` sets its password. What new accounts get is in `/etc/pw.conf`. An account is a line in `/etc/master.passwd`, which has the password's hash, one in `/etc/passwd`, which everyone may read, and a home directory in `/Users`. As on macOS, IDs of people start at 501, and their group is `staff`. The preset accounts are in `packages/base/etc`, and the home directory in `packages/canopy.toml`.

| Part | Source |
| --- | --- |
| `getty`, `login`, `passwd` | Apple's system_cmds |
| `pw` | FreeBSD's, with the file functions of Apple's `pwd_mkdb` |
| `su` | Apple's shell_cmds |
| `sudo` | [sudo](https://www.sudo.ws), unmodified |
| PAM, which checks passwords for `login`, `su` and `sudo`, as set in `/etc/pam.d` | Apple's OpenPAM and pam_modules |
| greetd, and COSMIC's lock screen with `pam_check_password` and the setuid program `check-password`, which only checks the password of whoever runs it | See [desktop.md](desktop.md) |
| Hashes of passwords (SHA-512) | PureDarwin's addition to Apple's `crypt` |

The `console` service (see [init.md](init.md)) runs `getty`, which takes the console away from processes that still use it, asks for a name and starts `login`.

## Patches

| Project | Purpose |
| --- | --- |
| system_cmds | `login`: ask for a password for unknown names too. `passwd`: work without Open Directory, hash with SHA-512 instead of DES, and let only root choose another file |

macOS keeps accounts in Open Directory, which is closed source. The kernel is therefore built without the interface through which it asks for them (see [kernel.md](kernel.md)), and `pam_unix` from OpenPAM, which macOS leaves out, checks the passwords.

Tested in QEMU: logging in and out, wrong passwords and unknown names, `su` as a member of `admin` and as another user, changing a password, adding and removing an account with `pw`, and `reboot`. With `sudo`: the same users, other target users, remembered passwords, `NOEXEC`, and stopping programs with Ctrl-C and Ctrl-Z.

## Limitations

- `pkg` keeps files that were changed locally. After a password has been changed, accounts that a later version of `base` adds are missing from `/etc/master.passwd`.
- Passwords do not expire, and `passwd` accepts a short one if it is entered often enough.
- There is no log of who used `sudo` or `su`, as nothing provides syslog.
- Everyone may write to `/dev/console`, as on macOS, but only the user who is logged in can read from it.
