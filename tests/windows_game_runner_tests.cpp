#include "engine/windows_game_runner.hpp"

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

class FakeProcessAdapter final : public engine::IProcessAdapter {
public:
    engine::ProcessLaunchSpec last_spec;
    bool should_start{true};
    engine::ProcessStatus status{true, true, -1, 0};
    bool terminated{false};

    engine::ProcessLaunchResult launch(const engine::ProcessLaunchSpec& spec) override {
        last_spec = spec;
        return {should_start, should_start ? 4242 : -1,
                should_start ? 0 : 2, should_start ? "" : "fake launch failure"};
    }
    engine::ProcessStatus poll(std::int64_t) override { return status; }
    bool terminate(std::int64_t, int) override { terminated = true; return true; }
};

int main() {
    const auto root = std::filesystem::temp_directory_path() / "engine-runner-tests";
    std::filesystem::create_directories(root);
    const auto wine = root / "wine";
    const auto game = root / "game.exe";
    for (const auto& path : {wine, game}) {
        std::FILE* file = std::fopen(path.string().c_str(), "wb");
        assert(file != nullptr);
        std::fputs("test", file);
        std::fclose(file);
    }

    FakeProcessAdapter process;
    engine::WindowsGameRunner runner(process);
    engine::WindowsLaunchRequest request;
    request.executable_path = game.string();
    request.working_directory = root.string();
    request.arguments = {"--test", "argument with spaces"};

    engine::ExecutionLayerStatus layers;
    layers.wine_available = true;
    layers.cpu_translator_available = true;
    layers.wine_fex_integration_available = true;
    layers.translator_integration = engine::CpuTranslationIntegration::FexCoreWineWow64;
    layers.wine_version = "test-wine";
    layers.translator_id = "test-fexcore";

    auto launched = runner.launch(request, layers, wine.string(), {"WINEDEBUG=-all"});
    assert(launched.accepted);
    assert(launched.validation.ready);
    assert(process.last_spec.executable_path == wine.string());
    assert(process.last_spec.working_directory == root.string());
    assert(process.last_spec.arguments.size() == 3);
    assert(process.last_spec.arguments[0] == game.string());
    assert(process.last_spec.arguments[1] == "--test");
    assert(process.last_spec.arguments[2] == "argument with spaces");

    engine::WindowsGameSession session(process);
    auto session_launch = session.launch(request, layers, wine.string());
    assert(session_launch.accepted);
    assert(session.state() == engine::WindowsGameSessionState::Running);
    assert(session.process_id() == 4242);
    assert(session.terminate() && process.terminated);
    process.status = {true, false, 0, 0};
    const auto completed = session.refresh();
    assert(completed.known && !completed.running && completed.exit_code == 0);
    assert(session.state() == engine::WindowsGameSessionState::Exited);
    assert(session.process_id() == -1);

    process.should_start = false;
    auto failed = runner.launch(request, layers, wine.string());
    assert(!failed.accepted);
    assert(!failed.validation.errors.empty());

    request.executable_path = (root / "missing.exe").string();
    auto rejected = runner.launch(request, layers, wine.string());
    assert(!rejected.accepted);
    assert(!rejected.validation.ready);

    std::filesystem::remove_all(root);
    return 0;
}
