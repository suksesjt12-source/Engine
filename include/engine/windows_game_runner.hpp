#pragma once

#include "engine/execution_pipeline.hpp"
#include "engine/process_adapter.hpp"

#include <string>
#include <vector>

namespace engine {

struct WindowsGameLaunchResult {
    bool accepted{false};
    ExecutionValidation validation;
    ProcessLaunchResult process;
};

// Coordinates preflight and Wine process creation. It does not claim that
// Wine/FEX interoperability or the requested game has been validated.
class WindowsGameRunner final {
public:
    explicit WindowsGameRunner(IProcessAdapter& process_adapter);

    [[nodiscard]] WindowsGameLaunchResult launch(
        const WindowsLaunchRequest& request,
        const ExecutionLayerStatus& layers,
        const std::string& wine_host_path,
        const std::vector<std::string>& environment = {});

private:
    IProcessAdapter& process_adapter_;
};

} // namespace engine
