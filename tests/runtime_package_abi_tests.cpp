#include "engine/runtime_package_manifest.hpp"
#include "engine/execution_environment.hpp"
#include <array>
#include <cassert>
#include <cstring>
#include <cstdint>
#include <elf.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {
static void write_bionic_elf(const std::filesystem::path& p,
                             const std::string& interpreter = "/system/bin/linker64") {
    const std::string needed = "libc.so";
    const std::string soname = "libwine.so";
    const std::uint64_t interp_offset = 0x100, dynamic_offset = 0x140, strings_offset = 0x200;
    std::vector<unsigned char> bytes(static_cast<std::size_t>(strings_offset + needed.size() + soname.size() + 2), 0);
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
    ph[2].p_vaddr=strings_offset; ph[2].p_filesz=needed.size()+soname.size()+2;
    ph[2].p_memsz=ph[2].p_filesz; ph[2].p_align=0x1000;
    std::memcpy(bytes.data()+header.e_phoff,ph.data(),sizeof(ph));
    std::array<Elf64_Dyn,5> dyn{};
    dyn[0].d_tag=DT_STRTAB; dyn[0].d_un.d_ptr=strings_offset;
    dyn[1].d_tag=DT_STRSZ; dyn[1].d_un.d_val=needed.size()+soname.size()+2;
    dyn[2].d_tag=DT_NEEDED; dyn[2].d_un.d_val=0;
    dyn[3].d_tag=DT_SONAME; dyn[3].d_un.d_val=needed.size()+1;
    dyn[4].d_tag=DT_NULL;
    std::memcpy(bytes.data()+dynamic_offset,dyn.data(),sizeof(dyn));
    std::memcpy(bytes.data()+interp_offset,interpreter.c_str(),interpreter.size()+1);
    std::memcpy(bytes.data()+strings_offset,needed.c_str(),needed.size()+1);
    std::memcpy(bytes.data()+strings_offset+needed.size()+1,soname.c_str(),soname.size()+1);
    std::ofstream f(p,std::ios::binary);
    f.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
}
void write_pe(const std::filesystem::path& p,unsigned short machine) {
    std::array<unsigned char,70> b{};b[0]='M';b[1]='Z';b[0x3c]=64;b[64]='P';b[65]='E';b[68]=machine&255;b[69]=(machine>>8)&255;
    std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());
}
std::string manifest(const std::string& ec_hash) {
return std::string(R"({"schema_version":1,"package_id":"abi-fixture","target":{"os":"android","abi":"arm64-v8a","host_libc":"bionic","minimum_android_api":26},"integration":{"cpu_translation":"fexcore","wine_mode":"wow64-arm64ec"},"components":[)")+
R"({"id":"wine","source":"https://example.org/wine","revision":"0123456789012345678901234567890123456789","version":"test","build_id":"wine-fixture","license":"LGPL-2.1-or-later","target_triple":"aarch64-linux-android","artifacts":[{"role":"wine-host","path":"bin/wine","sha256":"1dc2a2c06804c69f68047ae9ddc4dd87720e96bea381de7ec9c97030e2e7f216"},{"role":"wine-library","path":"lib/libwine.so","sha256":"1dc2a2c06804c69f68047ae9ddc4dd87720e96bea381de7ec9c97030e2e7f216"}]},)"+
R"({"id":"fex-arm64ec","source":"https://example.org/fex","revision":"0123456789012345678901234567890123456789","version":"test","build_id":"fex-fixture","license":"MIT","target_triple":"arm64ec-w64-mingw32","artifacts":[{"role":"fex-arm64ec","path":"lib/arm64ec.dll","sha256":")"+ec_hash+R"("}]},)"+
R"({"id":"fex-wow64","source":"https://example.org/fex","revision":"0123456789012345678901234567890123456789","version":"test","build_id":"fex-fixture","license":"MIT","target_triple":"aarch64-w64-mingw32","artifacts":[{"role":"fex-wow64","path":"lib/wow64.dll","sha256":"409b5b7390bfe5babe4fdca176344d137fb483c49f55e3a2c2adfd0ba271774c"}]}]})";
}
}
int main(){
 namespace fs=std::filesystem;auto base=fs::temp_directory_path()/"engine-runtime-abi-test";std::error_code ec;fs::remove_all(base,ec);
 fs::create_directories(base/"pkg"/"bin",ec);fs::create_directories(base/"pkg"/"lib",ec);assert(!ec);
 write_bionic_elf(base/"pkg"/"bin"/"wine");write_bionic_elf(base/"pkg"/"lib"/"libwine.so");write_pe(base/"pkg"/"lib"/"arm64ec.dll",0xA641);write_pe(base/"pkg"/"lib"/"wow64.dll",0xAA64);
 auto mf=base/"manifest.json";{std::ofstream f(mf);f<<manifest("f60d2019e7a10b0b7cc7c8b143d7bc778860254bef6532c546fcb37cc0a9be49");}
 auto ok=engine::verify_runtime_package(mf.string(),(base/"pkg").string());assert(ok.valid&&ok.artifacts.size()==4);
 auto elf=engine::inspect_android_bionic_elf((base/"pkg"/"bin"/"wine").string());assert(elf.valid_elf&&elf.soname=="libwine.so");
 write_bionic_elf(base/"pkg"/"bin"/"wine","/lib/ld-linux-aarch64.so.1");
 {std::ofstream f(mf);f<<manifest("f60d2019e7a10b0b7cc7c8b143d7bc778860254bef6532c546fcb37cc0a9be49");}
 auto glibc_host=engine::verify_runtime_package(mf.string(),(base/"pkg").string());assert(!glibc_host.valid);
 write_bionic_elf(base/"pkg"/"bin"/"wine");
 {std::ofstream f(mf);f<<manifest("f60d2019e7a10b0b7cc7c8b143d7bc778860254bef6532c546fcb37cc0a9be49");}
 write_pe(base/"pkg"/"lib"/"arm64ec.dll",0xAA64);
 {std::ofstream f(mf);f<<manifest("409b5b7390bfe5babe4fdca176344d137fb483c49f55e3a2c2adfd0ba271774c");}
 auto wrong_machine=engine::verify_runtime_package(mf.string(),(base/"pkg").string());assert(!wrong_machine.valid);
 fs::remove_all(base,ec);return 0;
}
