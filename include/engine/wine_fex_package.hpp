#pragma once

#include <string>
#include <vector>

namespace engine {

struct WineFexPackagePaths {
    std::string wine_host_binary;
    std::string fex_arm64ec_dll;
    std::string fex_wow64_dll;
    std::string wine_build_id;
    std::string fex_build_id;
};

enum class PeMachine {
    Unknown,
    Arm64,
    Arm64Ec
};

struct PeInspection {
    bool valid_pe{false};
    PeMachine machine{PeMachine::Unknown};
    std::string error;
};

struct PackageVerification {
    bool valid{false};
    std::vector<std::string> errors;
};

// Static file-format checks only. This does not prove runtime compatibility,
// validate signatures/hashes, or execute any package component.
[[nodiscard]] PeInspection inspect_pe_binary(const std::string& path);
[[nodiscard]] PackageVerification verify_wine_fex_package(
    const WineFexPackagePaths& paths);

} // namespace engine
