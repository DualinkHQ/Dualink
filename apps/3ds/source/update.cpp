// SPDX-License-Identifier: GPL-2.0-only
#include "update.hpp"
#include "download.hpp"
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <new>
#include <sys/stat.h>

namespace pad {
namespace {
constexpr u64 dualinkId=0x000400000fd41b00ULL;
constexpr char ciaPath[]="/3ds/Dualink/update.cia.part";
bool writeVerified(const std::string &path,const dl::release::Asset &asset,const uint8_t *image){
    FILE *out=fopen(path.c_str(),"wb");
    if(!out)return false;
    bool ok=fwrite(image,1,asset.size,out)==asset.size;
    ok=fclose(out)==0 && ok;
    if(!ok)return false;
    FILE *in=fopen(path.c_str(),"rb");
    if(!in)return false;
    uint8_t buf[8192];
    for(size_t offset=0;ok && offset<asset.size;){
        size_t n=std::min<size_t>(sizeof buf,asset.size-offset);
        ok=fread(buf,1,n,in)==n && std::memcmp(buf,image+offset,n)==0;
        offset+=n;
    }
    ok=ok && fgetc(in)==EOF && !ferror(in);
    fclose(in);
    return ok;
}
}
void Updater::init(const char *path){
    if(!envIsHomebrew()){
        target=dl::release::Target::Cia;
        return;
    }
    if(path && std::strncmp(path,"sdmc:/",6)==0)executable=path;
    else if(path && path[0]=='/')executable=std::string("sdmc:")+path;
    if(executable.size()<11 || executable.find("..")!=std::string::npos ||
       strcasecmp(executable.c_str()+executable.size()-5,".3dsx"))executable.clear();
}
Updater::~Updater(){cancel();join();}
void Updater::join(){
    if(worker){threadJoin(worker,UINT64_MAX);threadFree(worker);worker=nullptr;}
}
void Updater::cancel(){stopped=true;}
void Updater::check(){
    if(busy() || state()==State::Installing || state()==State::Installed)return;
    join();
    image.reset();
    asset={};
    serviceError=0;
    progress=0;
    stopped=false;
    stage=State::Checking;
    worker=threadCreate([](void *p){
        auto &self=*static_cast<Updater *>(p);
        const State result=self.run();
        if(result!=State::Ready || self.stopped)self.image.reset();
        self.stage=self.stopped?State::Idle:result;
    },this,192*1024,0x31,-2,false);
    if(!worker)stage=State::NoSpace;
}
bool Updater::verified() const {
    std::array<uint8_t,32> hash{};
    return image && mbedtls_sha256(image.get(),asset.size,hash.data(),0)==0 && hash==asset.hash;
}
Updater::State Updater::run(){
    using namespace dl::release;
    uint8_t manifest[manifestSize];
    auto failure=[](download::Result result){
        using R=download::Result;
        switch(result){
        case R::Dns:return State::Dns;
        case R::Tcp:return State::Tcp;
        case R::Time:return State::Time;
        case R::Certificate:return State::Certificate;
        case R::Tls:return State::Tls;
        case R::Http:case R::NotFound:return State::Http;
        default:return State::Network;
        }
    };
    auto result=download::get(manifestUrl,manifest,sizeof manifest,stopped,progress);
    if(result==download::Result::NotFound)return State::Empty;
    if(result!=download::Result::Ok)return failure(result);
    switch(dl::release::check(manifest,sizeof manifest,target,asset)){
    case Check::Current:return State::Current;
    case Check::Invalid:return State::Invalid;
    case Check::Newer:break;
    }
    if(!isCia() && executable.empty())return State::WrongTarget;
    image.reset(new(std::nothrow) uint8_t[asset.size]);
    if(!image)return State::NoSpace;
    progress=0;
    stage=State::Downloading;
    result=download::get(asset.url,image.get(),asset.size,stopped,progress);
    if(result!=download::Result::Ok)return failure(result);
    return verified()?State::Ready:State::Invalid;
}
void Updater::install(){
    if(state()!=State::Ready)return;
    join();
    if(!verified()){stage=State::Invalid;return;}
    stage=State::Installing;
    const bool sleep=aptIsSleepAllowed();
    aptSetSleepAllowed(false);
    const auto result=isCia()?installCia():installHomebrew();
    aptSetSleepAllowed(sleep);
    image.reset();
    stage=result;
}
Updater::State Updater::installHomebrew(){
    if(executable.empty() || std::memcmp(image.get(),"3DSX",4)!=0)return State::WrongTarget;
    FILE *current=fopen(executable.c_str(),"rb");
    if(!current)return State::WrongTarget;
    char header[4];
    bool ok=fread(header,1,4,current)==4 && std::memcmp(header,"3DSX",4)==0;
    fclose(current);
    if(!ok)return State::WrongTarget;
    const auto temp=executable+".new", backup=executable+".bak";
    if(!writeVerified(temp,asset,image.get())){remove(temp.c_str());return State::NoSpace;}
    remove(backup.c_str());
    if(rename(executable.c_str(),backup.c_str())){remove(temp.c_str());return State::InstallFailed;}
    if(rename(temp.c_str(),executable.c_str())){
        rename(backup.c_str(),executable.c_str());
        remove(temp.c_str());
        return State::InstallFailed;
    }
    return State::Installed;
}
Updater::State Updater::installCia(){
    u64 current{};
    Result rc=APT_GetProgramID(&current);
    if(R_FAILED(rc) || current!=dualinkId)return State::WrongTarget;
    const std::string staging=std::string("sdmc:")+ciaPath;
    if(!writeVerified(staging,asset,image.get())){remove(staging.c_str());return State::NoSpace;}
    rc=amInit();
    if(R_FAILED(rc)){
        remove(staging.c_str());
        serviceError=rc;
        return State::InstallFailed;
    }
    Handle file{};
    AM_TitleInfo info{},installed{};
    rc=FSUSER_OpenFileDirectly(&file,ARCHIVE_SDMC,fsMakePath(PATH_EMPTY,""),
                               fsMakePath(PATH_ASCII,ciaPath),FS_OPEN_READ,0);
    if(R_SUCCEEDED(rc)){
        rc=AM_GetCiaFileInfo(MEDIATYPE_SD,&info,file);
        FSFILE_Close(file);
    }
    remove(staging.c_str());
    if(R_SUCCEEDED(rc))rc=AM_GetTitleInfo(MEDIATYPE_SD,1,&current,&installed);
    if(R_SUCCEEDED(rc) && (info.titleID!=dualinkId || installed.titleID!=dualinkId || info.version<=installed.version)){
        amExit();
        return State::WrongTarget;
    }
    // Never delete the installed title. Only write the signed, in-memory
    // copy after checking both title IDs, on SD media only.
    Handle transaction{};
    if(R_SUCCEEDED(rc))rc=AM_StartCiaInstallOverwrite(&transaction,MEDIATYPE_SD);
    if(R_SUCCEEDED(rc)){
        for(u32 offset=0;offset<asset.size;){
            const u32 n=std::min<u32>(65536,asset.size-offset);
            u32 written=0;
            rc=FSFILE_Write(transaction,&written,offset,image.get()+offset,n,FS_WRITE_FLUSH);
            if(R_FAILED(rc) || written!=n){
                serviceError=rc;
                AM_CancelCIAInstall(transaction);
                amExit();
                return State::InstallFailed;
            }
            offset+=n;
        }
        rc=AM_FinishCiaInstall(transaction);
    }
    amExit();
    if(R_FAILED(rc)){serviceError=rc;return State::InstallFailed;}
    return State::Installed;
}
}
