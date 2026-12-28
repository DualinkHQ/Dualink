// macOS 13+; compile with Objective-C++ ARC. No event taps or microphone access.
#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#import <Carbon/Carbon.h>
#import <CoreMedia/CoreMedia.h>
#import <IOKit/hidsystem/IOLLEvent.h>
#import <IOKit/hidsystem/ev_keymap.h>
#import <ScreenCaptureKit/ScreenCaptureKit.h>
#import <Security/Security.h>
#include <mach/mach.h>
#include <mach/mach_host.h>
#include <mach/host_info.h>
#include <mach/vm_statistics.h>
#include "native.hpp"
#include <QHash>
#include <QtEndian>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>

namespace {
thread_local CGEventFlags modifiers = 0;
thread_local unsigned mouseButtons = 0;

bool post(CGEventRef event) {
    if (!event) return false;
    CGEventSetFlags(event, CGEventGetFlags(event) | modifiers);
    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
    return true;
}
bool cursor(CGPoint &point) {
    auto event = CGEventCreate(nullptr);
    if (!event) return false;
    point = CGEventGetLocation(event);
    CFRelease(event);
    return true;
}
bool mouse(CGMouseButton button, bool down) {
    static constexpr CGEventType types[][2] = {
        { kCGEventLeftMouseUp, kCGEventLeftMouseDown },
        { kCGEventRightMouseUp, kCGEventRightMouseDown },
        { kCGEventOtherMouseUp, kCGEventOtherMouseDown },
    };
    const auto bit = 1u << unsigned(button);
    if (!down) mouseButtons &= ~bit;
    CGPoint point;
    if (!cursor(point)) return false;
    const bool ok = post(CGEventCreateMouseEvent(nullptr, types[button][down], point, button));
    if (ok && down) mouseButtons |= bit;
    return ok;
}
bool systemKey(int key, bool down) {
    @autoreleasepool {
        const NSInteger state = down ? 0x0a00 : 0x0b00;
        NSEvent *event = [NSEvent otherEventWithType:NSEventTypeSystemDefined
            location:NSZeroPoint modifierFlags:NSEventModifierFlags(state)
            timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:0 context:nil
            subtype:NX_SUBTYPE_AUX_CONTROL_BUTTONS data1:(key << 16) | state data2:-1];
        if (!event.CGEvent) return false;
        CGEventPost(kCGHIDEventTap, event.CGEvent);
        return true;
    }
}
} // namespace

