#pragma once
#include <string>
#include <vector>
namespace engine {
struct RuntimeArtifactRecord { std::string component_id, role, relative_path, expected_sha256; };
struct RuntimeManifestVerification { bool valid{false}; std::string package_id; std::vector<RuntimeArtifactRecord> artifacts; std::vector<std::string> errors; };
[[nodiscard]] RuntimeManifestVerification verify_runtime_package_manifest(const std::string& manifest_path,const std::string& package_root);\n[[nodiscard]] RuntimeManifestVerification verify_runtime_package(const std::string& manifest_path,const std::string& package_root);
}
