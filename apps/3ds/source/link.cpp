// SPDX-License-Identifier: GPL-2.0-only
#include "link.hpp"
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>
#include <algorithm>
#include <cstring>
#include <cerrno>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/platform_util.h>
#include <mbedtls/ssl.h>

namespace pad {
namespace {
struct Guard {
    LightLock &lock;
    explicit Guard(LightLock &l) : lock(l) { LightLock_Lock(&lock); }
    ~Guard() { LightLock_Unlock(&lock); }
};
bool nonblocking(int fd) {
    const int f = fcntl(fd, F_GETFL, 0);
    return f != -1 && fcntl(fd, F_SETFL, f | O_NONBLOCK) == 0;
}
bool transient() {
    return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINTR;
}
bool pending(int code) {
    return code == MBEDTLS_ERR_SSL_WANT_READ || code == MBEDTLS_ERR_SSL_WANT_WRITE;
}
int readSocket(void *ctx, unsigned char *buf, size_t size) {
    const int n = recv(*static_cast<int *>(ctx), buf, size, 0);
    if (n >= 0) return n;
    return transient() ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_SSL_INTERNAL_ERROR;
}
int writeSocket(void *ctx, const unsigned char *buf, size_t size) {
    const int n = ::send(*static_cast<int *>(ctx), buf, size, 0);
    if (n >= 0) return n;
    return transient() ? MBEDTLS_ERR_SSL_WANT_WRITE : MBEDTLS_ERR_SSL_INTERNAL_ERROR;
}
int entropy(void *, unsigned char *buf, size_t size) {
    return R_SUCCEEDED(sslcGenerateRandomData(buf, size)) ? 0 : MBEDTLS_ERR_CTR_DRBG_ENTROPY_SOURCE_FAILED;
}
struct Channel {
    int fd{-1};
    int diagnostic=0;
    mbedtls_ctr_drbg_context rng{};
    mbedtls_ssl_context tls{};
    mbedtls_ssl_config config{};
    Channel() {
        mbedtls_ctr_drbg_init(&rng);
        mbedtls_ssl_init(&tls);
        mbedtls_ssl_config_init(&config);
    }
    ~Channel() {
        mbedtls_ssl_free(&tls);
        mbedtls_ssl_config_free(&config);
        mbedtls_ctr_drbg_free(&rng);
        if (fd >= 0) close(fd);
    }
    bool dial(const std::string &address, const std::atomic<bool> &stop) {
        fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0 || !nonblocking(fd)) { diagnostic=errno; return false; }
        sockaddr_in to{};
        to.sin_family = AF_INET;
        to.sin_port = htons(dl::Port);
        if (inet_pton(AF_INET, address.c_str(), &to.sin_addr) != 1) return false;
        int yes = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
        if (!connect(fd, reinterpret_cast<sockaddr *>(&to), sizeof to)) return true;
        if (errno==EISCONN) return true;
        if (errno != EINPROGRESS && errno!=EALREADY && !transient()) { diagnostic=errno; return false; }
        pollfd p{fd, POLLOUT, 0};
        for (int t = 0; t < 200 && !stop; ++t) {
            int r = poll(&p, 1, 40);
            if (r < 0 && !transient()) { diagnostic=errno; return false; }
            if (r > 0) {
                // Confirm completion using the actual peer, independently of
                // platform-specific SO_ERROR result conventions.
                sockaddr_in peer{};
                socklen_t length=sizeof peer;
                if (getpeername(fd,reinterpret_cast<sockaddr*>(&peer),&length)>=0 &&
                    peer.sin_addr.s_addr==to.sin_addr.s_addr && peer.sin_port==to.sin_port) return true;
                int error{};
                socklen_t n = sizeof error;
                const int status=getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&n);
                if (status>=0 && error) { diagnostic=error; return false; }
                if (p.revents & (POLLERR|POLLHUP|POLLNVAL)) {
                    diagnostic=status<0?errno:ECONNREFUSED;
                    return false;
                }
                if (p.revents & POLLOUT) return true;
            }
        }
        diagnostic=ETIMEDOUT;
        return false;
    }
    bool authenticate(const Bytes &key, const std::atomic<bool> &stop) {
        const auto *id = reinterpret_cast<const Byte *>(key.size() == 4 ? "Dualink1" : "Dualink2");
        if (mbedtls_ctr_drbg_seed(&rng, entropy, nullptr, id, 8) != 0 ||
            mbedtls_ssl_config_defaults(&config, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT) ||
            (key.size()==32 && mbedtls_ssl_conf_psk(&config, key.data(), key.size(), id, 8))) return false;
        static constexpr int setup[]={MBEDTLS_TLS_ECJPAKE_WITH_AES_128_CCM_8,0};
        static constexpr int saved[]={MBEDTLS_TLS_PSK_WITH_AES_128_GCM_SHA256,0};
        mbedtls_ssl_conf_ciphersuites(&config,key.size()==4?setup:saved);
        mbedtls_ssl_conf_rng(&config, mbedtls_ctr_drbg_random, &rng);
        if (mbedtls_ssl_setup(&tls, &config)) return false;
        if(key.size()==4 && mbedtls_ssl_set_hs_ecjpake_password(&tls,key.data(),key.size())) return false;
        mbedtls_ssl_set_bio(&tls, &fd, writeSocket, readSocket, nullptr);
        const u64 begin = osGetTime();
        while (!stop && osGetTime() - begin < 8000) {
            const int n = mbedtls_ssl_handshake(&tls);
            if (!n) return true;
            if (!pending(n)) { diagnostic=n; return false; }
            svcSleepThread(2000000);
        }
        return false;
    }
    bool write(Type type, const Bytes &body, u32 seq, unsigned deadline = 250) {
        const auto h = dl::header(type, seq, body.size());
        if (!dl::valid(h, seq)) return false;
        Bytes wire(h.begin(), h.end());
        wire.insert(wire.end(), body.begin(), body.end());
        const u64 begin = osGetTime();
        size_t offset{};
        while (offset < wire.size() && osGetTime() - begin < deadline) {
            int n = mbedtls_ssl_write(&tls, wire.data() + offset, wire.size() - offset);
            if (n > 0) offset += n;
            else if (pending(n)) svcSleepThread(1000000);
            else return false;
        }
        return offset == wire.size();
    }
};
}
bool usableIP(const std::string &ip) {
    in_addr a{};
    if (ip.size() > 15 || ip.find('\0') != std::string::npos || inet_pton(AF_INET, ip.c_str(), &a) != 1) return false;
    u32 n = ntohl(a.s_addr);
#if defined(DUALINK_LOOPBACK_TEST) && !defined(__3DS__)
    if (n==0x7f000001) return true;
#endif
    return (n >> 24) == 10 || (n >> 20) == 0xac1 || (n >> 16) == 0xc0a8 || (n >> 16) == 0xa9fe;
}
bool Discovery::open() {
    closeSocket();
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_port = htons(dl::Port + 1);
    local.sin_addr.s_addr = INADDR_ANY;
    if (fd < 0 || !nonblocking(fd) || bind(fd, reinterpret_cast<sockaddr *>(&local), sizeof local)) {
        closeSocket();
        return false;
    }
    return true;
}
void Discovery::scan(u64 now) {
    peers.erase(std::remove_if(peers.begin(), peers.end(), [now](const Peer& p){ return now-p.seen > 8000; }), peers.end());
    for (int i = 0; fd >= 0 && i < 4; ++i) {
        sockaddr_in from{};
        socklen_t size = sizeof from;
        char b[96]{}, address[16]{};
        int n = recvfrom(fd, b, sizeof b, 0, reinterpret_cast<sockaddr *>(&from), &size);
        if (n < 0) break;
        if (n <= 10 || n >= 96 || memcmp(b, "Dualink/1 ", 10)) continue;
        if (!inet_ntop(AF_INET, &from.sin_addr, address, sizeof address) || !usableIP(address)) continue;
        std::string name(b + 10, n - 10);
        if (!std::all_of(name.begin(), name.end(), [](unsigned char c){return c >= 32 && c < 127;})) name = "PC";
        auto it = std::find_if(peers.begin(), peers.end(), [&](const Peer &p){return p.ip == address;});
        if (it == peers.end()) {
            if (peers.size() < 12) peers.push_back({address, name.substr(0, 24), now});
        } else it->seen = now;
    }
}
void Discovery::closeSocket() {
    if (fd >= 0) close(fd);
    fd = -1;
    peers.clear();
}

