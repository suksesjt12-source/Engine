#include "engine/windows_game_runner.hpp"

#include <filesystem>

namespace engine {
namespace {

bool is_absolute_without_nul(const std::string& value) {
    return !value.empty() && value.front() == '/' &&
           value.find('\0') == std::string::npos;
}

bool is_regular_file(const std::string& path) {
    std::error_code error;
    return std::filesystem::is_regular_file(path, error) && !error;
}

bool is_directory(const std::string& path) {
    std::error_code error;
    return std::filesystem::is_directory(path, error) && !error;
}

} // namespace

WindowsGameRunner::WindowsGameRunner(IProcessAdapter& process_adapter)
    : process_adapter_(process_adapter) {}

WindowsGameLaunchResult WindowsGameRunner::launch(
    const WindowsLaunchRequest& request,
    const ExecutionLayerStatus& layers,
    const std::string& wine_host_path,
    const std::vector<std::string>& environment) {
    WindowsGameLaunchResult result;
    result.validation = validate_windows_launch(request, layers);

    if (!is_absolute_without_nul(wine_host_path) ||
        !is_regular_file(wine_host_path)) {
        result.validation.errors.emplace_back(
            "Wine host path must identify an existing absolute regular file.");
    }
    if (!is_absolute_without_nul(request.executable_path) ||
        !is_regular_file(request.executable_path)) {
        result.validation.errors.emplace_back(
            "Windows game path must identify an existing absolute regular file.");
    }
    if (!is_absolute_without_nul(request.working_directory) ||
        !is_directory(request.working_directory)) {
        result.validation.errors.emplace_back(
            "Game working directory must identify an existing absolute directory.");
    }

    result.validation.ready = result.validation.errors.empty();
    if (!result.validation.ready) {
        return result;
    }

    ProcessLaunchSpec spec;
    spec.executable_path = wine_host_path;
    spec.working_directory = request.working_directory;
    spec.environment = environment;
    spec.arguments.reserve(request.arguments.size() + 1);
    spec.arguments.push_back(request.executable_path);
    spec.arguments.insert(spec.arguments.end(),
                          request.arguments.begin(), request.arguments.end());

    result.process = process_adapter_.launch(spec);
    result.accepted = result.process.started;
    if (!result.accepted) {
        result.validation.errors.emplace_back(
            result.process.error.empty() ? "Wine process creation failed."
                                         : result.process.error);
    }
    return result;
}

} // namespace engine

namespace engine {
WindowsGameSession::WindowsGameSession(IProcessAdapter& adapter) : process_adapter_(adapter) {}
WindowsGameLaunchResult WindowsGameSession::launch(
    const WindowsLaunchRequest& request, const ExecutionLayerStatus& layers,
    const std::string& wine_host_path, const std::vector<std::string>& environment) {
    WindowsGameLaunchResult result;
    if (state_ == WindowsGameSessionState::Running) {
        result.validation.errors.emplace_back("This session already owns a running game process.");
        return result;
    }
    WindowsGameRunner runner(process_adapter_);
    result = runner.launch(request, layers, wine_host_path, environment);
    if (!result.accepted) {
        state_ = WindowsGameSessionState::Failed;
        process_id_ = -1;
        last_status_ = {};
        return result;
    }
    process_id_ = result.process.process_id;
    last_status_ = {true, true, -1, 0};
    state_ = WindowsGameSessionState::Running;
    return result;
}
ProcessStatus WindowsGameSession::refresh() {
    if (state_ != WindowsGameSessionState::Running || process_id_ <= 0) return last_status_;
    const auto status = process_adapter_.poll(process_id_);
    if (!status.known) return status;
    last_status_ = status;
    if (!status.running) { state_ = WindowsGameSessionState::Exited; process_id_ = -1; }
    return status;
}
bool WindowsGameSession::terminate(int signal_number) {
    return state_ == WindowsGameSessionState::Running && process_id_ > 0 &&
           process_adapter_.terminate(process_id_, signal_number);
}
WindowsGameSessionState WindowsGameSession::state() const noexcept { return state_; }
std::int64_t WindowsGameSession::process_id() const noexcept { return process_id_; }
} // namespace engine
