# Runtime architecture

## Scope

Engine is a standalone runtime, not a game launcher. It owns lifecycle, execution and graphics backend boundaries, runtime configuration, package verification and Android platform integration. A frontend may call a stable API later, but launcher UI is outside this repository's scope.

## Execution model

A Windows game on Android ARM64 requires several distinct layers:

1. Android platform integration: app lifecycle, storage, process facilities, surfaces, input and audio.
2. An Android-compatible host ABI and filesystem layout for Wine and its Unix-side dependencies.
3. Wine: Windows API compatibility and PE executable loading.
4. CPU translation: FEXCore integrated into a compatible Wine WoW64/ARM64EC implementation.
5. Graphics: a Vulkan device and Android surface path, followed by DXVK for supported Direct3D workloads.

These layers must be validated together. Packaging their binaries does not create a functioning runtime.

## CPU translation decision

The target architecture is AArch64-native Wine with FEXCore integrated through Wine WoW64/ARM64EC. The standalone FEX Linux frontend is not the Android execution path. FEX's own FAQ distinguishes the Linux frontend from FEXCore as a library, and states that FEXCore alone requires an integrating host.

See [docs/ANDROID_WINE_FEX_INTEGRATION.md](ANDROID_WINE_FEX_INTEGRATION.md) for the binary roles, host ABI decision and acceptance gates.

## Android host ABI

An AArch64 ELF machine field does not establish compatibility with Android Bionic. Every Wine host executable and Unix-side dependency must be proven compatible with the selected host strategy:

- Bionic-native: built for Android with a compatible NDK/API and dynamic-linker arrangement; or
- isolated Linux userspace: explicitly provisioned and tested, with a defined Android process and graphics boundary.

The project must not mix glibc binaries into a Bionic process by assumption. The current package manifest records Android ARM64 as the target but does not yet fully describe or verify the host libc and dependency closure.

## Core boundaries

- `RuntimeEngine`: lifecycle orchestration only.
- `IBackend`: stable boundary for execution, graphics, audio and input implementations.
- `RuntimeConfig`: runtime-level configuration; per-game configuration remains a separate model.
- Platform adapters: Android-specific code isolated from the portable core.
- Package verifier: validates authenticated metadata, file integrity and declared binary roles before any execution layer consumes a package.

## Integration sequence

1. Keep the portable core and Android NDK build/tests green.
2. Select a mutually compatible Wine/FEX source pair, including Wine-side integration patches and licenses.
3. Prove the Android host ABI and complete dynamic dependency set.
4. Build and verify Wine AArch64 host plus FEX ARM64EC and WoW64 modules.
5. Implement the Android process/environment adapter and validate Wine startup and x86/x86-64 dispatch on a device.
6. Establish Vulkan device/surface integration, then add DXVK.
7. Add audio/input adapters and end-to-end game tests.

Do not claim game compatibility until an actual Windows application has been launched and exercised on target hardware.
