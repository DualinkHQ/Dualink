#include "native.hpp"
#include <QFileInfo>
#include <QHash>
#include <QLibrary>
#include <QtEndian>
#include <windows.h>
#include <wincrypt.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <xinput.h>
#include <cmath>
using Microsoft::WRL::ComPtr;

namespace dl {
static bool dispatch(INPUT input){return SendInput(1,&input,sizeof(INPUT))==1;}
bool Native::key(QString code,bool down){
    INPUT e{};
    if(code.startsWith("Mouse")){
        e.type=INPUT_MOUSE;
        e.mi.dwFlags=code=="Mouse1"?(down?MOUSEEVENTF_LEFTDOWN:MOUSEEVENTF_LEFTUP):
            code=="Mouse2"?(down?MOUSEEVENTF_RIGHTDOWN:MOUSEEVENTF_RIGHTUP):
            (down?MOUSEEVENTF_MIDDLEDOWN:MOUSEEVENTF_MIDDLEUP);
    } else {
        static const QHash<QString,int> codes={{"Enter",VK_RETURN},{"Esc",VK_ESCAPE},{"Tab",VK_TAB},
            {"Space",VK_SPACE},{"Shift",VK_SHIFT},{"Ctrl",VK_CONTROL},{"Alt",VK_MENU},{"Backspace",VK_BACK},
            {"Left",VK_LEFT},{"Up",VK_UP},{"Down",VK_DOWN},{"Right",VK_RIGHT},{"Play",VK_MEDIA_PLAY_PAUSE},
            {"Next",VK_MEDIA_NEXT_TRACK},{"Prev",VK_MEDIA_PREV_TRACK},{"Vol+",VK_VOLUME_UP},
            {"Vol-",VK_VOLUME_DOWN},{"Mute",VK_VOLUME_MUTE}};
        int vk=codes.value(code,0);
        if(code.size()==1&&code[0].isLetterOrNumber()) vk=code[0].toUpper().unicode();
        if(!vk) return false;
        e.type=INPUT_KEYBOARD;e.ki.wVk=WORD(vk);
        e.ki.dwFlags=down?0:KEYEVENTF_KEYUP;
        if((vk>=VK_LEFT&&vk<=VK_DOWN)||vk>=VK_VOLUME_MUTE) e.ki.dwFlags|=KEYEVENTF_EXTENDEDKEY;
    }
    return dispatch(e);
}
void Native::move(int x,int y,int wheel){
    INPUT e{};e.type=INPUT_MOUSE;
    if(x||y){e.mi.dx=x;e.mi.dy=y;e.mi.dwFlags=MOUSEEVENTF_MOVE;dispatch(e);}
    if(wheel){e.mi.dwFlags=MOUSEEVENTF_WHEEL;e.mi.mouseData=DWORD(wheel*WHEEL_DELTA);dispatch(e);}
}
bool Native::text(QStringView s){
    INPUT e{};e.type=INPUT_KEYBOARD;
    for(auto c:s){
        e.ki.wScan=c.unicode();
        e.ki.dwFlags=KEYEVENTF_UNICODE;if(!dispatch(e))return false;
        e.ki.dwFlags|=KEYEVENTF_KEYUP;if(!dispatch(e))return false;
    }
    return true;
}
QString Native::foreground(){
    DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    wchar_t buf[2048];DWORD n=2048;QString app;
    if(h&&QueryFullProcessImageNameW(h,0,buf,&n)) app=QFileInfo(QString::fromWCharArray(buf,int(n))).fileName();
    if(h) CloseHandle(h);
    return app;
}
bool Native::emergency(){
    return GetAsyncKeyState(VK_CONTROL)<0&&GetAsyncKeyState(VK_SHIFT)<0&&GetAsyncKeyState(VK_F12)<0;
}
QString Native::capability(){return "Windows · SendInput / WASAPI";}
QString Native::stats(){
    MEMORYSTATUSEX mem{sizeof(mem)};GlobalMemoryStatusEx(&mem);
    FILETIME idle{},kernel{},user{};
    static quint64 prev=0,prevIdle=0;
    GetSystemTimes(&idle,&kernel,&user);
    auto time=[](FILETIME t){return quint64(t.dwHighDateTime)<<32|t.dwLowDateTime;};
    auto total=time(kernel)+time(user);
    auto cpu=prev&&total>prev?QString::number(100-100*(time(idle)-prevIdle)/(total-prev)):"-";
    prev=total;prevIdle=time(idle);
    return QString("CPU %1%   RAM %2%").arg(cpu).arg(mem.dwMemoryLoad);
}
QByteArray Native::protect(QByteArray b,bool encode,QString){
    DATA_BLOB in{DWORD(b.size()),reinterpret_cast<BYTE*>(b.data())},out{};
    if(b.isEmpty())return {};
    bool ok=encode?CryptProtectData(&in,L"Dualink",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out):
        CryptUnprotectData(&in,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out);
    if(!ok) return {};
    QByteArray result(reinterpret_cast<char*>(out.pbData),out.cbData);
    SecureZeroMemory(out.pbData,out.cbData);LocalFree(out.pbData);
    return result;
}

struct Apartment {
    HRESULT result=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    ~Apartment(){if(SUCCEEDED(result))CoUninitialize();}
};
static ComPtr<IMMDeviceEnumerator> devicesApi(){
    ComPtr<IMMDeviceEnumerator> api;
    CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&api));
    return api;
}
QStringList Loopback::devices(){
    Apartment co;
    QStringList devices{"Default output"};
    auto api=devicesApi(); ComPtr<IMMDeviceCollection> list;
    if(!api||FAILED(api->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&list)))return devices;
    UINT count=0; list->GetCount(&count);
    for(UINT i=0;i<count;i++){
        ComPtr<IMMDevice> dev;ComPtr<IPropertyStore> props;
        QString name=QString("Output %1").arg(i+1);
        if(SUCCEEDED(list->Item(i,&dev))&&SUCCEEDED(dev->OpenPropertyStore(STGM_READ,&props))){
            PROPVARIANT v{};if(SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName,&v))&&v.vt==VT_LPWSTR)
                name=QString::fromWCharArray(v.pwszVal);
            PropVariantClear(&v);
        }
        devices<<name;
    }
    return devices;
}
struct Loopback::Impl {
    Apartment co;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioCaptureClient> stream;
    WAVEFORMATEX *format=nullptr;
    bool fp=false;int phase=0;
    ~Impl(){ if(client)client->Stop();if(format)CoTaskMemFree(format); }
};
Loopback::Loopback()=default;
Loopback::~Loopback()=default;
bool Loopback::start(int index){
    stop();
    auto p=std::make_unique<Impl>();
    auto api=devicesApi();if(!api)return false;
    ComPtr<IMMDevice> device;
    if(index==0)api->GetDefaultAudioEndpoint(eRender,eConsole,&device);
    else {
        ComPtr<IMMDeviceCollection> list;
        if(SUCCEEDED(api->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&list)))list->Item(UINT(index-1),&device);
    }
    if(!device||FAILED(device->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,
        reinterpret_cast<void**>(p->client.GetAddressOf())))||FAILED(p->client->GetMixFormat(&p->format)))return false;
    auto f=p->format;
    p->fp=f->wFormatTag==WAVE_FORMAT_IEEE_FLOAT||
        (f->wFormatTag==WAVE_FORMAT_EXTENSIBLE&&reinterpret_cast<WAVEFORMATEXTENSIBLE*>(f)->SubFormat.Data1==WAVE_FORMAT_IEEE_FLOAT);
    if(f->wBitsPerSample!=(p->fp?32:16)||f->nChannels==0||f->nSamplesPerSec<24000) return false;
    if(FAILED(p->client->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_LOOPBACK,1000000,0,f,nullptr))||
       FAILED(p->client->GetService(IID_PPV_ARGS(&p->stream)))||FAILED(p->client->Start()))return false;
    impl=std::move(p);return true;
}
QByteArray Loopback::read(){
    QByteArray out;if(!impl)return out;
    auto &p=*impl;
    UINT32 frames=0;DWORD flags;BYTE *data;
    for(int packet=0;packet<8;packet++){
        auto hr=p.stream->GetBuffer(&data,&frames,&flags,nullptr,nullptr);
        if(hr==AUDCLNT_S_BUFFER_EMPTY)break;
        if(FAILED(hr)){stop();break;}
        for(UINT i=0;i<frames;i++){
            p.phase+=24000;
            if(p.phase<int(p.format->nSamplesPerSec))continue;
            p.phase-=int(p.format->nSamplesPerSec);
            float mix=0;
            auto channels=p.format->nChannels;
            if(!(flags&AUDCLNT_BUFFERFLAGS_SILENT)){
                for(UINT c=0;c<channels;++c){
                    auto j=i*channels+c;
                    mix+=p.fp?reinterpret_cast<float*>(data)[j]*32767:float(reinterpret_cast<short*>(data)[j]);
                }
            }
            qint16 sample=qint16(qBound(-32767.f,mix/channels,32767.f));
            out.append(reinterpret_cast<char*>(&sample),2);
        }
        p.stream->ReleaseBuffer(frames);
    }
    return out.right(4096);
}
void Loopback::stop(){impl.reset();}

