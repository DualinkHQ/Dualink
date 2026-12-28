// SPDX-License-Identifier: GPL-2.0-only
#include "ui.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pad {
namespace {
constexpr u32 rgba(unsigned r, unsigned g, unsigned b) { return 0xff000000 | b<<16 | g<<8 | r; }
constexpr u32 ink=rgba(244,247,255), soft=rgba(179,196,215), ocean=rgba(40,90,207),
              night=rgba(11,17,27), screen=rgba(20,30,46), tile=rgba(29,44,65),
              edge=rgba(68,90,118), aqua=rgba(147,218,255), mint=rgba(115,239,203),
              sea=rgba(16,62,64), pale=rgba(208,232,255);
void rect(float x,float y,float w,float h,u32 color) {
    if (w>0 && h>0) C2D_DrawRectSolid(x,y,0.05f,w,h,color);
}
void roundBox(float x,float y,float w,float h,float r,u32 color) {
    rect(x+r,y,w-2*r,h,color);
    rect(x,y+r,w,h-2*r,color);
    for (float cx:{x+r,x+w-r})
        for (float cy:{y+r,y+h-r}) C2D_DrawCircleSolid(cx,cy,.05f,r,color);
}
void line(float x,float y,float a,float b,float thickness,u32 color) {
    C2D_DrawLine(x,y,color,a,b,color,thickness,.1f);
}
void chevron(float x,float y,float direction,u32 color) {
    line(x,y-5,x+direction*5,y,2,color);
    line(x+direction*5,y,x,y+5,2,color);
}
void monitor(float x,float y,float scale,u32 tone) {
    roundBox(x,y,100*scale,63*scale,6*scale,tone);
    roundBox(x+4*scale,y+4*scale,92*scale,55*scale,3*scale,night);
    roundBox(x+42*scale,y+62*scale,16*scale,9*scale,2*scale,tone);
    roundBox(x+31*scale,y+69*scale,38*scale,4*scale,2*scale,tone);
    if (scale>.5f) {
        rect(x+11*scale,y+12*scale,78*scale,39*scale,screen);
        rect(x+11*scale,y+12*scale,78*scale,7*scale,ocean);
        rect(x+18*scale,y+26*scale,14*scale,17*scale,edge);
        rect(x+39*scale,y+27*scale,35*scale,3*scale,aqua);
        rect(x+39*scale,y+37*scale,21*scale,3*scale,edge);
    }
}
void handheld(float x,float y,float scale,u32 tone) {
    roundBox(x,y,90*scale,40*scale,6*scale,tone);
    rect(x+16*scale,y+4*scale,58*scale,32*scale,night);
    rect(x+20*scale,y+8*scale,50*scale,24*scale,sea);
    roundBox(x,y+42*scale,90*scale,39*scale,6*scale,tone);
    rect(x+24*scale,y+46*scale,42*scale,31*scale,night);
    rect(x+28*scale,y+50*scale,34*scale,23*scale,screen);
    rect(x+7*scale,y+59*scale,12*scale,4*scale,night);
    rect(x+11*scale,y+55*scale,4*scale,12*scale,night);
    for (int i=0;i<4;++i) {
        int ax[]={76,82,76,70}, ay[]={55,61,67,61};
        C2D_DrawCircleSolid(x+ax[i]*scale,y+ay[i]*scale,.1f,2.4f*scale,night);
    }
    if (scale>.5f) {
        line(x+22*scale,y+29*scale,x+40*scale,y+14*scale,2,mint);
        line(x+40*scale,y+14*scale,x+53*scale,y+25*scale,2,mint);
        line(x+53*scale,y+25*scale,x+67*scale,y+13*scale,2,mint);
        rect(x+32*scale,y+56*scale,26*scale,3*scale,aqua);
        rect(x+32*scale,y+64*scale,14*scale,3*scale,edge);
    }
}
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
    if (gameView.active()) {
#ifdef DUALINK_DIRECT
        if (gameView.connecting()) {
            button(10,177,300,49,Action::Back,tr(word::cancel));
        } else if (gameView.state()==ViewerHandoff::State::Details) {
            if (canNetwork && pref.key.size()==32 && usableIP(pref.address))
                button(10,117,300,48,Action::OpenViewer,tr(word::notifyPC),0,true);
            button(10,177,112,49,Action::Back,tr(word::back));
            button(132,177,178,49,Action::ReturnHome,tr(word::homeMenu));
        }
#else
        using S=Selector::State;
        if (gameView.state()==S::Ready) return;
        if (gameView.state()==S::Consent) {
            button(10,177,102,49,Action::Back,tr(word::cancel));
            button(120,177,190,49,Action::Install,tr(word::install),0,true);
        } else if (gameView.state()==S::ChooseHR) {
            button(120,177,190,49,Action::OpenSelector,tr(word::hrOpen),0,true);
            button(10,177,102,49,Action::Back,tr(word::back));
        } else if (gameView.state()==S::Checking || gameView.importing()) {
            button(10,177,300,49,Action::Back,tr(word::cancel));
        } else {
            button(10,177,146,49,Action::Back,tr(word::back));
            button(164,177,146,49,Action::Game,tr(word::retry),0,true);
        }
#endif
        return;
    }
    if (!online) {
        if (home) {
            button(12,11,296,80,Action::Control,tr(word::controlPC));
            button(12,100,296,80,Action::Game,tr(word::playPC));
            button(10,189,146,42,Action::Language,tr(word::languages));
            return;
        }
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
        button(10,190,140,40,Action::Back,tr(word::back));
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
            button(7+104*(i%3),46+72*(i/3),98,66,Action::Run,s.empty()?"â€”":s,page*6+i);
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
#ifdef DUALINK_DIRECT
        button(7,190,185,43,Action::Game,tr(word::notifyPC),0,true);
#else
        button(7,190,185,43,Action::Game,tr(isNew?word::playHRButton:word::playPC),0,true);
#endif
        button(199,190,114,43,Action::Disconnect,tr(word::disconnect));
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
void App::drawHome() {
    const bool game=focus==1;
    monitor(57,69,1.02f,game?mint:pale);
    handheld(253,65,1.f,game?mint:aqua);
    const float d=game?-1.f:1.f;
    for (int i=0;i<4;++i)
        C2D_DrawCircleSolid(200+d*(i*11-24),106,.1f,2.2f,i<2?edge:game?mint:aqua);
    chevron(200+d*24,106,d,game?mint:aqua);
    label(tr(word::ways),200,179,366,.68f,ink,true);
#ifdef DUALINK_DIRECT
    label(tr(game?word::alreadyStreaming:word::onPc),200,210,366,.45f,soft,true);
#else
    label(tr(game?(isNew?word::hrWait:word::onConsole):word::onPc),200,210,366,.45f,soft,true);
#endif
}
void App::drawGameView() {
#ifdef DUALINK_DIRECT
    const bool paired=canNetwork && pref.key.size()==32 && usableIP(pref.address);
    label(tr(word::existingStream),200,76,368,.67f,ink,true);
    label(tr(word::alreadyStreaming),200,110,368,.46f,mint,true);
    label(tr(word::viewFromPC),200,145,368,.46f,soft,true);
    if (gameView.connecting()) label(tr(word::state[1]),200,195,368,.51f,aqua,true);
    else if (!notice.empty()) label(notice,200,195,368,.47f,aqua,true);
    else label(tr(paired ? word::notifyHelp : word::returnHelp),200,195,368,.45f,soft,true);
    C2D_TargetClear(bottom,night);
    C2D_SceneBegin(bottom);
    roundBox(10,10,300,95,11,screen);
    label(tr(word::selfAddress),160,34,275,.44f,soft,true);
    label(localAddress.empty()?tr(word::checkWifi):localAddress,160,69,274,.65f,ink,true);
    if (!paired) label(tr(word::returnHelp),160,140,284,.41f,aqua,true);
    else if (gameView.connecting()) label(pref.address,160,140,284,.49f,aqua,true);
#else
    using S=Selector::State;
    const S state=gameView.state();
    const bool running=state==S::Checking || state==S::Installing;
    const bool warning=state==S::Invalid || state==S::Unavailable || state==S::Conflict ||
                       state==S::NoSpace || state==S::Failed || state==S::Manual;
    label(tr(word::gameState[int(state)]),200,83,364,.63f,ink,true);
    label(tr(word::gameHelp[int(state)]),200,120,364,.46f,soft,true);
    if (running) {
        rect(46,152,308,6,tile);
        rect(46,152,3.08f*gameView.percent(),6,mint);
    } else if (gameView.error()) {
        char code[16];
        std::snprintf(code,sizeof code,"0x%08lX",static_cast<unsigned long>(gameView.error()));
        label(code,200,153,300,.45f,aqua,true);
    } else if (state==S::Consent) label(tr(word::verified),200,155,368,.48f,mint,true);
    label(tr(warning?word::manualSelector:online?word::gameSend:word::gameManual),
          200,207,371,.44f,soft,true);
    C2D_TargetClear(bottom,night);
    C2D_SceneBegin(bottom);
    roundBox(10,11,300,151,11,screen);
    label("BootNTR Selector",160,38,270,.60f,ink,true);
    label("NTR-HR   v0.3.9.0    /    "+std::string(tr(word::regular)),160,65,272,.45f,mint,true);
    rect(27,83,266,1,edge);
    if (state==S::ChooseHR) {
        label(tr(word::hrSetup),160,107,273,.43f,ink,true);
        label(tr(word::hrPick),160,135,273,.45f,mint,true);
    } else if (state==S::Ready) {
        label(tr(word::gameHelp[int(S::Ready)]),160,120,276,.44f,aqua,true);
    } else if (state==S::Conflict || state==S::Manual || state==S::Unavailable) {
        label("HOME     >     BootNTR Selector",160,109,267,.47f,ink,true);
        label("000400000EB00000",160,135,268,.4f,soft,true);
    } else if (gameView.bundled()) {
        label(tr(word::bundledSource),160,99,271,.40f,mint,true);
        label(tr(word::selectorRole),160,119,273,.42f,ink,true);
        if (state==S::Consent) label(tr(word::once),160,141,270,.39f,soft,true);
    } else {
        label(tr(word::gameSource),160,99,271,.38f,soft,true);
        label("sdmc:/cias/",160,119,270,.40f,aqua,true);
        label("BootNTRSelector-PabloMK7-Banner.cia",160,141,278,.40f,ink,true);
    }
#endif
}
void App::drawButtons() {
    for (int i=0;i<int(buttons.size());++i) {
        const auto &b=buttons[i];
        bool selected=i==focus && (gameView.active() || !online || tab!=Tab::Pad);
        bool pressed=active==i && touching && b.act==pressedAction;
        bool mode=home && !gameView.active() && (b.act==Action::Control || b.act==Action::Game);
        const float radius=mode?12:6;
        if (selected || pressed) roundBox(b.x-2,b.y-2,b.w+4,b.h+4,radius+2,pressed?ink:aqua);
        if (mode) {
            bool game=b.act==Action::Game;
            u32 accent=game?mint:aqua;
            roundBox(b.x,b.y,b.w,b.h,radius,game?sea:rgba(24,55,111));
            if (game) handheld(b.x+16,b.y+22,.43f,accent);
            else monitor(b.x+14,b.y+24,.42f,accent);
            label(b.caption,b.x+70,b.y+28,191,.60f,ink);
#ifdef DUALINK_DIRECT
            label(tr(game?word::existingStream:word::pcSubtitle),b.x+70,b.y+54,194,.4f,
#else
            label(tr(game?(isNew?word::playHR:word::playSubtitle):word::pcSubtitle),b.x+70,b.y+54,194,.4f,
#endif
                  game?mint:pale);
            chevron(b.x+b.w-23,b.y+b.h/2,1,accent);
        } else {
            roundBox(b.x,b.y,b.w,b.h,radius,pressed?aqua:b.highlighted?ocean:tile);
            label(b.caption,b.x+b.w/2,b.y+b.h/2,b.w-10,b.h>38?.48f:.43f,
                  pressed?night:b.act==Action::None?soft:ink,true);
        }
    }
}
void App::render() {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return;
    C2D_TextBufClear(text);
    C2D_TargetClear(top,night);
    C2D_SceneBegin(top);
    const bool playing=!gameView.active() && online && pref.video && media.draw(now);
    if (!playing) {
        rect(0,43,400,1,tile);
        roundBox(15,10,24,24,6,ocean);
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
        if (gameView.active()) {
            drawGameView();
            drawButtons();
            C3D_FrameEnd(0);
            return;
        }
        if (!online && home) {
            drawHome();
        } else if (online) {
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
    if (!online && home) {
        label(tr(word::exit),236,210,144,.44f,soft,true);
    } else if (!online) {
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
    drawButtons();
    C3D_FrameEnd(0);
}
}
