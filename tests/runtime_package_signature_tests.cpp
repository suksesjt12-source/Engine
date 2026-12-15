#include "engine/runtime_package_manifest.hpp"
#include <sodium.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cstring>
#include <cstdint>
#include <elf.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

static std::string hex(const unsigned char* p, size_t n) {
    static const char d[] = "0123456789abcdef";
    std::string s;
    for (size_t i = 0; i < n; ++i) { s += d[p[i] >> 4]; s += d[p[i] & 15]; }
    return s;
}
static void write_bionic_elf(const std::filesystem::path& p) {
    const std::string interpreter = "/system/bin/linker64";
    const std::string needed = "libc.so";
    const std::uint64_t interp_offset = 0x100, dynamic_offset = 0x140, strings_offset = 0x200;
    std::vector<unsigned char> bytes(static_cast<std::size_t>(strings_offset + needed.size() + 1), 0);
    Elf64_Ehdr header{};
    header.e_ident[EI_MAG0]=ELFMAG0; header.e_ident[EI_MAG1]=ELFMAG1;
    header.e_ident[EI_MAG2]=ELFMAG2; header.e_ident[EI_MAG3]=ELFMAG3;
    header.e_ident[EI_CLASS]=ELFCLASS64; header.e_ident[EI_DATA]=ELFDATA2LSB;
    header.e_ident[EI_VERSION]=EV_CURRENT; header.e_type=ET_DYN;
    header.e_machine=EM_AARCH64; header.e_version=EV_CURRENT;
    header.e_ehsize=sizeof(Elf64_Ehdr); header.e_phoff=sizeof(Elf64_Ehdr);
    header.e_phentsize=sizeof(Elf64_Phdr); header.e_phnum=3;
    std::memcpy(bytes.data(),&header,sizeof(header));
    std::array<Elf64_Phdr,3> ph{};
    ph[0].p_type=PT_INTERP; ph[0].p_flags=PF_R; ph[0].p_offset=interp_offset;
    ph[0].p_filesz=interpreter.size()+1; ph[0].p_memsz=ph[0].p_filesz;
    ph[1].p_type=PT_DYNAMIC; ph[1].p_flags=PF_R; ph[1].p_offset=dynamic_offset;
    ph[1].p_filesz=4*sizeof(Elf64_Dyn); ph[1].p_memsz=ph[1].p_filesz;
    ph[2].p_type=PT_LOAD; ph[2].p_flags=PF_R; ph[2].p_offset=strings_offset;
    ph[2].p_vaddr=strings_offset; ph[2].p_filesz=needed.size()+1;
    ph[2].p_memsz=ph[2].p_filesz; ph[2].p_align=0x1000;
    std::memcpy(bytes.data()+header.e_phoff,ph.data(),sizeof(ph));
    std::array<Elf64_Dyn,4> dyn{};
    dyn[0].d_tag=DT_STRTAB; dyn[0].d_un.d_ptr=strings_offset;
    dyn[1].d_tag=DT_STRSZ; dyn[1].d_un.d_val=needed.size()+1;
    dyn[2].d_tag=DT_NEEDED; dyn[2].d_un.d_val=0;
    dyn[3].d_tag=DT_NULL;
    std::memcpy(bytes.data()+dynamic_offset,dyn.data(),sizeof(dyn));
    std::memcpy(bytes.data()+interp_offset,interpreter.c_str(),interpreter.size()+1);
    std::memcpy(bytes.data()+strings_offset,needed.c_str(),needed.size()+1);
    std::ofstream f(p,std::ios::binary);
    f.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
}
static void pe(const std::filesystem::path& p, unsigned short m) {
    std::array<unsigned char, 70> b{};
    b[0] = 'M'; b[1] = 'Z'; b[0x3c] = 64; b[64] = 'P'; b[65] = 'E';
    b[68] = m & 255; b[69] = m >> 8;
    std::ofstream f(p, std::ios::binary); f.write(reinterpret_cast<char*>(b.data()), b.size());
}