namespace dl {
bool Native::key(QString code, bool down) {
    if (!CGPreflightPostEventAccess()) {
        modifiers = 0;
        mouseButtons = 0;
        return false;
    }
    if (code == "Mouse1") return mouse(kCGMouseButtonLeft, down);
    if (code == "Mouse2") return mouse(kCGMouseButtonRight, down);
    if (code == "Mouse3") return mouse(kCGMouseButtonCenter, down);

    static const QHash<QString,int> media = {
        {"Play", NX_KEYTYPE_PLAY}, {"Next", NX_KEYTYPE_NEXT}, {"Prev", NX_KEYTYPE_PREVIOUS},
        {"Vol+", NX_KEYTYPE_SOUND_UP}, {"Vol-", NX_KEYTYPE_SOUND_DOWN}, {"Mute", NX_KEYTYPE_MUTE}
    };
    if (const auto i=media.constFind(code); i!=media.cend()) return systemKey(i.value(), down);
    static const QHash<QString,CGKeyCode> keys = {
        {"Enter",kVK_Return},{"Esc",kVK_Escape},{"Tab",kVK_Tab},{"Space",kVK_Space},
        {"Shift",kVK_Shift},{"Ctrl",kVK_Control},{"Alt",kVK_Option},{"Cmd",kVK_Command},
        {"Backspace",kVK_Delete},{"Left",kVK_LeftArrow},{"Up",kVK_UpArrow},
        {"Right",kVK_RightArrow},{"Down",kVK_DownArrow},
        {"A",kVK_ANSI_A},{"B",kVK_ANSI_B},{"C",kVK_ANSI_C},{"D",kVK_ANSI_D},
        {"E",kVK_ANSI_E},{"F",kVK_ANSI_F},{"G",kVK_ANSI_G},{"H",kVK_ANSI_H},
        {"I",kVK_ANSI_I},{"J",kVK_ANSI_J},{"K",kVK_ANSI_K},{"L",kVK_ANSI_L},
        {"M",kVK_ANSI_M},{"N",kVK_ANSI_N},{"O",kVK_ANSI_O},{"P",kVK_ANSI_P},
        {"Q",kVK_ANSI_Q},{"R",kVK_ANSI_R},{"S",kVK_ANSI_S},{"T",kVK_ANSI_T},
        {"U",kVK_ANSI_U},{"V",kVK_ANSI_V},{"W",kVK_ANSI_W},{"X",kVK_ANSI_X},
        {"Y",kVK_ANSI_Y},{"Z",kVK_ANSI_Z},{"0",kVK_ANSI_0},{"1",kVK_ANSI_1},
        {"2",kVK_ANSI_2},{"3",kVK_ANSI_3},{"4",kVK_ANSI_4},{"5",kVK_ANSI_5},
        {"6",kVK_ANSI_6},{"7",kVK_ANSI_7},{"8",kVK_ANSI_8},{"9",kVK_ANSI_9}
    };
    const auto it = keys.constFind(code.size()==1 ? code.toUpper() : code);
    if (it==keys.cend()) return false;
    CGEventFlags bit = 0;
    switch (it.value()) {
        case kVK_Shift: bit = kCGEventFlagMaskShift; break;
        case kVK_Option: bit = kCGEventFlagMaskAlternate; break;
        case kVK_Control: bit = kCGEventFlagMaskControl; break;
        case kVK_Command: bit = kCGEventFlagMaskCommand; break;
        default: break;
    }
    auto event = CGEventCreateKeyboardEvent(nullptr,it.value(),down);
    if (!event) return false;
    modifiers = down ? modifiers | bit : modifiers & ~bit;
    if (bit) CGEventSetFlags(event,CGEventGetFlags(event) & ~bit);
    return post(event);
}
void Native::move(int dx, int dy, int wheel) {
    if (!CGPreflightPostEventAccess()) return;
    CGPoint point;
    if ((dx||dy) && cursor(point)) {
        point.x += dx;
        point.y += dy;
        CGEventType type=kCGEventMouseMoved;
        CGMouseButton button=kCGMouseButtonLeft;
        if (mouseButtons&1) type=kCGEventLeftMouseDragged;
        else if (mouseButtons&2) { type=kCGEventRightMouseDragged; button=kCGMouseButtonRight; }
        else if (mouseButtons&4) { type=kCGEventOtherMouseDragged; button=kCGMouseButtonCenter; }
        if (auto event=CGEventCreateMouseEvent(nullptr,type,point,button)) {
            CGEventSetIntegerValueField(event,kCGMouseEventDeltaX,dx);
            CGEventSetIntegerValueField(event,kCGMouseEventDeltaY,dy);
            post(event);
        }
    }
    if (wheel) post(CGEventCreateScrollWheelEvent(nullptr,kCGScrollEventUnitLine,1,wheel));
}
bool Native::text(QStringView value) {
    if (!CGPreflightPostEventAccess()) return false;
    for (qsizetype i=0;i<value.size();) {
        UniChar units[2] = { value[i++].unicode(), 0 };
        UniCharCount count=1;
        if (QChar::isHighSurrogate(units[0]) && i<value.size() && value[i].isLowSurrogate()) {
            units[1] = value[i++].unicode();
            count = 2;
        }
        for (const bool down : {true,false}) {
            auto event=CGEventCreateKeyboardEvent(nullptr,0,down);
            if (!event) return false;
            CGEventSetFlags(event,0);
            CGEventKeyboardSetUnicodeString(event,count,units);
            CGEventPost(kCGHIDEventTap,event);
            CFRelease(event);
        }
    }
    return true;
}
QString Native::foreground() {
    @autoreleasepool {
        NSString *name=NSWorkspace.sharedWorkspace.frontmostApplication.executableURL.lastPathComponent;
        return name ? QString::fromNSString(name) : QString{};
    }
}
bool Native::emergency() {
    const auto state=kCGEventSourceStateCombinedSessionState;
    const auto flags=CGEventSourceFlagsState(state);
    return (flags & kCGEventFlagMaskControl) && (flags & kCGEventFlagMaskShift)
        && CGEventSourceKeyState(state,kVK_F12);
}
QString Native::stats() {
    static thread_local quint64 prevTotal=0,prevIdle=0;
    auto host = mach_host_self();
    host_cpu_load_info_data_t cpu{};
    mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
    QStringList fields;
    if (host_statistics(host,HOST_CPU_LOAD_INFO,reinterpret_cast<host_info_t>(&cpu),&count)==KERN_SUCCESS) {
        quint64 total=0;
        for (auto value:cpu.cpu_ticks) total+=value;
        const quint64 idle=cpu.cpu_ticks[CPU_STATE_IDLE];
        if (prevTotal && total>prevTotal && idle>=prevIdle && idle-prevIdle<=total-prevTotal)
            fields << QString("CPU %1%").arg(100-100*(idle-prevIdle)/(total-prevTotal));
        prevTotal=total;
        prevIdle=idle;
    }
    vm_statistics64_data_t vm{};
    count = HOST_VM_INFO64_COUNT;
    if (host_statistics64(host,HOST_VM_INFO64,reinterpret_cast<host_info64_t>(&vm),&count)==KERN_SUCCESS) {
        const quint64 pages=quint64(vm.active_count)+vm.wire_count+vm.compressor_page_count;
        fields << QString("RAM %1 MiB").arg(pages*vm_page_size/(1024*1024));
    }
    mach_port_deallocate(mach_task_self(),host);
    return fields.join("   ");
}
QString Native::capability() {
    return QString("macOS · %1 · %2 · No virtual HID")
        .arg(CGPreflightPostEventAccess() ? "Quartz" : "Accessibility permission required",
             CGPreflightScreenCaptureAccess() ? "ScreenCaptureKit" : "Screen recording permission required");
}

// Keep the credential in the local login keychain. device.bin holds only an
// opaque identifier. Replacing a pairing invalidates older identifiers.
QByteArray Native::protect(QByteArray data, bool encode, QString account) {
    @autoreleasepool {
        NSString *recordID=account.isEmpty()?@"paired-console-v1":("paired-console-"+account).toNSString();
        NSMutableDictionary *entry=[@{
            (__bridge id)kSecClass:(__bridge id)kSecClassGenericPassword,
            (__bridge id)kSecAttrService:@"io.github.dualinkhq.Dualink",
            (__bridge id)kSecAttrAccount:recordID
        } mutableCopy];
        if (encode) {
            if (data.isEmpty()) {
                SecItemDelete((__bridge CFDictionaryRef)entry);
                return {};
            }
            if (data.size()!=32) return {};
            QByteArray token(16, '\0');
            if (SecRandomCopyBytes(kSecRandomDefault,16,reinterpret_cast<unsigned char*>(token.data()))!=errSecSuccess) return {};
            const auto record=token+data;
            NSDictionary *attributes=@{
                (__bridge id)kSecValueData:[NSData dataWithBytes:record.constData() length:48]
            };
            OSStatus result=SecItemUpdate((__bridge CFDictionaryRef)entry,(__bridge CFDictionaryRef)attributes);
            if (result==errSecItemNotFound) {
                [entry addEntriesFromDictionary:attributes];
                result=SecItemAdd((__bridge CFDictionaryRef)entry,nullptr);
            }
            return result==errSecSuccess ? token : QByteArray{};
        }
        if (data.size()!=16) return {};
        entry[(__bridge id)kSecReturnData]=@YES;
        CFTypeRef raw=nullptr;
        if (SecItemCopyMatching((__bridge CFDictionaryRef)entry,&raw)!=errSecSuccess) return {};
        NSData *record=CFBridgingRelease(raw);
        if (record.length!=48 || std::memcmp(record.bytes,data.constData(),16)) return {};
        return QByteArray(static_cast<const char*>(record.bytes)+16,32);
    }
}
} // namespace dl

