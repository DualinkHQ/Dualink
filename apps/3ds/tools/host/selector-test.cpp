// SPDX-License-Identifier: GPL-2.0-only
#include "selector.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

// The launcher preference is separate from the title database. Use ordinary
// files under selector-test.py's scratch directory, never an actual SD card.
static void testLaunchChoice() {
    using namespace simulation;
    using pad::Selector;
    using S=Selector::State;
    constexpr char path[]="sdmc:/3ds/BootNTRSelector/config";
    constexpr char backup[]="sdmc:/3ds/Dualink/selector-v0390.bak";
    std::filesystem::create_directories("sdmc:/3ds/BootNTRSelector");
    std::filesystem::create_directories("sdmc:/3ds/Dualink");
    std::string config(544,0);
    config.replace(0,5,"\x9d\x72\x76\xb0\x04",5);
    config.replace(8,6,"sdmc:/");
    config.replace(264,13,"sdmc:/plugin/");
    config[529]=71;
    auto write=[&](const std::string &bytes){std::ofstream(path,std::ios::binary)<<bytes;};
    auto read=[](const char *file) {
        std::ifstream f(file,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f),{});
    };
    Selector flow;
    installed=true;
    flow.begin();
    assert(!flow.schedule(true)&&flow.state()==S::ChooseHR&&!std::filesystem::exists(path));
    pending=true;
    flow.openNormally();
    assert(flow.state()==S::Conflict&&!flow.schedule(true));
    pending=false;
    flow.begin();
    assert(!flow.schedule(true)&&flow.state()==S::ChooseHR);
    flow.openNormally();
    assert(flow.schedule(true)&&!std::filesystem::exists(path));
    for (auto bad:{config.substr(0,8),config+"x",std::string(544,0),
                   std::string(config).replace(0,1,"!"),std::string(config).replace(4,1,"!"),
                   std::string(config).replace(8,1,"!"),std::string(config).replace(270,250,250,'x')}) {
        write(bad);
        flow.begin();
        assert(!flow.schedule(true)&&flow.state()==S::ChooseHR);
        assert(read(path)==bad&&!std::filesystem::exists(backup));
    }
    write(config);
    flow.begin();
    assert(flow.schedule(false)&&read(path)==config&&!std::filesystem::exists(backup));
    collision=true;
    flow.begin();
    assert(!flow.schedule(true)&&read(path)==config);
    collision=false;
    flow.begin();
    registered=false;
    assert(!flow.schedule(true)&&read(path)==config);
    registered=true;
    std::ofstream(backup)<<"occupied";
    flow.begin();
    assert(!flow.schedule(true)&&read(path)==config&&read(backup)=="occupied");
    std::filesystem::remove(backup);
    flow.begin();
    assert(flow.schedule(true));
    std::string hr=config;
    hr[4]=16;
    assert(read(path)==hr&&read(backup)==config);
    flow.begin();
    assert(flow.schedule(true)&&read(path)==hr&&read(backup)==config);
    // Changing back to stock 3.6 in Selector is respected until the next
    // explicit Play on PC request. Keep the original backup and newer dates.
    config[529]=72;
    write(config);
    flow.begin();
    hr[529]=72;
    assert(flow.schedule(true)&&read(path)==hr&&read(backup)[529]==71);
    std::filesystem::remove(backup);
    config.resize(532);
    config[4]=0;
    write(config);
    flow.begin();
    assert(flow.schedule(true)&&read(path)==hr.substr(0,532)&&read(backup)==config);
    installed=false;
    launches=0;
    std::cout<<"Passed 3.6 HR selection, first use, settings protection and backup checks\n";
}

