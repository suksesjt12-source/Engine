# Windows execution pipeline

This document defines the preflight boundary for a future Windows execution backend.

## Required layers

1. **Linux userspace**: a compatible ARM64 userspace and filesystem layout.
2. **Wine**: Windows API compatibility and PE executable loading.
3. **CPU translation**: a translator compatible with the Linux userspace ABI and target device. FEX translates Linux x86/x86-64 userspace programs to AArch64; it does not replace Wine.
4. **Graphics**: a separate graphics backend and Vulkan device/surface path. DXVK may be used for supported Direct3D workloads after Vulkan is operational.

## Current implementation

- `WindowsLaunchRequest` carries the executable path, working directory, arguments and guest architecture.
- `ExecutionLayerStatus` describes whether the required execution layers have been discovered and identifies their versions.
- `validate_windows_launch` rejects incomplete requests and missing layers before launch.

This is only a validation contract. It does not start a process, mount a root filesystem, invoke Wine/FEX, or execute a Windows game. Concrete Android adapters and end-to-end tests are still required.
