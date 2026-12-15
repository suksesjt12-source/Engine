# Third-party components

No third-party runtime binaries are vendored in the initial scaffold.

Planned integration targets (each retains its upstream license and notices):

- Wine — Windows API compatibility: https://www.winehq.org/
- FEX-Emu — x86/x86-64 Linux userspace translation on AArch64: https://github.com/FEX-Emu/FEX
- DXVK — Direct3D 9/10/11 over Vulkan: https://github.com/doitsujin/dxvk
- Vulkan headers/loader and Android platform interfaces — https://www.khronos.org/vulkan/

Before bundling any component, record the exact upstream repository, pinned revision, license, patches, build options, supported ABI and reproducible build instructions here.

## Signature verification

### Production dependency

- libsodium 1.0.22-RELEASE — https://github.com/jedisct1/libsodium
- Upstream release archive SHA-256: `adbdd8f16149e81ac6078a03aca6fc03b592b89ef7b5ed83841c086191be3349`.
- License: ISC; retain the upstream license and notices when distributing.
- Engine production verification uses libsodium's detached Ed25519 verification API. The trusted public key remains caller-provisioned and is never read from the package being verified.
- CI builds the same pinned release from its source archive for host and Android ARM64, then runs host package-signature tests and an Android ARM64 Ed25519 link/architecture smoke check.
- Android cross-compilation follows the upstream Android build scripts using Android NDK 27.2.12479018 and API 26.

### Test-only compatibility fixture

- TweetNaCl 20140427 — public-domain reference implementation; see `third_party/tweetnacl/LICENSE` and https://tweetnacl.cr.yp.to/.
- TweetNaCl is no longer linked into the production runtime library. Its signing implementation is compiled only into the host signature test to generate a deterministic RFC 8032 fixture.
- The vendored reference code has not been independently audited in this project and must not be treated as a production cryptographic dependency.
