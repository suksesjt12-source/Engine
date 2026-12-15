#include "engine/execution_environment.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>

namespace engine {
namespace {

bool is_directory(const std::string& path) {
    std::error_code error;
    return !path.empty() && std::filesystem::is_directory(path, error) && !error;
}

bool is_file(const std::string& path) {
    std::error_code error;
    return !path.empty() && std::filesystem::is_regular_file(path, error) && !error;
}

} // namespace

BinaryInspection inspect_elf_binary(const std::string& path) {
    BinaryInspection result;
    if (!is_file(path)) {
        result.error = "Binary path is not a regular file.";
        return result;
    }

    std::ifstream input(path, std::ios::binary);
    std::array<unsigned char, 20> header{};
    if (!input.read(reinterpret_cast<char*>(header.data()),
                    static_cast<std::streamsize>(header.size()))) {
        result.error = "File is too small or could not be read as an ELF header.";
        return result;
    }

    if (header[0] != 0x7f || header[1] != 'E' ||
        header[2] != 'L' || header[3] != 'F') {
        result.error = "File does not have an ELF signature.";
        return result;
    }
    if (header[5] != 1) {
        result.error = "Only little-endian ELF binaries are supported by this inspector.";
        return result;
    }

    const auto elf_class = header[4];
    const auto machine = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(header[18]) |
        (static_cast<std::uint16_t>(header[19]) << 8));

    if (elf_class == 1 && machine == 3) {
        result.architecture = BinaryArchitecture::X86;
    } else if (elf_class == 2 && machine == 62) {
        result.architecture = BinaryArchitecture::X86_64;
    } else if (elf_class == 2 && machine == 183) {
        result.architecture = BinaryArchitecture::AArch64;
    } else {
        result.error = "ELF class and machine combination is unsupported or inconsistent.";
        return result;
    }

    result.valid_elf = true;
    return result;
}

ExecutionLayerStatus discover_execution_layers(
    const ExecutionEnvironmentPaths& paths,
    BinaryArchitecture* wine_architecture,
    BinaryArchitecture* translator_architecture) {
    ExecutionLayerStatus status;
    status.userspace_available = is_directory(paths.rootfs_directory);
    status.wine_available = is_file(paths.wine_binary);
    status.cpu_translator_available = is_file(paths.translator_binary);

    const auto wine = inspect_elf_binary(paths.wine_binary);
    const auto translator = inspect_elf_binary(paths.translator_binary);

    if (wine_architecture != nullptr) {
        *wine_architecture = wine.valid_elf ? wine.architecture : BinaryArchitecture::Unknown;
    }
    if (translator_architecture != nullptr) {
        *translator_architecture = translator.valid_elf
            ? translator.architecture : BinaryArchitecture::Unknown;
    }

    if (status.userspace_available) status.userspace_id = paths.rootfs_directory;
    if (status.wine_available) {
        status.wine_version = wine.valid_elf ? "elf-present-unversioned" : "present-non-elf-or-invalid";
    }
    if (status.cpu_translator_available) {
        status.translator_id = paths.translator_binary;
    }
    return status;
}

AbiValidation validate_execution_abi(
    GuestArchitecture game_architecture,
    BinaryArchitecture wine_architecture,
    BinaryArchitecture translator_architecture,
    CpuTranslationIntegration integration) {
    AbiValidation result;

    if (integration == CpuTranslationIntegration::Unspecified) {
        result.error = "CPU translation integration model is not specified.";
        return result;
    }

    const auto expected_wine = integration == CpuTranslationIntegration::FexCoreWineWow64
        ? BinaryArchitecture::AArch64
        : (game_architecture == GuestArchitecture::X86
            ? BinaryArchitecture::X86 : BinaryArchitecture::X86_64);

    if (wine_architecture != expected_wine) {
        result.error = integration == CpuTranslationIntegration::FexCoreWineWow64
            ? "Wine must be an AArch64 host binary for embedded FEXCore WoW64."
            : "Wine guest binary architecture does not match the selected game architecture.";
        return result;
    }
    if (translator_architecture != BinaryArchitecture::AArch64) {
        result.error = "CPU translation component must be AArch64 for this ARM64 target.";
        return result;
    }

    result.compatible = true;
    return result;
}

} // namespace engine
