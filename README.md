# Engine

A standalone Android PC-game runtime engine. The project owns its runtime architecture and integrates established open-source components through explicit backend adapters.

> Early development: the repository contains a portable runtime core, filesystem discovery, ELF architecture checks, Android Bionic interpreter/DT_NEEDED screening and a POSIX process adapter. It now includes a guarded Wine process-launch coordinator, but no Wine/FEX runtime is bundled and no Windows game has been validated. FEXCore integration, Vulkan and DXVK remain future integration work. The package verifier checks file formats, machine types and a preliminary Android Bionic ELF screen; it does not resolve the full dependency closure or certify that a package can run.

## Project principles

- Runtime engine first; no launcher/UI scope.
- Original core architecture; no dependency on Amphora source or branding.
- Components are isolated behind explicit interfaces.
- No component replacement without a documented technical reason.
- Android ARM64 is the first deployment target; host builds support development and tests.

## Architecture

```
Runtime Core
  ├── Configuration and lifecycle
  ├── Backend interfaces and capability model
  ├── Execution preflight and ELF ABI checks
  ├── POSIX process adapter (explicit argv/env/cwd)
  ├── Graphics backend interface
  │     ├── Vulkan device/surface path (planned)
  │     └── DXVK integration (planned)
  └── Android platform lifecycle adapters (planned)
```

Wine provides Windows API compatibility. FEX has two distinct models: its standalone Linux frontend (not an Android target) and FEXCore as a library integrated into compatible Wine WoW64/ARM64EC. Android work must investigate the latter; a standalone FEX process is not assumed. DXVK translates supported Direct3D workloads to Vulkan. These components are not interchangeable.

## Build the core

Requirements: CMake 3.20+, C++20 compiler, Ninja or Make.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/engine-runtime --version
```

## Android

The core and POSIX process adapter are cross-compiled with the Android NDK for `arm64-v8a`. Android-specific storage provisioning, graphics surfaces, input and application lifecycle integration remain separate work. A successful core build does not imply that Windows games can already run on Android.

## Current status

- [x] Runtime-core lifecycle and configuration foundation
- [x] Backend interfaces and capability model
- [x] Windows launch request and execution-layer preflight validation
- [x] Filesystem discovery and static ELF architecture checks
- [x] Wine ELF PT_INTERP and DT_NEEDED Bionic preflight screen (static, partial)
- [x] ABI gate for both Linux FEX frontend and embedded FEXCore/WoW64 Wine

- [x] POSIX process adapter with explicit argv, environment and working directory
- [x] Windows game launch coordinator: preflight, path checks and explicit Wine argv construction (not proof of runtime compatibility)
- [x] Host process-adapter tests
- [x] Host core and execution preflight tests
- [x] Static PE machine-type verification tests
- [x] Android NDK core compile
- [ ] Android device process-lifecycle verification
- [ ] Linux userspace and Wine integration
- [ ] Real Wine process startup and Windows game validation on Android
- [x] Explicit FEX Linux-frontend vs FEXCore/Wine integration preflight model (declarative only)
- [x] Static Wine ARM64 + FEX ARM64EC/WoW64 package format verifier
- [x] Runtime package provenance/integrity JSON Schema and unconfigured manifest template
- [x] Runtime manifest parser with artifact SHA-256 verification and package-root path containment
- [x] Role-bound package verification for AArch64 Wine ELF, FEX ARM64EC PE and FEX WoW64 ARM64 PE
- [x] Detached Ed25519 signature verification with caller-provisioned trusted public key (libsodium); publisher key provisioning and real Wine/FEX compatibility remain open
- [x] Manifest parsing, SHA-256 artifact verification and package-to-filesystem binding
- [ ] Runtime ABI and device-level integration verification
- [ ] Verified Android Wine + FEXCore WoW64 package integration
- [ ] Vulkan device and surface integration
- [ ] DXVK integration
- [ ] Audio and input adapters
- [ ] End-to-end Windows game validation

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/EXECUTION_PIPELINE.md](docs/EXECUTION_PIPELINE.md), [docs/ANDROID_WINE_FEX_INTEGRATION.md](docs/ANDROID_WINE_FEX_INTEGRATION.md) and [docs/PROCESS_ADAPTER.md](docs/PROCESS_ADAPTER.md) for implementation boundaries.

## Licensing

The Engine core is intended to use the MIT License. Third-party components retain their own licenses and notices; they will not be relicensed as part of this repository.


## Signed runtime package verification

The runtime package verifier now supports a detached Ed25519 signature over the exact manifest bytes. The signature is supplied as a 128-character hexadecimal sidecar file; the trusted 32-byte public key is supplied by the caller in hexadecimal and must come from an independent trust store, never from the downloaded package. `verify_signed_runtime_package` verifies the signature before invoking the full manifest, artifact-hash and ELF/PE role checks. Host tests cover a valid signature, an untrusted key and manifest tampering.

Production Ed25519 verification uses libsodium 1.0.22 through its detached-signature API. The pinned release is built from source in host and Android ARM64 CI; see [THIRD_PARTY.md](THIRD_PARTY.md) for the release hash and license. The signature test fixture is generated with libsodium; TweetNaCl is not required by the build. SHA-256 and Ed25519 verification do not establish that Wine and FEX interoperate or that a package is safe to execute. No trusted production public key or signed Wine/FEX release package is provisioned yet.
