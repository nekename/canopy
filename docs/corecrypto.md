# corecrypto

> [!WARNING]
> Canopy's kernel cryptography is not secure. Replace it before relying on Canopy to protect anything.

XNU has no cryptography of its own. It takes hashes, ciphers and random numbers from `corecrypto.kext`, and cannot boot without it.

Apple publishes corecrypto's source, but only licenses it for security evaluation over 90 days and forbids redistribution. Canopy uses the [fork that PureDarwin uses](https://github.com/Vali0004/corecrypto) instead, under the MPL-2.0.

By its own description, that fork is an interim, LLM-written extension of [NeoDarwin's corecrypto](https://github.com/NeoDarwinOS/corecrypto). It has not been audited, fuzzed or checked for side channels. The extension runs known-answer tests when it loads, which show that the algorithms give correct results, not that they are safe to use.

NeoDarwin does not accept AI-generated contributions, so nothing from the fork may be submitted there.
