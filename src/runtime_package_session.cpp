#include "engine/runtime_package_session.hpp"

#include <filesystem>

namespace engine {

RuntimePackageLaunchContext load_signed_runtime_package_for_launch(
    const std::string& manifest_path,
    const std::string& package_root,
    const std::string& signature_path,
    const std::string& trusted_public_key_hex) {
    RuntimePackageLaunchContext result;
    const auto verified = verify_signed_runtime_package(
        manifest_path, package_root, signature_path, trusted_public_key_hex);
    if (!verified.valid) {
        result.errors = verified.errors;
        if (result.errors.empty()) result.errors.emplace_back("Runtime package verification failed.");
        return result;
    }

    const RuntimeArtifactRecord* wine_host = nullptr;
    for (const auto& artifact : verified.artifacts) {
        if (artifact.role == "wine-host") {
            if (wine_host != nullptr) {
                result.errors.emplace_back("Runtime package contains multiple Wine host artifacts.");
                return result;
            }
            wine_host = &artifact;
        }
    }
    if (wine_host == nullptr) {
        result.errors.emplace_back("Verified package does not contain a Wine host artifact.");
        return result;
    }

    std::error_code error;
    const auto root = std::filesystem::canonical(package_root, error);
    if (error) {
        result.errors.emplace_back("Cannot resolve verified runtime package root.");
        return result;
    }
    const auto host = std::filesystem::canonical(root / wine_host->relative_path, error);
    if (error || !std::filesystem::is_regular_file(host, error) || error) {
        result.errors.emplace_back("Verified Wine host artifact is no longer available.");
        return result;
    }

    result.package_id = verified.package_id;
    result.wine_host_path = host.string();
    result.layers.wine_available = true;
    result.layers.cpu_translator_available = true;
    result.layers.wine_fex_integration_available = true;
    result.layers.translator_integration = CpuTranslationIntegration::FexCoreWineWow64;
    result.layers.wine_version = "verified-package:" + verified.package_id;
    result.layers.translator_id = "manifest-declared-fexcore-wow64-arm64ec";
    result.ready = true;
    return result;
}

} // namespace engine
