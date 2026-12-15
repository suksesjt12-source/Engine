# Engine

A standalone Android PC-game runtime engine. The project owns its runtime architecture and integrates established open-source components through explicit backend adapters.

> Early development: the repository contains a portable runtime core, filesystem discovery and static ELF ABI preflight. It does not yet launch Windows games. Wine, FEX, DXVK and Vulkan are not yet bundled or operational.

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
  ├── Windows execution preflight
  │     ├── Linux userspace discovery
  │     ├── Wine ELF inspection
  │     └── CPU translator ELF/ABI inspection
  ├── Graphics backend interface
  │     ├── Vulkan device/surface path (planned)
  │     └── DXVK integration (planned)
  └── Android platform adapters (planned)
```

Wine provides Windows API compatibility. FEX translates x86/x86-64 Linux userspace programs to AArch64; it is not a Windows loader and must be paired with a suitable Wine/Linux userspace arrangement. DXVK translates Direct3D 9/10/11 to Vulkan. These components are not interchangeable.

## Build the core

Requirements: CMake 3.20+, C++20 compiler, Ninja or Make.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/engine-runtime --version
```

## Android

The portable core is cross-compiled with the Android NDK for `arm64-v8a`. Android-specific process, filesystem, graphics-surface and input integration will live in separate platform adapters. A successful core build does not imply that Windows games can already run on Android.

## Current status

- [x] Runtime-core lifecycle and configuration foundation
- [x] Backend interfaces and capability model
- [x] Windows launch request and execution-layer preflight validation
- [x] Filesystem discovery and static ELF architecture checks
- [x] ABI gate for x86/x86-64 Wine guest binary and AArch64 translator
- [x] Host core and execution preflight tests
- [ ] Android NDK build verification
- [ ] Android platform process adapter
- [ ] Linux userspace and Wine integration
- [ ] Compatible CPU translation integration
- [ ] Vulkan device and surface integration
- [ ] DXVK integration
- [ ] Audio and input adapters
- [ ] End-to-end Windows game validation

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [docs/EXECUTION_PIPELINE.md](docs/EXECUTION_PIPELINE.md) for implementation boundaries and the integration sequence.

## Licensing

The Engine core is intended to use the MIT License. Third-party components retain their own licenses and notices; they will not be relicensed as part of this repository.
