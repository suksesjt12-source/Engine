# Runtime architecture

## Scope

Engine is the runtime, not a game launcher. It owns lifecycle, backend selection, configuration, resource boundaries and platform integration. A separate frontend may call a stable API later, but is not part of this repository's initial scope.

## Execution model

A Windows game requires several distinct layers:

1. Android platform adapter supplies filesystem access, process facilities, surfaces, input and audio.
2. A compatible Linux userspace and Windows compatibility layer provide the environment expected by Wine.
3. Wine implements Windows API compatibility.
4. CPU translation is supplied by a translator compatible with the selected userspace and ABI. FEX translates Linux x86/x86-64 programs to AArch64; it does not independently load Windows PE executables.
5. Graphics translation such as DXVK maps supported Direct3D interfaces to Vulkan. A usable Vulkan driver and Android surface integration are also required.

These layers must be validated together. Merely packaging their binaries does not create a functioning runtime.

## Core boundaries

- `RuntimeEngine`: lifecycle orchestration only.
- `IBackend`: stable boundary for execution, graphics, audio and input implementations.
- `RuntimeConfig`: runtime-level configuration; per-game configuration will be a separate model.
- Platform adapters: Android-specific code isolated from the portable core.

## Integration sequence

1. Build and test the portable core.
2. Add Android NDK build and Android platform adapter.
3. Establish a supported Linux userspace/rootfs strategy.
4. Integrate and validate Wine.
5. Integrate a compatible CPU translation path.
6. Integrate Vulkan device/surface handling, then DXVK.
7. Add audio/input and end-to-end game tests.

Do not claim game compatibility until an actual Windows application has been launched and exercised on target hardware.
