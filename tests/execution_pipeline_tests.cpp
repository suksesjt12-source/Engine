#include "engine/execution_pipeline.hpp"

#include <cassert>

int main() {
    engine::WindowsLaunchRequest request;
    request.executable_path = "/games/sample/game.exe";
    request.working_directory = "/games/sample";

    engine::ExecutionLayerStatus layers;
    auto missing = engine::validate_windows_launch(request, layers);
    assert(!missing.ready);
    assert(missing.errors.size() == 5);

    // Linux FEX frontend: requires a compatible Linux userspace.
    layers.userspace_available = true;
    layers.wine_available = true;
    layers.cpu_translator_available = true;
    layers.userspace_id = "x86_64-rootfs";
    layers.wine_version = "wine-test";
    layers.translator_id = "fex-linux-frontend";
    layers.translator_integration = engine::CpuTranslationIntegration::FexLinuxFrontend;
    auto linux_ready = engine::validate_windows_launch(request, layers);
    assert(linux_ready.ready);
    assert(linux_ready.errors.empty());

    // Android-oriented model: FEXCore is embedded in compatible Wine WoW64.
    layers.userspace_available = false;
    layers.userspace_id.clear();
    layers.translator_id = "fexcore-wine-wow64";
    layers.translator_integration = engine::CpuTranslationIntegration::FexCoreWineWow64;
    layers.wine_fex_integration_available = true;
    auto android_model_ready = engine::validate_windows_launch(request, layers);
    assert(android_model_ready.ready);
    assert(android_model_ready.errors.empty());

    layers.wine_fex_integration_available = false;
    auto missing_wine_hook = engine::validate_windows_launch(request, layers);
    assert(!missing_wine_hook.ready);
    assert(missing_wine_hook.errors.size() == 1);

    layers.wine_fex_integration_available = true;
    request.executable_path.clear();
    auto invalid_request = engine::validate_windows_launch(request, layers);
    assert(!invalid_request.ready);
    assert(invalid_request.errors.size() == 1);
    return 0;
}
