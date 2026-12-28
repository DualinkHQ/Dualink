// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <3ds.h>
#include <atomic>
#include <memory>
#include <release.hpp>

namespace pad {
class Updater {
public:
    enum class State { Idle, Checking, Current, Empty, Downloading, Ready, Installing, Installed,
                       Network, Invalid, NoSpace, InstallFailed, WrongTarget, Dns, Tcp, Time, Certificate, Tls, Http };
    void init(const char *path);
    ~Updater();
    void check();
    void cancel();
    void join();
    void install();
    State state() const { return stage.load(); }
    bool busy() const { auto s=state(); return s==State::Checking || s==State::Downloading; }
    bool isCia() const { return target==dl::release::Target::Cia; }
    int percent() const { return progress.load(); }
    const std::string &version() const { return asset.version; }
    unsigned error() const { return serviceError; }
private:
    dl::release::Target target=dl::release::Target::Homebrew;
    std::string executable;
    std::atomic<State> stage{State::Idle};
    std::atomic<int> progress{};
    std::atomic<bool> stopped{};
    Thread worker{};
    dl::release::Asset asset;
    std::unique_ptr<uint8_t[]> image;
    unsigned serviceError{};
    State run();
    State installCia();
    State installHomebrew();
    bool verified() const;
};
}
