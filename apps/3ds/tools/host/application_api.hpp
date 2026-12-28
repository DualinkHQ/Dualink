// SPDX-License-Identifier: GPL-2.0-only
#pragma once
// Unit-test substitutes for AM, APT and RomFS. No install, launch or IPC runs on a host.
#include <3ds.h>
#include <cassert>
#include <cstring>
#include <vector>
using u8=uint8_t;
using u16=uint16_t;
using Handle=u32;
using Result=int;
using NS_APPID=int;
struct AM_TitleInfo { u64 titleID{}; u16 version{}; };
constexpr int APPID_NONE=0, MEDIATYPE_SD=1, RUNFLAG_APTWORKAROUND=1, RUNFLAG_APTREINIT=2;
namespace simulation {
inline constexpr u64 selectorId=0x000400000eb00000ULL;
inline bool active=true, registered=true, permitted=true, installed=false, pending=false;
inline bool shortWrite=false, finishFail=false, collision=false;
inline bool homebrew=false, romfs=false, mounted=false;
inline u16 version=2263;
inline int flags=0, sessions=0, installs=0, cancellations=0, completions=0, launches=0;
inline std::vector<u8> bytes;
}
inline bool envIsHomebrew() { return simulation::homebrew; }
inline Result romfsMountSelf(const char *name) {
    assert(!simulation::mounted && !std::strcmp(name,"dlsetup"));
    if (!simulation::romfs) return -1;
    simulation::mounted=true;
    return 0;
}
inline Result romfsUnmount(const char *name) {
    assert(simulation::mounted && !std::strcmp(name,"dlsetup"));
    simulation::mounted=false;
    return 0;
}
inline int envGetSystemRunFlags() { return simulation::flags; }
inline bool aptIsActive() { return simulation::active; }
inline bool aptShouldClose() { return !simulation::active; }
inline NS_APPID aptGetMenuAppID() { return 1; }
inline int APT_IsRegistered(NS_APPID, bool *out) { *out=simulation::registered; return 0; }
inline void aptSetChainloader(u64 id, int media) {
    assert(id==simulation::selectorId && media==MEDIATYPE_SD && simulation::installed);
    simulation::launches++;
}
inline Result amInit() {
    if (!simulation::permitted) return -1;
    assert(simulation::sessions==0);
    ++simulation::sessions;
    return 0;
}
inline void amExit() { assert(simulation::sessions==1); --simulation::sessions; }
inline Result AM_GetNumPendingTitles(u32 *count,int media) {
    assert(media==MEDIATYPE_SD);
    *count=simulation::pending;
    return 0;
}
inline Result AM_GetPendingTitleList(u32 *size,u64 *ids,u32 count,int media) {
    assert(count==1 && media==MEDIATYPE_SD);
    *size=1;
    ids[0]=simulation::selectorId;
    return 0;
}
inline Result AM_GetTitleCount(int media,u32 *out) {
    assert(media==MEDIATYPE_SD);
    *out=1+simulation::installed;
    return 0;
}
inline Result AM_GetTitleList(u32 *size,int media,u32 count,u64 *ids) {
    assert(media==MEDIATYPE_SD);
    *size=count;
    ids[0]=0x000400000fd41b00ULL;
    if (simulation::installed) ids[1]=simulation::selectorId;
    return 0;
}
inline Result AM_GetTitleInfo(int media,int count,u64 *ids,AM_TitleInfo *info) {
    assert(media==MEDIATYPE_SD && count==1 && *ids==simulation::selectorId);
    info->titleID=*ids;
    info->version=simulation::version;
    return 0;
}
inline Result AM_GetTitleProductCode(int media,u64 id,char *code) {
    assert(media==MEDIATYPE_SD && id==simulation::selectorId);
    std::strcpy(code,simulation::collision?"CTR-P-TEST":"CTR-P-BNTR");
    return 0;
}
inline Result AM_StartCiaInstall(int media,Handle *out) {
    assert(media==MEDIATYPE_SD && !simulation::installed && !simulation::pending);
    *out=15;
    simulation::bytes.clear();
    ++simulation::installs;
    return 0;
}
inline Result FSFILE_Write(Handle file,u32 *wrote,u64 pos,const u8 *data,u32 size,int) {
    assert(file==15 && pos==simulation::bytes.size());
    *wrote=size-simulation::shortWrite;
    simulation::bytes.insert(simulation::bytes.end(),data,data+*wrote);
    return 0;
}
inline Result AM_CancelCIAInstall(Handle file) {
    assert(file==15);
    ++simulation::cancellations;
    return 0;
}
inline Result AM_FinishCiaInstall(Handle file) {
    assert(file==15 && simulation::bytes.size()==2040768);
    if (simulation::finishFail) return -2;
    ++simulation::completions;
    simulation::installed=true;
    return 0;
}
