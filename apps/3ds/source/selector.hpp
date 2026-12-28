#pragma once
#include <3ds.h>
#include <mbedtls/sha256.h>
#include <cstdio>
#include <memory>

namespace pad {
// The v0.3.9.0 regular selector and Mode3 are distinct packages.
// The package stays on the user's own SD, outside the shared directory.
class Selector {
public:
    enum class State { Idle, Checking, Consent, Installing, Ready, Missing, Invalid,
                       Unavailable, Conflict, NoSpace, Failed, Manual };
    static constexpr u64 title=0x000400000eb00000ULL;
    static constexpr u16 version=2263;
    static constexpr u32 length=2040768;
    static constexpr const char *path="sdmc:/cias/BootNTRSelector-PabloMK7-Banner.cia";
    Selector() { mbedtls_sha256_init(&digest); }
    ~Selector();
    Selector(const Selector &) = delete;
    State state() const { return step; }
    bool active() const { return step!=State::Idle; }
    bool importing() const { return step==State::Installing; }
    unsigned percent() const { return offset*100/length; }
    u32 error() const { return errorCode; }
    void begin();
    void confirm();
    void advance();
    void cancel();
    bool schedule();
private:
    State step{State::Idle};
    std::unique_ptr<u8[]> package;
    FILE *file{};
    Handle transfer{};
    bool service{};
    mbedtls_sha256_context digest{};
    u32 offset{}, errorCode{};
    bool query(Result result);
    State inspect();
    bool canSwitch();
    void releaseService();
    void finish(State result);
};
}
