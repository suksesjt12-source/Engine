#include "engine/execution_environment.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>

int main() {
    const auto base = std::filesystem::temp_directory_path() / "engine-runtime-discovery-test";
    std::error_code error;
    std::filesystem::remove_all(base, error);
    std::filesystem::create_directories(base / "rootfs", error);
    assert(!error);

    const auto wine = base / "rootfs" / "wine";
    const auto translator = base / "translator";
    { std::ofstream file(wine); file << "placeholder"; }
    { std::ofstream file(translator); file << "placeholder"; }

    engine::ExecutionEnvironmentPaths paths{
        (base / "rootfs").string(), wine.string(), translator.string()
    };
    auto found = engine::discover_execution_layers(paths);
    assert(found.userspace_available);
    assert(found.wine_available);
    assert(found.cpu_translator_available);
    assert(found.wine_version == "present-unverified");

    paths.translator_binary = (base / "missing-translator").string();
    auto partial = engine::discover_execution_layers(paths);
    assert(partial.userspace_available);
    assert(partial.wine_available);
    assert(!partial.cpu_translator_available);

    std::filesystem::remove_all(base, error);
    return 0;
}
