# Third-party components

No third-party runtime binaries are vendored in the initial scaffold.

Planned integration targets (each retains its upstream license and notices):

- Wine — Windows API compatibility: https://www.winehq.org/
- FEX-Emu — x86/x86-64 Linux userspace translation on AArch64: https://github.com/FEX-Emu/FEX
- DXVK — Direct3D 9/10/11 over Vulkan: https://github.com/doitsujin/dxvk
- Vulkan headers/loader and Android platform interfaces — https://www.khronos.org/vulkan/

Before bundling any component, record the exact upstream repository, pinned revision, license, patches, build options, supported ABI and reproducible build instructions here.

## Signature verification

### Current implementation

- TweetNaCl 20140427 — portable Ed25519 verification, sourced from the TweetNaCl reference implementation via the `sbp/tweetnacl-tools` mirror. The upstream code is public-domain; see `third_party/tweetnacl/LICENSE` and https://tweetnacl.cr.yp.to/.
- This vendored implementation has not been independently audited in this project. Engine currently uses it for signature verification; tests use its signing function with a fixed test-only key.

### Candidate replacement validation

- libsodium 1.0.22-RELEASE — https://github.com/jedisct1/libsodium
- Upstream release archive SHA-256: `adbdd8f16149e81ac6078a03aca6fc03b592b89ef7b5ed83841c086191be3349`.
- License: ISC; retain upstream LICENSE when distributing.
- CI builds the upstream Android ARM64 static library and links RFC 8032 Ed25519 positive/negative vectors against it.
- This is an isolated compatibility/build validation only. Production Engine verification still uses TweetNaCl until the libsodium path is integrated and the full host + Android test matrix passes.
- Android build procedure follows upstream `dist-build/android-armv8-a.sh` using Android NDK 27.2.12479018 and API 26.
