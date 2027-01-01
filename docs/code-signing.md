# Code signing

> [!WARNING]
> Canopy does not enforce code signatures. Any program can run, and any program can claim any entitlement.

On macOS, two closed-source extensions decide what may run: AppleMobileFileIntegrity (AMFI) checks signatures and entitlements, and AppleImage4 verifies the lists of trusted system software, called trust caches. XNU refuses to boot without them.

Canopy follows PureDarwin in replacing them:

- **AMFI** is replaced by a permissive stand-in, `amfi.kext`, which approves every signature. A patch makes it tell dyld to ignore `DYLD_` variables in setuid programs. Otherwise whoever starts one could load their own code into it, and become root.
- **AppleImage4** has no replacement. Kernel patch 0006 leaves trust caches disabled instead of panicking.

Entitlements are the privileges that a program's signature says it holds. The stand-in reads them from the signature without verifying it, so an entitlement check in the kernel offers no protection against a program that was signed to pass it. Ordinary Unix permissions still apply.

`codesign` does not sign anything. Programs that change others, such as [pixi](packages.md#programs-from-elsewhere), run it afterwards, and it removes the signature that no longer matches with Apple's `codesign_allocate`. The kernel would let the program run anyway, but print a warning for every part that has changed.

Tested in QEMU: `DYLD_PRINT_LIBRARIES` works for an ordinary program, and is ignored in a setuid one and removed from its environment.