// Optional installed driver client. Resolve only from the system directory, never CWD.
struct Pad::Impl {
    QLibrary lib{qEnvironmentVariable("SystemRoot")+"/System32/ViGEmClient.dll"};
    using Create=void*(__cdecl*)();
    using Attach=unsigned(__cdecl*)(void*);
    using Target=unsigned(__cdecl*)(void*,void*);
    using Free=void(__cdecl*)(void*);
    using Update=unsigned(__cdecl*)(void*,void*,XINPUT_GAMEPAD);
    void *client=nullptr,*pad=nullptr;
    Free release=nullptr,freePad=nullptr,disconnect=nullptr;
    Target remove=nullptr; Update send=nullptr;
    bool attached=false;
    bool init(){
        auto alloc=Create(lib.resolve("vigem_alloc"));
        auto connect=Attach(lib.resolve("vigem_connect"));
        auto create=Create(lib.resolve("vigem_target_x360_alloc"));
        auto add=Target(lib.resolve("vigem_target_add"));
        remove=Target(lib.resolve("vigem_target_remove"));release=Free(lib.resolve("vigem_free"));
        freePad=Free(lib.resolve("vigem_target_free")); disconnect=Free(lib.resolve("vigem_disconnect"));
        send=Update(lib.resolve("vigem_target_x360_update"));
        if(!alloc||!connect||!create||!add||!remove||!release||!freePad||!disconnect||!send)return false;
        client=alloc();if(!client||connect(client)!=0x20000000)return false;
        pad=create();return attached=pad&&add(client,pad)==0x20000000;
    }
    ~Impl(){if(attached)remove(client,pad);if(pad)freePad(pad);if(client){disconnect(client);release(client);}}
};
Pad::Pad()=default;
Pad::~Pad()=default;
bool Pad::update(quint32 mask,int cx,int cy,int rx,int ry){
    if(!impl){impl=std::make_unique<Impl>();impl->init();}
    if(!impl->attached)return false;
    static const WORD buttons[]={0x2000,0x1000,32,16,8,4,1,2,512,256,0x8000,0x4000};
    XINPUT_GAMEPAD x{};
    for(int i=0;i<12;i++)if(mask&(1u<<i))x.wButtons|=buttons[i];
    x.bLeftTrigger=mask&(1<<14)?255:0;x.bRightTrigger=mask&(1<<15)?255:0;
    auto axis=[](int v){return short(qBound(-156,v,156)*209);};
    x.sThumbLX=axis(cx);x.sThumbLY=axis(cy);x.sThumbRX=axis(rx);x.sThumbRY=axis(ry);
    return impl->send(impl->client,impl->pad,x)==0x20000000;
}
void Pad::stop(){impl.reset();}
}
