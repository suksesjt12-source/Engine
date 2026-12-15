#include "engine/windows_game_runner.hpp"

#include <filesystem>

namespace engine {
namespace {

bool is_absolute_without_nul(const std::string& value) {
    return !value.empty() && value.front() == '/' &&
           value.find('\\0') == std::string::npos;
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
