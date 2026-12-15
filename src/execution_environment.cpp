#include "engine/execution_environment.hpp"

#include <filesystem>

namespace engine {
namespace {

bool is_directory(const std::string& path) {
    std::error_code error;
    return !path.empty() && std::filesystem::is_directory(path, error) && !error;
}

bool is_file(const std::string& path) {
    std::error_code error;
    return !path.empty() && std::filesystem::is_regular_file(path, error) && !error;
}

} // namespace

ExecutionLayerStatus discover_execution_layers(
    const ExecutionEnvironmentPaths& paths) {
    ExecutionLayerStatus status;

    status.userspace_available = is_directory(paths.rootfs_directory);
    status.wine_available = is_file(paths.wine_binary);
    status.cpu_translator_available = is_file(paths.translator_binary);

    if (status.userspace_available) {
        status.userspace_id = paths.rootfs_directory;
    }
    if (status.wine_available) {
        // Binary presence is not a version or ABI compatibility check.
        status.wine_version = "present-unverified";
    }
    if (status.cpu_translator_available) {
        status.translator_id = paths.translator_binary;
    }
    return status;
}

} // namespace engine
