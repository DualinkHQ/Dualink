// SPDX-License-Identifier: GPL-2.0-only
#include "ui.hpp"
#include "safety.hpp"
#include <mbedtls/platform_util.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <malloc.h>
#ifdef DUALINK_DIRECT
#include <arpa/inet.h>
#endif

extern "C" {
// Software keyboard, libjpeg and the system font all use the application stack.
u32 __stacksize__ = 256*1024;
}
namespace pad {
App::App(bool ready) : canNetwork(ready) {
    top = C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    bottom = C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
    text = C2D_TextBufNew(2048);
    buttons.reserve(16);
    bool newer{};
    if (R_SUCCEEDED(APT_CheckNew3DS(&newer))) isNew = newer;
    u8 language=CFG_LANGUAGE_EN;
    if (R_SUCCEEDED(cfguInit())) {
        if (R_FAILED(CFGU_GetSystemModel(&hardware))) hardware=255;
        CFGU_GetSystemLanguage(&language);
        cfguExit();
    }
    static constexpr const char *names[]={"3DS","3DS XL","New 3DS","2DS","New 3DS XL","New 2DS XL"};
    model=hardware<6 ? names[hardware] : isNew ? "New 3DS family" : "3DS family";
    pref.japanese=language==CFG_LANGUAGE_JP;
    pref.load();
    media.mute(pref.muted);
    if (isNew) {
        osSetSpeedupEnable(true);
        extra=R_SUCCEEDED(irrstInit());
    }
    batteryService=R_SUCCEEDED(ptmuInit());
    gyro=R_SUCCEEDED(HIDUSER_EnableGyroscope());
}
App::~App() {
    link.disconnect();
    discovery.closeSocket();
    if (text) C2D_TextBufDelete(text);
    if (gyro) HIDUSER_DisableGyroscope();
    if (extra) irrstExit();
    if (batteryService) ptmuExit();
    if (isNew) osSetSpeedupEnable(false);
}
void App::say(Words pair) {
    notice=tr(pair);
    noticeUntil=osGetTime()+4000;
}
void App::save() {
    if (!pref.save()) say(word::notSaved);
}
std::string App::keyboard(Words hint,int count,bool hide) {
    SwkbdState kb{};
    swkbdInit(&kb,hide?SWKBD_TYPE_NUMPAD:SWKBD_TYPE_NORMAL,2,count);
    swkbdSetValidation(&kb,hide?SWKBD_FIXEDLEN:SWKBD_NOTEMPTY,0,0);
    swkbdSetHintText(&kb,tr(hint));
    if (hide) swkbdSetPasswordMode(&kb,SWKBD_PASSWORD_HIDE_DELAY);
    char value[1025]{};
    keyboardOpen=true;
    auto ok=swkbdInputText(&kb,value,sizeof value)==SWKBD_BUTTON_CONFIRM;
    keyboardOpen=false;
    hidScanInput();
    held=down=0;
    std::string result;
    if (ok) result=value;
    mbedtls_platform_zeroize(value,sizeof value);
    return result;
}
void App::pair(std::string ip, bool reconnect) {
    if (!canNetwork) { say(word::unavailable); return; }
    if (!usableIP(ip)) { say(word::privateIP); return; }
    Bytes key(4);
    if (reconnect) key=pref.key;
    else {
        auto value=keyboard(word::enterKey,4,true);
        if (value.empty()) return;
        bool ok=decodePin(value,key.data());
        mbedtls_platform_zeroize(value.data(),value.size());
        if (!ok) {
            mbedtls_platform_zeroize(key.data(),key.size());
            say(word::wrongKey);
            return;
        }
    }
    discovery.closeSocket();
    searching=waitForget=false;
    pcIndex=0;
    target=ip;
    auto flags=Byte(isNew | media.capabilities(isNew) | (gyro?8:0));
    Bytes hello{flags,battery};
    hello.insert(hello.end(),model.begin(),model.end());
    link.connectTo(ip,key,hello);
    mbedtls_platform_zeroize(key.data(),key.size());
    notice.clear();
    focus=0;
}
void App::drop(Words why) {
#ifdef DUALINK_DIRECT
    gameView.lost();
#endif
    resetInput();
    link.disconnect();
    media.reset();
    storage.reset();
    for (auto &caption:labels) caption.clear();
    status.clear();
    online=paused=false;
    tab=Tab::Pad;
    focus=0;
    observed=LinkState::Idle;
    pcIndex=0;
    searching=!home && !gameView.active() && canNetwork && discovery.open();
    say(why);
}
void App::resetInput() {
    if (online) link.send(Type::Release);
    scrollTravel=dx=dy=wheel=mouse=drag=travel=0;
    pointing=scrolling=touching=gyroHeld=false;
    active=-1;
    lastMask=0;
    nextPoll=0;
}
void App::reportShell(LidSample event) {
    if (!online) return;
    int shell=-1;
    u8 sample{};
    if (batteryService && LidTracker::hinged(hardware) && R_SUCCEEDED(PTMU_GetShellState(&sample)))
        shell=sample;
    if (auto code=lid.update(hardware,shell,event))
        link.send(Type::Lid,{*code});
    lastShell=osGetTime();
}
bool App::read(Message &msg) {
    auto &b=msg.body;
    switch (msg.type) {
    case Type::Welcome:
        if (link.pairing) {
            pref.key=b;
            pref.address=target;
            save();
            mbedtls_platform_zeroize(b.data(),b.size());
        }
        online=true;
        resetInput();
#ifdef DUALINK_DIRECT
        if (gameView.connecting()) {
            gameView.welcome();
            return true;
        }
#endif
        lid.reset();
        reportShell(LidSample::Poll);
        link.send(Type::Mode,{Byte(pref.video)});
        link.send(Type::Profile,{Byte(pref.profile)});
        return true;
    case Type::Label: {
        if (b.empty() || b[0]>=12) return false;
        std::string caption(b.begin()+1,b.end());
        if (cleanText(caption)) labels[b[0]]=caption;
        return true;
    }
    case Type::Status: {
        std::string s(b.begin(),b.end());
        if (cleanText(s)) status=s;
        return true;
    }
    case Type::Settings: case Type::Audio: case Type::Jpeg: case Type::H264:
        return media.consume(msg.type,b,link);
    default:
        if (gameView.active() && msg.type>=Type::List) {
            if (msg.type==Type::Get || msg.type==Type::Begin || msg.type==Type::List) link.send(Type::Cancel);
            return true;
        }
        return storage.consume(msg.type,b);
    }
}
bool App::sync() {
    auto s=link.state.load();
    if (s!=observed) {
        if (s>=LinkState::Unreachable) {
            const int code=link.diagnostic.load();
            drop(word::state[int(s)]);
            if (code) notice+=std::string(s==LinkState::Auth?"  TLS ":"  TCP ")+std::to_string(code);
            noticeUntil=now+30000;
            return false;
        }
        observed=s;
    }
    Message msg;
    for (int i=0; i<12 && link.pop(msg); ++i) {
        if (!read(msg)) { drop(word::state[int(LinkState::Invalid)]); return false; }
    }
    if (online) storage.tick(now);
    return true;
}
void App::handle(Action act, int value) {
    if (act!=Action::Forget) waitForget=false;
    switch (act) {
    case Action::Control:
        home=false;
        focus=pcIndex=0;
        searching=canNetwork && discovery.open();
        break;
    case Action::Back:
        if (gameView.active()) {
#ifdef DUALINK_DIRECT
            if (gameView.connecting()) drop(word::disconnected);
#endif
            gameView.cancel();
            if (online) tab=Tab::Settings;
        } else {
            home=true;
            searching=false;
            discovery.closeSocket();
        }
        focus=0;
        notice.clear();
        break;
    case Action::Game: {
        if (storage.busy()) { say(word::busy); return; }
        resetInput();
        focus=0;
        notice.clear();
#ifdef DUALINK_DIRECT
        localAddress.clear();
        if (canNetwork) {
            in_addr self{};
            self.s_addr=static_cast<u32>(gethostid());
            char address[INET_ADDRSTRLEN]{};
            if (inet_ntop(AF_INET,&self,address,sizeof address) && usableIP(address))
                localAddress=address;
        }
        gameView.begin(online);
#else
        gameView.begin();
#endif
        break;
    }
#ifdef DUALINK_DIRECT
    case Action::OpenViewer:
        if (canNetwork && pref.key.size()==32 && usableIP(pref.address)) {
            gameView.reconnect();
            pair(pref.address,true);
        }
        break;
    case Action::ReturnHome:
        gameView.exitToHome();
        break;
#else
    case Action::Reboot:
        rebootPending=true;
        break;
#endif
    case Action::Discover:
        searching=discovery.open();
        if (!searching) say(word::unavailable);
        pcIndex=0;
        break;
    case Action::Manual: {
        auto ip=keyboard(word::privateIP,15);
        if (!ip.empty()) pair(ip,false);
        break;
    }
    case Action::Pair: {
        if (!discovery.peers.empty()) pair(discovery.peers[pcIndex].ip,false);
        else if (!pref.address.empty()) pair(pref.address,false);
        break;
    }
    case Action::Reconnect: pair(pref.address,true); break;
    case Action::Retry: if (!target.empty()) pair(target,false); break;
    case Action::Forget:
        if (waitForget) {
            say(pref.forget()?word::unpaired:word::notSaved);
            waitForget=false;
        } else waitForget=true;
        break;
    case Action::Language: pref.japanese=!pref.japanese; notice.clear(); save(); break;
    case Action::PrevPC:
    case Action::NextPC: {
        int n=discovery.peers.size();
        if (n) pcIndex=(pcIndex+n+(act==Action::PrevPC?-1:1))%n;
        break;
    }
    case Action::Disconnect: drop(word::disconnected); break;
    case Action::Tab:
        resetInput();
        tab=Tab(value);
        focus=4;
        if (tab==Tab::Files) { fileIndex=0; storage.refresh(); }
        break;
    case Action::Drag: if (!paused) drag=!drag; break;
    case Action::Keyboard: {
        if (paused) break;
        if (storage.busy()) { say(word::busy); break; }
        resetInput();
        auto message=keyboard(word::write,256);
        if (!message.empty()) link.send(Type::Text,Bytes(message.begin(),message.end()));
        break;
    }
    case Action::Run:
        if (!paused && !labels[value].empty()) link.send(Type::Action,{Byte(value)});
        break;
    case Action::Page: page=1-page; break;
    case Action::SwitchSource: fromSD=!fromSD; fileIndex=0; break;
    case Action::ChooseFile: fileIndex+=value; break;
    case Action::Refresh: storage.refresh(); break;
    case Action::CopyFile: {
        const auto &entries=fromSD?storage.sdFiles:storage.pcFiles;
        if (fileIndex>=0 && fileIndex<int(entries.size()) && !storage.busy()) {
            if (fromSD) storage.offer(entries[fileIndex]);
            else storage.request(entries[fileIndex]);
        }
        break;
    }
    case Action::Stop: storage.cancel(); break;
    case Action::Profile:
        pref.profile=(pref.profile+1)%3;
        link.send(Type::Profile,{Byte(pref.profile)});
        save();
        break;
    case Action::ToggleMode:
        pref.video=!pref.video;
        link.send(Type::Mode,{Byte(pref.video)});
        save();
        break;
    case Action::Mute:
        pref.muted=!pref.muted;
        media.mute(pref.muted);
        save();
        break;
    case Action::Gyro:
        if (gyro) {
            pref.gyro=!pref.gyro;
            if (pref.gyro) say(word::recenter);
            save();
        }
        break;
    case Action::Pause: resetInput(); paused=!paused; break;
    default: break;
    }
}
void App::processTouch() {
    touchPosition touch{};
    hidTouchRead(&touch);
    const int x=touch.px, y=touch.py;
    const bool pressed=held&KEY_TOUCH;
    if (pressed && !touching) {
        heldAt=now;
        travel=scrollTravel=0;
        active=-1;
        pressedAction=Action::None;
        for (int i=0; i<int(buttons.size()); ++i) {
            if (!buttons[i].inside(x,y)) continue;
            focus=active=i;
            pressedAction=buttons[i].act;
            break;
        }
        if (active<0 && online && !gameView.active() && tab==Tab::Pad && !paused && y>=42 && y<187) {
            pointing=x<265;
            scrolling=!pointing;
        }
    } else if (pressed) {
        int mx=x-previousX, my=y-previousY;
        if (pointing) { dx+=mx; dy+=my; travel+=std::abs(mx)+std::abs(my); }
        if (scrolling) { scrollTravel-=my; wheel+=scrollTravel/10; scrollTravel%=10; }
    }
    if (pressed) {
        previousX=x; previousY=y;
        if (active>=0 && active<int(buttons.size())) {
            switch (buttons[active].act) {
            case Action::Left: mouse=1; break;
            case Action::Right: mouse=2; break;
            default: break;
            }
        }
    }
    if (!pressed && touching) {
        if (pointing && travel<=6 && now-heldAt<250 && !drag) mouse=1;
        if (active>=0 && active<int(buttons.size()) && buttons[active].act==pressedAction &&
            buttons[active].inside(previousX,previousY))
            handle(buttons[active].act,buttons[active].value);
        active=-1;
        pointing=scrolling=false;
    }
    touching=pressed;
}
void App::padInput() {
    if (!online || gameView.active() || paused || tab!=Tab::Pad) return;
    u32 mask=held&(extra?0xcfff:0x0fff);
    if (extra) mask|=irrstKeysHeld()&(KEY_ZL|KEY_ZR);
    if ((mask & (KEY_START|KEY_SELECT)) == (KEY_START|KEY_SELECT)) return;
    const bool gyroActive=gyro && pref.gyro && (mask&KEY_R);
    if (gyroActive) mask&=~KEY_R;
    const u32 bits=mask|u32(mouse|drag)<<16|u32(gyroActive)<<20;
    if (now<nextPoll && bits==lastMask) return;
    nextPoll=now+30;
    lastMask=bits;
    circlePosition stick{}, c{};
    angularRate rate{};
    hidCircleRead(&stick);
    if (extra) irrstCstickRead(&c);
    if (gyroActive) {
        hidGyroRead(&rate);
        if (!gyroHeld) { centerX=rate.y; centerY=rate.z; }
    }
    gyroHeld=gyroActive;
    Bytes b(24);
    dl::put32(b.data(),mask);
    auto put=[&](int at,int v){dl::put16(b.data()+at,u16(std::clamp(v,-32768,32767)));};
    put(4,stick.dx); put(6,stick.dy);
    put(8,c.dx); put(10,c.dy);
    put(12,gyroActive?rate.y-centerX:0); put(14,gyroActive?rate.z-centerY:0);
    put(16,dx); put(18,dy); put(20,wheel);
    b[22]=mouse|drag;
    b[23]=gyroActive;
    link.send(Type::Input,b);
    dx=dy=wheel=0;
    mouse=0;
}
void App::tick() {
    now=osGetTime();
    if (batteryService && now-lastBattery>10000) {
        if (R_FAILED(PTMU_GetBatteryLevel(&battery))) battery=255;
        lastBattery=now;
    }
    if (!notice.empty() && now>=noticeUntil) notice.clear();
    if (searching && now-last>250) {
        discovery.scan(now);
        if (pcIndex>=int(discovery.peers.size())) pcIndex=0;
        last=now;
    }
    if (suspend) {
        suspend=false;
        gameView.cancel();
        discovery.closeSocket();
        searching=false;
        drop(word::disconnected);
        compose();
        render();
        return;
    }
    if (!sync()) {
        compose();
        render();
        return;
    }
    if (online && now>=lastShell && now-lastShell>=100) reportShell(LidSample::Poll);
#ifndef DUALINK_DIRECT
    gameView.advance();
#endif
    compose();
    if (!buttons.empty()) {
        if (focus>=int(buttons.size())) focus=0;
        if (gameView.active() || !online || tab!=Tab::Pad) {
            int n=buttons.size();
            if (down&(KEY_DUP|KEY_DLEFT)) focus=(focus+n-1)%n;
            if (down&(KEY_DDOWN|KEY_DRIGHT)) focus=(focus+1)%n;
            if (down&KEY_A) handle(buttons[focus].act,buttons[focus].value);
            else if (down&KEY_B) {
                if (gameView.active()) handle(Action::Back);
                else if (online) handle(Action::Tab,int(Tab::Pad));
                else if (observed!=LinkState::Idle) drop(word::disconnected);
                else if (waitForget) waitForget=false;
                else handle(Action::Back);
            }
        }
    }
    processTouch();
    if (online && (held&(KEY_START|KEY_SELECT))==(KEY_START|KEY_SELECT)) drop(word::disconnected);
    padInput();
    compose();
    render();
}
bool App::run() {
    if (!top || !bottom || !text) return false;
    aptHookCookie hook{};
    aptHook(&hook, [](APT_HookType event,void *ctx) {
        auto &app=*static_cast<App *>(ctx);
        if (event==APTHOOK_ONSLEEP || (event==APTHOOK_ONSUSPEND && !app.keyboardOpen)) {
            app.suspend=true;
            app.gameView.cancel();
            app.link.suspendInput();
        }
        // Never treat a HOME transition or network loss as physical closure.
        if (event==APTHOOK_ONSLEEP) app.reportShell(LidSample::EnterSleep);
        if (event==APTHOOK_ONSUSPEND && !app.keyboardOpen) {
            // Cancel connect/handshake while the app still owns its services.
            app.link.requestStop();
            app.discovery.closeSocket();
            app.searching=false;
        }
        if (event==APTHOOK_ONWAKEUP) app.reportShell(LidSample::Wake);
    },this);
    while (aptMainLoop()) {
        hidScanInput();
        if (extra) irrstScanInput();
        held=hidKeysHeld();
        down=hidKeysDown();
        if (observed==LinkState::Idle && !gameView.active() && down&KEY_START) {
            // Only the explicit in-app exit still owns the display.
            C3D_FrameSync();
            break;
        }
        tick();
#ifndef DUALINK_DIRECT
        if (rebootPending) { C3D_FrameSync(); break; }
#endif
#ifdef DUALINK_DIRECT
        if (gameView.ready(online)) {
#else
        if (gameView.ready()) {
#endif
            if (online) link.handoff();
            C3D_FrameSync();
            break;
        }
    }
    aptUnhook(&hook);
    // HOME can close the app after GSP ownership has been released.
    // Waiting for another frame here can stall shutdown indefinitely.
    link.disconnect();
    discovery.closeSocket();
    return rebootPending;
}
}

int main() {
    gfxInitDefault();
    gfxSet3D(false);
    auto *memory=static_cast<u32 *>(memalign(0x1000,1024*1024));
    bool sockets=memory && R_SUCCEEDED(socInit(memory,1024*1024));
    bool rng=sockets && R_SUCCEEDED(sslcInit(0));
#ifndef DUALINK_DIRECT
    bool reboot=false;
#endif
    if (C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        if (C2D_Init(2048)) {
            C2D_Prepare();
#ifndef DUALINK_DIRECT
            { pad::App app(sockets && rng); reboot=app.run(); }
#else
            { pad::App app(sockets && rng); app.run(); }
#endif
            C2D_Fini();
        }
        C3D_Fini();
    }
    if (rng) sslcExit();
    if (sockets) socExit();
    free(memory);
    gfxExit();
#ifndef DUALINK_DIRECT
    // A failed load after boot services were patched needs a clean console.
    if (reboot && R_SUCCEEDED(ptmSysmInit())) {
        PTMSYSM_RebootAsync(0);
        ptmSysmExit();
    }
#endif
    return 0;
}
