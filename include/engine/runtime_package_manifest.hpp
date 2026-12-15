#pragma once
#include <string>
#include <vector>
namespace engine {
struct RuntimeArtifactRecord { std::string component_id, role, relative_path, expected_sha256; };
struct RuntimeManifestVerification { bool valid{false}; std::string package_id; std::vector<RuntimeArtifactRecord> artifacts; std::vector<std::string> errors; };
[[nodiscard]] RuntimeManifestVerification verify_runtime_package_manifest(const std::string& manifest_path,const std::string& package_root);
[[nodiscard]] RuntimeManifestVerification verify_runtime_package_manifest_content(const std::string& manifest_content,const std::string& package_root);
[[nodiscard]] RuntimeManifestVerification verify_runtime_package_content(const std::string& manifest_content,const std::string& package_root);
[[nodiscard]] RuntimeManifestVerification verify_runtime_package(const std::string& manifest_path,const std::string& package_root);
// The detached signature covers the exact manifest bytes. The public key must
// be provisioned independently by the caller; never trust a key from the package.
[[nodiscard]] RuntimeManifestVerification verify_signed_runtime_package(
    const std::string& manifest_path, const std::string& package_root,
    const std::string& signature_path, const std::string& trusted_public_key_hex);
}
