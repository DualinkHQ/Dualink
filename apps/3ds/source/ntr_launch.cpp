// SPDX-License-Identifier: GPL-2.0-only
#include "ntr_launch.hpp"
#include "ntr/payload_patch.hpp"
#include <cstdio>
#include <cstring>

extern "C" {
void ntrInit(void);
bool ntrIsNew3DS(void);
Result bnBootNTR(void);
extern char *g_primary_error, *g_secondary_error, *g_third_error;
extern bool g_exit, g_modified;
extern const unsigned char ntr_payload_boot_begin[], ntr_payload_boot_end[];
extern const unsigned char ntr_payload_menu_begin[], ntr_payload_menu_end[];
extern const unsigned char ntr_payload_pm_begin[], ntr_payload_pm_end[];
extern const unsigned char ntr_payload_nwm_begin[], ntr_payload_nwm_end[];
extern const unsigned char ntr_payload_game_begin[], ntr_payload_game_end[];
extern const unsigned char ntr_payload_nwm_o3ds_begin[], ntr_payload_nwm_o3ds_end[];
extern const unsigned char ntr_payload_csnd_begin[], ntr_payload_csnd_end[];
int createDir(const char *path);
}

namespace pad {
namespace {
constexpr const char *binariesPath="/3ds/Dualink/ntr/";
constexpr const char *pluginPath="/3ds/Dualink/ntr/plugin/";
constexpr const char *sdDir="sdmc:/3ds/Dualink/ntr/";
struct Entry { const char *name; const unsigned char *begin, *end; };
const Entry entries[]={
    {"ntr.hr.boot.bin",ntr_payload_boot_begin,ntr_payload_boot_end},
    {"ntr.hr.menu.bin",ntr_payload_menu_begin,ntr_payload_menu_end},
    {"ntr.hr.pm.bin",ntr_payload_pm_begin,ntr_payload_pm_end},
    {"ntr.hr.nwm.bin",ntr_payload_nwm_begin,ntr_payload_nwm_end},
    {"ntr.hr.game.bin",ntr_payload_game_begin,ntr_payload_game_end},
    {"ntr.hr.nwm.o3ds.bin",ntr_payload_nwm_o3ds_begin,ntr_payload_nwm_o3ds_end},
    {"ntr.hr.csnd.bin",ntr_payload_csnd_begin,ntr_payload_csnd_end},
};
constexpr unsigned count=sizeof(entries)/sizeof(entries[0]);
}

unsigned NtrLaunch::percent() const {
    if (step==State::Booting) return 100;
    return index*100/count;
}
void NtrLaunch::setError() {
    const char *parts[]={g_primary_error,g_secondary_error,g_third_error};
    std::size_t used=0;
    for (const char *part:parts) {
        if (!part) continue;
        if (used && used+3<sizeof(message)) { message[used++]=' '; message[used++]='/'; message[used++]=' '; }
        for (; *part && used+1<sizeof(message); ++part) message[used++]=*part=='\n'?' ':*part;
    }
    message[used]=0;
    if (!used) std::snprintf(message,sizeof message,"%s",step==State::WriteFailed?"SD write failed":"boot failed");
}
void NtrLaunch::begin() {
    if (step==State::NeedsReboot) return;
    ntrInit();
    index=0;
    message[0]=0;
    step=State::Preparing;
    if (createDir(binariesPath)!=0 || createDir(pluginPath)!=0) {
        step=State::WriteFailed;
        setError();
    }
}
void NtrLaunch::advance() {
    if (step==State::Preparing) {
        if (index>=count) { step=State::Booting; return; }
        const auto &e=entries[index];
        char path[64];
        std::snprintf(path,sizeof path,"%s%s",sdDir,e.name);
        const NtrPayload payload{e.name,e.begin,static_cast<std::size_t>(e.end-e.begin)};
        if (!writeNtrPayload(payload,path,binariesPath,pluginPath,ntrIsNew3DS())) {
            step=State::WriteFailed;
            setError();
            return;
        }
        if (++index>=count) step=State::Booting;
    } else if (step==State::Booting) {
        const Result result=bnBootNTR();
        if (result==0 || g_exit) step=State::Ready;
        else if (g_modified) step=State::NeedsReboot;
        else step=State::BootFailed;
        if (step!=State::Ready) setError();
    }
}
void NtrLaunch::cancel() {
    if (step==State::NeedsReboot) return;
    step=State::Idle;
    index=0;
    message[0]=0;
}
}
