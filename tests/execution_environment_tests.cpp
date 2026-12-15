#include "engine/execution_environment.hpp"

#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>

namespace {
void write_elf(const std::filesystem::path& path, unsigned char elf_class,
               unsigned char machine_low, unsigned char machine_high) {
    std::array<unsigned char, 20> header{};
    header[0] = 0x7f; header[1] = 'E'; header[2] = 'L'; header[3] = 'F';
    header[4] = elf_class; header[5] = 1;
    header[18] = machine_low; header[19] = machine_high;
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(header.data()),
               static_cast<std::streamsize>(header.size()));
}
}

int main() {
    const auto base = std::filesystem::temp_directory_path() / "engine-runtime-discovery-test";
    std::error_code error;
    std::filesystem::remove_all(base, error);
    std::filesystem::create_directories(base / "rootfs", error);
    assert(!error);

    const auto wine = base / "rootfs" / "wine";
    const auto translator = base / "translator";
    write_elf(wine, 2, 62, 0);       // ELF64, EM_X86_64
    write_elf(translator, 2, 183, 0); // ELF64, EM_AARCH64

    engine::ExecutionEnvironmentPaths paths{
        (base / "rootfs").string(), wine.string(), translator.string()
    };
    engine::BinaryArchitecture wine_arch = engine::BinaryArchitecture::Unknown;
    engine::BinaryArchitecture translator_arch = engine::BinaryArchitecture::Unknown;
    auto found = engine::discover_execution_layers(paths, &wine_arch, &translator_arch);
    assert(found.userspace_available);
    assert(found.wine_available);
    assert(found.cpu_translator_available);
    assert(found.wine_version == "elf-present-unversioned");
    assert(wine_arch == engine::BinaryArchitecture::X86_64);
    assert(translator_arch == engine::BinaryArchitecture::AArch64);

    auto compatible = engine::validate_execution_abi(
        engine::GuestArchitecture::X86_64, wine_arch, translator_arch,\n        engine::CpuTranslationIntegration::FexLinuxFrontend);
    assert(compatible.compatible);
    auto wrong_game = engine::validate_execution_abi(
        engine::GuestArchitecture::X86, wine_arch, translator_arch,\n        engine::CpuTranslationIntegration::FexLinuxFrontend);
    assert(!wrong_game.compatible);
    auto wrong_translator = engine::validate_execution_abi(
        engine::GuestArchitecture::X86_64, wine_arch, engine::BinaryArchitecture::X86_64,\n        engine::CpuTranslationIntegration::FexLinuxFrontend);
    assert(!wrong_translator.compatible);

    // Embedded FEXCore/WoW64 uses native AArch64 Wine plus AArch64 FEXCore,
    // while the selected Windows game may still be x86-64.
    auto embedded_compatible = engine::validate_execution_abi(
        engine::GuestArchitecture::X86_64, engine::BinaryArchitecture::AArch64,
        engine::BinaryArchitecture::AArch64,
        engine::CpuTranslationIntegration::FexCoreWineWow64);
    assert(embedded_compatible.compatible);
    auto embedded_wrong_wine = engine::validate_execution_abi(
        engine::GuestArchitecture::X86_64, engine::BinaryArchitecture::X86_64,
        engine::BinaryArchitecture::AArch64,
        engine::CpuTranslationIntegration::FexCoreWineWow64);
    assert(!embedded_wrong_wine.compatible);

    paths.translator_binary = (base / "missing-translator").string();
    auto partial = engine::discover_execution_layers(paths);
    assert(partial.userspace_available);
    assert(partial.wine_available);
    assert(!partial.cpu_translator_available);

    std::filesystem::remove_all(base, error);
    return 0;
}
