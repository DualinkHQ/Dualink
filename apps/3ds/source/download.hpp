// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <atomic>
#include <cstdint>
#include <string>
namespace pad::download {
enum class Result { Ok, NotFound, Failed, Cancelled, Dns, Tcp, Time, Certificate, Tls, Http };
bool split(const std::string &url,std::string &host,std::string &path);
Result get(const std::string &url,uint8_t *out,size_t size,const std::atomic<bool> &cancel,std::atomic<int> &percent);
}
