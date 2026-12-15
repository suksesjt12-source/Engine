# Third-party components

No third-party runtime binaries are vendored in the initial scaffold.

Planned integration targets (each retains its upstream license and notices):

- Wine — Windows API compatibility: https://www.winehq.org/
- FEX-Emu — x86/x86-64 Linux userspace translation on AArch64: https://github.com/FEX-Emu/FEX
- DXVK — Direct3D 9/10/11 over Vulkan: https://github.com/doitsujin/dxvk
- Vulkan headers/loader and Android platform interfaces — https://www.khronos.org/vulkan/

Before bundling any component, record the exact upstream repository, pinned revision, license, patches, build options, supported ABI and reproducible build instructions here.
