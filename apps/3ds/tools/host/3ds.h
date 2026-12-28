// SPDX-License-Identifier: GPL-2.0-only
#pragma once
// Linux integration-test adapters for the libctru calls used by link.cpp.
// TCP, Mbed TLS, framing, hashing and SD I/O use the production code paths.
#ifdef __3DS__
#error "A host test header was added to a console build"
#endif
#include <chrono>
#include <cstdint>
#include <mutex>
#include <thread>
#include <sys/random.h>
using u32 = uint32_t;
using u64 = uint64_t;
using s32 = int32_t;
using LightLock = std::mutex;
using Thread = std::thread *;
constexpr int CUR_THREAD_HANDLE=0;
inline void LightLock_Init(LightLock *) {}
inline void LightLock_Lock(LightLock *lock) { lock->lock(); }
inline void LightLock_Unlock(LightLock *lock) { lock->unlock(); }
inline void svcGetThreadPriority(s32 *,int) {}
inline void svcSleepThread(u64 n) { std::this_thread::sleep_for(std::chrono::nanoseconds(n)); }
inline u64 osGetTime() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline Thread threadCreate(void(*fn)(void *), void *p, size_t, int, int, bool) { return new std::thread(fn,p); }
inline void threadJoin(Thread thread,u64) { thread->join(); }
inline void threadFree(Thread thread) { delete thread; }
inline bool R_SUCCEEDED(int r) { return r==0; }
inline int sslcGenerateRandomData(unsigned char *data,size_t n) {
    return getrandom(data,n,0)==ssize_t(n) ? 0 : -1;
}
