// SPDX-License-Identifier: GPL-2.0-only
#include "payload_patch.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Bytes = std::vector<unsigned char>;
static constexpr std::uint32_t npos = 0xffffffffu;

static Bytes readFile(const fs::path &path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
static std::uint32_t findBytes(const unsigned char *data, std::size_t size,
                               const void *needle, std::size_t length, std::size_t from = 0) {
    if (length == 0 || size < length) return npos;
    for (std::size_t i = from; i + length <= size; ++i)
        if (std::memcmp(data + i, needle, length) == 0) return static_cast<std::uint32_t>(i);
    return npos;
}
static std::uint32_t findBytes(const Bytes &bytes, const void *needle, std::size_t length,
                               std::size_t from = 0) {
    return findBytes(bytes.data(), bytes.size(), needle, length, from);
}

int main(int argc, char **argv) {
    using namespace pad;
    assert(argc == 3);
    const fs::path inputs = argv[1];
    const fs::path outputs = argv[2];
    fs::create_directories(outputs);
    constexpr const char *binaries = "/3ds/Dualink/ntr/";
    constexpr const char *plugin = "/3ds/Dualink/ntr/plugin/";
    struct Expected { const char *name; std::size_t size; };
    const Expected files[] = {
        {"ntr.hr.boot.bin", 13984}, {"ntr.hr.menu.bin", 120224},
        {"ntr.hr.pm.bin", 54704}, {"ntr.hr.nwm.bin", 259846},
        {"ntr.hr.game.bin", 52208}, {"ntr.hr.nwm.o3ds.bin", 111208},
        {"ntr.hr.csnd.bin", 15808},
    };
    for (const auto &item : files) {
        const Bytes input = readFile(inputs / item.name);
        assert(input.size() == item.size);
        const NtrPayload payload{item.name, input.data(), input.size()};
        Bytes output, again;
        assert(patchNtrPayload(payload, binaries, plugin, true, output));
        assert(output.size() == input.size() + 9 * 0x100);
        assert(patchNtrPayload(payload, binaries, plugin, true, again) && again == output);
        const auto outPath = (outputs / item.name).string();
        assert(writeNtrPayload(payload, outPath.c_str(), binaries, plugin, true));
        assert(readFile(outPath) == output);
        for (std::size_t i = 0; i < 9; ++i) {
            const auto *slot = output.data() + input.size() + i * 0x100;
            std::size_t length = 0;
            while (length < 0x100 && slot[length]) ++length;
            assert(length < 0x100 && slot[length] == 0);
        }
    }

    // The 3.6 HR boot payload contains /axiwram.dmp without an absolute pointer
    // (BootNTR's patcher finds no xref and leaves the trailer empty).
    // Keep that upstream result: the string is cleared and no slot is appended.
    const Bytes boot = readFile(inputs / "ntr.hr.boot.bin");
    const NtrPayload bootPayload{"ntr.hr.boot.bin", boot.data(), boot.size()};
    constexpr const char *dump = "/axiwram.dmp";
    const std::uint32_t dumpAt = findBytes(boot, dump, std::strlen(dump));
    assert(dumpAt != npos);
    for (bool isNew : {true, false}) {
        Bytes out;
        assert(patchNtrPayload(bootPayload, binaries, plugin, isNew, out));
        assert(out.size() == boot.size() + 9 * 0x100);
        assert(std::memcmp(out.data(), boot.data(), dumpAt) == 0);
        assert(findBytes(out, dump, std::strlen(dump), dumpAt) == npos);
        for (std::size_t i = dumpAt; i < dumpAt + std::strlen(dump); ++i) assert(out[i] == 0);
        for (std::size_t i = boot.size(); i < out.size(); ++i) assert(out[i] == 0);
    }

    // A dump path with a matching absolute xref is relocated to the loader path.
    Bytes dumpInput(64, 0);
    std::memcpy(dumpInput.data() + 8, dump, std::strlen(dump) + 1);
    const std::uint32_t dumpXref = 8 + 0x100100;
    std::memcpy(dumpInput.data() + 32, &dumpXref, 4);
    const NtrPayload dumpPayload{"ntr.hr.boot.bin", dumpInput.data(), dumpInput.size()};
    Bytes dumpOut;
    assert(patchNtrPayload(dumpPayload, binaries, plugin, true, dumpOut));
    const std::string kernel = std::string(binaries) + "Kernel.dmp";
    assert(std::string(reinterpret_cast<const char *>(dumpOut.data() + dumpInput.size())) == kernel);
    const std::uint32_t dumpTarget = static_cast<std::uint32_t>(dumpInput.size()) + 0x100100;
    assert(findBytes(dumpOut.data(), dumpInput.size(), &dumpTarget, 4) != npos);

    // Synthetic payloads cover the plugin, binary and debug slots. On Old 3DS
    // BootNTR skips /debug.flag, so the following slot must pack one slot earlier.
    Bytes synthetic(80, 0);
    const char binaryPath[] = "/ntr.bin";
    const char pluginPath[] = "/plugin/%s";
    const char debugPath[] = "/debug.flag";
    std::memcpy(synthetic.data() + 8, binaryPath, sizeof binaryPath);
    std::memcpy(synthetic.data() + 16, pluginPath, sizeof pluginPath);
    std::memcpy(synthetic.data() + 32, debugPath, sizeof debugPath);
    const std::uint32_t x0 = 8 + 0x100100, x1 = 16 + 0x100100, x2 = 32 + 0x100100;
    std::memcpy(synthetic.data() + 48, &x0, 4);
    std::memcpy(synthetic.data() + 52, &x1, 4);
    std::memcpy(synthetic.data() + 56, &x2, 4);
    const NtrPayload syn{"ntr.hr.boot.bin", synthetic.data(), synthetic.size()};
    Bytes newer, older;
    assert(patchNtrPayload(syn, binaries, plugin, true, newer));
    const std::string name = std::string(binaries) + "ntr.hr.boot.bin";
    const std::string plug = std::string(plugin) + "%s";
    assert(std::string(reinterpret_cast<const char *>(newer.data() + synthetic.size())) == name);
    assert(std::string(reinterpret_cast<const char *>(newer.data() + synthetic.size() + 0x100)) == plug);
    assert(std::string(reinterpret_cast<const char *>(newer.data() + synthetic.size() + 0x200)) == name);
    assert(patchNtrPayload(syn, binaries, plugin, false, older));
    assert(std::string(reinterpret_cast<const char *>(older.data() + synthetic.size())) == name);
    assert(std::string(reinterpret_cast<const char *>(older.data() + synthetic.size() + 0x100)) == plug);
    assert(older[synthetic.size() + 0x200] == 0);
    assert(std::memcmp(older.data() + 32, debugPath, sizeof debugPath) == 0);

    Bytes ignored;
    const NtrPayload empty{"ntr.hr.boot.bin", nullptr, 0};
    assert(!patchNtrPayload(empty, binaries, plugin, true, ignored));
    const NtrPayload valid{"ntr.hr.boot.bin", synthetic.data(), synthetic.size()};
    assert(!patchNtrPayload(valid, std::string(300, 'x').c_str(), plugin, true, ignored));
    assert(!patchNtrPayload(valid, binaries, std::string(300, 'x').c_str(), true, ignored));
    std::cout << "Passed NTR-HR payload relocation, packing, bounds and output file checks\n";
    return 0;
}
