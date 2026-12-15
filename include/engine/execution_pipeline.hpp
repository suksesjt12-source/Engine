#pragma once

#include "engine/backend.hpp"

#include <string>
#include <vector>

namespace engine {

enum class GuestArchitecture {
    X86,
    X86_64
};

struct WindowsLaunchRequest {
    std::string executable_path;
    std::string working_directory;
    std::vector<std::string> arguments;
    GuestArchitecture architecture{GuestArchitecture::X86_64};
};

struct ExecutionLayerStatus {
    bool userspace_available{false};
    bool wine_available{false};
    bool cpu_translator_available{false};
    std::string userspace_id;
    std::string wine_version;
    std::string translator_id;
};

struct ExecutionValidation {
    bool ready{false};
    std::vector<std::string> errors;
};

// Validates the inputs and required execution layers before any process is started.
// This is deliberately a preflight contract, not a Windows process launcher.
[[nodiscard]] ExecutionValidation validate_windows_launch(
    const WindowsLaunchRequest& request,
    const ExecutionLayerStatus& layers);

} // namespace engine