int main(int argc,char **argv) {
    using namespace simulation;
    using pad::Selector;
    using S=Selector::State;
    testLaunchChoice();
    Selector flow;
    assert(!flow.schedule(true));
    flags=RUNFLAG_APTREINIT;
    flow.begin(); assert(flow.state()==S::Manual);
    flags=0;
    registered=false;
    flow.begin(); assert(flow.state()==S::Manual);
    registered=true;
    permitted=false;
    flow.begin(); assert(flow.state()==S::Unavailable);
    permitted=true;
    pending=true;
    flow.begin(); assert(flow.state()==S::Conflict);
    pending=false;
    installed=true;
    collision=true;
    flow.begin(); assert(flow.state()==S::Conflict);
    collision=false;
    version=2264;
    flow.begin(); assert(flow.state()==S::Conflict);
    version=2263;
    flow.begin(); assert(flow.state()==S::Ready && flow.schedule(true));
    assert(launches==1 && !installs);
    installed=false;
    flow.begin(); assert(flow.state()==S::Missing);
    std::filesystem::create_directories("sdmc:/cias");
    std::ofstream(Selector::path,std::ios::binary) << "truncated";
    flow.begin(); assert(flow.state()==S::Invalid);
    std::ofstream(Selector::path,std::ios::binary).seekp(Selector::length-1).put('X');
    auto check=[&](){
        flow.begin();
        for(int i=0;i<100 && flow.state()==S::Checking;++i) flow.advance();
        assert(flow.state()!=S::Checking);
    };
    check(); assert(flow.state()==S::Invalid);
    flow.confirm(); assert(!installs && !sessions);
    romfs=true;
    std::filesystem::create_directories("dlsetup:");
    std::filesystem::copy_file(Selector::path,Selector::embedded);
    flow.begin();
    assert(flow.state()==S::Checking && mounted && flow.bundled());
    flow.cancel();
    assert(!mounted && !flow.bundled() && !installs);
    check();
    assert(flow.state()==S::Invalid && flow.bundled() && !mounted && !installs);
    homebrew=true;
    check();
    assert(flow.state()==S::Invalid && !flow.bundled() && !mounted);
    homebrew=false;
    std::filesystem::remove(Selector::embedded);
    check();
    assert(flow.state()==S::Invalid && !flow.bundled() && !mounted);
    std::cout << "Selector loader checks, conflicts, absent package and wrong digest passed\n";
    if (argc<2) return 0;
    // Optional local fixture. The package is never part of the repository or CI artifact.
    std::filesystem::copy_file(argv[1],Selector::path,std::filesystem::copy_options::overwrite_existing);
    check(); assert(flow.state()==S::Consent && !installs);
    assert(!mounted && !flow.bundled());
    flow.cancel();
    std::filesystem::rename(Selector::path,Selector::embedded);
    check();
    assert(flow.state()==S::Consent && flow.bundled() && !mounted && !installs);
    installed=true;
    flow.confirm(); assert(flow.state()==S::Conflict && !installs);
    installed=false;
    check(); flow.confirm(); flow.advance(); flow.cancel();
    assert(cancellations==1 && sessions==0 && !installed);
    check(); flow.confirm(); shortWrite=true; flow.advance();
    assert(flow.state()==S::Failed && cancellations==2 && !sessions);
    shortWrite=false;
    check(); flow.confirm(); finishFail=true;
    while (flow.importing()) flow.advance();
    assert(flow.state()==S::Failed && !sessions);
    finishFail=false;
    check();
    std::ofstream(Selector::embedded,std::ios::binary) << "changed after verification";
    flow.confirm();
    while (flow.importing()) flow.advance();
    assert(flow.state()==S::Ready && flow.schedule(true));
    std::ifstream original(argv[1],std::ios::binary);
    std::vector<u8> expected{std::istreambuf_iterator<char>(original),{}};
    assert(expected==bytes && !sessions && installed && completions==1 && launches==2);
    const int before=installs;
    flow.begin();
    assert(flow.state()==S::Ready && !flow.bundled() && !mounted && installs==before);
    std::cout << "Local release hash, consent, race, cancellation, short write, failure and exact-byte simulated install passed\n";
}
