#include "ui.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pad {
namespace {
constexpr u32 rgba(unsigned r, unsigned g, unsigned b) { return 0xff000000 | b<<16 | g<<8 | r; }
constexpr u32 ink=rgba(242,247,255), soft=rgba(171,191,224), ocean=rgba(49,104,237),
              night=rgba(12,22,43), screen=rgba(17,35,69), tile=rgba(31,55,99),
              edge=rgba(80,109,157), aqua=rgba(158,244,255), mint=rgba(116,243,195);
void rect(float x,float y,float w,float h,u32 color) { C2D_DrawRectSolid(x,y,0.05f,w,h,color); }
std::string number(int n) { return std::to_string(n); }
std::string sizeText(u32 bytes) {
    char tmp[48];
    if (bytes<1024) snprintf(tmp,sizeof tmp,"%lu B",(unsigned long)bytes);
    else if (bytes<1048576) snprintf(tmp,sizeof tmp,"%lu KiB",(unsigned long)(bytes/1024));
    else snprintf(tmp,sizeof tmp,"%.1f MiB",bytes/1048576.);
    return tmp;
}
}
void App::button(int x,int y,int w,int h,Action action,std::string caption,int value,bool high) {
    buttons.push_back({x,y,w,h,action,std::move(caption),value,high});
}
void App::compose() {
    buttons.clear();
    if (!online) {
        if (observed!=LinkState::Idle) {
            button(35,137,250,50,Action::Disconnect,tr(word::cancel));
            return;
        }
        if (canNetwork) {
            button(10,10,174,42,Action::Discover,tr(searching?word::discoveryOn:word::discover),0,!searching);
            button(192,10,118,42,Action::Manual,tr(word::enterIP));
            if (!discovery.peers.empty()) {
                auto &pc=discovery.peers[pcIndex];
                button(10,60,40,47,Action::PrevPC,"<");
                button(56,60,208,47,Action::Pair,std::string(tr(word::choose))+"  "+pc.name,0,true);
                button(270,60,40,47,Action::NextPC,">");
            } else if (!target.empty()) {
                button(10,60,300,47,Action::Retry,std::string(tr(word::retryPC))+"  "+target,0,true);
            }
            if (!pref.address.empty()) {
                button(10,128,174,43,Action::Reconnect,tr(word::reconnect));
                button(192,128,118,43,Action::Forget,tr(waitForget?word::confirmForget:word::forget),0,waitForget);
            }
        }
        button(10,190,140,40,Action::Language,tr(word::languages));
        if (!pref.address.empty() && discovery.peers.empty())
            button(158,190,152,40,Action::Pair,tr(word::newKey));
        return;
    }
    for (int i=0; i<4; ++i) button(4+i*79,4,75,34,Action::Tab,tr(word::tabs[i]),i,i==int(tab));
    switch (tab) {
    case Tab::Pad:
        button(6,191,71,43,Action::Left,tr(word::left));
        button(83,191,71,43,Action::Right,tr(word::right));
        button(160,191,78,43,Action::Drag,tr(drag?word::releaseDrag:word::drag),0,drag);
        button(244,191,70,43,Action::Keyboard,tr(word::type));
        break;
    case Tab::Panel:
        for (int i=0; i<6; ++i) {
            auto &s=labels[6*page+i];
            button(7+104*(i%3),46+72*(i/3),98,66,Action::Run,s.empty()?"—":s,page*6+i);
        }
        button(7,190,306,43,Action::Page,"<     "+number(page+1)+"  /  2     >");
        break;
    case Tab::Files: {
        const auto &list=fromSD?storage.sdFiles:storage.pcFiles;
        const int n=list.size();
        fileIndex=std::clamp(fileIndex,0,std::max(0,n-1));
        if (storage.busy()) {
            button(7,187,306,45,Action::Stop,tr(word::cancel));
            break;
        }
        button(7,45,150,39,Action::SwitchSource,fromSD?"SD   >   PC":"PC   >   SD",0,true);
        button(163,45,150,39,Action::Refresh,tr(word::update));
        if (n) {
            button(7,93,42,48,Action::ChooseFile,"<",-1);
            button(271,93,42,48,Action::ChooseFile,">",1);
            button(7,187,306,45,Action::CopyFile,tr(fromSD?word::upload:word::download),0,true);
        }
        break;
    }
    case Tab::Settings:
        button(7,46,150,41,Action::ToggleMode,tr(pref.video?word::remote:word::control),0,pref.video);
        button(163,46,150,41,Action::Profile,std::string(tr(word::profile))+"  "+number(pref.profile+1));
        button(7,94,150,41,media.sound()?Action::Mute:Action::None,
               tr(!media.sound()?word::noSound:pref.muted?word::mute:word::audioOn));
        button(163,94,150,41,gyro?Action::Gyro:Action::None,
               tr(!gyro?word::noGyro:pref.gyro?word::gyro:word::gyroOff),0,pref.gyro&&gyro);
        button(7,142,150,41,Action::Language,tr(word::languages));
        button(163,142,150,41,Action::Pause,tr(paused?word::enable:word::disable),0,paused);
        button(7,190,306,43,Action::Disconnect,tr(word::disconnect));
        break;
    }
}
void App::label(const std::string &s,float x,float y,float maxWidth,float scale,u32 color,bool center) {
    if (s.empty()) return;
    C2D_Text t{};
    C2D_TextParse(&t,text,s.c_str());
    float w=0,h=0;
    C2D_TextGetDimensions(&t,scale,scale,&w,&h);
    float fit=w>maxWidth ? maxWidth/w : 1;
    if (center) x-=w*fit/2;
    C2D_DrawText(&t,C2D_WithColor,x,y-h/2,0.5f,scale*fit,scale,color);
}
void App::render() {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return;
    C2D_TextBufClear(text);
    C2D_TargetClear(top,night);
    C2D_SceneBegin(top);
    const bool playing=online && pref.video && media.draw(now);
    if (!playing) {
        rect(0,0,400,44,screen);
        rect(15,10,24,24,ocean);
        rect(22,16,12,3,ink);
        rect(31,16,3,7,ink);
        rect(19,22,15,2,aqua);
        rect(19,23,3,6,aqua);
        rect(19,27,12,2,aqua);
        label("Dualink",48,22,120,.64f,ink);
        label(model,193,22,112,.46f,soft);
        for (unsigned i=0; i<3; ++i) rect(318+i*5,27-i*4,3,4+i*4,i<osGetWifiStrength()?aqua:edge);
        rect(348,16,29,14,edge); rect(377,20,3,6,edge);
        rect(350,18,25,10,night);
        if (battery<=5) rect(350,18,5*battery,10,mint);
        if (online) {
            label(target,200,76,375,.74f,ink,true);
            label(pref.video?tr(word::waiting):tr(word::control),200,108,370,.47f,aqua,true);
            if (tab==Tab::Files) {
                label(tr(word::filesHere),200,144,362,.54f,ink,true);
                if (!storage.current.name.empty()) label(storage.current.name,200,171,375,.42f,soft,true);
            } else {
                label(status.empty()?tr(word::noData):status,200,143,375,.48f,ink,true);
                std::string codec=media.codec()==2?"MVD":media.codec()==1?"JPEG":tr(word::off);
                label(std::string(tr(word::profile))+" "+number(pref.profile+1)+"     /     "+
                    codec+"     /     "+tr(!media.sound()?word::noSound:pref.muted?word::mute:word::audioOn),
                    200,173,375,.44f,soft,true);
            }
            label(tr(word::release),200,215,380,.43f,soft,true);
        } else {
            label(tr(canNetwork?word::state[int(observed)]:word::unavailable),200,78,376,.73f,ink,true);
            if (observed!=LinkState::Idle) {
                label(target,200,127,370,.62f,aqua,true);
                label(tr(word::onlyCode),200,163,370,.46f,soft,true);
            } else {
                label(tr(word::listen),200,118,370,.47f,ink,true);
                label(tr(word::verify),200,146,370,.43f,soft,true);
                if (!pref.address.empty())
                    label(std::string(tr(word::saved))+"    "+pref.address,200,176,370,.46f,aqua,true);
                label(tr(word::controls),81,214,154,.42f,soft,true);
                label(tr(word::exit),310,214,154,.42f,soft,true);
            }
        }
    }
    if (!notice.empty()) {
        rect(6,194,388,40,screen);
        label(notice,200,214,372,.46f,aqua,true);
    }
    C2D_TargetClear(bottom,night);
    C2D_SceneBegin(bottom);
    if (!online) {
        if (observed!=LinkState::Idle) {
            label(tr(word::state[int(observed)]),160,80,304,.57f,ink,true);
        } else {
            if (discovery.peers.empty() && target.empty())
                label(tr(canNetwork?word::waitKey:word::unavailable),160,83,304,.46f,soft,true);
            else if (!discovery.peers.empty()) {
                auto &p=discovery.peers[pcIndex];
                label(p.ip+"   "+number(pcIndex+1)+" / "+number(discovery.peers.size()),160,117,300,.39f,aqua,true);
            }
            if (pref.address.empty()) label(tr(word::onlyCode),160,147,302,.41f,soft,true);
        }
    } else if (tab==Tab::Pad) {
        rect(6,44,254,141,pointing?tile:screen);
        rect(266,44,48,141,scrolling?ocean:tile);
        rect(288,65,4,99,edge);
        rect(283,98,14,33,aqua);
        label(tr(paused?word::stopped:word::move),133,99,238,.55f,ink,true);
        if (!paused) label(tr(pref.gyro&&gyro?word::gyro:word::tap),133,132,232,.43f,aqua,true);
        if (pointing) C2D_DrawCircleSolid(previousX,previousY,.65f,5,aqua);
    } else if (tab==Tab::Files) {
        const auto &list=fromSD?storage.sdFiles:storage.pcFiles;
        if (storage.busy()) {
            label(storage.current.name,160,75,306,.49f,ink,true);
            label(sizeText(storage.progress)+"  /  "+sizeText(storage.current.size),160,108,306,.47f,aqua,true);
            rect(10,133,300,6,tile);
            if (storage.current.size) rect(10,133,300.f*storage.progress/storage.current.size,6,mint);
        } else if (!list.empty()) {
            const auto &item=list[fileIndex];
            label(item.name,160,105,209,.44f,ink,true);
            label(sizeText(item.size)+"      "+number(fileIndex+1)+" / "+number(list.size()),160,131,209,.4f,soft,true);
        } else label(tr(storage.loading?word::files[1]:word::empty),160,115,300,.45f,soft,true);
        label(tr(word::files[int(storage.status)]),160,163,305,.44f,aqua,true);
    }
    for (int i=0;i<int(buttons.size());++i) {
        const auto &b=buttons[i];
        bool selected=(i==focus && (!online || tab!=Tab::Pad));
        bool pressed=(active==i && touching);
        if (selected || pressed) rect(b.x-1,b.y-1,b.w+2,b.h+2,aqua);
        rect(b.x,b.y,b.w,b.h,pressed?aqua:b.highlighted?ocean:tile);
        label(b.caption,b.x+b.w/2,b.y+b.h/2,b.w-10,b.h>38?.48f:.43f,
              pressed?night:b.act==Action::None?soft:ink,true);
    }
    C3D_FrameEnd(0);
}
}
