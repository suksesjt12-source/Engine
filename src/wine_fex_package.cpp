#include "engine/wine_fex_package.hpp"
#include "engine/execution_environment.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>

namespace engine {
namespace {

bool is_regular_file(const std::string& path) {
    std::error_code error;
    return !path.empty() && std::filesystem::is_regular_file(path, error) && !error;
}

std::uint16_t read_u16(const unsigned char* p) {
    return static_cast<std::uint16_t>(p[0]) |
           static_cast<std::uint16_t>(static_cast<std::uint16_t>(p[1]) << 8);
}

std::uint32_t read_u32(const unsigned char* p) {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

} // namespace

PeInspection inspect_pe_binary(const std::string& path) {
    PeInspection result;
    if (!is_regular_file(path)) {
        result.error = "PE path is not a regular file.";
        return result;
    }

    std::ifstream input(path, std::ios::binary);
    std::array<unsigned char, 64> dos{};
    if (!input.read(reinterpret_cast<char*>(dos.data()),
                    static_cast<std::streamsize>(dos.size()))) {
        result.error = "File is too small for a DOS/PE header.";
        return result;
    }
    if (dos[0] != 'M' || dos[1] != 'Z') {
        result.error = "Missing DOS MZ signature.";
        return result;
    }

    const auto pe_offset = read_u32(dos.data() + 0x3c);
    if (pe_offset > static_cast<std::uint32_t>(
            std::numeric_limits<std::streamoff>::max() - 6)) {
        result.error = "PE header offset is out of range.";
        return result;
    }
    input.seekg(static_cast<std::streamoff>(pe_offset), std::ios::beg);
    std::array<unsigned char, 6> pe{};
    if (!input.read(reinterpret_cast<char*>(pe.data()),
                    static_cast<std::streamsize>(pe.size()))) {
        result.error = "PE header is truncated.";
        return result;
    }
    if (pe[0] != 'P' || pe[1] != 'E' || pe[2] != 0 || pe[3] != 0) {
        result.error = "Missing PE signature.";
        return result;
    }

    switch (read_u16(pe.data() + 4)) {
    case 0xAA64: result.machine = PeMachine::Arm64; break;
    case 0xA641: result.machine = PeMachine::Arm64Ec; break;
    default:
        result.error = "PE machine type is not ARM64 or ARM64EC.";
        return result;
    }
    result.valid_pe = true;
    return result;
}

PackageVerification verify_wine_fex_package(const WineFexPackagePaths& paths) {
    PackageVerification result;

    if (paths.wine_build_id.empty()) {
        result.errors.emplace_back("Wine build ID is missing.");
    }
    if (paths.fex_build_id.empty()) {
        result.errors.emplace_back("FEX build ID is missing.");
    }

    const auto wine = inspect_elf_binary(paths.wine_host_binary);
    if (!wine.valid_elf || wine.architecture != BinaryArchitecture::AArch64) {
        result.errors.emplace_back(
            "Wine host executable must be a valid AArch64 ELF binary.");
    }

    const auto arm64ec = inspect_pe_binary(paths.fex_arm64ec_dll);
    if (!arm64ec.valid_pe || arm64ec.machine != PeMachine::Arm64Ec) {
        result.errors.emplace_back(
            "FEX ARM64EC module must be a valid ARM64EC PE binary (machine 0xA641).");
    }

    const auto wow64 = inspect_pe_binary(paths.fex_wow64_dll);
    if (!wow64.valid_pe || wow64.machine != PeMachine::Arm64) {
        result.errors.emplace_back(
            "FEX WoW64 module must be a valid ARM64 PE binary (machine 0xAA64).");
    }

    result.valid = result.errors.empty();
    return result;
}

} // namespace engine
