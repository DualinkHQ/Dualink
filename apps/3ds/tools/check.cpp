#include "../source/safety.hpp"
#include "../source/avc.hpp"
#include "../source/lid.hpp"
#include "wire.hpp"
#include <array>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

int main() {
    using namespace pad;
    assert(dl::vectorTest());
    const dl::Header lidBytes{'D','L',1,16,0,0,0,3,0,0,0,1};
    assert(dl::header(dl::Type::Lid,3,1)==lidBytes);
    assert(dl::valid(lidBytes,3) && !dl::valid(dl::header(dl::Type::Lid,3,0),3));
    assert(!dl::valid(dl::header(dl::Type::Lid,3,2),3));
    for (unsigned model : {0,1,2,4,5}) {
        LidTracker lid;
        assert(!lid.update(model,-1,LidSample::Poll));
        assert(lid.update(model,1,LidSample::Poll)==0);
        assert(!lid.update(model,1,LidSample::Poll));
        assert(lid.update(model,0,LidSample::EnterSleep)==1);
        assert(lid.update(model,1,LidSample::Wake)==0);
        assert(lid.update(model,1,LidSample::EnterSleep)==2);
        assert(lid.update(model,-1,LidSample::Wake)==3);
        assert(lid.update(model,0,LidSample::Poll)==1);
        assert(!lid.update(model,0,LidSample::EnterSleep));
        lid.reset();
        assert(lid.update(model,0,LidSample::Poll)==1);
    }
    for (unsigned model : {3,6,255}) {
        LidTracker lid;
        assert(!lid.update(model,1,LidSample::Poll));
        assert(lid.update(model,0,LidSample::EnterSleep)==2);
        assert(lid.update(model,1,LidSample::Wake)==3);
    }
    for (const auto &s : {"../file", "C:\\secret", "a/b", "NUL.txt", "lPt1.dat", "com³",
                          "CONIN$", " file", "a.", "a ", "aux .txt", "p:<x>", "\xc0\xaf", "\xfe",
                          "\xed\xa0\x80", "\xe3\x81", "file\xE2\x80\xAEtxt"}) assert(!safeName(s));
    assert(!safeName(std::string("a\0b",3)));
    assert(!safeName(std::string(121,'a')));
    assert(safeName("春のメモ.txt") && safeName("photo 04.jpeg"));
    std::array<uint8_t,16> psk{};
    assert(!decodeKey("abcd",psk.data()));
    assert(!decodeKey(std::string(32,'g'),psk.data()));
    assert(decodeKey("00112233445566778899AABBCCDDEEff",psk.data()));
    for (size_t i=0;i<psk.size();++i) assert(psk[i]==17*i);
    std::ifstream f("assets/probe.h264",std::ios::binary);
    std::vector<uint8_t> probe{std::istreambuf_iterator<char>(f),{}};
    int units=0;
    auto count=[&](const uint8_t *,size_t){ ++units; return true; };
    assert(eachNal(probe.data(),probe.size(),count) && units==3);
    for (size_t i=0;i<6;++i) assert(!eachNal(probe.data(),i,count));
    for (size_t i=0;i<probe.size();++i) {
        auto flipped=probe;
        flipped[i]^=255;
        eachNal(flipped.data(),flipped.size(),count);
    }
    probe[5]=100;
    assert(!eachNal(probe.data(),probe.size(),count));
    std::cout << "Passed wire, lid sensor, sleep/wake, UTF-8, SD basename, PSK input and AVC metadata checks\n";
}