// Each capture owns its sink. A late callback after stop cannot write to a new session.
@interface DualinkAudioSink : NSObject <SCStreamOutput, SCStreamDelegate> {
@public
    std::mutex lock;
    QByteArray pending;
}
@end

@implementation DualinkAudioSink
- (void)stream:(SCStream *)stream didStopWithError:(NSError *)error {
    (void)stream; (void)error;
    std::lock_guard guard(lock);
    pending.clear();
}
- (void)stream:(SCStream *)stream didOutputSampleBuffer:(CMSampleBufferRef)buffer
        ofType:(SCStreamOutputType)kind {
    (void)stream;
    if (kind!=SCStreamOutputTypeAudio || !CMSampleBufferDataIsReady(buffer)) return;
    const auto format=CMSampleBufferGetFormatDescription(buffer);
    if (!format) return;
    const auto *desc=CMAudioFormatDescriptionGetStreamBasicDescription(format);
    if (!desc || desc->mSampleRate!=24000 || desc->mChannelsPerFrame!=1 ||
        desc->mFormatID!=kAudioFormatLinearPCM || desc->mBitsPerChannel!=32 ||
        !(desc->mFormatFlags & kAudioFormatFlagIsFloat)) return;
    const auto frames=CMSampleBufferGetNumSamples(buffer);
    if (frames<1 || frames>8192) return;
    AudioBufferList list{};
    CMBlockBufferRef block=nullptr;
    const OSStatus status=CMSampleBufferGetAudioBufferListWithRetainedBlockBuffer(
        buffer,nullptr,&list,sizeof(list),nullptr,nullptr,
        kCMSampleBufferFlag_AudioBufferList_Assure16ByteAlignment,&block);
    if (!status && list.mNumberBuffers==1 && list.mBuffers[0].mData &&
            list.mBuffers[0].mDataByteSize>=frames*sizeof(float)) {
        const auto *samples=static_cast<const float*>(list.mBuffers[0].mData);
        QByteArray pcm(frames*2,Qt::Uninitialized);
        for (qsizetype i=0;i<frames;++i) {
            const auto f=std::isfinite(samples[i]) ? std::clamp(samples[i],-1.f,1.f) : 0.f;
            qToLittleEndian<qint16>(qint16(std::lround(f*32767.f)),pcm.data()+i*2);
        }
        std::lock_guard guard(lock);
        pending.append(pcm);
        if (pending.size()>4096) pending.remove(0,pending.size()-4096);
    }
    if (block) CFRelease(block);
}
@end

