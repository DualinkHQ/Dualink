#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace dl {
using Byte = std::uint8_t;
enum class Type : Byte {
    Hello=1, Welcome, Bye, Ping, Pong, Settings, Status, Label, Clock,
    Input=10, Text, Action, Release, Profile, Mode, Lid, Game, View, ViewState,
    Jpeg=20, H264, Audio, Fallback, Ack,
    List=30, Entry, EndList, Get, Begin, Ready, Data, Digest, Done, Cancel
};
constexpr Byte ClockCapability = 0x20;
constexpr Byte ViewCapability = 0x10;
enum class ViewCommand : Byte { Fit, Fill, Smaller, Larger, Follow, Left, Right, Up, Down, Previous, Next };
constexpr std::size_t MaxPayload = 65536, Chunk = 8192;
constexpr std::uint32_t MaxFile = 256u * 1024 * 1024;
constexpr std::uint16_t Port = 49380;
using Header = std::array<Byte,12>;
constexpr std::uint16_t get16(const Byte *p){return std::uint16_t((p[0]<<8)|p[1]);}
constexpr std::uint32_t get32(const Byte *p){return (std::uint32_t(get16(p))<<16)|get16(p+2);}
constexpr void put16(Byte *p, std::uint16_t n){p[0]=Byte(n>>8);p[1]=Byte(n);}
constexpr void put32(Byte *p, std::uint32_t n){put16(p,std::uint16_t(n>>16));put16(p+2,std::uint16_t(n));}
constexpr Header header(Type t, std::uint32_t seq, std::uint32_t len){
    Header h{'D','L',1,Byte(t)};
    put32(h.data()+4,seq); put32(h.data()+8,len);
    return h;
}
constexpr bool valid(const Header& h, std::uint32_t sequence){
    auto t=h[3]; auto n=get32(h.data()+8);
    if(h[0]!='D'||h[1]!='L'||h[2]!=1||get32(h.data()+4)!=sequence||n>MaxPayload) return false;
    if (!((t>=1&&t<=9)||(t>=10&&t<=19)||(t>=20&&t<=24)||(t>=30&&t<=39))) return false;
    switch(Type(t)){
    case Type::Hello: return n>=2 && n<=64;
    case Type::Welcome: return n==32||n==0;
    case Type::Input: return n==24;
    case Type::Profile: case Type::Action: case Type::Mode: case Type::Lid: return n==1;
    case Type::View: return n==1;
    case Type::ViewState: return n==6;
    case Type::Settings: return n==12;
    case Type::Clock: case Type::Ping: case Type::Pong: case Type::Ack: return n==4;
    case Type::Jpeg: case Type::H264: return n>4;
    case Type::Audio: return n>=6 && n<=4100 && !(n%2);
    case Type::Data: return n>0 && n<=Chunk;
    case Type::Digest: return n==32;
    case Type::Begin: case Type::Entry: return n>=5 && n<=124;
    case Type::Get: return n>0 && n<=120;
    case Type::Status: case Type::Cancel: return n<=128;
    case Type::Label: return n>=1&&n<=64;
    case Type::Text: return n>0&&n<=1024;
    default: return n==0;
    }
}
constexpr bool vectorTest(){
    constexpr Header expected{0x44,0x4c,1,10,1,2,3,4,0,0,0,24};
    auto h=header(Type::Input,0x01020304,24);
    for(std::size_t i=0;i<h.size();++i) if(h[i]!=expected[i]) return false;
    return valid(expected,0x01020304)&&!valid(expected,0);
}
static_assert(vectorTest(),"Wire header mismatch");
}
