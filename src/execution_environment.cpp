#include "engine/execution_environment.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <elf.h>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <vector>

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

bool range_is_valid(std::uint64_t offset, std::uint64_t length, std::uint64_t size) {
    return offset <= size && length <= size - offset;
}

template <typename T>
bool read_object(std::ifstream& input, std::uint64_t offset, std::uint64_t size, T& value) {
    if (!range_is_valid(offset, sizeof(T), size) ||
        offset > static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max())) {
        return false;
    }
    input.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    return static_cast<bool>(input.read(reinterpret_cast<char*>(&value),
                                         static_cast<std::streamsize>(sizeof(T))));
}

bool is_bionic_linker64(const std::string& path) {
    static const std::set<std::string> accepted{
        "/system/bin/linker64",
        "/system/bin/bootstrap/linker64",
        "/system/bin/linker_asan64",
        "/apex/com.android.runtime/bin/linker64"
    };
    return accepted.count(path) != 0;
}

bool looks_like_glibc_dependency(const std::string& name) {
    static const std::set<std::string> glibc_names{
        "libc.so.6", "libm.so.6", "libpthread.so.0", "libdl.so.2",
        "librt.so.1", "libresolv.so.2", "libutil.so.1", "libanl.so.1",
        "ld-linux-aarch64.so.1"
    };
    return glibc_names.count(name) != 0;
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

AndroidBionicElfInspection inspect_android_bionic_elf(const std::string& path) {
    AndroidBionicElfInspection result;
    if (!is_file(path)) {
        result.error = "Wine host is not a regular file.";
        return result;
    }

    std::error_code size_error;
    const auto file_size = std::filesystem::file_size(path, size_error);
    if (size_error || file_size < sizeof(Elf64_Ehdr)) {
        result.error = "Cannot determine ELF file size or ELF header is truncated.";
        return result;
    }

    std::ifstream input(path, std::ios::binary);
    Elf64_Ehdr header{};
    if (!input || !read_object(input, 0, file_size, header)) {
        result.error = "Cannot read ELF64 header.";
        return result;
    }
    if (header.e_ident[EI_MAG0] != ELFMAG0 ||
        header.e_ident[EI_MAG1] != ELFMAG1 ||
        header.e_ident[EI_MAG2] != ELFMAG2 ||
        header.e_ident[EI_MAG3] != ELFMAG3 ||
        header.e_ident[EI_CLASS] != ELFCLASS64 ||
        header.e_ident[EI_DATA] != ELFDATA2LSB ||
        header.e_machine != EM_AARCH64 || header.e_type != ET_DYN) {
        result.error = "Wine host must be a little-endian ELF64 AArch64 binary.";
        return result;
    }
    if (header.e_phentsize != sizeof(Elf64_Phdr) ||
        header.e_phnum == 0 || header.e_phnum > 4096 ||
        !range_is_valid(header.e_phoff,
            static_cast<std::uint64_t>(header.e_phnum) * sizeof(Elf64_Phdr), file_size)) {
        result.error = "ELF program-header table is invalid or out of bounds.";
        return result;
    }

    std::vector<Elf64_Phdr> program_headers;
    program_headers.reserve(header.e_phnum);
    for (std::uint16_t i = 0; i < header.e_phnum; ++i) {
        Elf64_Phdr phdr{};
        const auto offset = header.e_phoff +
            static_cast<std::uint64_t>(i) * sizeof(Elf64_Phdr);
        if (!read_object(input, offset, file_size, phdr)) {
            result.error = "Cannot read ELF program header.";
            return result;
        }
        if (!range_is_valid(phdr.p_offset, phdr.p_filesz, file_size)) {
            result.error = "ELF segment points outside the file.";
            return result;
        }
        program_headers.push_back(phdr);
    }

    const Elf64_Phdr* interpreter_segment = nullptr;
    const Elf64_Phdr* dynamic_segment = nullptr;
    for (const auto& phdr : program_headers) {
        if (phdr.p_type == PT_INTERP) {
            if (interpreter_segment != nullptr) {
                result.error = "ELF contains multiple PT_INTERP segments.";
                return result;
            }
            interpreter_segment = &phdr;
        } else if (phdr.p_type == PT_DYNAMIC) {
            if (dynamic_segment != nullptr) {
                result.error = "ELF contains multiple PT_DYNAMIC segments.";
                return result;
            }
            dynamic_segment = &phdr;
        }
    }
    if (interpreter_segment == nullptr || interpreter_segment->p_filesz < 2 ||
        interpreter_segment->p_filesz > 4096) {
        result.error = "Wine host must declare a bounded PT_INTERP Android linker path.";
        return result;
    }

    std::vector<char> interpreter(static_cast<std::size_t>(interpreter_segment->p_filesz));
    input.seekg(static_cast<std::streamoff>(interpreter_segment->p_offset), std::ios::beg);
    if (!input.read(interpreter.data(), static_cast<std::streamsize>(interpreter.size())) ||
        interpreter.back() != '\0') {
        result.error = "ELF PT_INTERP is truncated or not NUL-terminated.";
        return result;
    }
    if (std::find(interpreter.begin(), interpreter.end() - 1, '\0') != interpreter.end() - 1) {
        result.error = "ELF PT_INTERP contains embedded NUL data.";
        return result;
    }
    result.interpreter_path.assign(interpreter.data());
    if (!is_bionic_linker64(result.interpreter_path)) {
        result.error = "ELF interpreter is not a recognized Android Bionic linker64 path.";
        return result;
    }

    if (dynamic_segment == nullptr || dynamic_segment->p_filesz == 0 ||
        dynamic_segment->p_filesz > 16U * 1024U * 1024U ||
        dynamic_segment->p_filesz % sizeof(Elf64_Dyn) != 0) {
        result.error = "Wine host must contain a valid bounded PT_DYNAMIC segment.";
        return result;
    }

    std::vector<Elf64_Dyn> dynamic_entries(
        static_cast<std::size_t>(dynamic_segment->p_filesz / sizeof(Elf64_Dyn)));
    input.seekg(static_cast<std::streamoff>(dynamic_segment->p_offset), std::ios::beg);
    if (!input.read(reinterpret_cast<char*>(dynamic_entries.data()),
                    static_cast<std::streamsize>(dynamic_segment->p_filesz))) {
        result.error = "Cannot read ELF dynamic table.";
        return result;
    }

    std::uint64_t string_table_address = 0;
    std::uint64_t string_table_size = 0;
    std::vector<std::uint64_t> needed_offsets;
    std::uint64_t soname_offset = std::numeric_limits<std::uint64_t>::max();
    bool seen_string_table = false;
    bool seen_string_table_size = false;
    bool dynamic_terminated = false;
    for (const auto& entry : dynamic_entries) {
        if (entry.d_tag == DT_NULL) {
            dynamic_terminated = true;
            break;
        }
        if (entry.d_tag == DT_STRTAB) {
            if (seen_string_table) {
                result.error = "ELF dynamic table contains multiple DT_STRTAB entries.";
                return result;
            }
            seen_string_table = true;
            string_table_address = entry.d_un.d_ptr;
        } else if (entry.d_tag == DT_STRSZ) {
            if (seen_string_table_size) {
                result.error = "ELF dynamic table contains multiple DT_STRSZ entries.";
                return result;
            }
            seen_string_table_size = true;
            string_table_size = entry.d_un.d_val;
        } else if (entry.d_tag == DT_NEEDED) {
            needed_offsets.push_back(entry.d_un.d_val);
        } else if (entry.d_tag == DT_SONAME) {
            if (soname_offset != std::numeric_limits<std::uint64_t>::max()) {
                result.error = "ELF dynamic table contains multiple DT_SONAME entries.";
                return result;
            }
            soname_offset = entry.d_un.d_val;
        }
    }
    if (!dynamic_terminated || string_table_address == 0 ||
        string_table_size == 0 || string_table_size > 16U * 1024U * 1024U) {
        result.error = "ELF dynamic table is incomplete or has an invalid string table.";
        return result;
    }

    bool mapped = false;
    std::uint64_t string_table_offset = 0;
    for (const auto& phdr : program_headers) {
        if (phdr.p_type != PT_LOAD || string_table_address < phdr.p_vaddr) continue;
        const auto delta = string_table_address - phdr.p_vaddr;
        if (delta <= phdr.p_filesz &&
            range_is_valid(phdr.p_offset + delta, string_table_size, file_size) &&
            string_table_size <= phdr.p_filesz - delta) {
            string_table_offset = phdr.p_offset + delta;
            mapped = true;
            break;
        }
    }
    if (!mapped) {
        result.error = "ELF dynamic string table is not mapped by a file-backed PT_LOAD segment.";
        return result;
    }

    std::vector<char> string_table(static_cast<std::size_t>(string_table_size));
    input.seekg(static_cast<std::streamoff>(string_table_offset), std::ios::beg);
    if (!input.read(string_table.data(), static_cast<std::streamsize>(string_table.size()))) {
        result.error = "Cannot read ELF dynamic string table.";
        return result;
    }

    if (soname_offset != std::numeric_limits<std::uint64_t>::max()) {
        if (soname_offset >= string_table.size()) {
            result.error = "ELF DT_SONAME offset is outside the dynamic string table.";
            return result;
        }
        const auto begin = string_table.begin() + static_cast<std::ptrdiff_t>(soname_offset);
        const auto end = std::find(begin, string_table.end(), '\0');
        if (end == string_table.end() || end == begin) {
            result.error = "ELF DT_SONAME is empty or not NUL-terminated.";
            return result;
        }
        result.soname.assign(begin, end);
        if (result.soname.find('/') != std::string::npos) {
            result.error = "ELF DT_SONAME must be a library name, not a path.";
            return result;
        }
        if (looks_like_glibc_dependency(result.soname)) {
            result.error = "ELF DT_SONAME contains a glibc-specific library name: " + result.soname;
            return result;
        }
    }

    for (const auto offset : needed_offsets) {
        if (offset >= string_table.size()) {
            result.error = "ELF DT_NEEDED offset is outside the dynamic string table.";
            return result;
        }
        const auto begin = string_table.begin() + static_cast<std::ptrdiff_t>(offset);
        const auto end = std::find(begin, string_table.end(), '\0');
        if (end == string_table.end() || end == begin) {
            result.error = "ELF DT_NEEDED entry is empty or not NUL-terminated.";
            return result;
        }
        std::string name(begin, end);
        if (name.find('/') != std::string::npos) {
            result.error = "ELF DT_NEEDED must use a SONAME, not a path.";
            return result;
        }
        if (looks_like_glibc_dependency(name)) {
            result.error = "ELF DT_NEEDED contains a glibc-specific library: " + name;
            return result;
        }
        result.needed_libraries.push_back(std::move(name));
    }

    if (std::find(result.needed_libraries.begin(), result.needed_libraries.end(), "libc.so") ==
        result.needed_libraries.end()) {
        result.error = "Wine host DT_NEEDED does not declare Android Bionic libc.so.";
        return result;
    }

    result.valid_elf = true;
    result.passes_android_bionic_screen = true;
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