Link::Link() { LightLock_Init(&mutex); }
Link::~Link() { disconnect(); }
void Link::cleanup() {
    stop = true;
    if (worker) { threadJoin(worker, UINT64_MAX); threadFree(worker); worker = nullptr; }
    if (!secret.empty()) mbedtls_platform_zeroize(secret.data(), secret.size());
    secret.clear();
    incoming.clear();
    outgoing.clear();
}
void Link::disconnect() {
    cleanup();
    state = LinkState::Idle;
}
void Link::handoff() {
    if (state==LinkState::Online) {
        Guard lock(mutex);
        outgoing.clear();
        gameRequested=true;
        stop=true;
    }
    disconnect();
    gameRequested=false;
}
void Link::connectTo(const std::string &ip, const Bytes &key, const Bytes &greeting) {
    cleanup();
    diagnostic=0;
    if (!usableIP(ip) || (key.size() != 4 && key.size() != 32)) {
        state = LinkState::Invalid;
        return;
    }
    address = ip;
    secret = key;
    pairing = key.size() == 4;
    hello = greeting;
    state = LinkState::Connecting;
    stop = false;
    s32 priority = 0x30;
    svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    worker = threadCreate([](void *ctx) { static_cast<Link *>(ctx)->run(); }, this,
                          192 * 1024, priority, -2, false);
    if (!worker) state = LinkState::Busy;
}
bool Link::canQueueFilePacket() {
    Guard g(mutex);
    // Pace bulk traffic to one worker batch and leave space for input and cancellation.
    return state == LinkState::Online && outgoing.size() < 4;
}
bool Link::send(Type type, const Bytes &body) {
    if (state != LinkState::Online || !dl::valid(dl::header(type, 0, body.size()), 0)) return false;
    if (type==Type::Lid && (body.size()!=1 || body[0]>3)) return false;
    Guard g(mutex);
    if (outgoing.size() >= 32) { state = LinkState::Busy; stop = true; return false; }
    outgoing.push_back({type,body});
    return true;
}
void Link::suspendInput() {
    if (state!=LinkState::Online) return;
    Guard g(mutex);
    // APT may stop the worker before it can transmit. Discard stale actions.
    outgoing.erase(std::remove_if(outgoing.begin(),outgoing.end(),
                   [](const Message &m){ return m.type!=Type::Lid; }),outgoing.end());
    outgoing.push_front({Type::Release,{}});
}
bool Link::next(Message &message) {
    Guard g(mutex);
    if (outgoing.empty()) return false;
    message = std::move(outgoing.front());
    outgoing.pop_front();
    return true;
}
bool Link::pop(Message &message) {
    Guard g(mutex);
    if (incoming.empty()) return false;
    message = std::move(incoming.front());
    incoming.pop_front();
    return true;
}
bool Link::deliver(Message message) {
    Guard g(mutex);
    // Only independent still frames and all-IDR samples may be dropped.
    auto video = [](Type t) { return t == Type::H264 || t == Type::Jpeg; };
    if (video(message.type) || message.type == Type::Settings || message.type == Type::Status) {
        auto stale = [&](const Message &m) {
            return message.type == Type::Status ? m.type == Type::Status : video(m.type);
        };
        incoming.erase(std::remove_if(incoming.begin(), incoming.end(), stale), incoming.end());
    }
    if (message.type == Type::Audio && incoming.size() > 8) return true;
    if (incoming.size() >= 128) return false;
    incoming.push_back(std::move(message));
    return true;
}
void Link::run() {
    Channel ch;
    if (!ch.dial(address, stop)) { diagnostic=ch.diagnostic; state = LinkState::Unreachable; return; }
    state = LinkState::Handshake;
    if (!ch.authenticate(secret, stop)) { diagnostic=ch.diagnostic; state = LinkState::Auth; return; }
    mbedtls_platform_zeroize(secret.data(), secret.size());
    state = LinkState::Approval;
    u32 tx{}, rx{};
    if (!ch.write(Type::Hello, hello, tx++)) { state = LinkState::Lost; return; }
    u64 lastRead = osGetTime(), lastPing = lastRead;
    dl::Header h{};
    Message incomingPacket;
    bool readingBody = false;
    size_t offset = 0;
    while (!stop) {
        Message out;
        for (int i = 0; i < 4 && next(out); ++i) {
            if (!ch.write(out.type, out.body, tx++)) { state = LinkState::Lost; return; }
        }
        const auto now = osGetTime();
        if (now - lastRead > (state == LinkState::Approval ? 90000 : 10000)) {
            state = LinkState::Timeout;
            return;
        }
        if (state == LinkState::Online && now - lastPing >= 2000) {
            Bytes stamp(4);
            dl::put32(stamp.data(), now);
            if (!ch.write(Type::Ping, stamp, tx++)) { state = LinkState::Lost; return; }
            lastPing = now;
        }
        Byte *dest = readingBody ? incomingPacket.body.data() : h.data();
        size_t wanted = readingBody ? incomingPacket.body.size() : h.size();
        int n = mbedtls_ssl_read(&ch.tls, dest + offset, wanted - offset);
        if (pending(n)) { svcSleepThread(2000000); continue; }
        if (n <= 0) { state = LinkState::Lost; return; }
        offset += n;
        if (offset < wanted) continue;
        offset = 0;
        if (!readingBody) {
            if (!dl::valid(h, rx++)) { state = LinkState::Invalid; return; }
            incomingPacket.type = Type(h[3]);
            incomingPacket.body.resize(dl::get32(h.data()+8));
            if (!incomingPacket.body.empty()) { readingBody = true; continue; }
        }
        readingBody = false;
        lastRead = now;
        const Type type = incomingPacket.type;
        if (type == Type::Bye) { state = LinkState::Lost; return; }
        if (type == Type::Ping) {
            if (!ch.write(Type::Pong, incomingPacket.body, tx++)) { state = LinkState::Lost; return; }
            continue;
        }
        if (type == Type::Pong) continue;
        if (state == LinkState::Approval) {
            if (type != Type::Welcome || incomingPacket.body.size() != (pairing ? 32 : 0)) { state = LinkState::Invalid; return; }
            state = LinkState::Online;
        } else if (type == Type::Welcome) { state = LinkState::Invalid; return; }
        if (!deliver(std::move(incomingPacket))) { state = LinkState::Busy; return; }
    }
    if (state == LinkState::Online && ch.write(Type::Release, {}, tx++, 100)) {
        // If the TCP session survived, flush the final shell reports before
        // teardown. Never replay input or transfer data on wake.
        Message out;
        unsigned reports=0;
        while (reports<2 && next(out)) {
            if (out.type!=Type::Lid) continue;
            if (!ch.write(Type::Lid,out.body,tx++,40)) return;
            ++reports;
        }
        if (gameRequested && !ch.write(Type::Game, {}, tx++, 150)) return;
        ch.write(Type::Bye, {}, tx++, 100);
    }
    mbedtls_ssl_close_notify(&ch.tls);
}
}
