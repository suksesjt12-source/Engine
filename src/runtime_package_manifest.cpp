#include "engine/runtime_package_manifest.hpp"
#include "engine/execution_environment.hpp"
#include "engine/wine_fex_package.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <variant>
namespace engine { namespace {
struct J {
 using O=std::map<std::string,J>; using A=std::vector<J>;
 std::variant<std::nullptr_t,bool,double,std::string,O,A> v;
 const J* get(const std::string& k)const{auto p=std::get_if<O>(&v);if(!p)return nullptr;auto i=p->find(k);return i==p->end()?nullptr:&i->second;}
 const std::string* s()const{return std::get_if<std::string>(&v);}
 const A* a()const{return std::get_if<A>(&v);}
 const double* n()const{return std::get_if<double>(&v);}
};
struct Parser {
 std::string x;size_t p=0;std::string err;
 void ws(){while(p<x.size()&&(x[p]==' '||x[p]=='\n'||x[p]=='\r'||x[p]=='\t'))++p;}
 bool str(std::string& o){ws();if(p>=x.size()||x[p++]!='"')return bad("Expected string");while(p<x.size()){char c=x[p++];if(c=='"')return true;if(c=='\\'){if(p>=x.size())return bad("Bad escape");char e=x[p++];switch(e){case '"':case '\\':case '/':o+=e;break;case 'n':o+='\n';break;case 'r':o+='\r';break;case 't':o+='\t';break;case 'b':o+='\b';break;case 'f':o+='\f';break;default:return bad("Unsupported JSON escape");}}else{if(static_cast<unsigned char>(c)<32)return bad("Control in string");o+=c;}}return bad("Unterminated string");}
 bool bad(const char* e){if(err.empty())err=e;return false;}
 bool val(J& j,int d=0){if(d>64)return bad("Nesting too deep");ws();if(p>=x.size())return bad("Unexpected EOF");char c=x[p];
 if(c=='"'){std::string s;if(!str(s))return false;j.v=std::move(s);return true;}
 if(c=='{'){++p;J::O o;ws();if(p<x.size()&&x[p]=='}'){++p;j.v=std::move(o);return true;}for(;;){std::string k;if(!str(k))return false;ws();if(p>=x.size()||x[p++]!=':')return bad("Expected colon");J z;if(!val(z,d+1))return false;if(!o.emplace(k,std::move(z)).second)return bad("Duplicate key");ws();if(p<x.size()&&x[p]=='}'){++p;j.v=std::move(o);return true;}if(p>=x.size()||x[p++]!=',')return bad("Expected comma");}}
 if(c=='['){++p;J::A a;ws();if(p<x.size()&&x[p]==']'){++p;j.v=std::move(a);return true;}for(;;){J z;if(!val(z,d+1))return false;a.push_back(std::move(z));ws();if(p<x.size()&&x[p]==']'){++p;j.v=std::move(a);return true;}if(p>=x.size()||x[p++]!=',')return bad("Expected comma");}}
 if(x.compare(p,4,"true")==0){p+=4;j.v=true;return true;}if(x.compare(p,5,"false")==0){p+=5;j.v=false;return true;}if(x.compare(p,4,"null")==0){p+=4;j.v=nullptr;return true;}
 size_t b=p;if(x[p]=='-')++p;while(p<x.size()&&x[p]>='0'&&x[p]<='9')++p;if(p<x.size()&&x[p]=='.'){++p;while(p<x.size()&&x[p]>='0'&&x[p]<='9')++p;}if(b==p)return bad("Invalid value");try{j.v=std::stod(x.substr(b,p-b));}catch(...){return bad("Invalid number");}return true;}
 bool parse(J& j){if(!val(j))return false;ws();return p==x.size()||bad("Trailing JSON data");}
};
constexpr uint32_t K[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
uint32_t rr(uint32_t x,int n){return(x>>n)|(x<<(32-n));}
std::string digest(const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);if(!f)return{};std::vector<unsigned char>b((std::istreambuf_iterator<char>(f)),{});uint64_t bits=uint64_t(b.size())*8;b.push_back(128);while(b.size()%64!=56)b.push_back(0);for(int i=7;i>=0;--i)b.push_back((bits>>(i*8))&255);
 uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
 for(size_t q=0;q<b.size();q+=64){uint32_t w[64];for(int i=0;i<16;++i)w[i]=(uint32_t(b[q+4*i])<<24)|(uint32_t(b[q+4*i+1])<<16)|(uint32_t(b[q+4*i+2])<<8)|b[q+4*i+3];for(int i=16;i<64;++i){uint32_t a=rr(w[i-15],7)^rr(w[i-15],18)^(w[i-15]>>3),z=rr(w[i-2],17)^rr(w[i-2],19)^(w[i-2]>>10);w[i]=w[i-16]+a+w[i-7]+z;}
 uint32_t a=h[0],c=h[2],bb=h[1],d=h[3],e=h[4],ff=h[5],g=h[6],hh=h[7];for(int i=0;i<64;++i){uint32_t s=rr(e,6)^rr(e,11)^rr(e,25),ch=(e&ff)^(~e&g),t=hh+s+ch+K[i]+w[i],s0=rr(a,2)^rr(a,13)^rr(a,22),maj=(a&bb)^(a&c)^(bb&c),t2=s0+maj;hh=g;g=ff;ff=e;e=d+t;d=c;c=bb;bb=a;a=t+t2;}h[0]+=a;h[1]+=bb;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=ff;h[6]+=g;h[7]+=hh;}
 const char* hex="0123456789abcdef";std::string out;for(auto z:h)for(int i=7;i>=0;--i)out+=hex[(z>>(i*4))&15];return out;}
const std::string* gs(const J* j){return j?j->s():nullptr;}
bool hexn(std::string s,size_t n){if(s.size()!=n)return false;for(char c:s)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;return true;}
}}
engine::RuntimeManifestVerification engine::verify_runtime_package_manifest_content(const std::string& content,const std::string& root){
 RuntimeManifestVerification r;auto err=[&](std::string s){r.errors.push_back(std::move(s));};
 if(content.size()>4*1024*1024){err("Manifest exceeds 4 MiB.");return r;}
 Parser p{content};J j;if(!p.parse(j)){err("Invalid JSON: "+p.err);return r;}
 auto field=[&](const J* o,const char* k,const std::string& label){auto s=gs(o?o->get(k):nullptr);if(!s||s->empty()){err(label+" missing or not a string.");return std::string{};}return *s;};
 auto n=j.get("schema_version");if(!n||!n->n()||*n->n()!=1)err("schema_version must be 1.");
 r.package_id=field(&j,"package_id","package_id");
 const J* t=j.get("target");if(field(t,"os","target.os")!="android")err("Target OS must be android.");if(field(t,"abi","target.abi")!="arm64-v8a")err("Target ABI must be arm64-v8a.");if(field(t,"host_libc","target.host_libc")!="bionic")err("Target host_libc must be bionic; glibc binaries are not accepted as Android-native Wine host binaries.");auto api=t?t->get("minimum_android_api"):nullptr;if(!api||!api->n()||*api->n()<26||*api->n()>1000)err("minimum_android_api must be >= 26.");
 const J* in=j.get("integration");if(field(in,"cpu_translation","cpu_translation")!="fexcore")err("CPU translation must be fexcore.");if(field(in,"wine_mode","wine_mode")!="wow64-arm64ec")err("Wine mode must be wow64-arm64ec.");
 auto cs=j.get("components");auto arr=cs?cs->a():nullptr;if(!arr){err("components must be an array.");return r;}
 std::error_code ec;auto base=std::filesystem::canonical(root,ec);if(ec||!std::filesystem::is_directory(base)){err("Package root is not a directory.");return r;}
 std::set<std::string> required{"wine","fex-arm64ec","fex-wow64"},seen;
 for(const auto& c:*arr){std::string id=field(&c,"id","component.id");if(!required.count(id)){err("Unknown component: "+id);continue;}if(!seen.insert(id).second){err("Duplicate component: "+id);continue;}
 auto src=field(&c,"source",id+".source");if(src.rfind("https://",0)!=0)err(id+" source must be HTTPS.");if(!hexn(field(&c,"revision",id+".revision"),40))err(id+" revision must be 40 hex characters.");
 field(&c,"version",id+".version");field(&c,"build_id",id+".build_id");field(&c,"license",id+".license");field(&c,"target_triple",id+".target_triple");
 auto aj=c.get("artifacts");auto aa=aj?aj->a():nullptr;if(!aa||aa->empty()){err(id+" artifacts must be a non-empty array.");continue;}
 for(const auto& a:*aa){auto role=field(&a,"role","artifact.role"),rel=field(&a,"path","artifact.path"),hs=field(&a,"sha256","artifact.sha256");if(!hexn(hs,64)){err(id+" artifact SHA-256 must be 64 hex characters.");continue;}
 std::filesystem::path rp(rel);if(rel.empty()||rp.is_absolute()){err("Artifact path must be relative.");continue;}bool traversal=false;for(const auto& part:rp)if(part==".."||part==".")traversal=true;if(traversal){err("Artifact path traversal rejected: "+rel);continue;}
 auto full=std::filesystem::canonical(base/rp,ec);if(ec){ec.clear();err("Artifact missing: "+rel);continue;}auto bi=base.begin(),fi=full.begin();for(;bi!=base.end()&&fi!=full.end()&&*bi==*fi;++bi,++fi){}if(bi!=base.end()){err("Artifact escapes package root: "+rel);continue;}if(!std::filesystem::is_regular_file(full)){err("Artifact is not a regular file: "+rel);continue;}
 auto actual=digest(full);std::string expected=hs;for(char& x:expected)if(x>='A'&&x<='F')x=char(x-'A'+'a');if(actual.empty()||actual!=expected){err("SHA-256 mismatch: "+rel);continue;}r.artifacts.push_back({id,role,rel,expected});
 }}
 for(auto& id:required)if(!seen.count(id))err("Required component missing: "+id);
 r.valid=r.errors.empty();return r;
}

