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
enum class WindowsGameSessionState { Idle, Running, Exited, Failed };

// Owns and monitors one launched Wine host process.
class WindowsGameSession final {
public:
    explicit WindowsGameSession(IProcessAdapter& process_adapter);
    [[nodiscard]] WindowsGameLaunchResult launch(
        const WindowsLaunchRequest& request, const ExecutionLayerStatus& layers,
        const std::string& wine_host_path,
        const std::vector<std::string>& environment = {});
    [[nodiscard]] ProcessStatus refresh();
    [[nodiscard]] bool terminate(int signal_number = 15);
    [[nodiscard]] WindowsGameSessionState state() const noexcept;
    [[nodiscard]] std::int64_t process_id() const noexcept;
private:
    IProcessAdapter& process_adapter_;
    WindowsGameSessionState state_{WindowsGameSessionState::Idle};
    std::int64_t process_id_{-1};
    ProcessStatus last_status_;
};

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
