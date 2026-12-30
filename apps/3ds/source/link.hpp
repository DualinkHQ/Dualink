// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <3ds.h>
#include <wire.hpp>
#include <array>
#include <atomic>
#include <deque>
#include <string>
#include <vector>

namespace pad {
using dl::Byte;
using dl::Type;
using Bytes = std::vector<Byte>;
struct Message {
    Type type{};
    Bytes body;
};
struct Peer {
    std::string ip;
    std::string name;
    u64 seen;
};
bool usableIP(const std::string &ip);
class Discovery {
    int fd{-1};
public:
    std::vector<Peer> peers;
    bool open();
    void scan(u64 now);
    void closeSocket();
    ~Discovery() { closeSocket(); }
};

enum class LinkState { Idle, Connecting, Handshake, Approval, Online, Unreachable, Auth, Timeout, Lost, Invalid, Busy };

// The worker exclusively owns TLS. A short critical section is used only for
// queue operations, never for network, drawing, keyboard or disk access.
class Link {
    LightLock mutex{};
    std::deque<Message> incoming, outgoing;
    std::atomic<bool> stop{false};
    std::atomic<bool> gameRequested{false};
    Thread worker{};
    std::string address;
    Bytes secret, hello;
    void run();
    bool deliver(Message message);
    bool next(Message &message);
    void cleanup();
public:
    std::atomic<LinkState> state{LinkState::Idle};
    std::atomic<int> diagnostic{0};
    bool pairing{};
    Link();
    ~Link();
    Link(const Link &) = delete;
    void connectTo(const std::string &ip, const Bytes &key, const Bytes &greeting);
    void disconnect();
    void handoff();
    void requestStop() { stop=true; }
    void suspendInput();
    bool canQueueFilePacket();
    bool send(Type type, const Bytes &body = {});
    bool pop(Message &message);
};
}
