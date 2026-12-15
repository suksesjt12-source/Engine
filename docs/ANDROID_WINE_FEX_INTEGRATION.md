# Android Wine + FEXCore integration plan

## Decision

The Android target must use an AArch64-native Wine host with FEXCore integrated through Wine's WoW64/ARM64EC path. Do not launch the standalone FEX Linux frontend as if it were an Android Windows-game runtime.

This is an integration target, not a claim that the current repository already contains a compatible build.

## Why the distinction matters

FEX documents two separate products:

- The standalone FEX Linux frontend runs x86/x86-64 Linux programs on AArch64 Linux and expects an x86-64 Linux root filesystem. The FEX FAQ explicitly says this frontend is not an Android target.
- FEXCore is a reusable translation library. It can be built for Android AArch64, but the library alone does not load Windows applications; it needs a compatible host such as a Wine WoW64/ARM64EC integration.

References:
- [FEX FAQ](https://wiki.fex-emu.com/index.php/FAQ)
- [FEX ARM64EC development notes](https://wiki.fex-emu.com/index.php/Development%3AARM64EC)
- [FEX WoW64 integration release notes](https://fex-emu.com/FEX-2310/)

## Required binary roles

The existing schema-v1 package contract checks these three roles:

| Role | Expected format | Expected machine |
|---|---|---|
| `wine-host` | ELF, 64-bit, little-endian | AArch64 |
| `wine-library` | ELF shared library, 64-bit, little-endian | AArch64 |
| `fex-arm64ec` | PE | ARM64EC (`0xA641`) |
| `fex-wow64` | PE | ARM64 (`0xAA64`) |

FEX's ARM64EC build notes describe building the Windows emulator modules separately, using the ARM64EC and AArch64 MinGW targets. The same notes warn that upstream Wine has missing pieces for full FEX/ARM64EC support and point to a Wine fork for the best results at the time of writing.

The machine checks in Engine are only a first filter. They do not prove that the modules export the expected symbols, that Wine has the matching loader and registry configuration, or that the revisions work together.

## Android host ABI is a separate gate

AArch64 ELF does not tell us whether a binary is compatible with Android's Bionic libc or with a glibc-based Linux userspace. The package manifest now requires `target.host_libc = "bionic"`; the verifier rejects a manifest declaring glibc. The Wine ELF preflight now parses PT_INTERP and DT_NEEDED, requires a recognized Android linker64 path, rejects obvious glibc loader/library names, and rejects DT_NEEDED entries containing paths. This is still only a preliminary screen: it does not resolve every dependency against the target device, inspect symbol versions/relocations, or prove execution compatibility.

Before selecting a Wine package, the build must explicitly prove one of these strategies:

1. **Bionic-native host:** Wine and its Unix-side dependencies are built for Android/Bionic with the Android NDK-compatible ABI and linker arrangement.
2. **Isolated Linux userspace:** a documented and tested Linux userspace is provided, and the Android process/surface boundary is deliberately designed to host it.

Do not silently mix glibc Wine binaries with a Bionic process. Do not treat an AArch64 ELF header as proof of Android compatibility.

## Integration requirements

A candidate package is acceptable only when all of the following are recorded and tested:

1. Exact Wine source repository, immutable commit, patch set and license.
2. Exact FEX source commit and separate ARM64EC/WoW64 module build configurations.
3. Exact Wine/FEX pairing, including the Wine-side loader changes required by those FEX modules.
4. Host libc and Android API-level requirements for every ELF dependency; inspect PT_INTERP and DT_NEEDED and resolve the complete dependency closure.
5. Every packaged Wine ELF shared library is declared as `wine-library` and receives the same AArch64/Bionic preflight as `wine-host`; expected PE exports/imports and Wine registry configuration are checked for both x86 and amd64 dispatch.
6. A reproducible package manifest with SHA-256 hashes and a detached signature from a separately provisioned trust key.
7. Device test proving Wine starts, then a small x86 Windows test program starts through the intended WoW64 path.
8. Separate device test proving x86-64 Windows code reaches the ARM64EC path.

The current signature verifier authenticates the manifest only when the caller supplies a trusted public key. It does not provision that key or certify upstream compatibility.

## Build and test sequence

1. Keep the portable core and Android ARM64 CI green.
2. Select a Wine/FEX source pair only after checking matching patches, licenses, host libc and target ABI.
3. Build the Wine host and both FEX PE modules reproducibly; record actual commit IDs and build IDs.
4. Resolve the complete DT_NEEDED dependency closure against the declared Android API/device environment and add symbol-version/relocation validation.
5. Add package-level checks for all Wine ELF shared objects, not only the Wine host executable.
6. Add an Android process/environment adapter that invokes the verified Wine host with a controlled environment.
7. Verify Wine startup and WoW64/ARM64EC dispatch on a real Android ARM64 device.
8. Only after execution works, implement the Vulkan device/surface path and evaluate DXVK.

## Current repository status

Implemented: portable runtime core, POSIX process adapter, static ELF/PE checks (including every declared Wine shared library), package manifest parsing, artifact SHA-256 checks, role-bound ABI checks, and detached Ed25519 manifest verification.

Not implemented: selected Wine/FEX source pair, Android-compatible Wine host package, FEX modules, complete dynamic dependency/symbol resolution, Wine configuration, package download/install, Android device process verification, Vulkan surface, DXVK, audio/input integration, or Windows game execution.

A successful core build is not a successful Windows runtime. No game compatibility or performance claim should be made before device testing.


## Current upstream reference candidate (not bundled)

GameNative's Proton Wine 11.0-3 release (tag `proton-11.0-3-20261213`, published 2026-12-13) identifies source commit `56dbfe52632ac463e0407b167ba2ba1e4057b8f3`. Its ARM64EC asset `proton-11.0-3-arm64ec.wcp` is 98,918,271 bytes with release metadata SHA-256 `1a611770066f855dfddebfb9c248fd8bbfc4e41edc9f1b3de5f4d79e520cb9a1`. The release describes a single Android SDK 28 build with 16 KiB page-size support, and lists Android/Bionic fixes plus FEX integration. Its release notes mark the build as testing-only. This is useful evidence that an Android/Bionic Wine + ARM64EC/FEX integration exists in the ecosystem, but Engine does not vendor or depend on its binary: the release package is not yet validated against Engine's manifest, package layout, license/provenance requirements, runtime dependencies, or target-device execution. Treat it as a candidate for a later source and binary audit, not as a selected runtime dependency.

Reference: [GameNative Proton Wine releases](https://github.com/GameNative/proton-wine/releases).
