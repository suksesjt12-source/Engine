# Windows execution pipeline

This document defines the discovery and preflight boundary for a future Windows execution backend.

## CPU translation integration models

FEX has two materially different integration paths:

1. **FEX Linux frontend**: the standalone FEX process translates x86/x86-64 Linux userspace programs on an AArch64 Linux host. It requires an x86-64 root filesystem. This is not the Android execution path.
2. **FEXCore inside Wine WoW64/ARM64EC**: FEXCore is used as a library/backend inside a suitably patched and configured Wine build. Wine remains the Windows API compatibility layer. This is the Android direction to investigate, not a standalone FEX process.

The upstream FEX FAQ says the standalone FEX Linux environment is not supported on Android. It distinguishes FEXCore, which can be built for Android AArch64, from a usable Android runtime: FEXCore alone is only a library and requires an integrating host. See [FEX FAQ](https://wiki.fex-emu.com/index.php/FAQ), [FEX WoW64 release notes](https://fex-emu.com/FEX-2310/) and [FEX ARM64EC notes](https://wiki.fex-emu.com/index.php/Development%3AARM64EC).

## Required layers

1. **Platform execution environment**: a compatible Android/Linux userspace and filesystem arrangement for the selected Wine build.
2. **Wine**: Windows API compatibility and PE executable loading.
3. **CPU translation**: explicitly select either the Linux FEX frontend or FEXCore integrated into Wine WoW64/ARM64EC. These paths are not interchangeable and must not be chained as standalone processes.
4. **Graphics**: a separate graphics backend and Vulkan device/surface path. DXVK may be used for supported Direct3D workloads after Vulkan is operational.

## Implemented discovery and ABI checks

- ExecutionEnvironmentPaths accepts the rootfs directory, Wine binary path and CPU-translator binary path.
- discover_execution_layers checks the rootfs directory, file presence and ELF metadata for the two binaries.
- inspect_elf_binary validates ELF magic, little-endian encoding, class and machine for x86, x86-64 and AArch64.
- validate_execution_abi checks different Wine ABIs by integration mode: the Linux FEX frontend expects an x86/x86-64 Wine guest binary matching the game; embedded FEXCore/WoW64 expects an AArch64 Wine host binary. The translation component must be AArch64 in both cases.
- These are static header checks only. They do not inspect dynamic dependencies, symbol versions, libc compatibility, FEX configuration, Wine build features, rootfs completeness or runtime interoperability.
- Wine version and FEXCore/WoW64 support must come from trusted package metadata or an explicit integration manifest; they are not inferred from an ELF header.

## Preflight

- WindowsLaunchRequest carries the executable path, working directory, arguments and guest architecture.
- ExecutionLayerStatus now requires an explicit CpuTranslationIntegration.
- FEX Linux frontend mode requires a Linux userspace identity.
- FEXCore/Wine WoW64 mode requires an explicit declaration that the Wine package contains the compatible integration. It does not require a standalone FEX Linux rootfs.
- These are declarative gates, not proof that supplied components interoperate. A future package verifier must validate the integration manifest and runtime ABI.

## Not implemented yet

This code does not provision a root filesystem, verify a Wine FEXCore build manifest, invoke Wine/FEX, start a Windows process, create a Vulkan surface, or execute a Windows game. Next work is to define and verify a concrete Wine package contract for Android, then implement its process/environment adapter and test it on a device. No FEX frontend or Wine integration is currently bundled or operational.


## Android Wine + FEXCore package contract

The Android package model is native AArch64 Wine plus two Windows PE emulator modules:
- Wine host executable: AArch64 ELF.
- FEX ARM64EC module: PE machine `0xA641`.
- FEX WoW64 x86 module: ARM64 PE machine `0xAA64`.
- Explicit Wine and FEX build identifiers are required.

The Engine now provides `inspect_pe_binary` and `verify_wine_fex_package` to check these file-format and machine-type requirements. The verifier does not execute files, inspect DLL exports/imports, validate hashes/signatures, prove Wine registry configuration, validate Android dynamic dependencies, or establish that the selected Wine/FEX revisions interoperate. Build IDs are identifiers supplied by the package source, not cryptographic attestations.

This contract is based on the FEX ARM64EC build notes, which describe separate ARM64EC and AArch64 WoW64 modules and their use by Wine. See [FEX ARM64EC development notes](https://wiki.fex-emu.com/index.php/Development%3AARM64EC).


## Runtime package manifest (schema v1)

The repository now defines `schemas/runtime-package.schema.json` as the machine-readable provenance contract and `runtime-package.manifest.example.json` as an intentionally unconfigured template. A release manifest must identify the Android ABI and minimum API, declare the FEXCore + Wine WoW64/ARM64EC integration mode, and contain exactly one component entry for Wine, FEX ARM64EC and FEX WoW64. Each component records its HTTPS source, immutable 40-character Git commit, version, build ID, license, target triple, and artifact-relative paths with SHA-256 digests.

The example is deliberately not a usable package manifest: all revision, build-ID and digest placeholders must be replaced with values from the actual built artifacts, and the template note removed. The schema validates metadata shape only. It does not currently parse manifests in the runtime, hash files, verify licenses, establish trusted provenance, inspect PE exports/imports, or prove that Wine and FEX interoperate. Those checks must be implemented before accepting or executing a downloaded package. Never treat a schema-valid manifest as a security signature or runtime compatibility certificate.


## Runtime manifest verifier implementation

`verify_runtime_package_manifest(manifest_path, package_root)` now parses schema-v1 JSON, requires the Android ARM64 + FEXCore/WoW64-ARM64EC integration identity, checks the three required component IDs, validates immutable revision and SHA-256 field shapes, and verifies each artifact's digest against its actual file. Artifact paths must be relative, may not contain dot/traversal segments, must resolve to regular files, and must remain inside the canonical package root (including symlink resolution). The parser rejects duplicate JSON keys and applies a 4 MiB manifest size and 64-level nesting limit.

This is an integrity and package-layout gate only. SHA-256 does not authenticate who published a package. The manifest is not yet cryptographically signed; no actual Wine/FEX release artifacts have been selected or bundled; PE import/export compatibility, Android dynamic dependencies, Wine configuration and device execution remain unverified.


## Role-bound package ABI verification

Schema-v1 artifacts now carry a semantic `role`: `wine-host`, `fex-arm64ec`, or `fex-wow64`. The new `verify_runtime_package` entry point first performs manifest, path-containment and SHA-256 checks, then inspects the actual files associated with those roles:
- `wine-host`: AArch64 ELF.
- `fex-arm64ec`: PE machine `0xA641`.
- `fex-wow64`: ARM64 PE machine `0xAA64`.

The verifier rejects missing, duplicate or unknown runtime roles and wrong binary machine types. Host fixtures cover both a valid role-to-binary package and a machine mismatch. This remains a static compatibility preflight: it does not inspect PE imports/exports, dynamic linker dependencies, Wine build options or runtime behavior, and it does not establish that the pinned upstream revisions are mutually compatible.

## Publisher authenticity

Publisher signature verification is still not enabled. A SHA-256 digest in a manifest detects accidental or malicious artifact changes only when the manifest itself is trusted; it does not authenticate the manifest author. The next security gate needs a vetted Ed25519 implementation available on both Android and host builds, a separately provisioned trusted public key, a canonical signed payload format, and negative tests for modified payloads, unknown keys and invalid signatures. Until then, do not treat downloaded manifests as trusted or execute packages from untrusted sources.


## Detached Ed25519 package signatures

`verify_signed_runtime_package(manifest_path, package_root, signature_path, trusted_public_key_hex)` verifies a detached Ed25519 signature over the exact manifest file bytes before parsing the package or accepting artifact metadata. The sidecar signature is 64 bytes encoded as 128 hexadecimal characters (optional trailing whitespace is trimmed). The trusted public key is 32 bytes encoded as 64 hexadecimal characters and is passed by the caller from an independent trust store. The package cannot nominate its own trust key.

After signature verification, the function runs the complete package verifier: manifest structure, path containment, SHA-256 digests, and required Wine/FEX ELF/PE roles. A changed manifest, malformed signature or wrong public key is rejected. Tests use a fixed RFC 8032 test key only; its private key is test-only and is not embedded in production code.

The verifier uses the TweetNaCl 20140427 C reference implementation, vendored under `third_party/tweetnacl`. It is portable to the host and Android NDK. The upstream reference implementation has not been independently audited as part of this project; deployments requiring stronger assurance should replace it with a maintained, independently audited cryptographic library. The OS-backed `/dev/urandom` adapter exists only to satisfy TweetNaCl's key-generation symbol; Engine uses the library for verification and does not generate signing keys.

This feature does not provision a production trust store, rotate/revoke keys, fetch signed packages, or authorize execution. The caller must pin/provision the public key securely and must not accept a public key shipped alongside the package.


## Signed-manifest snapshot handling

Signature verification now passes the exact in-memory manifest bytes that were authenticated into the manifest and ABI verifier. The verifier no longer reopens the manifest path after signature validation, eliminating the manifest-path time-of-check/time-of-use substitution window. The path-based APIs read the manifest once and delegate to the same content-based verification path. Artifact files are still opened separately during hashing and later ELF/PE inspection; deployments should stage packages in a directory not writable by untrusted processes while verification and execution are performed.
