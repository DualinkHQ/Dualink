// SPDX-License-Identifier: GPL-2.0-only
#include "ui.hpp"
#include "update_clock.hpp"
#include <3ds/util/utf.h>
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
std::string sizeText(u32 bytes,bool french) {
    if (bytes<1024) return std::to_string(bytes)+(french?" o":" B");
    if (bytes<1048576) return std::to_string(bytes/1024)+(french?" Kio":" KiB");
    char tmp[48];
    snprintf(tmp,sizeof tmp,"%.1f %s",bytes/1048576.,french?"Mio":"MiB");
    std::string result=tmp;
    if (french) std::replace(result.begin(),result.end(),'.',',');
    return result;
}
}
void App::button(int x,int y,int w,int h,Action action,std::string caption,int value,bool high) {
    buttons.push_back({x,y,w,h,action,std::move(caption),value,high});
}
void App::compose() {
    buttons.clear();
    if (updatePage) {
        using U=Updater::State;
        const auto state=updater.state();
        if (state==U::Installed) {
            button(12,90,296,56,Action::Exit,tr(word::closeApp),0,true);
        } else if(confirmUpdate) {
            button(12,37,296,65,Action::Back,tr(word::later));
            button(12,119,296,65,Action::InstallUpdate,tr(word::install),0,true);
        } else {
            button(12,12,296,52,Action::AutoUpdates,tr(pref.automaticUpdates?word::autoOn:word::autoOff),0,pref.automaticUpdates);
            if (updater.busy())button(12,68,296,48,Action::CancelUpdate,tr(word::cancel));
            else if(state==U::Ready)button(12,68,296,48,Action::InstallUpdate,tr(word::install),0,true);
            else button(12,68,296,48,Action::CheckUpdate,tr(word::checkUpdate),0,true);
            button(12,123,296,48,Action::SetClock,tr(word::setClock));
            button(12,179,296,48,Action::Back,tr(word::back));
        }
        return;
    }
    if (choosingLanguage) {
        for (int i=0;i<languageCount;++i)
            button(16,6+i*33,288,29,Action::SetLanguage,languageNames[i],i,i==int(pref.language));
        button(16,6+languageCount*33,288,30,Action::Back,tr(word::back));
        return;
    }
    if (ntr.active()) {
        using S=NtrLaunch::State;
        const S state=ntr.state();
        if (state==S::Ready) return;
        if (state==S::NeedsReboot) {
            button(10,177,300,49,Action::Reboot,tr(word::reboot),0,true);
        } else if (ntr.busy()) {
            button(10,177,300,49,Action::Back,tr(word::cancel));
        } else {
            button(10,177,146,49,Action::Back,tr(word::back));
            button(164,177,146,49,Action::Game,tr(word::retry),0,true);
        }
        return;
    }
    if (!online) {
        if (home) {
            button(12,11,296,80,Action::Control,tr(word::controlPC));
            button(12,100,296,80,Action::Game,tr(word::playPC));
            button(10,189,146,42,Action::Language,tr(word::languages));
            button(164,189,146,42,Action::Updates,tr(word::updates),0,updater.state()==Updater::State::Ready);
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
    for (int i=0;i<5;++i) button(4+i*63,4,60,34,Action::Tab,tr(word::tabs[i]),i,i==int(tab));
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
    case Tab::View: {
        if (!viewReady || !media.codec()) break;
        using V=dl::ViewCommand;
        auto control=[&](int x,int y,int w,V command,const char *caption,bool enabled=true,bool high=false){
            button(x,y,w,36,enabled?Action::View:Action::None,caption,int(command),high);
        };
        const bool swap=view[3]&4, follow=view[3]&1, fill=view[3]&2;
        const bool movable=fill || view[2]>10;
        control(7,44,60,V::Previous,"<",swap);
        control(253,44,60,V::Next,">",swap);
        control(7,85,72,V::Fit,tr(word::fit),true,!fill && view[2]==10);
        control(85,85,73,V::Fill,tr(word::fill),true,fill);
        control(163,85,72,V::Smaller,"−",view[2]>10);
        control(241,85,72,V::Larger,"+",view[2]<80);
        control(7,129,96,V::Follow,tr(follow?word::follow:word::manual),movable,follow);
        control(175,129,65,V::Up,"↑",movable);
        control(106,169,65,V::Left,"←",movable);
        control(175,169,65,V::Down,"↓",movable);
        control(244,169,69,V::Right,"→",movable);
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
        button(7,190,185,43,Action::Game,tr(word::playPC),0,true);
        button(199,190,114,43,Action::Disconnect,tr(word::disconnect));
        break;
    }
}
void App::label(const std::string &s,float x,float y,float maxWidth,float scale,u32 color,bool center) {
    if (s.empty()) return;
    C2D_Text t{};
    // Prefer the embedded subset for UI text. User names and file names
    // can contain other characters available only in the system font.
    C2D_Font font=uiFont;
    bool wide=false;
    for (size_t i=0;font && i<s.size();) {
        if (static_cast<unsigned char>(s[i])<128) { ++i; continue; }
        uint32_t code{};
        const auto length=decode_utf8(&code,reinterpret_cast<const uint8_t *>(s.data()+i));
        if (length<=0 || C2D_FontGlyphIndexFromCodePoint(font,code)==C2D_FontGetInfo(font)->alterCharIndex) {
            font=nullptr;
            break;
        }
        // Enlarge CJK text without changing the size of accented Latin labels.
        if (code>=0x2e80) wide=true;
        i+=length;
    }
    if (font && wide) scale*=1.22f;
    C2D_TextFontParse(&t,font,text,s.c_str());
    float w=0,h=0;
    C2D_TextGetDimensions(&t,scale,scale,&w,&h);
    float fit=w>maxWidth ? maxWidth/w : 1;
    if (center) x-=w*fit/2;
    C2D_DrawText(&t,C2D_WithColor,x,y-h/2,0.5f,scale*fit,scale,color);
}
void App::drawHome() {
    // Stay on the home screen only, never redraw over a live stream.
    for (int i=0;i<7;++i) {
        const int size=6+(i*11)%18;
        const int x=int((now/64+i*67)%452)-26;
        const int y=52+(i*37)%94;
        roundBox(x,y,size,size,3,screen);
        roundBox(x+1,y+1,size-2,size-2,2,night);
    }
    const bool game=focus==1;
    monitor(57,69,1.02f,game?mint:pale);
    handheld(253,65,1.f,game?mint:aqua);
    const float d=game?-1.f:1.f;
    for (int i=0;i<4;++i)
        C2D_DrawCircleSolid(200+d*(i*11-24),106,.1f,2.2f,i<2?edge:game?mint:aqua);
    chevron(200+d*24,106,d,game?mint:aqua);
    label(tr(updater.state()==Updater::State::Ready?word::updateStates[int(Updater::State::Ready)]:word::ways),200,179,366,.61f,ink,true);
    label(tr(game?word::gameSubtitle:word::onPc),200,210,366,.45f,soft,true);
}
void App::drawGameView() {
    using S=NtrLaunch::State;
    const S state=ntr.state();
    const int at=int(state);
    const bool warning=state==S::WriteFailed || state==S::BootFailed || state==S::NeedsReboot;
    label(tr(word::playPC),200,82,364,.60f,ink,true);
    label(tr(word::gameState[at]),200,116,364,.48f,warning?aqua:soft,true);
    if (ntr.busy()) {
        rect(46,148,308,6,tile);
        rect(46,148,3.08f*ntr.percent(),6,mint);
    } else if (warning) {
        label(ntr.error(),200,150,360,.43f,aqua,true);
    }
    if (ntr.busy())
        label(tr(word::keepOpenWhileStarting),200,207,371,.42f,soft,true);
    C2D_TargetClear(bottom,night);
    C2D_SceneBegin(bottom);
    roundBox(10,11,300,151,11,screen);
    handheld(66,37,.72f,aqua);
    chevron(160,66,1,warning?soft:mint);
    monitor(189,40,.72f,warning?soft:mint);
    const auto &hint = state==S::WriteFailed ? word::checkCard
                     : state==S::BootFailed ? word::checkLoader
                     : state==S::NeedsReboot ? word::afterRestart
                     : word::startFromHome;
    label(tr(hint),160,128,276,.44f,ink,true);
}
void App::drawButtons() {
    for (int i=0;i<int(buttons.size());++i) {
        const auto &b=buttons[i];
        bool selected=i==focus && (ntr.active() || !online || tab!=Tab::Pad);
        bool pressed=active==i && touching && b.act==pressedAction;
        bool mode=home && !ntr.active() && (b.act==Action::Control || b.act==Action::Game);
        const float radius=mode?12:6;
        if (selected || pressed) roundBox(b.x-2,b.y-2,b.w+4,b.h+4,radius+2,pressed?ink:mint);
        else roundBox(b.x,b.y+2,b.w,b.h,radius,rgba(5,10,17));
        if (mode) {
            bool game=b.act==Action::Game;
            u32 accent=game?mint:aqua;
            roundBox(b.x,b.y,b.w,b.h,radius,game?sea:rgba(24,55,111));
            roundBox(b.x+2,b.y+2,b.w-4,b.h/2-2,10,game?rgba(18,86,82):rgba(32,76,154));
            rect(b.x+12,b.y+2,b.w-24,1,game?mint:aqua);
            if (game) handheld(b.x+16,b.y+22,.43f,accent);
            else monitor(b.x+14,b.y+24,.42f,accent);
            label(b.caption,b.x+70,b.y+28,191,.60f,ink);
            label(tr(game?word::gameSubtitle:word::pcSubtitle),b.x+70,b.y+54,194,.4f,
                  game?mint:pale);
            chevron(b.x+b.w-23,b.y+b.h/2,1,accent);
        } else {
            const bool disabled=b.act==Action::None;
            const u32 face=pressed?aqua:disabled?screen:b.highlighted?sea:tile;
            roundBox(b.x,b.y,b.w,b.h,radius,face);
            if (!disabled && !pressed) {
                roundBox(b.x+1,b.y+1,b.w-2,b.h/2,5,b.highlighted?rgba(20,118,108):rgba(44,65,93));
                rect(b.x+6,b.y+1,b.w-12,1,b.highlighted?mint:edge);
            }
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
    const bool french=pref.language==Language::French;
    const char *percent=french?" %":"%";
    const bool playing=!choosingLanguage && !ntr.active() && online && pref.video && media.draw(now);
    if (!playing) {
        rect(0,43,400,1,tile);
        roundBox(15,10,24,24,6,rgba(56,207,255));
        roundBox(16,11,22,22,5,rgba(10,80,228));
        roundBox(16,11,22,12,5,rgba(12,152,250));
        rect(18,14,4,1,ink); rect(19.5f,12.5f,1,4,ink);
        roundBox(21,15,13,8,3,ink);
        roundBox(23,17,9,4,2,rgba(12,152,250));
        rect(21,19,5,4,rgba(12,152,250));
        roundBox(20,21,13,8,3,mint);
        roundBox(22,23,9,4,2,rgba(10,80,228));
        rect(28,23,5,2,rgba(10,80,228));
        rect(27,21,6,2,ink);
        label("Dualink",48,22,120,.64f,ink);
        label(model,182,14,128,.43f,soft);
        label(consoleIp.empty()?"IP  —":"IP  "+consoleIp,182,31,128,.48f,consoleIp.empty()?soft:aqua);
        for (unsigned i=0; i<3; ++i) rect(318+i*5,27-i*4,3,4+i*4,i<osGetWifiStrength()?aqua:edge);
        rect(348,16,29,14,edge); rect(377,20,3,6,edge);
        rect(350,18,25,10,night);
        if (battery<=5) rect(350,18,5*battery,10,mint);
        if (updatePage) {
            using U=Updater::State;
            const auto state=installPending?U::Installing:updater.state();
            static_assert(sizeof word::updateStates/sizeof *word::updateStates==int(U::Http)+1);
            label(std::string("Dualink  v")+DUALINK_VERSION+(updater.isCia()?"   CIA":"   3DSX"),200,75,370,.62f,ink,true);
            label(tr(word::updateStates[int(state)]),200,116,370,.53f,mint,true);
            if(state==U::Downloading) {
                rect(41,151,318,7,tile);
                rect(41,151,3.18f*updater.percent(),7,aqua);
                label(number(updater.percent())+percent,200,182,120,.46f,ink,true);
            } else if(state==U::Ready || state==U::Installed) {
                label("v"+updater.version(),200,154,340,.61f,ink,true);
            } else if(state==U::InstallFailed && updater.error()) {
                char detail[16]; std::snprintf(detail,sizeof detail,"0x%08X",updater.error());
                label(detail,200,159,320,.5f,aqua,true);
            }
            if (!confirmUpdate && !updater.busy() && state!=U::Ready && state!=U::Installed && state!=U::InstallFailed)
                label(clock::display(pref.language==Language::Japanese?9:0),200,160,350,.48f,ink,true);
            label(!notice.empty()?notice:tr(confirmUpdate?word::keepOpen:word::clockHelp),200,213,376,.42f,soft,true);
            C2D_TargetClear(bottom,night);
            C2D_SceneBegin(bottom);
            drawButtons();
            C3D_FrameEnd(0);
            return;
        }
        if (choosingLanguage) {
            label(tr(word::languages),200,94,365,.72f,ink,true);
            label(languageNames[focus<languageCount ? focus : int(pref.language)],200,143,366,.66f,mint,true);
            label(tr(word::controls),200,201,372,.50f,soft,true);
            C2D_TargetClear(bottom,night);
            C2D_SceneBegin(bottom);
            drawButtons();
            C3D_FrameEnd(0);
            return;
        }
        if (ntr.active()) {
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
    if (!online && !home) {
        if (observed!=LinkState::Idle) {
            roundBox(12,20,296,99,12,screen);
            label(tr(word::state[int(observed)]),160,54,282,.55f,ink,true);
            for(int i=0;i<3;++i)
                roundBox(36+i*84,87,78,6,3,i<int(observed)?mint:edge);
        } else {
            if (discovery.peers.empty() && target.empty())
                label(tr(canNetwork?word::waitKey:word::unavailable),160,83,304,.46f,soft,true);
            else if (!discovery.peers.empty()) {
                auto &p=discovery.peers[pcIndex];
                label(p.ip+"   "+number(pcIndex+1)+" / "+number(discovery.peers.size()),160,117,300,.39f,aqua,true);
            }
            if (pref.address.empty()) label(tr(word::onlyCode),160,147,302,.41f,soft,true);
        }
    } else if (online && tab==Tab::View) {
        if (!viewReady || !media.codec()) {
            monitor(125,65,.70f,aqua);
            label(tr(!viewReady?word::upgrade:word::shareVideo),160,152,294,.5f,ink,true);
        } else {
            const std::string name=view[0] ? "PC   "+number(view[0])+" / "+number(view[1]) : tr(word::window);
            label(name+"     "+number(view[2]/10)+(french?",":".")+number(view[2]%10)+"×",160,62,176,.55f,mint,true);
            label(tr(word::moveView),55,188,94,.4f,soft,true);
            if (view[1]>1 && !(view[3]&4)) label(tr(word::allowSwitch),160,223,302,.39f,aqua,true);
            else label("X  "+number(view[4])+percent+"      Y  "+number(view[5])+percent,160,223,296,.44f,soft,true);
        }
    } else if (online && tab==Tab::Pad) {
        roundBox(6,44,254,141,10,pointing?tile:screen);
        for(int y=55;y<181;y+=15)
            for(int x=17;x<254;x+=15)rect(x,y,1,1,edge);
        roundBox(266,44,48,141,10,scrolling?ocean:tile);
        rect(288,65,4,99,edge);
        rect(283,98,14,33,aqua);
        label(tr(paused?word::stopped:word::move),133,99,238,.55f,ink,true);
        if (!paused) label(tr(pref.gyro&&gyro?word::gyro:word::tap),133,132,232,.43f,aqua,true);
        if (pointing) C2D_DrawCircleSolid(previousX,previousY,.65f,5,aqua);
    } else if (online && tab==Tab::Files) {
        const auto &list=fromSD?storage.sdFiles:storage.pcFiles;
        if (storage.busy()) {
            label(storage.current.name,160,75,306,.49f,ink,true);
            label(sizeText(storage.progress,french)+"  /  "+sizeText(storage.current.size,french),160,108,306,.47f,aqua,true);
            rect(10,133,300,6,tile);
            if (storage.current.size) rect(10,133,300.f*storage.progress/storage.current.size,6,mint);
        } else if (!list.empty()) {
            const auto &item=list[fileIndex];
            label(item.name,160,105,209,.44f,ink,true);
            label(sizeText(item.size,french)+"      "+number(fileIndex+1)+" / "+number(list.size()),160,131,209,.4f,soft,true);
        } else label(tr(storage.loading?word::files[1]:word::empty),160,115,300,.45f,soft,true);
        label(tr(word::files[int(storage.status)]),160,163,305,.44f,aqua,true);
    }
    drawButtons();
    C3D_FrameEnd(0);
}
}
