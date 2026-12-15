# Windows execution pipeline

This document defines the discovery, package and preflight boundaries for the future Windows execution backend.

## CPU translation integration models

FEX has two materially different integration paths:

1. **FEX Linux frontend**: a standalone process translating x86/x86-64 Linux programs on an AArch64 Linux host. It expects an x86-64 Linux root filesystem and is not the Android Windows-game execution path.
2. **FEXCore inside Wine WoW64/ARM64EC**: FEXCore is used as a library/backend inside a suitably integrated Wine build. Wine remains responsible for Windows API compatibility and PE loading. This is the selected direction for Engine.

The FEX FAQ explicitly distinguishes the unsupported Android standalone frontend from FEXCore as a library that can be built for Android AArch64 but needs an integrating host. The ARM64EC notes describe separate ARM64EC and AArch64 WoW64 modules and warn that upstream Wine has missing pieces for full integration. See [FEX FAQ](https://wiki.fex-emu.com/index.php/FAQ), [FEX WoW64 release notes](https://fex-emu.com/FEX-2310/) and [FEX ARM64EC notes](https://wiki.fex-emu.com/index.php/Development%3AARM64EC).

See [ANDROID_WINE_FEX_INTEGRATION.md](ANDROID_WINE_FEX_INTEGRATION.md) for the integration acceptance plan.

## Required layers

1. **Android host environment**: a proven Bionic-native Wine host or a deliberately isolated Linux userspace. AArch64 ELF alone does not prove libc compatibility.
2. **Wine**: AArch64 host, Windows API compatibility, PE loading and matching FEX integration patches/configuration.
3. **CPU translation**: FEXCore integrated into Wine WoW64/ARM64EC. Do not chain a standalone FEX Linux process into this path.
4. **Graphics**: Vulkan device and Android surface path. DXVK is a later layer for supported Direct3D workloads.

## Implemented discovery and ABI checks

- ExecutionEnvironmentPaths accepts the rootfs directory, Wine binary path and CPU-translator binary path.
- discover_execution_layers checks the rootfs directory, file presence and ELF metadata for the two binaries.
- inspect_elf_binary validates ELF magic, little-endian encoding, class and machine for x86, x86-64 and AArch64.
- validate_execution_abi distinguishes the guest Wine binary expected by the standalone FEX Linux frontend from an AArch64 Wine host expected by embedded FEXCore/WoW64.
- The runtime package verifier checks the required Wine/FEX component roles, SHA-256 artifact hashes, path containment and declared ELF/PE machine types.
- `WindowsGameRunner` gates launch on declarative preflight, validates absolute Wine/game paths and the working directory, then invokes the Wine host directly with an argv vector. It does not use a shell or infer Wine/FEX command-line options.
- `WindowsGameSession` now owns one launched process lifecycle: it prevents duplicate launch while running, exposes the process ID, polls exit status, records normal exit/signal status, and requests termination through the process adapter.
- Detached Ed25519 verification authenticates the exact manifest bytes only when the caller supplies a trusted public key from an independent trust store. Production key provisioning/rotation/revocation is not implemented.

The Wine host additionally receives a bounded ELF64 program-header/dynamic-table inspection: PT_INTERP must name a recognized Android linker64 path; DT_NEEDED names are extracted; obvious glibc-specific SONAMEs and path-valued dependencies are rejected. These checks are static and deliberately conservative. They do not resolve the full dependency closure against a device/API level, inspect symbol versions or relocations, validate PE imports/exports, Wine build options, FEX configuration, registry dispatch, or runtime interoperability.

## Android Wine + FEXCore package roles

The schema-v1 package model requires `target.host_libc = "bionic"` and expects:

- `wine-host`: AArch64 ELF.
- `fex-arm64ec`: PE machine `0xA641`.
- `fex-wow64`: ARM64 PE machine `0xAA64`.

These roles are necessary but insufficient. The manifest's Bionic declaration is a policy gate, not proof of the binary's actual libc. AArch64 ELF does not identify Bionic versus glibc compatibility. The package verifier now screens the Wine host's ELF interpreter and direct DT_NEEDED entries, but still needs full dependency closure and symbol/relocation validation before accepting an actual Android Wine package. The source revisions must also be a tested pair; independent commit IDs do not establish compatibility.

## Preflight

- WindowsLaunchRequest carries the executable path, working directory, arguments and guest architecture.
- ExecutionLayerStatus requires an explicit CpuTranslationIntegration.
- FEX Linux frontend mode requires a Linux userspace identity.
- FEXCore/Wine WoW64 mode requires an explicit declaration that Wine contains the compatible integration.
- These are declarative gates, not proof that supplied components interoperate.

## Signed package to launch-context bridge

`load_signed_runtime_package_for_launch` now verifies the detached manifest signature with an independently supplied trusted public key, performs the package ABI/hash checks, resolves the `wine-host` artifact under the canonical package root, and returns a launch context for `WindowsGameSession`. The FEXCore/WoW64 integration flags in that context represent the signed manifest's declared integration contract only; they do not prove runtime interoperability or replace device testing. Callers must keep the package directory protected from modification between verification and process launch.

## Not implemented yet

Engine does not yet select or build a Wine/FEX source pair, provision a runtime userspace, validate Android libc/dependencies, inspect PE exports/imports, establish Wine/FEX interoperability, create a Vulkan surface, integrate DXVK, or execute a validated Windows game. The new Wine process coordinator is only a process-launch boundary; it does not supply the missing runtime components. No Wine/FEX runtime package is currently bundled or operational.

## Runtime package manifest and verification

The schema-v1 manifest identifies Android ARM64 and the FEXCore + Wine WoW64/ARM64EC integration mode. It records exactly one Wine, FEX ARM64EC and FEX WoW64 component, with HTTPS source, immutable Git revision, version, build ID, license, target triple and artifact-relative paths with SHA-256 digests.

The verifier parses the manifest, rejects duplicate JSON keys, enforces size/depth limits, checks artifact hashes, constrains paths to the canonical package root, and binds the three semantic roles to expected ELF/PE machine types. Detached Ed25519 signatures cover the exact manifest bytes; the trusted public key is supplied separately by the caller. Production verification uses libsodium 1.0.22. Test signing fixtures use libsodium as well.

This does not establish publisher trust unless a securely provisioned key is supplied. It also does not prove that Wine and FEX interoperate or that the package is safe to execute. No production key or real signed Wine/FEX package is provisioned.

## Signed-manifest snapshot handling

Signature verification passes the exact in-memory manifest bytes that were authenticated into the manifest and ABI verifier, avoiding a manifest-path substitution between signature validation and parsing. Artifact files are still opened separately during hashing and ELF/PE inspection; deployments should stage packages in a directory not writable by untrusted processes during verification and execution.
