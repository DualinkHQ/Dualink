// SPDX-License-Identifier: GPL-2.0-only
#include "media.hpp"
#include "avc.hpp"
#include "probe.h"
#include <cstring>

namespace pad {
Media::Media() {
    jpeg = tj3Init(TJINIT_DECOMPRESS);
    pixels = static_cast<Byte *>(linearAlloc(Pitch*Rows*3));
    if (jpeg && pixels && C3D_TexInit(&image, Pitch, Rows, GPU_RGB8)) {
        memset(pixels,0,Pitch*Rows*3);
        tj3Set(jpeg,TJPARAM_MAXPIXELS,Width*Height);
        tj3Set(jpeg,TJPARAM_MAXMEMORY,2);
        tj3Set(jpeg,TJPARAM_SCANLIMIT,8);
        tj3Set(jpeg,TJPARAM_STOPONWARNING,1);
        C3D_TexSetFilter(&image,GPU_NEAREST,GPU_NEAREST);
        videoReady = true;
    }
    pcm = static_cast<Byte *>(linearAlloc(Block*AudioSlots));
}
void Media::startAudio() {
    if (!audioReady && pcm && R_SUCCEEDED(ndspInit())) {
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        ndspChnReset(0);
        ndspChnSetInterp(0,NDSP_INTERP_LINEAR);
        ndspChnSetRate(0,24000);
        ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
        float mix[12]{1,1};
        ndspChnSetMix(0,mix);
        audioReady = true;
    }
}
void Media::stopAudio() {
    if (audioReady) {
        flushAudio();
        ndspExit();
        audioReady=false;
    }
}
Media::~Media() {
    reset();
    stopAudio();
    if (pcm) linearFree(pcm);
    if (jpeg) tj3Destroy(jpeg);
    if (videoReady) C3D_TexDelete(&image);
    if (pixels) linearFree(pixels);
}
Byte Media::capabilities(bool isNew) {
    // Pairing must not allocate decoder buffers or call the MVD service.
    canTryMvd = videoReady && isNew;
    return (canTryMvd ? 2 : 0) | (audioReady ? 4 : 0);
}
void Media::startMvd() {
    if (canTryMvd && !mvdReady) {
        nal = static_cast<Byte *>(linearMemAlign(dl::MaxPayload+32,128));
        decoded = static_cast<Byte *>(linearMemAlign(Width*Height*2,128));
        if (nal && decoded && R_SUCCEEDED(mvdstdInit(MVDMODE_VIDEOPROCESSING, MVD_INPUT_H264,
                MVD_OUTPUT_RGB565, MVD_DEFAULT_WORKBUF_SIZE, nullptr))) {
            mvdReady = true;
            mvdstdGenerateDefaultConfig(&mvdConfig,Width,Height,Width,Height,nullptr,
                                      reinterpret_cast<u32 *>(decoded),nullptr);
            // Verify the decoder before accepting the first H.264 frame.
            if (!h264(probe,sizeof probe) || !memcmp(decoded,decoded+2*(120*Width+200),2))
                endMvd();
        } else endMvd();
    }
}
void Media::endMvd() {
    if (mvdReady) mvdstdExit();
    if (nal) linearFree(nal);
    if (decoded) linearFree(decoded);
    mvdReady = false;
    nal = decoded = nullptr;
}
bool Media::h264(const Byte *frame, size_t length) {
    if (!mvdReady || length > dl::MaxPayload-4) return false;
    bool ready = false;
    auto submit = [&](const Byte *body, size_t bytes) {
        nal[0] = nal[1] = 0; nal[2] = 1;
        memcpy(nal+3,body,bytes);
        GSPGPU_FlushDataCache(nal,bytes+3);
        MVDSTD_ProcessNALUnitOut result{};
        auto status = mvdstdProcessVideoFrame(nal,bytes+3,0,&result);
        if (status == MVD_STATUS_FRAMEREADY) ready = true;
        return status == MVD_STATUS_FRAMEREADY || status == MVD_STATUS_PARAMSET || status == MVD_STATUS_OK;
    };
    if (!eachNal(frame,length,submit) || !ready) return false;
    Result status = MVD_STATUS_BUSY;
    for (int i = 0; i<30 && status == MVD_STATUS_BUSY; ++i) {
        status = mvdstdRenderVideoFrame(&mvdConfig,false);
        if (status == MVD_STATUS_BUSY) svcSleepThread(500000);
    }
    if (status != MVD_STATUS_OK) return false;
    GSPGPU_InvalidateDataCache(decoded,Width*Height*2);
    for (size_t y=0; y<Height; ++y) memcpy(pixels+y*Pitch*2,decoded+y*Width*2,Width*2);
    return true;
}
bool Media::still(const Byte *frame, size_t length) {
    return videoReady && tj3DecompressHeader(jpeg,frame,length)==0
        && tj3Get(jpeg,TJPARAM_JPEGWIDTH)==int(Width)
        && tj3Get(jpeg,TJPARAM_JPEGHEIGHT)==int(Height)
        && tj3Get(jpeg,TJPARAM_PRECISION)==8
        && !tj3Get(jpeg,TJPARAM_PROGRESSIVE) && !tj3Get(jpeg,TJPARAM_LOSSLESS)
        && tj3Decompress8(jpeg,frame,length,pixels,Pitch*3,TJPF_BGR)==0;
}
void Media::flushAudio() {
    if (audioReady) ndspChnWaveBufClear(0);
    memset(buffers,0,sizeof buffers);
    writeSlot=primed=0;
    hasAudioTime=false;
}
void Media::play(const Bytes &packet) {
    if (!audioReady || !useAudio || muted) return;
    u32 stamp=dl::get32(packet.data());
    if (hasAudioTime && stamp-lastAudio>180) flushAudio();
    lastAudio=stamp;
    hasAudioTime=true;
    if (buffers[writeSlot].status==NDSP_WBUF_PLAYING || buffers[writeSlot].status==NDSP_WBUF_QUEUED)
        flushAudio();
    auto *block=pcm+Block*writeSlot;
    memcpy(block,packet.data()+4,packet.size()-4);
    DSP_FlushDataCache(block,packet.size()-4);
    ndspWaveBuf &buf=buffers[writeSlot];
    buf={};
    buf.data_vaddr=block;
    buf.nsamples=(packet.size()-4)/2;
    if (!primed) { primed=1; writeSlot=1; return; }
    if (primed==1) { ndspChnWaveBufAdd(0,&buffers[0]); primed=2; }
    ndspChnWaveBufAdd(0,&buf);
    writeSlot=(writeSlot+1)%AudioSlots;
}
void Media::reset() {
    flushAudio();
    endMvd();
    format=0;
    hasPicture=fresh=awaiting=useAudio=false;
}
void Media::fallback(Link &link) {
    endMvd();
    hasPicture=fresh=false;
    format=0;
    awaiting=true;
    link.send(Type::Fallback);
}
bool Media::consume(Type type, const Bytes &packet, Link &link) {
    const Byte *data=packet.data();
    if (type==Type::Settings) {
        if (data[0]>2 || data[1]>1 || dl::get16(data+2)!=Width || dl::get16(data+4)!=Height
            || dl::get16(data+6)!=Width || dl::get16(data+8)!=Height || dl::get16(data+10)!=64) return false;
        flushAudio();
        useAudio=data[1];
        format=data[0];
        fresh=hasPicture=awaiting=false;
        if (format==2) {
            startMvd();
            if (!mvdReady) fallback(link);
        } else endMvd();
        return !format || videoReady;
    }
    if (type==Type::Audio) { play(packet); return true; }
    if (type!=Type::Jpeg && type!=Type::H264) return false;
    if (awaiting || !format) return true;
    if (type==Type::H264 && format==2) {
        if (!h264(data+4,packet.size()-4)) { fallback(link); return true; }
    } else if (type==Type::Jpeg && format==1) {
        if (!still(data+4,packet.size()-4)) return false;
    } else return false;
    fresh=true;
    return link.send(Type::Ack,Bytes(data,data+4));
}
bool Media::draw(u64 now) {
    if (fresh) {
        const u32 dim=GX_BUFFER_DIM(Pitch,Rows);
        const auto packed = format==2 ? GX_TRANSFER_FMT_RGB565 : GX_TRANSFER_FMT_RGB8;
        const u32 flags = GX_TRANSFER_IN_FORMAT(packed) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)
                        | GX_TRANSFER_FLIP_VERT(1) | GX_TRANSFER_OUT_TILED(1);
        GSPGPU_FlushDataCache(pixels,Pitch*Rows*(format==2?2:3));
        C3D_SyncDisplayTransfer(reinterpret_cast<u32 *>(pixels),dim,static_cast<u32 *>(image.data),dim,flags);
        fresh=false;
        hasPicture=true;
        lastVisible=now;
    }
    if (!hasPicture || now-lastVisible>2000) return false;
    C2D_DrawImageAt(C2D_Image{&image,&crop},0,0,0);
    return true;
}
}
