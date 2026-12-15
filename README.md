# Engine

A standalone Android PC-game runtime engine. The project owns its runtime architecture and integrates established open-source components through explicit backend adapters.

> Early development: this repository currently contains the runtime-core foundation only. Wine, FEX, DXVK and Vulkan are integration targets, not yet bundled or operational in this initial scaffold.

## Project principles

- Runtime engine first; no launcher/UI scope.
- Original core architecture; no dependency on Amphora source or branding.
- Components are isolated behind versioned interfaces.
- No component replacement without a documented technical reason.
- Android ARM64 is the first deployment target; host builds support development and tests.

## Architecture

```
Runtime Core
  ├── Configuration and lifecycle
  ├── Backend registry and capability negotiation
  ├── Execution backend interface
  │     ├── Wine integration (planned)
  │     └── FEX integration (planned; requires a compatible Linux userspace)
  ├── Graphics backend interface
  │     ├── Vulkan device discovery (planned)
  │     └── DXVK integration (planned)
  ├── Audio backend interface (planned)
  └── Android platform adapter (planned)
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

The core is kept platform-neutral so it can be cross-compiled with the Android NDK. Android-specific process, filesystem, graphics-surface and input integration will live in separate platform adapters. A successful core build does not imply that Windows games can already run on Android.

## Current status

- [x] Runtime-core lifecycle and configuration foundation
- [x] Backend interfaces and capability model
- [x] Host build and unit tests
- [ ] Android NDK build verification
- [ ] Android platform adapter
- [ ] Wine userspace integration
- [ ] FEX execution integration
- [ ] Vulkan device and surface integration
- [ ] DXVK integration
- [ ] Audio and input adapters
- [ ] End-to-end Windows game validation

## Licensing

The Engine core is intended to use the MIT License. Third-party components retain their own licenses and notices; they will not be relicensed as part of this repository.
