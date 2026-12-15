# Windows execution pipeline

This document defines the discovery and preflight boundary for a future Windows execution backend.

## Required layers

1. **Linux userspace**: a compatible ARM64 userspace and filesystem layout.
2. **Wine**: Windows API compatibility and PE executable loading.
3. **CPU translation**: a translator compatible with the Linux userspace ABI and target device. FEX translates Linux x86/x86-64 userspace programs to AArch64; it does not replace Wine.
4. **Graphics**: a separate graphics backend and Vulkan device/surface path. DXVK may be used for supported Direct3D workloads after Vulkan is operational.

## Implemented discovery layer

- `ExecutionEnvironmentPaths` accepts the rootfs directory, Wine binary path and CPU-translator binary path.
- `discover_execution_layers` checks that the rootfs is a directory and that the two binary paths are regular files.
- Discovery is filesystem-only. It does not execute binaries, inspect ELF ABI, verify CPU features, query Wine/FEX versions, or prove that the selected components can work together.
- Wine is marked `present-unverified` rather than assigned a fabricated version.

## Preflight

- `WindowsLaunchRequest` carries the executable path, working directory, arguments and guest architecture.
- `ExecutionLayerStatus` describes discovered layer presence and identifiers.
- `validate_windows_launch` rejects incomplete requests and missing layers before a future launch adapter is invoked.

## Not implemented yet

This code does not mount or provision a root filesystem, invoke Wine/FEX, start a Windows process, create a Vulkan surface, or execute a Windows game. The next integration step must add ABI/architecture checks and a platform-specific process adapter, followed by Android device testing.
