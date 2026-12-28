#include "selector.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char **argv) {
    using namespace simulation;
    using pad::Selector;
    using S=Selector::State;
    Selector flow;
    assert(!flow.schedule());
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
    flow.begin(); assert(flow.state()==S::Ready && flow.schedule());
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
    assert(flow.state()==S::Ready && flow.schedule());
    std::ifstream original(argv[1],std::ios::binary);
    std::vector<u8> expected{std::istreambuf_iterator<char>(original),{}};
    assert(expected==bytes && !sessions && installed && completions==1 && launches==2);
    const int before=installs;
    flow.begin();
    assert(flow.state()==S::Ready && !flow.bundled() && !mounted && installs==before);
    std::cout << "Local release hash, consent, race, cancellation, short write, failure and exact-byte simulated install passed\n";
}
