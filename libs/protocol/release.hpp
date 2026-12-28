#pragma once
#include "version.hpp"
#include "release_key.hpp"
#include "wire.hpp"
#include <mbedtls/ecdsa.h>
#include <mbedtls/sha256.h>
#include <algorithm>
#include <cstring>
#include <string>

namespace dl::release {
// DLU1 | major, minor, patch, reserved | 3 x (u32be length, SHA-256) | P1363 signature.
enum class Target { Windows, Cia, Homebrew };
constexpr size_t signedSize=116, manifestSize=signedSize+64;
constexpr char manifestUrl[]="https://github.com/DualinkHQ/Dualink/releases/latest/download/Dualink.update";
struct Asset {
    std::string version;
    uint32_t size=0;
    std::array<Byte,32> hash{};
    std::string url;
};
constexpr unsigned versionNumber(const char *text) {
    unsigned result=0;
    for(int i=0;i<3;i++){
        if(*text<'0'||*text>'9')return 0;
        unsigned n=0;
        do {
            n=n*10+unsigned(*text++-'0');
            if(n>255)return 0;
        } while(*text>='0'&&*text<='9');
        result=result*256+n;
        if(*text++!=(i==2?'\0':'.'))return 0;
    }
    return result;
}
static_assert(versionNumber(DUALINK_VERSION)>0);

inline bool authentic(const Byte *data, size_t size) {
    if(size!=manifestSize || std::memcmp(data,"DLU1",4)!=0 || data[7]!=0)return false;
    static_assert(sizeof publicKey==131);
    Byte key[65], digest[32];
    auto digit=[](char c){return c<='9'?c-'0':c-'A'+10;};
    for(size_t i=0;i<65;++i)key[i]=Byte(16*digit(publicKey[i*2])+digit(publicKey[i*2+1]));
    mbedtls_ecp_group group;
    mbedtls_ecp_point point;
    mbedtls_mpi r,s;
    mbedtls_ecp_group_init(&group);
    mbedtls_ecp_point_init(&point);
    mbedtls_mpi_init(&r);
    mbedtls_mpi_init(&s);
    const bool ok=mbedtls_sha256(data,signedSize,digest,0)==0 &&
        mbedtls_ecp_group_load(&group,MBEDTLS_ECP_DP_SECP256R1)==0 &&
        mbedtls_ecp_point_read_binary(&group,&point,key,sizeof key)==0 &&
        mbedtls_ecp_check_pubkey(&group,&point)==0 &&
        mbedtls_mpi_read_binary(&r,data+signedSize,32)==0 &&
        mbedtls_mpi_read_binary(&s,data+signedSize+32,32)==0 &&
        mbedtls_ecdsa_verify(&group,digest,sizeof digest,&point,&r,&s)==0;
    mbedtls_mpi_free(&s);
    mbedtls_mpi_free(&r);
    mbedtls_ecp_point_free(&point);
    mbedtls_ecp_group_free(&group);
    return ok;
}
enum class Check { Invalid, Current, Newer };
inline Check check(const Byte *data, size_t size, Target target, Asset &asset,
                   unsigned installed=versionNumber(DUALINK_VERSION)) {
    asset={};
    if(!authentic(data,size))return Check::Invalid;
    const unsigned version=get32(data+4)>>8;
    if(version<=installed)return Check::Current;
    const auto offset=8+36*static_cast<unsigned>(target);
    const auto length=get32(data+offset);
    if(length<1024 || length>(target==Target::Windows?160U:12U)*1024*1024)return Check::Invalid;
    asset.size=length;
    asset.version=std::to_string(data[4])+"."+std::to_string(data[5])+"."+std::to_string(data[6]);
    std::copy_n(data+offset+4,32,asset.hash.begin());
    const char *name=target==Target::Windows?"Dualink-Setup.exe":target==Target::Cia?"Dualink.cia":"Dualink.3dsx";
    asset.url="https://github.com/DualinkHQ/Dualink/releases/download/v"+asset.version+"/"+name;
    return Check::Newer;
}
}
