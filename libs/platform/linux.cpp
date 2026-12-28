#include "native.hpp"
#include <QFile>
#include <QMutex>
#include <QHash>
#include <thread>
#include <utility>
#include <cmath>
#include <atomic>
#include <fcntl.h>
#include <linux/uinput.h>
#include <unistd.h>
#include <pulse/simple.h>
#include <sys/sysinfo.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/extensions/XTest.h>
#include <X11/keysym.h>

namespace dl {
static Display *screen(){
    struct XConn {
        Display *d=qEnvironmentVariableIsSet("WAYLAND_DISPLAY")?nullptr:XOpenDisplay(nullptr);
        ~XConn(){if(d)XCloseDisplay(d);}
    };
    thread_local XConn c;
    return c.d;
}
bool Native::key(QString k,bool down){
    auto d=screen();if(!d)return false;
    static const QHash<QString,QByteArray> keys={{"Space","space"},{"Ctrl","Control_L"},{"Shift","Shift_L"},
        {"Alt","Alt_L"},{"Enter","Return"},{"Esc","Escape"},{"Backspace","BackSpace"},
        {"Mute","XF86AudioMute"},{"Play","XF86AudioPlay"},{"Next","XF86AudioNext"},{"Prev","XF86AudioPrev"},
        {"Vol+","XF86AudioRaiseVolume"},{"Vol-","XF86AudioLowerVolume"}};
    if(k.startsWith("Mouse"))XTestFakeButtonEvent(d,k=="Mouse1"?1:k=="Mouse2"?3:2,down,0);
    else {
        auto vk=XKeysymToKeycode(d,XStringToKeysym(keys.value(k,k.toLatin1()).constData()));
        if(!vk)return false;
        XTestFakeKeyEvent(d,vk,down,0);
    }
    XFlush(d);return true;
}
void Native::move(int x,int y,int wheel){
    if(auto d=screen()){
        if(x||y)XTestFakeRelativeMotionEvent(d,x,y,0);
        for(int i=0;i<std::abs(wheel);i++){
            XTestFakeButtonEvent(d,wheel>0?4:5,true,0);
            XTestFakeButtonEvent(d,wheel>0?4:5,false,0);
        }
        XFlush(d);
    }
}
bool Native::text(QStringView s){
    if(!screen())return false;
    for(auto u:s.toString().toUcs4()){
        key("Ctrl",true);key("Shift",true);key("u",true);key("u",false);key("Shift",false);key("Ctrl",false);
        for(auto c:QString::number(u,16)){key(QString(c),true);key(QString(c),false);}
        key("Enter",true);key("Enter",false);
    }
    return true;
}
QString Native::foreground(){
    auto d=screen();if(!d)return {};
    auto get=[d](Window w,const char *property,Atom type){
        Atom a;int f;unsigned long n,r;unsigned char *out=nullptr;unsigned long val=0;
        if(XGetWindowProperty(d,w,XInternAtom(d,property,False),0,1,False,type,&a,&f,&n,&r,&out)==Success&&n==1&&out&&f==32)
            val=*reinterpret_cast<unsigned long*>(out);
        if(out)XFree(out);
        return val;
    };
    auto win=get(DefaultRootWindow(d),"_NET_ACTIVE_WINDOW",XA_WINDOW);if(!win)return {};
    QFile comm(QString("/proc/%1/comm").arg(get(win,"_NET_WM_PID",XA_CARDINAL)));
    return comm.open(QFile::ReadOnly)?QString::fromUtf8(comm.readAll()).trimmed():QString{};
}
QString Native::stats(){
    struct sysinfo info{};
    if(sysinfo(&info)||!info.totalram)return {};
    return QString("Load %1  RAM %2%").arg(double(info.loads[0])/65536,0,'f',1).arg(100-100*info.freeram/info.totalram);
}
QString Native::capability(){return qEnvironmentVariableIsSet("WAYLAND_DISPLAY")?"Wayland · portal capture · XTest input unavailable":"X11 · XTest / PulseAudio";}
bool Native::emergency(){
    auto d=screen();if(!d)return false;
    char keys[32]{};XQueryKeymap(d,keys);
    auto down=[&](KeySym s){auto k=XKeysymToKeycode(d,s);return (keys[k/8]&(1<<(k%8)))!=0;};
    return down(XK_F12)&&(down(XK_Control_L)||down(XK_Control_R))&&(down(XK_Shift_L)||down(XK_Shift_R));
}
QByteArray Native::protect(QByteArray b,bool,QString){return b;}

struct Loopback::Impl{
    pa_simple *stream=nullptr;
    QMutex mutex;
    QByteArray data;
    std::jthread thread;
    ~Impl(){if(thread.joinable()){thread.request_stop();thread.join();}if(stream)pa_simple_free(stream);}
};
Loopback::Loopback()=default;
Loopback::~Loopback()=default;
QStringList Loopback::devices(){return {"PulseAudio / PipeWire · default monitor"};}
bool Loopback::start(int){
    stop();impl=std::make_unique<Impl>();auto p=impl.get();
    pa_sample_spec spec{PA_SAMPLE_S16LE,24000,1};
    pa_buffer_attr attr{uint32_t(-1),uint32_t(-1),uint32_t(-1),uint32_t(-1),960};
    p->stream=pa_simple_new(nullptr,"Dualink",PA_STREAM_RECORD,"@DEFAULT_MONITOR@","Desktop",&spec,nullptr,&attr,nullptr);
    if(!p->stream)return false;
    p->thread=std::jthread([p](std::stop_token token){
        char b[960];
        while(!token.stop_requested()&&!pa_simple_read(p->stream,b,sizeof b,nullptr)){
            QMutexLocker guard(&p->mutex);p->data=(p->data+QByteArray(b,sizeof b)).right(3840);
        }
    });
    return true;
}
QByteArray Loopback::read(){if(!impl)return {};QMutexLocker lock(&impl->mutex);return std::exchange(impl->data,{});}
void Loopback::stop(){impl.reset();}
struct Pad::Impl {
    int fd=-1;
    Impl(){
        fd=::open("/dev/uinput",O_WRONLY|O_NONBLOCK|O_CLOEXEC);
        if(fd<0)return;
        ioctl(fd,UI_SET_EVBIT,EV_KEY);ioctl(fd,UI_SET_EVBIT,EV_ABS);
        for(int k=BTN_GAMEPAD;k<=BTN_THUMBR;k++)ioctl(fd,UI_SET_KEYBIT,k);
        for(int k=BTN_DPAD_UP;k<=BTN_DPAD_RIGHT;k++)ioctl(fd,UI_SET_KEYBIT,k);
        for(int k:{ABS_X,ABS_Y,ABS_RX,ABS_RY}){
            ioctl(fd,UI_SET_ABSBIT,k);uinput_abs_setup s{};s.code=k;
            s.absinfo.minimum=-156;s.absinfo.maximum=156;ioctl(fd,UI_ABS_SETUP,&s);
        }
        uinput_setup u{};u.id.bustype=BUS_VIRTUAL;qstrncpy(u.name,"Dualink",UINPUT_MAX_NAME_SIZE);
        if(ioctl(fd,UI_DEV_SETUP,&u)<0||ioctl(fd,UI_DEV_CREATE)<0){::close(fd);fd=-1;}
    }
    ~Impl(){if(fd>=0){ioctl(fd,UI_DEV_DESTROY);::close(fd);}}
};
Pad::Pad()=default;
Pad::~Pad()=default;
void Pad::stop(){impl.reset();}
bool Pad::update(quint32 buttons,int x,int y,int rx,int ry){
    if(!impl)impl=std::make_unique<Impl>();
    if(impl->fd<0)return false;
    input_event ev[21]{};
    static const quint16 keys[]={BTN_EAST,BTN_SOUTH,BTN_SELECT,BTN_START,BTN_DPAD_RIGHT,BTN_DPAD_LEFT,BTN_DPAD_UP,
        BTN_DPAD_DOWN,BTN_TR,BTN_TL,BTN_NORTH,BTN_WEST,0,0,BTN_TL2,BTN_TR2};
    int n=0;
    for(int i=0;i<16;++i)if(keys[i])ev[n++]={{},EV_KEY,keys[i],int(buttons>>i&1)};
    ev[n++]={{},EV_ABS,ABS_X,x};ev[n++]={{},EV_ABS,ABS_Y,-y};
    ev[n++]={{},EV_ABS,ABS_RX,rx};ev[n++]={{},EV_ABS,ABS_RY,-ry};
    ev[n++]={{},EV_SYN,SYN_REPORT,0};
    return ::write(impl->fd,ev,n*sizeof(input_event))==ssize_t(n*sizeof(input_event));
}
}
