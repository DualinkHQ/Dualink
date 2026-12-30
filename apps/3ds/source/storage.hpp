// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "link.hpp"
#include "strings.hpp"
#include <mbedtls/sha256.h>
#include <cstdio>
#include <deque>

namespace pad {
struct Preferences {
    Bytes key;
    std::string address;
    Language language{Language::English};
    bool gyro{}, muted{}, video{true}, automaticUpdates{true};
    int profile{};
    bool load();
    bool save() const;
    bool forget();
private:
    bool readFile(const char *path);
};
struct FileEntry {
    std::string name;
    u32 size;
};
enum class FileStatus { Idle, Waiting, Transfer, Saved, Sent, Cancelled, Refused, Full, Conflict, CheckFailed, ReadError, Failed };
class Storage {
    Link &link;
    enum class Phase { Idle, WaitBegin, WaitReady, Upload, Download, WaitDone } phase{Phase::Idle};
    FILE *file{};
    mbedtls_sha256_context hash{};
    std::string temp;
    std::vector<FileEntry> announced;
    size_t cursor{};
    bool listing{}, requestedList{}, refreshPending{};
    std::deque<Type> cancelledReplies;
    u64 activeAt{};
    void end(FileStatus status);
    void reject(FileStatus status);
    void receive(const FileEntry &entry);
    void finish(const Bytes &expected);
    bool writeFile(const Bytes &payload);
public:
    std::vector<FileEntry> sdFiles, pcFiles;
    FileEntry current;
    u32 progress{};
    FileStatus status{FileStatus::Idle};
    bool loading{};
    explicit Storage(Link &connection);
    ~Storage();
    bool busy() const { return phase != Phase::Idle; }
    void cancel();
    void reset();
    void refresh();
    void scan();
    void request(const FileEntry &entry);
    void offer(const FileEntry &entry);
    bool consume(Type type, const Bytes &payload);
    void tick(u64 now);
};
}
