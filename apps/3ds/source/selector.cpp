#include "selector.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <new>
#include <sys/statvfs.h>

namespace pad {
namespace {
// Published SHA-256 of xzn/ntr-hr v0.3.9.0, regular BootNTR Selector.
constexpr std::array<u8,32> expected{
    0xee,0xd1,0x9b,0x0e,0x5c,0x9a,0x47,0xa0,0xf1,0x78,0x63,0xbe,0xe7,0x0d,0x33,0x22,
    0xb8,0xac,0x53,0x6b,0x98,0xc5,0x66,0x76,0x28,0x80,0x95,0x1e,0x66,0x8b,0xe8,0x2d
};
constexpr u32 block=64*1024;
}
Selector::~Selector() {
    cancel();
    mbedtls_sha256_free(&digest);
}
bool Selector::query(Result result) {
    if (R_SUCCEEDED(result)) return true;
    errorCode=static_cast<u32>(result);
    return false;
}
void Selector::releaseService() {
    if (transfer) { AM_CancelCIAInstall(transfer); transfer=0; }
    if (service) { amExit(); service=false; }
}
void Selector::closePackage() {
    if (file) { fclose(file); file=nullptr; }
    if (mounted) { romfsUnmount("dlsetup"); mounted=false; }
}
void Selector::finish(State result) {
    closePackage();
    releaseService();
    package.reset();
    step=result;
}
void Selector::cancel() {
    finish(State::Idle);
    fromBundle=false;
    offset=errorCode=0;
}
bool Selector::canSwitch() {
    // Some 3DSX hosts retain ownership of APT and ignore exit targets.
    if (envGetSystemRunFlags() & (RUNFLAG_APTWORKAROUND|RUNFLAG_APTREINIT)) return false;
    if (!aptIsActive() || aptShouldClose()) return false;
    NS_APPID home=aptGetMenuAppID();
    bool registered=false;
    return home!=APPID_NONE && query(APT_IsRegistered(home,&registered)) && registered;
}
Selector::State Selector::inspect() {
    if (!canSwitch()) return State::Manual;
    if (!service) {
        if (!query(amInit())) return State::Unavailable;
        service=true;
    }
    // A query failure is not evidence of an empty slot. Refuse any pending
    // import of this ID, including interrupted installations.
    for (bool pending : {true,false}) {
        u32 count=0, received=0;
        if (!query(pending ? AM_GetNumPendingTitles(&count,MEDIATYPE_SD)
                           : AM_GetTitleCount(MEDIATYPE_SD,&count)) || count>4096)
            return State::Unavailable;
        if (!count) continue;
        std::unique_ptr<u64[]> ids(new (std::nothrow) u64[count]);
        if (!ids || !query(pending ? AM_GetPendingTitleList(&received,ids.get(),count,MEDIATYPE_SD)
                                  : AM_GetTitleList(&received,MEDIATYPE_SD,count,ids.get()))
            || received!=count) return State::Unavailable;
        if (std::find(ids.get(),ids.get()+count,title)==ids.get()+count) continue;
        if (pending) return State::Conflict;
        AM_TitleInfo info{};
        u64 id=title;
        char product[17]{};
        if (!query(AM_GetTitleInfo(MEDIATYPE_SD,1,&id,&info)) ||
            !query(AM_GetTitleProductCode(MEDIATYPE_SD,title,product))) return State::Unavailable;
        if (info.titleID!=title || info.version!=version || std::strcmp(product,"CTR-P-BNTR")!=0)
            return State::Conflict;
        return State::Ready;
    }
    return State::Missing;
}
void Selector::begin() {
    cancel();
    auto found=inspect();
    releaseService();
    if (found!=State::Missing) { finish(found); return; }
    // Only look for setup media if the title is absent. The regular CIA
    // and 3DSX keep the existing SD-only flow.
    if (!envIsHomebrew() && R_SUCCEEDED(romfsMountSelf("dlsetup"))) {
        mounted=true;
        file=fopen(embedded,"rb");
        fromBundle=file!=nullptr;
        if (!file) closePackage();
    }
    if (!file) file=fopen(path,"rb");
    if (!file) { finish(State::Missing); return; }
    if (fseek(file,0,SEEK_END) || ftell(file)!=static_cast<long>(length) || fseek(file,0,SEEK_SET)) {
        finish(State::Invalid); return;
    }
    package.reset(new (std::nothrow) u8[length]);
    if (!package || mbedtls_sha256_starts(&digest,0)) { finish(State::Failed); return; }
    step=State::Checking;
}
void Selector::confirm() {
    if (step!=State::Consent || !package) return;
    // Import only the exact verified bytes in memory. Never reopen a path
    // between consent and the write, or replace a title that appeared since.
    auto found=inspect();
    if (found!=State::Missing) { finish(found==State::Ready?State::Conflict:found); return; }
    struct statvfs space{};
    if (!statvfs("sdmc:/",&space) && space.f_frsize &&
        u64(space.f_bavail)*space.f_frsize<length+512*1024) { finish(State::NoSpace); return; }
    Handle started{};
    if (!query(AM_StartCiaInstall(MEDIATYPE_SD,&started)) || !started) {
        finish(State::Unavailable); return;
    }
    transfer=started;
    offset=0;
    step=State::Installing;
}
void Selector::advance() {
    if (step!=State::Checking && step!=State::Installing) return;
    const u32 bytes=std::min(block,length-offset);
    if (step==State::Checking) {
        if (fread(package.get()+offset,1,bytes,file)!=bytes ||
            mbedtls_sha256_update(&digest,package.get()+offset,bytes)) { finish(State::Invalid); return; }
        offset+=bytes;
        if (offset==length) {
            std::array<u8,32> actual{};
            if (fgetc(file)!=EOF || ferror(file) || mbedtls_sha256_finish(&digest,actual.data()) ||
                actual!=expected) { finish(State::Invalid); return; }
            closePackage();
            step=State::Consent;
        }
        return;
    }
    u32 written{};
    if (!query(FSFILE_Write(transfer,&written,offset,package.get()+offset,bytes,0)) || written!=bytes) {
        finish(State::Failed); return;
    }
    offset+=bytes;
    if (offset==length) {
        // Finish consumes the import handle. Never retry or replace a title on failure.
        const Handle token=transfer;
        transfer=0;
        if (!query(AM_FinishCiaInstall(token))) { finish(State::Failed); return; }
        const State result=inspect();
        finish(result==State::Missing?State::Failed:result);
    }
}
bool Selector::schedule() {
    if (step!=State::Ready) return false;
    if (!canSwitch()) { finish(State::Manual); return false; }
    aptSetChainloader(title,MEDIATYPE_SD);
    return true;
}
}
