#pragma once

#include "engine/backend.hpp"

#include <string>
#include <vector>

namespace engine {

enum class GuestArchitecture {
    X86,
    X86_64
};

// FEX Linux frontend and FEXCore-in-Wine are distinct integration models.
enum class CpuTranslationIntegration {
    Unspecified,
    FexLinuxFrontend,
    FexCoreWineWow64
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
    bool wine_fex_integration_available{false};
    CpuTranslationIntegration translator_integration{CpuTranslationIntegration::Unspecified};
    std::string userspace_id;
    std::string wine_version;
    std::string translator_id;
};

struct ExecutionValidation {
    bool ready{false};
    std::vector<std::string> errors;
};

// Preflight contract only; this does not launch a Windows process.
[[nodiscard]] ExecutionValidation validate_windows_launch(
    const WindowsLaunchRequest& request,
    const ExecutionLayerStatus& layers);

} // namespace engine
