#include "engine/wine_fex_package.hpp"

#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>

namespace {
void write_elf_aarch64(const std::filesystem::path& path) {
    std::array<unsigned char, 20> h{};
    h[0]=0x7f; h[1]='E'; h[2]='L'; h[3]='F'; h[4]=2; h[5]=1;
    h[18]=183; h[19]=0;
    std::ofstream f(path,std::ios::binary);
    f.write(reinterpret_cast<const char*>(h.data()),static_cast<std::streamsize>(h.size()));
}
void write_pe(const std::filesystem::path& path, unsigned short machine) {
    std::array<unsigned char, 70> h{};
    h[0]='M'; h[1]='Z'; h[0x3c]=64;
    h[64]='P'; h[65]='E'; h[66]=0; h[67]=0;
    h[68]=static_cast<unsigned char>(machine & 0xff);
    h[69]=static_cast<unsigned char>((machine >> 8) & 0xff);
    std::ofstream f(path,std::ios::binary);
    f.write(reinterpret_cast<const char*>(h.data()),static_cast<std::streamsize>(h.size()));
}
}

int main() {
    const auto base=std::filesystem::temp_directory_path()/"engine-wine-fex-package-test";
    std::error_code ec;
    std::filesystem::remove_all(base,ec);
    std::filesystem::create_directories(base,ec);
    assert(!ec);

    const auto wine=base/"wine";
    const auto arm64ec=base/"libarm64ecfex.dll";
    const auto wow64=base/"libwow64fex.dll";
    write_elf_aarch64(wine);
    write_pe(arm64ec,0xA641);
    write_pe(wow64,0xAA64);

    engine::WineFexPackagePaths paths{
        wine.string(),arm64ec.string(),wow64.string(),"wine-build","fex-build"
    };
    const auto valid=engine::verify_wine_fex_package(paths);
    assert(valid.valid);
    assert(valid.errors.empty());

    write_pe(arm64ec,0xAA64);
    const auto wrong_arm64ec=engine::verify_wine_fex_package(paths);
    assert(!wrong_arm64ec.valid);
    assert(wrong_arm64ec.errors.size()==1);

    write_pe(arm64ec,0xA641);
    paths.wine_build_id.clear();
    const auto missing_metadata=engine::verify_wine_fex_package(paths);
    assert(!missing_metadata.valid);
    assert(missing_metadata.errors.size()==1);

    const auto malformed=engine::inspect_pe_binary(wine.string());
    assert(!malformed.valid_pe);

    std::filesystem::remove_all(base,ec);
    return 0;
}
