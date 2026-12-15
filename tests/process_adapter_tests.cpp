#include "engine/process_adapter.hpp"

#include <cassert>
#include <chrono>
#include <thread>

int main() {
    engine::PosixProcessAdapter adapter;

    engine::ProcessLaunchSpec invalid;
    invalid.executable_path = "relative/program";
    auto rejected = adapter.launch(invalid);
    assert(!rejected.started);
    assert(!rejected.error.empty());

    engine::ProcessLaunchSpec missing;
    missing.executable_path = "/definitely/not/a/real/engine-test-binary";
    auto missing_result = adapter.launch(missing);
    assert(!missing_result.started);
    assert(missing_result.error_code != 0);

    assert(!adapter.terminate(1, 15));
    assert(!adapter.poll(1).known);

    engine::ProcessLaunchSpec request;
    request.executable_path = "/bin/true";
    request.arguments = {"argument with spaces", "literal;not-a-shell-command"};
    request.environment = {"ENGINE_ADAPTER_TEST=enabled"};
    auto launched = adapter.launch(request);
    assert(launched.started);
    assert(launched.process_id > 0);

    engine::ProcessStatus status;
    for (int attempt = 0; attempt < 200; ++attempt) {
        status = adapter.poll(launched.process_id);
        if (status.known && !status.running) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    assert(status.known);
    assert(!status.running);
    assert(status.exit_code == 0);
    assert(status.terminating_signal == 0);
    return 0;
}
