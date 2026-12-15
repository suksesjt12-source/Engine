#include "engine/runtime_package_manifest.hpp"
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

namespace {
void write_elf(const std::filesystem::path& p) {
    std::array<unsigned char,20> b{}; b[0]=0x7f;b[1]='E';b[2]='L';b[3]='F';b[4]=2;b[5]=1;b[18]=183;
    std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());
}
void write_pe(const std::filesystem::path& p,unsigned short machine) {
    std::array<unsigned char,70> b{};b[0]='M';b[1]='Z';b[0x3c]=64;b[64]='P';b[65]='E';b[68]=machine&255;b[69]=(machine>>8)&255;
    std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());
}
std::string manifest(const std::string& ec_hash) {
return std::string(R"({"schema_version":1,"package_id":"abi-fixture","target":{"os":"android","abi":"arm64-v8a","host_libc":"bionic","minimum_android_api":26},"integration":{"cpu_translation":"fexcore","wine_mode":"wow64-arm64ec"},"components":[)")+
R"({"id":"wine","source":"https://example.org/wine","revision":"0123456789012345678901234567890123456789","version":"test","build_id":"wine-fixture","license":"LGPL-2.1-or-later","target_triple":"aarch64-linux-android","artifacts":[{"role":"wine-host","path":"bin/wine","sha256":"db825324fe88e8c66b386d4bd42030a16d51e4b90959cffa84fde3fde39732c9"}]},)"+
R"({"id":"fex-arm64ec","source":"https://example.org/fex","revision":"0123456789012345678901234567890123456789","version":"test","build_id":"fex-fixture","license":"MIT","target_triple":"arm64ec-w64-mingw32","artifacts":[{"role":"fex-arm64ec","path":"lib/arm64ec.dll","sha256":")"+ec_hash+R"("}]},)"+
R"({"id":"fex-wow64","source":"https://example.org/fex","revision":"0123456789012345678901234567890123456789","version":"test","build_id":"fex-fixture","license":"MIT","target_triple":"aarch64-w64-mingw32","artifacts":[{"role":"fex-wow64","path":"lib/wow64.dll","sha256":"409b5b7390bfe5babe4fdca176344d137fb483c49f55e3a2c2adfd0ba271774c"}]}]})";
}
}
int main(){
 namespace fs=std::filesystem;auto base=fs::temp_directory_path()/"engine-runtime-abi-test";std::error_code ec;fs::remove_all(base,ec);
 fs::create_directories(base/"pkg"/"bin",ec);fs::create_directories(base/"pkg"/"lib",ec);assert(!ec);
 write_elf(base/"pkg"/"bin"/"wine");write_pe(base/"pkg"/"lib"/"arm64ec.dll",0xA641);write_pe(base/"pkg"/"lib"/"wow64.dll",0xAA64);
 auto mf=base/"manifest.json";{std::ofstream f(mf);f<<manifest("f60d2019e7a10b0b7cc7c8b143d7bc778860254bef6532c546fcb37cc0a9be49");}
 auto ok=engine::verify_runtime_package(mf.string(),(base/"pkg").string());assert(ok.valid&&ok.artifacts.size()==3);
 write_pe(base/"pkg"/"lib"/"arm64ec.dll",0xAA64);
 {std::ofstream f(mf);f<<manifest("409b5b7390bfe5babe4fdca176344d137fb483c49f55e3a2c2adfd0ba271774c");}
 auto wrong_machine=engine::verify_runtime_package(mf.string(),(base/"pkg").string());assert(!wrong_machine.valid);
 fs::remove_all(base,ec);return 0;
}
