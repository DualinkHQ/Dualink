// SPDX-License-Identifier: GPL-2.0-only
#include "update_clock.hpp"
#include <mbedtls/platform_time.h>
#include <cstdio>
#include <limits>
namespace pad::clock {
namespace {
// Only changed on the main thread while the downloader is stopped.
int64_t offset=0;
constexpr char file[]="sdmc:/3ds/Dualink/update-time.bin";
mbedtls_time_t corrected(mbedtls_time_t *out){
    const auto now=mbedtls_time_t(int64_t(std::time(nullptr))+offset);
    if(out)*out=now;
    return now;
}
}
void init(){
    if(auto f=fopen(file,"rb")){
        int64_t delta=0;
        if(fread(&delta,sizeof delta,1,f)==1 && delta>=-4102444800LL && delta<=4102444800LL)
            offset=delta;
        fclose(f);
    }
#ifdef __3DS__
    mbedtls_platform_set_time(corrected);
#endif
}
bool adjust(int64_t utc){
    if(utc<1735657200 || utc>4102444799LL || utc>std::numeric_limits<time_t>::max())return false;
    const int64_t next=utc-int64_t(std::time(nullptr));
    if(next-offset<5 && next-offset>-5)return true;
    offset=next;
    auto f=fopen(file,"wb");
    if(!f)return false;
    bool ok=fwrite(&offset,sizeof offset,1,f)==1;
    return fclose(f)==0 && ok;
}
std::string display(int zoneHours){
    time_t value=corrected(nullptr)+zoneHours*3600;
    std::tm date{};
    char result[40]{};
    if(!gmtime_r(&value,&date))return "-";
    std::strftime(result,sizeof result,"%Y/%m/%d  %H:%M",&date);
    return std::string(result)+(zoneHours==9?"  JST":"  UTC");
}
}