engine::RuntimeManifestVerification engine::verify_runtime_package_manifest(const std::string& manifest_path,const std::string& package_root) {
    std::ifstream f(manifest_path,std::ios::binary);
    if(!f){ RuntimeManifestVerification r; r.errors.emplace_back("Cannot open manifest."); return r; }
    std::string raw((std::istreambuf_iterator<char>(f)),{});
    return verify_runtime_package_manifest_content(raw,package_root);
}

engine::RuntimeManifestVerification engine::verify_runtime_package_content(const std::string& manifest_content,const std::string& package_root) {
    auto result = verify_runtime_package_manifest_content(manifest_content, package_root);
    if (!result.valid) return result;

    const RuntimeArtifactRecord* wine = nullptr;
    const RuntimeArtifactRecord* arm64ec = nullptr;
    const RuntimeArtifactRecord* wow64 = nullptr;
    std::vector<const RuntimeArtifactRecord*> wine_libraries;
    for (const auto& artifact : result.artifacts) {
        const RuntimeArtifactRecord** slot = nullptr;
        if (artifact.role == "wine-host") {
            if (artifact.component_id != "wine")
                result.errors.emplace_back("wine-host artifact must belong to the wine component.");
            slot = &wine;
        } else if (artifact.role == "wine-library") {
            if (artifact.component_id != "wine")
                result.errors.emplace_back("wine-library artifacts must belong to the wine component.");
            wine_libraries.push_back(&artifact);
        } else if (artifact.role == "fex-arm64ec") {
            if (artifact.component_id != "fex-arm64ec")
                result.errors.emplace_back("fex-arm64ec artifact must belong to the fex-arm64ec component.");
            slot = &arm64ec;
        } else if (artifact.role == "fex-wow64") {
            if (artifact.component_id != "fex-wow64")
                result.errors.emplace_back("fex-wow64 artifact must belong to the fex-wow64 component.");
            slot = &wow64;
        } else {
            result.errors.emplace_back("Unsupported runtime artifact role: " + artifact.role);
            continue;
        }
        if (slot != nullptr) {
            if (*slot) result.errors.emplace_back("Duplicate runtime artifact role: " + artifact.role);
            else *slot = &artifact;
        }
    }
    if (!wine) result.errors.emplace_back("Required artifact role wine-host is missing.");
    if (!arm64ec) result.errors.emplace_back("Required artifact role fex-arm64ec is missing.");
    if (!wow64) result.errors.emplace_back("Required artifact role fex-wow64 is missing.");
    if (!result.errors.empty()) { result.valid = false; return result; }

    const auto root = std::filesystem::canonical(package_root);
    const auto validate_bionic_elf = [&](const RuntimeArtifactRecord& artifact,
                                         const std::string& label) {
        const auto path = (root / artifact.relative_path).string();
        const auto elf = inspect_elf_binary(path);
        if (!elf.valid_elf || elf.architecture != BinaryArchitecture::AArch64) {
            result.errors.emplace_back(label + " must be a valid AArch64 ELF image.");
            return;
        }
        const auto bionic = inspect_android_bionic_elf(path);
        if (!bionic.valid_elf || !bionic.passes_android_bionic_screen) {
            result.errors.emplace_back(label + " failed Android Bionic ELF preflight: " + bionic.error);
        }
    };
    validate_bionic_elf(*wine, "wine-host");
    for (const auto* library : wine_libraries) {
        validate_bionic_elf(*library, "wine-library " + library->relative_path);
    }

    const auto ec_pe = inspect_pe_binary((root / arm64ec->relative_path).string());
    if (!ec_pe.valid_pe || ec_pe.machine != PeMachine::Arm64Ec)
        result.errors.emplace_back("fex-arm64ec must be a valid ARM64EC PE image (0xA641).");
    const auto wow_pe = inspect_pe_binary((root / wow64->relative_path).string());
    if (!wow_pe.valid_pe || wow_pe.machine != PeMachine::Arm64)
        result.errors.emplace_back("fex-wow64 must be a valid ARM64 PE image (0xAA64).");
    result.valid = result.errors.empty();
    return result;
}

engine::RuntimeManifestVerification engine::verify_runtime_package(const std::string& manifest_path,const std::string& package_root) {
    std::ifstream f(manifest_path,std::ios::binary);
    if(!f){ RuntimeManifestVerification r; r.errors.emplace_back("Cannot open manifest."); return r; }
    std::string raw((std::istreambuf_iterator<char>(f)),{});
    return verify_runtime_package_content(raw,package_root);
}
