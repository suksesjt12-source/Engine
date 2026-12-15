# Third-party components

No third-party runtime binaries are vendored in the initial scaffold.

Planned integration targets (each retains its upstream license and notices):

- Wine — Windows API compatibility: https://www.winehq.org/
- FEX-Emu — x86/x86-64 Linux userspace translation on AArch64: https://github.com/FEX-Emu/FEX
- DXVK — Direct3D 9/10/11 over Vulkan: https://github.com/doitsujin/dxvk
- Vulkan headers/loader and Android platform interfaces — https://www.khronos.org/vulkan/

Before bundling any component, record the exact upstream repository, pinned revision, license, patches, build options, supported ABI and reproducible build instructions here.


## Vendored signature verification

- TweetNaCl 20140427 — portable Ed25519 signature verification, sourced from the TweetNaCl reference implementation via the `sbp/tweetnacl-tools` mirror. The upstream TweetNaCl code is public-domain; see `third_party/tweetnacl/LICENSE` and https://tweetnacl.cr.yp.to/. The vendored implementation has not been independently audited in this project. Engine uses it for verification only; the test suite uses its signing function with a fixed test-only key.
