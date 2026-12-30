// SPDX-License-Identifier: GPL-2.0-only
#include "../source/safety.hpp"
#include "../source/strings.hpp"
#include "../source/update_clock.hpp"
#include "../source/avc.hpp"
#include "../source/lid.hpp"
#include "../source/pad_keys.hpp"
#include "wire.hpp"
#include <array>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

int main() {
    using namespace pad;
    constexpr uint32_t a=1, b=2, direction=1<<5, touch=1<<20;
    PadKeys padKeys;
    for (auto used : {b,a|direction,b|touch,a|(1u<<14)|(1u<<15)}) {
        padKeys.suppressHeld(used);
        assert(padKeys.filter(used)==0);
        assert(padKeys.filter(used)==0);
        const auto fresh=used & b ? a : b;
        assert(padKeys.filter(used|fresh)==fresh);
        assert(padKeys.filter(fresh)==fresh);
        assert(padKeys.filter(used|fresh)==(used|fresh));
    }
    assert(pad::clock::parse("202501010900",9)==1735689600);
    assert(pad::clock::parse("202602290900",9)<0);
    assert(pad::clock::parse("202802292359",0)>0);
    assert(pad::clock::parse("202802302360",0)<0);
    assert(pad::clock::parse("2028023023XX",0)<0);
    static_assert(storedLanguage(8,0)==Language::English);
    static_assert(storedLanguage(9,0)==Language::Japanese);
    static_assert(storedLanguage(9,255)==Language::Japanese);
    static_assert(storedLanguage(8,4)==Language::Traditional);
    static_assert(storedLanguage(8,5)==Language::French);
    static_assert(storedLanguage(8,6)==Language::English);
    assert(std::string(languageNames[5])=="Français");
    assert(std::string(word::playPC(Language::French))=="Afficher sur PC");
    assert(std::string(word::tabs[3](Language::French))=="Paramètres");
    for (int i=0;i<languageCount;++i) {
        const auto language=static_cast<Language>(i);
        assert(storedLanguage(14+(i==1),i)==language);
        assert(cleanText(languageNames[i]));
        assert(cleanText(word::playPC(language)));
        assert(cleanText(word::languages(language)));
        for (const auto &row:word::files) assert(cleanText(row(language)));
    }
    assert(dl::valid(dl::header(dl::Type::View,0,1),0));
    assert(dl::valid(dl::header(dl::Type::ViewState,0,6),0));
    assert(!dl::valid(dl::header(dl::Type::ViewState,0,5),0));
    assert(dl::vectorTest());
    const dl::Header gameBytes{'D','L',1,17,0,0,0,5,0,0,0,0};
    assert(dl::header(dl::Type::Game,5,0)==gameBytes);
    assert(dl::valid(gameBytes,5) && !dl::valid(dl::header(dl::Type::Game,5,1),5));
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
    std::array<uint8_t,4> pin{};
    for(auto invalid:{"","123","12345","12a3"," 123"})assert(!decodePin(invalid,pin.data()));
    assert(decodePin("0012",pin.data()) && pin[0]=='0' && pin[3]=='2');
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