int main() {
    namespace fs = std::filesystem;
    auto b = fs::temp_directory_path() / "engine-signed-package-test";
    std::error_code ec;
    fs::remove_all(b, ec);
    fs::create_directories(b / "pkg" / "bin");
    fs::create_directories(b / "pkg" / "lib");
    write_bionic_elf(b / "pkg" / "bin" / "wine");
    pe(b / "pkg" / "lib" / "ec.dll", 0xA641);
    pe(b / "pkg" / "lib" / "wow.dll", 0xAA64);

    const char* h1 = "1dc2a2c06804c69f68047ae9ddc4dd87720e96bea381de7ec9c97030e2e7f216";
    const char* h2 = "f60d2019e7a10b0b7cc7c8b143d7bc778860254bef6532c546fcb37cc0a9be49";
    const char* h3 = "409b5b7390bfe5babe4fdca176344d137fb483c49f55e3a2c2adfd0ba271774c";
    std::string m = std::string(R"({"schema_version":1,"package_id":"signed","target":{"os":"android","abi":"arm64-v8a","host_libc":"bionic","minimum_android_api":26},"integration":{"cpu_translation":"fexcore","wine_mode":"wow64-arm64ec"},"components":[)") +
        R"({"id":"wine","source":"https://example.org/wine","revision":"0123456789012345678901234567890123456789","version":"1","build_id":"w","license":"LGPL","target_triple":"aarch64-linux-android","artifacts":[{"role":"wine-host","path":"bin/wine","sha256":")" + h1 + R"("}]},)" +
        R"({"id":"fex-arm64ec","source":"https://example.org/fex","revision":"0123456789012345678901234567890123456789","version":"1","build_id":"f","license":"MIT","target_triple":"arm64ec-w64-mingw32","artifacts":[{"role":"fex-arm64ec","path":"lib/ec.dll","sha256":")" + h2 + R"("}]},)" +
        R"({"id":"fex-wow64","source":"https://example.org/fex","revision":"0123456789012345678901234567890123456789","version":"1","build_id":"f","license":"MIT","target_triple":"aarch64-w64-mingw32","artifacts":[{"role":"fex-wow64","path":"lib/wow.dll","sha256":")" + h3 + R"("}]}]})";

    auto mf = b / "manifest.json";
    auto sig = b / "manifest.sig";
    { std::ofstream f(mf, std::ios::binary); f << m; }

    const std::string seed = "9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60";
    const std::string pub = "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a";
    auto dec = [](const std::string& s) {
        std::vector<unsigned char> v(s.size() / 2);
        for (size_t i = 0; i < v.size(); ++i) {
            auto n = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
            v[i] = static_cast<unsigned char>((n(s[2 * i]) << 4) | n(s[2 * i + 1]));
        }
        return v;
    };
    auto sd = dec(seed), pd = dec(pub);
    std::array<unsigned char, crypto_sign_SEEDBYTES> seed_bytes{};
    std::copy(sd.begin(), sd.end(), seed_bytes.begin());
    std::array<unsigned char, crypto_sign_PUBLICKEYBYTES> generated_public{};
    std::array<unsigned char, crypto_sign_SECRETKEYBYTES> secret_key{};
    assert(crypto_sign_seed_keypair(generated_public.data(), secret_key.data(), seed_bytes.data()) == 0);
    assert(std::equal(generated_public.begin(), generated_public.end(), pd.begin(), pd.end()));
    std::array<unsigned char, crypto_sign_BYTES> signature{};
    unsigned long long signature_length = 0;
    assert(crypto_sign_detached(signature.data(), &signature_length,
        reinterpret_cast<const unsigned char*>(m.data()), static_cast<unsigned long long>(m.size()), secret_key.data()) == 0);
    assert(signature_length == crypto_sign_BYTES);
    const std::string signature_hex = hex(signature.data(), signature.size());
    { std::ofstream f(sig); f << signature_hex; }

    auto good = engine::verify_signed_runtime_package(mf.string(), (b / "pkg").string(), sig.string(), pub);
    assert(good.valid && good.package_id == "signed");
    auto wrong = engine::verify_signed_runtime_package(mf.string(), (b / "pkg").string(), sig.string(),
        "3b6a27bcceb6a42d62a3a8d02a6f0d73653215771de243a63ac048a18b59da29");
    assert(!wrong.valid);

    { std::ofstream f(mf, std::ios::trunc); f << m << ' '; }
    auto changed = engine::verify_signed_runtime_package(mf.string(), (b / "pkg").string(), sig.string(), pub);
    assert(!changed.valid);

    { std::ofstream f(sig, std::ios::trunc); f << std::string(257, 'a'); }
    auto oversized_signature = engine::verify_signed_runtime_package(mf.string(), (b / "pkg").string(), sig.string(), pub);
    assert(!oversized_signature.valid);

    { std::ofstream f(mf, std::ios::trunc); f << std::string(4U * 1024U * 1024U + 1U, ' '); }
    { std::ofstream f(sig, std::ios::trunc); f << signature_hex; }
    auto oversized_manifest = engine::verify_signed_runtime_package(mf.string(), (b / "pkg").string(), sig.string(), pub);
    assert(!oversized_manifest.valid);

    fs::remove_all(b, ec);
    return 0;
}
