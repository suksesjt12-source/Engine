#include "engine/runtime_package_manifest.hpp"
extern "C" {
#include "tweetnacl.h"
}
#include <algorithm>
#include <array>
#include <fstream>
#include <string>
#include <vector>
namespace {
constexpr size_t kMaxManifestBytes = 4U * 1024U * 1024U;
constexpr size_t kMaxSignatureFileBytes = 256U;

bool read_file_limited(const std::string& path, size_t limit, std::string& output) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return false;
    std::array<char, 4096> buffer{};
    while (input) {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const auto count = input.gcount();
        if (count > 0) {
            const auto bytes = static_cast<size_t>(count);
            if (bytes > limit - output.size()) return false;
            output.append(buffer.data(), bytes);
        }
    }
    return !input.bad();
}

bool decode_hex(const std::string& input, unsigned char* output, size_t output_size) {
    if (input.size() != output_size * 2) return false;
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < output_size; ++i) {
        const int hi = nibble(input[i * 2]), lo = nibble(input[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        output[i] = static_cast<unsigned char>((hi << 4) | lo);
    }
    return true;
}

void add_error(engine::RuntimeManifestVerification& result, const std::string& message) {
    result.valid = false;
    result.errors.push_back(message);
}
}

engine::RuntimeManifestVerification engine::verify_signed_runtime_package(
    const std::string& manifest_path, const std::string& package_root,
    const std::string& signature_path, const std::string& trusted_public_key_hex) {
    RuntimeManifestVerification result;
    std::array<unsigned char, crypto_sign_PUBLICKEYBYTES> public_key{};
    if (!decode_hex(trusted_public_key_hex, public_key.data(), public_key.size())) {
        add_error(result, "Trusted Ed25519 public key must be exactly 64 hexadecimal characters.");
        return result;
    }

    std::string manifest;
    if (!read_file_limited(manifest_path, kMaxManifestBytes, manifest)) {
        add_error(result, "Cannot read signed manifest or it exceeds the 4 MiB limit.");
        return result;
    }

    std::string signature_text;
    if (!read_file_limited(signature_path, kMaxSignatureFileBytes, signature_text)) {
        add_error(result, "Cannot read detached signature or it exceeds the 256-byte limit.");
        return result;
    }
    while (!signature_text.empty() && (signature_text.back() == '\n' ||
           signature_text.back() == '\r' || signature_text.back() == ' ' ||
           signature_text.back() == '\t')) signature_text.pop_back();

    std::array<unsigned char, crypto_sign_BYTES> signature{};
    if (!decode_hex(signature_text, signature.data(), signature.size())) {
        add_error(result, "Detached signature must be exactly 128 hexadecimal characters.");
        return result;
    }

    std::vector<unsigned char> signed_message(signature.size() + manifest.size());
    std::copy(signature.begin(), signature.end(), signed_message.begin());
    std::copy(manifest.begin(), manifest.end(), signed_message.begin() + signature.size());
    std::vector<unsigned char> verified_message(manifest.size() + crypto_sign_BYTES);
    unsigned long long verified_size = 0;
    if (crypto_sign_open(verified_message.data(), &verified_size, signed_message.data(),
            static_cast<unsigned long long>(signed_message.size()), public_key.data()) != 0 ||
        verified_size != manifest.size() ||
        !std::equal(manifest.begin(), manifest.end(), verified_message.begin())) {
        add_error(result, "Ed25519 signature verification failed.");
        return result;
    }

    // Parse and verify the exact byte sequence whose signature was checked.
    return verify_runtime_package_content(manifest, package_root);
}
