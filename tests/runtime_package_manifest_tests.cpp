#include "engine/runtime_package_manifest.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>
int main(){namespace fs=std::filesystem;auto b=fs::temp_directory_path()/"engine-manifest-test";std::error_code ec;fs::remove_all(b,ec);fs::create_directories(b/"pkg",ec);assert(!ec);
 for(auto n:{"wine","arm.dll","wow.dll"}){std::ofstream f(b/"pkg"/n,std::ios::binary);f<<"abc";}
 const char* hash="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
 auto make=[&](const char* h){return std::string(R"({"schema_version":1,"package_id":"test","target":{"os":"android","abi":"arm64-v8a","host_libc":"bionic","minimum_android_api":26},"integration":{"cpu_translation":"fexcore","wine_mode":"wow64-arm64ec"},"components":[)")+
 R"({"id":"wine","source":"https://example.org/wine","revision":"0123456789012345678901234567890123456789","version":"1","build_id":"w","license":"LGPL","target_triple":"aarch64-linux-android","artifacts":[{"role":"wine-host","path":"wine","sha256":")"+h+R"("}]},)" +
 R"({"id":"fex-arm64ec","source":"https://example.org/fex","revision":"0123456789012345678901234567890123456789","version":"1","build_id":"f","license":"MIT","target_triple":"arm64ec-w64-mingw32","artifacts":[{"role":"fex-arm64ec","path":"arm.dll","sha256":")"+h+R"("}]},)" +
 R"({"id":"fex-wow64","source":"https://example.org/fex","revision":"0123456789012345678901234567890123456789","version":"1","build_id":"f","license":"MIT","target_triple":"aarch64-w64-mingw32","artifacts":[{"role":"fex-wow64","path":"wow.dll","sha256":")"+h+R"("}]}]})";};
 auto mf=b/"manifest.json";{std::ofstream f(mf);f<<make(hash);}auto ok=engine::verify_runtime_package_manifest(mf.string(),(b/"pkg").string());assert(ok.valid&&ok.artifacts.size()==3&&ok.package_id=="test");
 {std::ofstream f(mf);f<<make(std::string(64,'0').c_str());}auto bad=engine::verify_runtime_package_manifest(mf.string(),(b/"pkg").string());assert(!bad.valid);
 {auto wrong_host=make(hash);auto pos=wrong_host.find("\"host_libc\":\"bionic\"");assert(pos!=std::string::npos);wrong_host.replace(pos,std::string("\"host_libc\":\"bionic\"").size(),"\"host_libc\":\"glibc\"");std::ofstream f(mf);f<<wrong_host;}auto wrong_host_abi=engine::verify_runtime_package_manifest(mf.string(),(b/"pkg").string());assert(!wrong_host_abi.valid);
 {std::ofstream f(mf);f<<"{ invalid";}auto malformed=engine::verify_runtime_package_manifest(mf.string(),(b/"pkg").string());assert(!malformed.valid);
 fs::remove_all(b,ec);return 0;}
