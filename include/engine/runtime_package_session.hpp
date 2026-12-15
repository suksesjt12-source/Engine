#pragma once

#include "engine/execution_pipeline.hpp"
#include "engine/runtime_package_manifest.hpp"

#include <string>
#include <vector>

namespace engine {

struct RuntimePackageLaunchContext {
    bool ready{false};
    std::string package_id;
    std::string wine_host_path;
    ExecutionLayerStatus layers;
    std::vector<std::string> errors;
};

// Loads only a detached-signature-verified package. The trusted key must
// come from outside the package (for example, the application's trust store).
[[nodiscard]] RuntimePackageLaunchContext load_signed_runtime_package_for_launch(
    const std::string& manifest_path,
    const std::string& package_root,
    const std::string& signature_path,
    const std::string& trusted_public_key_hex);

} // namespace engine
