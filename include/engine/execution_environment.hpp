#pragma once

#include "engine/execution_pipeline.hpp"

#include <string>

namespace engine {

struct ExecutionEnvironmentPaths {
    std::string rootfs_directory;
    std::string wine_binary;
    std::string translator_binary;
};

// ELF architecture is inspected from file headers only; binaries are never executed.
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

// Discovers files on disk and inspects ELF machine/class metadata only.
[[nodiscard]] ExecutionLayerStatus discover_execution_layers(
    const ExecutionEnvironmentPaths& paths,
    BinaryArchitecture* wine_architecture = nullptr,
    BinaryArchitecture* translator_architecture = nullptr);

struct AbiValidation {
    bool compatible{false};
    std::string error;
};

// Linux frontend: Wine guest binary matches the game architecture.
// Embedded FEXCore/WoW64: Wine itself is an AArch64 host binary.
// In both modes, the translation component must be AArch64.
[[nodiscard]] AbiValidation validate_execution_abi(
    GuestArchitecture game_architecture,
    BinaryArchitecture wine_architecture,
    BinaryArchitecture translator_architecture,
    CpuTranslationIntegration integration);

} // namespace engine
