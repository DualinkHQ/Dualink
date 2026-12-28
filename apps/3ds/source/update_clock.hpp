// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <ctime>
#include <cstdint>
#include <string>
namespace pad::clock {
inline bool leap(int y){return y%4==0 && (y%100!=0 || y%400==0);}
inline int64_t parse(const std::string &digits,int zoneHours){
    if(digits.size()!=12 || digits.find_first_not_of("0123456789")!=std::string::npos)return -1;
    auto two=[&](int i){return (digits[i]-'0')*10+digits[i+1]-'0';};
    const int year=two(0)*100+two(2),month=two(4),day=two(6),hour=two(8),minute=two(10);
    if(year<2025 || year>2099 || month<1 || month>12 || hour>23 || minute>59)return -1;
    const int months[]={31,leap(year)?29:28,31,30,31,30,31,31,30,31,30,31};
    if(day<1 || day>months[month-1])return -1;
    int64_t days=day-1;
    for(int i=1970;i<year;++i)days+=365+leap(i);
    for(int i=1;i<month;++i)days+=months[i-1];
    return days*86400+(hour-zoneHours)*3600+minute*60;
}
void init();
bool adjust(int64_t utc);
std::string display(int zoneHours);
}
