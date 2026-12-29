# Kernel

Canopy builds XNU 12377.121.6 (Darwin 25.5, macOS 26.5) in its `RELEASE X86_64` configuration. `kernel/build.sh` applies `patches/xnu` to a copy of the source, so the submodule stays untouched.

## Patches

| Patch | Purpose |
| --- | --- |
| 0001 | Let the build validate export lists on Linux, where `/dev/null` cannot be seeked |
| 0002 | Boot without typed allocation data, which only Apple's compiler generates (from [darwin_embedded](https://github.com/merckhung/darwin_embedded)) |
| 0003 | Use the clock frequency measured by the boot loader when the CPU does not report its own |

## Differences from Apple's kernel

- **Weaker heap hardening.** Debian's clang cannot tell which types contain pointers, so `kernel/apple-builtins.h` reports every type as plain data. Allocation works normally, but XNU no longer keeps pointers and data in separate heaps.
- **Stand-in headers.** XNU includes headers from the closed-source TrustCache, CodeSignature and CoreEntitlements projects. `kernel/include` has PureDarwin's reconstructions, which are only valid for x86_64.
- **No profiling of extensions.** `kernel/cc_kext.c` stubs out the hooks for it.
