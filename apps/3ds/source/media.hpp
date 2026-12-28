// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "link.hpp"
#include <citro2d.h>
#include <turbojpeg.h>

namespace pad {
class Media {
    static constexpr size_t Width=400, Height=240, Pitch=512, Rows=256;
    static constexpr size_t AudioSlots=5, Block=4096;
    C3D_Tex image{};
    Tex3DS_SubTexture crop{Width,Height,0,1,float(Width)/Pitch,1-float(Height)/Rows};
    Byte *pixels{}, *nal{}, *decoded{}, *pcm{};
    ndspWaveBuf buffers[AudioSlots]{};
    MVDSTD_Config mvdConfig{};
    tjhandle jpeg{};
    bool videoReady{}, audioReady{}, useAudio{}, mvdReady{}, fresh{}, awaiting{}, hasPicture{};
    unsigned writeSlot{}, primed{};
    u32 lastAudio{};
    bool hasAudioTime{};
    u64 lastVisible{};
    Byte format{};
    bool canTryMvd{};
    void startMvd();
    void endMvd();
    bool h264(const Byte *frame, size_t length);
    bool still(const Byte *frame, size_t length);
    void play(const Bytes &packet);
    void flushAudio();
    void fallback(Link &link);
public:
    bool muted{};
    Media();
    ~Media();
    Media(const Media &) = delete;
    Byte capabilities(bool isNew);
    void reset();
    void startAudio();
    void stopAudio();
    bool consume(Type type, const Bytes &packet, Link &link);
    bool draw(u64 now);
    bool sound() const { return audioReady; }
    void mute(bool value) { muted=value; if (muted) flushAudio(); }
    Byte codec() const { return format; }
};
}
