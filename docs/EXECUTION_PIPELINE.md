# Windows execution pipeline

This document defines the discovery and preflight boundary for a future Windows execution backend.

## Required layers

1. **Linux userspace**: a compatible ARM64 userspace and filesystem layout.
2. **Wine**: Windows API compatibility and PE executable loading.
3. **CPU translation**: a translator compatible with the Linux userspace ABI and target device. FEX translates Linux x86/x86-64 userspace programs to AArch64; it does not replace Wine.
4. **Graphics**: a separate graphics backend and Vulkan device/surface path. DXVK may be used for supported Direct3D workloads after Vulkan is operational.

## Implemented discovery and ABI checks

- `ExecutionEnvironmentPaths` accepts the rootfs directory, Wine binary path and CPU-translator binary path.
- `discover_execution_layers` checks the rootfs directory, file presence and ELF metadata for the two binaries.
- `inspect_elf_binary` validates ELF magic, little-endian encoding, class and machine for x86, x86-64 and AArch64.
- `validate_execution_abi` requires the Wine guest binary to match the selected game architecture and the translator executable to be AArch64.
- These are static header checks only. They do not inspect dynamic dependencies, symbol versions, libc compatibility, FEX configuration, Wine build features, rootfs completeness or runtime interoperability.
- Wine version is deliberately not inferred from an ELF header.

## Preflight

- `WindowsLaunchRequest` carries the executable path, working directory, arguments and guest architecture.
- `ExecutionLayerStatus` describes discovered layer presence and identifiers.
- `validate_windows_launch` rejects incomplete requests and missing layers before a future launch adapter is invoked.

## Not implemented yet

This code does not mount or provision a root filesystem, invoke Wine/FEX, start a Windows process, create a Vulkan surface, or execute a Windows game. The next integration step is a platform-specific process adapter with explicit environment and lifecycle handling, followed by Android device testing. ABI header validation is necessary but not sufficient for a working Wine/FEX stack.
