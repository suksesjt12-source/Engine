#pragma once

#include "engine/execution_pipeline.hpp"

#include <string>
#include <vector>

namespace engine {

struct ExecutionEnvironmentPaths {
    std::string rootfs_directory;
    std::string wine_binary;
    std::string translator_binary;
};

enum class BinaryArchitecture {
    Unknown,
    X86,
    X86_64,
    AArch64
};

struct BinaryInspection {
    bool valid_elf{false};
    BinaryArchitecture architecture{BinaryArchitecture::Unknown};
    std::string error;
};

[[nodiscard]] BinaryInspection inspect_elf_binary(const std::string& path);

// A static ELF preflight only. Passing this screen does not prove that every
// dependency exists on the device or that the binary can be executed.
struct AndroidBionicElfInspection {
    bool valid_elf{false};
    bool passes_android_bionic_screen{false};
    std::string interpreter_path;
    std::string soname;
    std::vector<std::string> needed_libraries;
    std::string error;
};

[[nodiscard]] AndroidBionicElfInspection inspect_android_bionic_elf(
    const std::string& path);

// Discovers files on disk and inspects ELF machine/class metadata only.
[[nodiscard]] ExecutionLayerStatus discover_execution_layers(
    const ExecutionEnvironmentPaths& paths,
    BinaryArchitecture* wine_architecture = nullptr,
    BinaryArchitecture* translator_architecture = nullptr);

struct AbiValidation {
    bool compatible{false};
    std::string error;
};

[[nodiscard]] AbiValidation validate_execution_abi(
    GuestArchitecture game_architecture,
    BinaryArchitecture wine_architecture,
    BinaryArchitecture translator_architecture,
    CpuTranslationIntegration integration);

} // namespace engine
