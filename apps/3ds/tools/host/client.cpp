// SPDX-License-Identifier: GPL-2.0-only
#include "storage.hpp"
#include <cassert>
#include <iostream>
#include <sys/stat.h>

void storageChecks();

int main(int argc, char **argv) {
    using namespace pad;
    assert(argc==2);
    std::string purpose=argv[1];
    mkdir("sdmc:",0700);
    if (purpose=="storage") {
        storageChecks();
        return 0;
    }
    if (purpose=="cancel-connect") {
        Link link;
        for (int i=0;i<5;++i) {
            link.connectTo("127.0.0.1",Bytes(32,7),{0,4,'T'});
            const u64 limit=osGetTime()+2000;
            while(link.state==LinkState::Connecting && osGetTime()<limit) svcSleepThread(1000000);
            assert(link.state==LinkState::Handshake);
            link.requestStop();
            link.disconnect();
            assert(link.state==LinkState::Idle && osGetTime()<limit);
        }
        return 0;
    }
    Preferences pref;
    const bool seed=purpose=="seed";
    const bool wrong=purpose=="wrong";
    const bool replay=purpose=="replay";
    if (seed || wrong) {
        pref.key.resize(32);
        std::cin.read(reinterpret_cast<char *>(pref.key.data()),32);
        assert(std::cin);
    } else {
        assert(pref.load() && pref.key.size()==32 && pref.address=="127.0.0.1");
    }
    Link link;
    Storage sd(link);
    link.connectTo("127.0.0.1",pref.key,{0,4,'S','I','M'});
    u64 deadline=osGetTime()+15000;
    while (osGetTime()<deadline) {
        if (link.state==LinkState::Auth && wrong) return 0;
        if (link.state==LinkState::Invalid && replay) return 0;
        assert(link.state<LinkState::Unreachable);
        Message packet;
        while (link.pop(packet)) {
            if (packet.type==Type::Welcome) {
                if (seed) {
                    assert(packet.body.empty());
                    pref.address="127.0.0.1";
                    for (int i=0;i<languageCount;++i) {
                        pref.language=static_cast<Language>(i);
                        pref.automaticUpdates=i%2==0;
                        pref.muted=true;
                        pref.gyro=true;
                        pref.profile=2;
                        assert(pref.save());
                        Preferences loaded;
                        assert(loaded.load() && loaded.language==pref.language);
                        assert(loaded.automaticUpdates==pref.automaticUpdates);
                        assert(loaded.key==pref.key && loaded.address==pref.address);
                        assert(loaded.video && loaded.muted && loaded.gyro && loaded.profile==2);
                    }
                }
                assert(link.send(Type::Input,Bytes(24,0)));
                assert(!link.send(Type::Lid,{}));
                assert(!link.send(Type::Lid,{4}));
                for (Byte event=0;event<=3;++event) assert(link.send(Type::Lid,{event}));
            } else if (packet.type==Type::Status) {
                assert(packet.body==Bytes{42});
                if (purpose=="game") {
                    assert(!link.send(Type::Game,{1}));
                    link.handoff();
                    assert(link.state==LinkState::Idle);
                    return 0;
                }
                if (purpose=="saved") {
                    link.suspendInput();
                    assert(link.send(Type::Lid,{1}));
                    assert(link.send(Type::Lid,{0}));
                }
                link.disconnect();
                return 0;
            } else assert(sd.consume(packet.type,packet.body));
        }
        sd.tick(osGetTime());
        svcSleepThread(1000000);
    }
    return 1;
}