namespace dl {
struct Loopback::Impl {
    SCStream *stream=nil;
    DualinkAudioSink *sink=nil;
    ~Impl() {
        [stream stopCaptureWithCompletionHandler:nil];
        [stream removeStreamOutput:sink type:SCStreamOutputTypeAudio error:nil];
    }
};
Loopback::Loopback()=default;
Loopback::~Loopback()=default;
QStringList Loopback::devices() { return {"System audio (ScreenCaptureKit)"}; }

bool Loopback::start(int device) {
    stop();
    // This worker can wait for startup, but never block on a GUI permission prompt.
    if (device!=0 || [NSThread isMainThread] || !CGPreflightScreenCaptureAccess()) return false;
    @autoreleasepool {
        dispatch_semaphore_t ready=dispatch_semaphore_create(0);
        __block SCDisplay *display=nil;
        [SCShareableContent getShareableContentExcludingDesktopWindows:YES onScreenWindowsOnly:YES
            completionHandler:^(SCShareableContent *content,NSError *error) {
                if (!error) display=content.displays.firstObject;
                dispatch_semaphore_signal(ready);
            }];
        if (dispatch_semaphore_wait(ready,dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC)) || !display) return false;
        SCContentFilter *filter=[[SCContentFilter alloc] initWithDisplay:display excludingWindows:@[]];
        SCStreamConfiguration *config=[SCStreamConfiguration new];
        config.width=64;
        config.height=64;
        config.capturesAudio=YES;
        config.excludesCurrentProcessAudio=YES;
        config.sampleRate=24000;
        config.channelCount=1;
        auto current=std::make_unique<Impl>();
        current->sink=[DualinkAudioSink new];
        current->stream=[[SCStream alloc] initWithFilter:filter configuration:config delegate:current->sink];
        dispatch_queue_t queue=dispatch_queue_create("io.github.dualinkhq.audio",DISPATCH_QUEUE_SERIAL);
        if (![current->stream addStreamOutput:current->sink type:SCStreamOutputTypeAudio
                        sampleHandlerQueue:queue error:nil]) return false;
        __block bool started=false;
        [current->stream startCaptureWithCompletionHandler:^(NSError *error) {
            started=!error;
            dispatch_semaphore_signal(ready);
        }];
        if (dispatch_semaphore_wait(ready,dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC)) || !started) return false;
        impl=std::move(current);
        return true;
    }
}
QByteArray Loopback::read() {
    if (!impl) return {};
    std::unique_lock guard(impl->sink->lock,std::try_to_lock);
    if (!guard.owns_lock()) return {};
    QByteArray result;
    result.swap(impl->sink->pending);
    return result;
}
void Loopback::stop() { impl.reset(); }

// The unsigned desktop build has no virtual HID driver or provisioning.
// Quartz key, pointer and media mappings remain available without one.
struct Pad::Impl {};
Pad::Pad()=default;
Pad::~Pad()=default;
bool Pad::update(quint32,int,int,int,int) { return false; }
void Pad::stop() { impl.reset(); }
} // namespace dl
