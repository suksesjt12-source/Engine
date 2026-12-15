#include "engine/execution_environment.hpp"

#include <array>
#include <cassert>
#include <cstring>
#include <elf.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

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

void write_android_elf(const std::filesystem::path& path,
                       const std::string& interpreter,
                       const std::string& needed,
                       bool duplicate_string_table = false,
                       bool duplicate_string_table_size = false) {
    const std::uint64_t interp_offset = 0x100;
    const std::uint64_t dynamic_offset = 0x140;
    const std::uint64_t strings_offset = 0x200;
    std::vector<unsigned char> bytes(
        static_cast<std::size_t>(strings_offset + needed.size() + 1), 0);

    Elf64_Ehdr header{};
    header.e_ident[EI_MAG0] = ELFMAG0;
    header.e_ident[EI_MAG1] = ELFMAG1;
    header.e_ident[EI_MAG2] = ELFMAG2;
    header.e_ident[EI_MAG3] = ELFMAG3;
    header.e_ident[EI_CLASS] = ELFCLASS64;
    header.e_ident[EI_DATA] = ELFDATA2LSB;
    header.e_ident[EI_VERSION] = EV_CURRENT;
    header.e_type = ET_DYN;
    header.e_machine = EM_AARCH64;
    header.e_version = EV_CURRENT;
    header.e_ehsize = sizeof(Elf64_Ehdr);
    header.e_phoff = sizeof(Elf64_Ehdr);
    header.e_phentsize = sizeof(Elf64_Phdr);
    header.e_phnum = 3;
    std::memcpy(bytes.data(), &header, sizeof(header));

    std::array<Elf64_Phdr, 3> phdrs{};
    phdrs[0].p_type = PT_INTERP;
    phdrs[0].p_flags = PF_R;
    phdrs[0].p_offset = interp_offset;
    phdrs[0].p_filesz = interpreter.size() + 1;
    phdrs[0].p_memsz = phdrs[0].p_filesz;
    phdrs[1].p_type = PT_DYNAMIC;
    phdrs[1].p_flags = PF_R;
    phdrs[1].p_offset = dynamic_offset;
    const auto dynamic_count = static_cast<std::size_t>(
        4 + (duplicate_string_table ? 1 : 0) +
        (duplicate_string_table_size ? 1 : 0));
    phdrs[1].p_filesz = dynamic_count * sizeof(Elf64_Dyn);
    phdrs[1].p_memsz = phdrs[1].p_filesz;
    phdrs[2].p_type = PT_LOAD;
    phdrs[2].p_flags = PF_R;
    phdrs[2].p_offset = strings_offset;
    phdrs[2].p_vaddr = strings_offset;
    phdrs[2].p_filesz = needed.size() + 1;
    phdrs[2].p_memsz = phdrs[2].p_filesz;
    phdrs[2].p_align = 0x1000;
    std::memcpy(bytes.data() + header.e_phoff, phdrs.data(), sizeof(phdrs));

    std::vector<Elf64_Dyn> dynamic;
    Elf64_Dyn strtab{};
    strtab.d_tag = DT_STRTAB;
    strtab.d_un.d_ptr = strings_offset;
    dynamic.push_back(strtab);
    if (duplicate_string_table) dynamic.push_back(strtab);
    Elf64_Dyn strsz{};
    strsz.d_tag = DT_STRSZ;
    strsz.d_un.d_val = needed.size() + 1;
    dynamic.push_back(strsz);
    if (duplicate_string_table_size) dynamic.push_back(strsz);
    Elf64_Dyn needed_entry{};
    needed_entry.d_tag = DT_NEEDED;
    needed_entry.d_un.d_val = 0;
    dynamic.push_back(needed_entry);
    dynamic.push_back(Elf64_Dyn{});
    dynamic.back().d_tag = DT_NULL;
    std::memcpy(bytes.data() + dynamic_offset, dynamic.data(),
                dynamic.size() * sizeof(Elf64_Dyn));
    std::memcpy(bytes.data() + interp_offset, interpreter.c_str(), interpreter.size() + 1);
    std::memcpy(bytes.data() + strings_offset, needed.c_str(), needed.size() + 1);

    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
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
    write_elf(wine, 2, 62, 0);
    write_elf(translator, 2, 183, 0);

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
        engine::GuestArchitecture::X86_64, wine_arch, translator_arch,
        engine::CpuTranslationIntegration::FexLinuxFrontend);
    assert(compatible.compatible);
    auto wrong_game = engine::validate_execution_abi(
        engine::GuestArchitecture::X86, wine_arch, translator_arch,
        engine::CpuTranslationIntegration::FexLinuxFrontend);
    assert(!wrong_game.compatible);
    auto wrong_translator = engine::validate_execution_abi(
        engine::GuestArchitecture::X86_64, wine_arch, engine::BinaryArchitecture::X86_64,
        engine::CpuTranslationIntegration::FexLinuxFrontend);
    assert(!wrong_translator.compatible);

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

    const auto bionic_elf = base / "bionic-wine";
    write_android_elf(bionic_elf, "/system/bin/linker64", "libc.so");
    auto bionic = engine::inspect_android_bionic_elf(bionic_elf.string());
    assert(bionic.valid_elf && bionic.passes_android_bionic_screen);
    assert(bionic.interpreter_path == "/system/bin/linker64");
    assert(bionic.needed_libraries.size() == 1 && bionic.needed_libraries[0] == "libc.so");

    const auto duplicate_strtab = base / "duplicate-strtab";
    write_android_elf(duplicate_strtab, "/system/bin/linker64", "libc.so", true, false);
    auto rejected_duplicate_strtab = engine::inspect_android_bionic_elf(duplicate_strtab.string());
    assert(!rejected_duplicate_strtab.passes_android_bionic_screen);
    assert(rejected_duplicate_strtab.error.find("multiple DT_STRTAB") != std::string::npos);

    const auto duplicate_strsz = base / "duplicate-strsz";
    write_android_elf(duplicate_strsz, "/system/bin/linker64", "libc.so", false, true);
    auto rejected_duplicate_strsz = engine::inspect_android_bionic_elf(duplicate_strsz.string());
    assert(!rejected_duplicate_strsz.passes_android_bionic_screen);
    assert(rejected_duplicate_strsz.error.find("multiple DT_STRSZ") != std::string::npos);

    const auto glibc_interpreter = base / "glibc-interpreter";
    write_android_elf(glibc_interpreter, "/lib/ld-linux-aarch64.so.1", "libc.so");
    auto rejected_interpreter = engine::inspect_android_bionic_elf(glibc_interpreter.string());
    assert(!rejected_interpreter.passes_android_bionic_screen);

    const auto glibc_library = base / "glibc-library";
    write_android_elf(glibc_library, "/system/bin/linker64", "libc.so.6");
    auto rejected_library = engine::inspect_android_bionic_elf(glibc_library.string());
    assert(!rejected_library.passes_android_bionic_screen);

    const auto path_dependency = base / "path-dependency";
    write_android_elf(path_dependency, "/system/bin/linker64", "/tmp/libcustom.so");
    auto rejected_path = engine::inspect_android_bionic_elf(path_dependency.string());
    assert(!rejected_path.passes_android_bionic_screen);

    const auto missing_bionic_libc = base / "missing-bionic-libc";
    write_android_elf(missing_bionic_libc, "/system/bin/linker64", "libcustom.so");
    auto rejected_missing_libc = engine::inspect_android_bionic_elf(missing_bionic_libc.string());
    assert(!rejected_missing_libc.passes_android_bionic_screen);

    paths.translator_binary = (base / "missing-translator").string();
    auto partial = engine::discover_execution_layers(paths);
    assert(partial.userspace_available);
    assert(partial.wine_available);
    assert(!partial.cpu_translator_available);

    std::filesystem::remove_all(base, error);
    return 0;
}
