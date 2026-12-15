#pragma once

#include "engine/execution_pipeline.hpp"

#include <string>

namespace engine {

struct ExecutionEnvironmentPaths {
    std::string rootfs_directory;
    std::string wine_binary;
    std::string translator_binary;
};

// Discovers files on disk only. It does not execute or trust third-party binaries.
[[nodiscard]] ExecutionLayerStatus discover_execution_layers(
    const ExecutionEnvironmentPaths& paths);

} // namespace engine
