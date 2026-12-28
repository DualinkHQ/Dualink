// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "media.hpp"
#include "storage.hpp"
#include "strings.hpp"
#include "lid.hpp"
#ifdef DUALINK_DIRECT
#include "viewer_handoff.hpp"
#else
#include "ntr_launch.hpp"
#endif

namespace pad {
enum class Action {
    None, Discover, Manual, Pair, Retry, Reconnect, Forget, Language, PrevPC, NextPC, Disconnect,
    Tab, Left, Right, Drag, Keyboard, Run, Page, SwitchSource, ChooseFile,
    CopyFile, Refresh, Stop, Profile, ToggleMode, Mute, Gyro, Pause,
    Control, Game, Back,
#ifdef DUALINK_DIRECT
    OpenViewer, ReturnHome
#else
    Reboot
#endif
};
enum class Tab { Pad, Panel, Files, Settings };
struct Button {
    int x,y,w,h;
    Action act;
    std::string caption;
    int value;
    bool highlighted;
    bool inside(int px,int py) const { return px>=x && px<x+w && py>=y && py<y+h; }
};
class App {
    C3D_RenderTarget *top{}, *bottom{};
    C2D_TextBuf text{};
    Preferences pref;
    Link link;
    Storage storage{link};
    Discovery discovery;
    Media media;
    LidTracker lid;
#ifdef DUALINK_DIRECT
    ViewerHandoff gameView;
    std::string localAddress;
#else
    NtrLaunch gameView;
#endif
    std::vector<Button> buttons;
    std::string labels[12], status, target, notice, model;
    bool isNew{}, gyro{}, extra{}, batteryService{}, online{}, searching{}, waitForget{}, fromSD{}, paused{};
    bool keyboardOpen{}, suspend{}, canNetwork{}, home{true};
    int focus{}, page{}, pcIndex{}, fileIndex{}, active{-1}, previousX{}, previousY{};
    Action pressedAction{Action::None};
    int dx{}, dy{}, wheel{}, scrollTravel{}, travel{}, mouse{}, drag{};
    int centerX{}, centerY{};
    u64 now{}, last{}, nextPoll{}, noticeUntil{}, heldAt{}, lastBattery{}, lastShell{};
    u8 battery{255}, hardware{255};
    u32 held{}, down{}, lastMask{};
    bool touching{}, scrolling{}, pointing{}, gyroHeld{}, rebootPending{};
    Tab tab{Tab::Pad};
    LinkState observed{LinkState::Idle};
    const char *tr(Words pair) const { return pair(pref.japanese); }
    void say(Words pair);
    void save();
    void pair(std::string address, bool reconnect);
    void drop(Words why);
    void resetInput();
    void reportShell(LidSample event);
    void padInput();
    void processTouch();
    void handle(Action act, int value=0);
    void compose();
    void render();
    void drawHome();
    void drawGameView();
    void drawButtons();
    void label(const std::string &s, float x, float y, float maxWidth, float scale, u32 color, bool center=false);
    void button(int x,int y,int w,int h,Action action,std::string caption,int value=0,bool high=false);
    std::string keyboard(Words hint, int count, bool hide=false);
    bool read(Message &msg);
    bool sync();
    void tick();
public:
    explicit App(bool ready);
    ~App();
    bool run();
};
}
