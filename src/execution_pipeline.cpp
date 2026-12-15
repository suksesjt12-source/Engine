#include "engine/execution_pipeline.hpp"

namespace engine {

ExecutionValidation validate_windows_launch(
    const WindowsLaunchRequest& request,
    const ExecutionLayerStatus& layers) {
    ExecutionValidation result;

    if (request.executable_path.empty()) {
        result.errors.emplace_back("Windows executable path is empty.");
    }
    if (request.working_directory.empty()) {
        result.errors.emplace_back("Working directory is empty.");
    }
    if (!layers.userspace_available) {
        result.errors.emplace_back("A compatible Linux userspace is not available.");
    }
    if (!layers.wine_available) {
        result.errors.emplace_back("Wine is not available.");
    }
    if (!layers.cpu_translator_available) {
        result.errors.emplace_back("A compatible CPU translation backend is not available.");
    }
    if (layers.userspace_id.empty()) {
        result.errors.emplace_back("Linux userspace identity is missing.");
    }
    if (layers.wine_version.empty()) {
        result.errors.emplace_back("Wine version is not identified.");
    }
    if (layers.translator_id.empty()) {
        result.errors.emplace_back("CPU translator identity is missing.");
    }

    result.ready = result.errors.empty();
    return result;
}

} // namespace engine
