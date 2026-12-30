// SPDX-License-Identifier: GPL-2.0-only
#include "storage.hpp"
#include "safety.hpp"
#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <mbedtls/platform_util.h>
#include <algorithm>
#include <cstring>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

namespace pad {
namespace {
constexpr char folder[] = "sdmc:/3ds/Dualink/";
constexpr char share[] = "sdmc:/3ds/Dualink/Files/";
constexpr char config[] = "sdmc:/3ds/Dualink/settings.bin";
constexpr char staging[] = "sdmc:/3ds/Dualink/settings.new";
constexpr char backup[] = "sdmc:/3ds/Dualink/settings.bak";
void initDirs() {
    mkdir("sdmc:/3ds", 0700);
    mkdir(folder, 0700);
    mkdir(share, 0700);
}
bool exists(const std::string &path) {
    struct stat s{};
    return stat(path.c_str(), &s) == 0 || errno != ENOENT;
}
bool fileInfo(const std::string &name, FileEntry &entry) {
    struct stat st{};
    if (!safeName(name) || stat((share + name).c_str(), &st) || !S_ISREG(st.st_mode)
        || st.st_size < 0 || static_cast<uint64_t>(st.st_size) > dl::MaxFile) return false;
    entry = {name, static_cast<u32>(st.st_size)};
    return true;
}
Bytes metadata(const FileEntry &entry) {
    Bytes result(4);
    dl::put32(result.data(), entry.size);
    result.insert(result.end(), entry.name.begin(), entry.name.end());
    return result;
}
}
bool Preferences::load() {
    initDirs();
    if (exists(config)) {
        if (!readFile(config)) return false;
        // A completed save can be interrupted before the old pairing is removed.
        remove(backup);
        remove(staging);
        return true;
    }
    // Between renames the staged settings may already contain a completed
    // unpair. Prefer that record over a backup with obsolete credentials.
    for (const char *path : {staging,backup}) {
        if (!readFile(path)) continue;
        if (!rename(path,config)) {
            remove(staging);
            remove(backup);
        }
        return true;
    }
    return false;
}
bool Preferences::readFile(const char *path) {
    FILE *f = fopen(path,"rb");
    if (!f) return false;
    Byte bytes[56]{};
    bool valid = fread(bytes, 1, sizeof bytes, f) == sizeof bytes && fgetc(f) == EOF && !ferror(f)
              && !memcmp(bytes,"DL1",3) && bytes[3] <= 15 && bytes[4] <= 2 && bytes[5] <= 15;
    fclose(f);
    if (valid) {
        if (!key.empty()) mbedtls_platform_zeroize(key.data(),key.size());
        address.clear();
        key.clear();
        std::string ip(reinterpret_cast<const char *>(bytes+6), bytes[5]);
        if (!ip.empty() && usableIP(ip)) {
            address = ip;
            key.assign(bytes+24, bytes+56);
        }
        language = storedLanguage(bytes[3], bytes[21]);
        automaticUpdates = bytes[22] != 1; // Legacy settings have a zero here.
        gyro = bytes[3] & 2;
        muted = bytes[3] & 4;
        video = bytes[3] & 8;
        profile = bytes[4];
    }
    mbedtls_platform_zeroize(bytes, sizeof bytes);
    return valid;
}
bool Preferences::save() const {
    initDirs();
    FILE *f = fopen(staging, "wb");
    if (!f) return false;
    // DL1 leaves bytes 21..23 unused between the IPv4 string and the key.
    // Preserve the legacy JP bit so old builds can still read these settings.
    const bool jp = language == Language::Japanese;
    Byte bytes[56]{'D','L','1',Byte(jp | gyro<<1 | muted<<2 | video<<3),Byte(profile)};
    bytes[21] = static_cast<Byte>(language);
    bytes[22] = automaticUpdates ? 0 : 1;
    if (key.size() == 32 && usableIP(address)) {
        bytes[5] = address.size();
        memcpy(bytes+6,address.data(),address.size());
        memcpy(bytes+24,key.data(),key.size());
    }
    bool ok = fwrite(bytes,1,sizeof bytes,f) == sizeof bytes;
    mbedtls_platform_zeroize(bytes, sizeof bytes);
    ok = fclose(f) == 0 && ok;
    if (!ok) { remove(staging); return false; }
    const bool hadSettings = exists(config);
    if (hadSettings && ((exists(backup) && remove(backup)) || rename(config,backup))) {
        remove(staging);
        return false;
    }
    if (rename(staging,config)) {
        if (hadSettings) rename(backup,config);
        remove(staging);
        return false;
    }
    return !exists(backup) || remove(backup)==0;
}
bool Preferences::forget() {
    if (!key.empty()) mbedtls_platform_zeroize(key.data(),key.size());
    key.clear();
    address.clear();
    if (save()) return true;
    // Keep the saved entry available for another attempt when removal fails.
    load();
    return false;
}

Storage::Storage(Link &connection) : link(connection) {
    mbedtls_sha256_init(&hash);
}
Storage::~Storage() {
    reset();
    mbedtls_sha256_free(&hash);
}
void Storage::end(FileStatus result) {
    if (file) { fclose(file); file = nullptr; }
    if (!temp.empty()) { remove(temp.c_str()); temp.clear(); }
    phase = Phase::Idle;
    status = result;
}
void Storage::reset() {
    end(FileStatus::Idle);
    announced.clear();
    pcFiles.clear();
    listing = loading = requestedList = refreshPending = false;
    cancelledReplies.clear();
}
void Storage::reject(FileStatus result) {
    end(result);
    link.send(Type::Cancel);
}
void Storage::cancel() {
    if (phase == Phase::WaitReady) cancelledReplies.push_back(Type::Ready);
    if (phase == Phase::WaitBegin) cancelledReplies.push_back(Type::Begin);
    if (busy()) reject(FileStatus::Cancelled);
}
void Storage::scan() {
    initDirs();
    sdFiles.clear();
    auto *dir = opendir(share);
    if (!dir) { status = FileStatus::ReadError; return; }
    while (auto *e = readdir(dir)) {
        FileEntry entry;
        if (fileInfo(e->d_name, entry)) sdFiles.push_back(entry);
        if (sdFiles.size() == 100) break;
    }
    closedir(dir);
    std::sort(sdFiles.begin(), sdFiles.end(), [](const FileEntry &a, const FileEntry &b){return a.name < b.name;});
}
void Storage::refresh() {
    if (busy() || loading) return;
    scan();
    pcFiles.clear();
    requestedList = true;
    refreshPending = false;
    loading = link.send(Type::List);
    activeAt = osGetTime();
}
void Storage::request(const FileEntry &entry) {
    if (busy() || loading || refreshPending || !safeName(entry.name)) return;
    if (exists(share + entry.name)) { status = FileStatus::Conflict; return; }
    current = entry;
    progress = 0;
    phase = Phase::WaitBegin;
    status = FileStatus::Waiting;
    activeAt = osGetTime();
    link.send(Type::Get, Bytes(entry.name.begin(), entry.name.end()));
}
void Storage::offer(const FileEntry &entry) {
    if (busy()) { reject(FileStatus::Refused); return; }
    FileEntry actual;
    if (!fileInfo(entry.name,actual) || entry.size != actual.size ||
        !(file = fopen((share + entry.name).c_str(), "rb")) || mbedtls_sha256_starts(&hash,0)) {
        reject(FileStatus::ReadError);
        return;
    }
    current = actual;
    progress = 0;
    phase = Phase::WaitReady;
    status = FileStatus::Waiting;
    activeAt = osGetTime();
    link.send(Type::Begin, metadata(actual));
}
void Storage::receive(const FileEntry &entry) {
    if ((phase != Phase::Idle && phase != Phase::WaitBegin) ||
        (phase == Phase::WaitBegin && (current.name != entry.name || current.size != entry.size))) {
        reject(FileStatus::Refused);
        return;
    }
    current = entry;
    progress = 0;
    initDirs();
    if (exists(share + entry.name)) { reject(FileStatus::Conflict); return; }
    struct statvfs space{};
    if (!statvfs(share, &space) && uint64_t(space.f_bavail) * space.f_frsize < entry.size + 32768u) {
        reject(FileStatus::Full);
        return;
    }
    std::string stagingName = folder + std::string("incoming-") + std::to_string(osGetTime()) + ".part";
    int fd = open(stagingName.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0600);
    if (fd < 0) { reject(FileStatus::Full); return; }
    temp = stagingName;
    file = fdopen(fd, "wb");
    if (!file) close(fd);
    if (!file || mbedtls_sha256_starts(&hash,0)) { reject(FileStatus::Failed); return; }
    phase = Phase::Download;
    status = FileStatus::Transfer;
    link.send(Type::Ready);
}
bool Storage::writeFile(const Bytes &data) {
    return phase == Phase::Download && data.size() <= current.size - progress
        && fwrite(data.data(),1,data.size(),file) == data.size()
        && !mbedtls_sha256_update(&hash,data.data(),data.size());
}
void Storage::finish(const Bytes &expected) {
    Byte digest[32];
    if (phase != Phase::Download || progress != current.size || mbedtls_sha256_finish(&hash,digest)
        || memcmp(digest,expected.data(),sizeof digest)) {
        reject(FileStatus::CheckFailed);
        return;
    }
    bool ok = fclose(file) == 0;
    file = nullptr;
    std::string dest = share + current.name;
    if (!ok || exists(dest) || rename(temp.c_str(), dest.c_str())) {
        reject(FileStatus::Failed);
        return;
    }
    temp.clear();
    link.send(Type::Done);
    end(FileStatus::Saved);
    scan();
}
bool Storage::consume(Type type, const Bytes &payload) {
    activeAt = osGetTime();
    // A retry can already be waiting when the previous ordered reply arrives.
    if (!cancelledReplies.empty() && (type==cancelledReplies.front() || type==Type::Cancel)) {
        cancelledReplies.pop_front();
        return true;
    }
    switch (type) {
    case Type::List:
        // A new SD inventory request can follow a change of the PC share.
        // Drain any old PC listing before fetching its replacement.
        if (requestedList) {
            pcFiles.clear();
            refreshPending = true;
        }
        scan();
        announced = sdFiles;
        listing = true;
        cursor = 0;
        return true;
    case Type::Entry: case Type::Begin: {
        FileEntry entry{std::string(payload.begin()+4,payload.end()),dl::get32(payload.data())};
        if (entry.size > dl::MaxFile || !safeName(entry.name)) {
            if (type == Type::Begin) reject(FileStatus::Refused);
        } else if (type == Type::Begin) receive(entry);
        else if (loading && !refreshPending && pcFiles.size() < 100) pcFiles.push_back(entry);
        return true;
    }
    case Type::EndList: loading = false; return true;
    case Type::Get: {
        FileEntry entry;
        if (!fileInfo(std::string(payload.begin(),payload.end()),entry)) reject(FileStatus::Refused);
        else offer(entry);
        return true;
    }
    case Type::Ready:
        if (phase == Phase::Idle) return true;
        if (phase != Phase::WaitReady) return false;
        phase = Phase::Upload;
        status = FileStatus::Transfer;
        return true;
    case Type::Data:
        if (phase == Phase::Idle) return true; // In flight when a transfer was cancelled.
        if (!writeFile(payload)) reject(FileStatus::Failed);
        else progress += payload.size();
        return true;
    case Type::Digest:
        if (phase != Phase::Idle) finish(payload);
        return true;
    case Type::Done:
        if (phase == Phase::WaitDone) end(FileStatus::Sent);
        return true;
    case Type::Cancel:
        loading = false;
        end(FileStatus::Cancelled);
        return true;
    default: return false;
    }
}
void Storage::tick(u64 now) {
    if (refreshPending && !loading && !busy() && link.canQueueFilePacket()) {
        loading = link.send(Type::List);
        refreshPending = !loading;
        activeAt = now;
    }
    if (listing) {
        for (int i = 0; i < 3 && cursor < announced.size() && link.canQueueFilePacket(); ++i) {
            if (!link.send(Type::Entry, metadata(announced[cursor]))) break;
            ++cursor;
        }
        if (cursor == announced.size() && link.canQueueFilePacket())
            listing = !link.send(Type::EndList);
    }
    if (phase == Phase::Upload && link.canQueueFilePacket()) {
        // One 8 KiB part per rendered tick keeps control packets responsive.
        if (progress < current.size) {
            Bytes data(std::min<u32>(dl::Chunk,current.size-progress));
            if (fread(data.data(),1,data.size(),file) != data.size() || mbedtls_sha256_update(&hash,data.data(),data.size()))
                reject(FileStatus::ReadError);
            else if (!link.send(Type::Data,data)) reject(FileStatus::Failed);
            else {
                progress += data.size();
                activeAt = now;
            }
        } else {
            Bytes digest(32);
            if (mbedtls_sha256_finish(&hash,digest.data()) || !link.send(Type::Digest,digest)) {
                reject(FileStatus::Failed);
                return;
            }
            phase = Phase::WaitDone;
            activeAt = now;
        }
    }
    if ((busy() || loading) && now > activeAt && now - activeAt > 15000) {
        loading = false;
        reject(FileStatus::Failed);
    }
}
}
