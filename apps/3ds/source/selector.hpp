// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <3ds.h>
#include <mbedtls/sha256.h>
#include <cstdio>
#include <memory>

namespace pad {
// The v0.3.9.0 regular selector and Mode3 are distinct packages.
// Only our own read-only RomFS or the local SD installer folder is used.
class Selector {
public:
    enum class State { Idle, Checking, Consent, Installing, Ready, Missing, Invalid,
                       Unavailable, Conflict, NoSpace, Failed, Manual, ChooseHR };
    static constexpr u64 title=0x000400000eb00000ULL;
    static constexpr u16 version=2263;
    static constexpr u32 length=2040768;
    static constexpr const char *path="sdmc:/cias/BootNTRSelector-PabloMK7-Banner.cia";
    static constexpr const char *embedded="dlsetup:/BootNTRSelector-PabloMK7-Banner.cia";
    Selector() { mbedtls_sha256_init(&digest); }
    ~Selector();
    Selector(const Selector &) = delete;
    State state() const { return step; }
    bool active() const { return step!=State::Idle; }
    bool importing() const { return step==State::Installing; }
    bool bundled() const { return fromBundle; }
    unsigned percent() const { return offset*100/length; }
    u32 error() const { return errorCode; }
    void begin();
    void confirm();
    void advance();
    void cancel();
    bool schedule(bool preferHR);
    void openNormally();
private:
    State step{State::Idle};
    std::unique_ptr<u8[]> package;
    FILE *file{};
    Handle transfer{};
    bool service{};
    bool mounted{}, fromBundle{}, normalLaunch{};
    mbedtls_sha256_context digest{};
    u32 offset{}, errorCode{};
    bool query(Result result);
    State inspect();
    bool canSwitch();
    void closePackage();
    void releaseService();
    void finish(State result);
};
}
