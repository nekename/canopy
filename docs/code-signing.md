# Code signing

> [!WARNING]
> Canopy does not enforce code signatures. Any program can run, and any program can claim any entitlement.

On macOS, two closed-source extensions decide what may run: AppleMobileFileIntegrity (AMFI) checks signatures and entitlements, and AppleImage4 verifies the lists of trusted system software, called trust caches. XNU refuses to boot without them.

Canopy follows PureDarwin in replacing them:

- **AppleImage4** has no replacement. Kernel patch 0006 leaves trust caches disabled instead of panicking.
