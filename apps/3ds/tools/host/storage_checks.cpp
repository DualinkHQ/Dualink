// SPDX-License-Identifier: GPL-2.0-only
#include "storage.hpp"
#include <cassert>
#include <cerrno>
#include <cstring>
#include <fstream>

namespace {
constexpr char settings[] = "sdmc:/3ds/Dualink/settings.bin";
constexpr char backup[] = "sdmc:/3ds/Dualink/settings.bak";
constexpr char staging[] = "sdmc:/3ds/Dualink/settings.new";
bool failPublish{};
}

extern "C" int __real_rename(const char *, const char *);
extern "C" int __wrap_rename(const char *from, const char *to) {
    if (failPublish && std::strcmp(from,staging)==0 && std::strcmp(to,settings)==0) {
        errno=EIO;
        return -1;
    }
    return __real_rename(from,to);
}

void storageChecks() {
    using namespace pad;
    Preferences original;
    original.address="127.0.0.1";
    original.key=Bytes(32,5);
    assert(original.save());
    original.muted=true;
    failPublish=true;
    assert(!original.save());
    failPublish=false;
    Preferences restored;
    assert(restored.load() && restored.key==original.key && !restored.muted);

    // Power loss after moving the old settings aside.
    assert(std::rename(settings,backup)==0);
    std::ofstream(staging)<<"partial";
    Preferences recovered;
    assert(recovered.load() && recovered.key==original.key);
    failPublish=true;
    assert(!recovered.forget() && recovered.key==original.key);
    failPublish=false;
    std::ifstream paired(settings,std::ios::binary);
    assert(recovered.forget());
    // Interrupt an unpair with both old and new records still on disk.
    std::ofstream(backup,std::ios::binary)<<paired.rdbuf();
    assert(std::rename(settings,staging)==0);
    Preferences unpaired;
    assert(unpaired.load() && unpaired.key.empty() && unpaired.address.empty());
    assert(!std::ifstream(backup));
    // Power loss after the unpaired file was published, before backup cleanup.
    std::ifstream oldSettings(settings,std::ios::binary);
    assert(original.save());
    assert(std::rename(settings,backup)==0);
    std::ofstream(settings,std::ios::binary)<<oldSettings.rdbuf();
    assert(unpaired.load() && unpaired.key.empty());
    assert(!std::ifstream(backup));
    assert(std::remove(settings)==0);
    assert(!unpaired.load());

    Link listing;
    listing.state=LinkState::Online;
    Storage remote(listing);
    remote.refresh();
    assert(remote.consume(Type::Entry,{0,0,0,1,'a'}));
    assert(remote.consume(Type::List,{}));
    assert(remote.consume(Type::Entry,{0,0,0,1,'b'}));
    assert(remote.consume(Type::EndList,{}));
    assert(remote.pcFiles.empty());
    remote.tick(osGetTime());
    assert(remote.loading);
    assert(remote.consume(Type::Entry,{0,0,0,1,'c'}));
    assert(remote.consume(Type::EndList,{}));
    assert(remote.pcFiles.size()==1 && remote.pcFiles[0].name=="c");
    assert(remote.consume(Type::List,{}));
    assert(remote.pcFiles.empty());

    Link emptyLink;
    emptyLink.state=LinkState::Online;
    Storage empty(emptyLink);
    empty.refresh();
    assert(empty.consume(Type::EndList,{}));
    assert(empty.pcFiles.empty() && !empty.loading);
    assert(empty.consume(Type::List,{}));
    empty.tick(osGetTime());
    assert(empty.loading);

    Link link;
    link.state=LinkState::Online;
    Storage files(link);
    const FileEntry item{"data.bin",64*dl::Chunk};
    std::ofstream("sdmc:/3ds/Dualink/Files/data.bin",std::ios::binary)<<std::string(item.size,'d');
    files.offer(item);
    files.cancel();
    assert(files.consume(Type::Ready,{}) && !files.busy());
    assert(files.status==FileStatus::Cancelled && link.state==LinkState::Online);

    Link retryLink;
    retryLink.state=LinkState::Online;
    Storage retry(retryLink);
    retry.offer(item);
    retry.cancel();
    retry.offer(item);
    assert(retry.consume(Type::Ready,{}));
    retry.tick(osGetTime());
    assert(retry.busy() && retry.progress==0);
    assert(retry.consume(Type::Ready,{}));
    retry.tick(osGetTime());
    assert(retry.progress>0);

    Link downloadLink;
    downloadLink.state=LinkState::Online;
    Storage download(downloadLink);
    const FileEntry remoteFile{"pc.dat",3};
    const Bytes begin{0,0,0,3,'p','c','.','d','a','t'};
    download.request(remoteFile);
    download.cancel();
    download.request(remoteFile);
    assert(download.consume(Type::Begin,begin));
    assert(download.status==FileStatus::Waiting);
    assert(download.consume(Type::Begin,begin));
    assert(download.status==FileStatus::Transfer);
    download.cancel();

    // No worker drains this link. The sender must pause before the queue fills.
    files.offer(item);
    assert(files.consume(Type::Ready,{}));
    for (int i=0;i<100;++i) files.tick(osGetTime());
    assert(link.state==LinkState::Online && files.busy());
    assert(files.progress>0 && files.progress<item.size);
    files.cancel();
    assert(!files.busy() && link.send(Type::Release));
}
