#include "engine/execution_pipeline.hpp"

#include <cassert>

int main() {
    engine::WindowsLaunchRequest request;
    request.executable_path = "/games/sample/game.exe";
    request.working_directory = "/games/sample";

    engine::ExecutionLayerStatus layers;
    auto missing = engine::validate_windows_launch(request, layers);
    assert(!missing.ready);
    assert(missing.errors.size() == 6);

    layers.userspace_available = true;
    layers.wine_available = true;
    layers.cpu_translator_available = true;
    layers.userspace_id = "arm64-rootfs";
    layers.wine_version = "wine-test";
    layers.translator_id = "fex-adapter";
    auto ready = engine::validate_windows_launch(request, layers);
    assert(ready.ready);
    assert(ready.errors.empty());

    request.executable_path.clear();
    auto invalid_request = engine::validate_windows_launch(request, layers);
    assert(!invalid_request.ready);
    assert(invalid_request.errors.size() == 1);
    return 0;
}
