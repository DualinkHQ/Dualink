// SPDX-License-Identifier: GPL-2.0-only
// Port of xzn/BootNTR pathPatcher.c (ntr_bins, c38e48fe), MIT.
#include "payload_patch.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace pad {
namespace {
constexpr std::uint32_t base = 0x100100;
constexpr std::size_t slots = 9;
constexpr std::size_t slotSize = 0x100;
constexpr const char *original[slots] = {
    "/ntr.bin", "/plugin/%s", "/debug.flag", "/axiwram.dmp", "/pid0.dmp",
    "/pid2.dmp", "/pid3.dmp", "/pidf.dmp", "/arm11.bin"
};
constexpr const char *fixedNames[slots] = {
    "", "", "", "Kernel.dmp", "FS.dmp", "PM.dmp", "SM.dmp", "HomeMenu.dmp", "arm11.dmp"
};

std::uint32_t memfind(const unsigned char *start, std::uint32_t size,
                      const void *pattern, std::uint32_t patternSize) {
    if (patternSize == 0 || size < patternSize) return 0;
    std::uint32_t table[256];
    const auto *bytes = static_cast<const unsigned char *>(pattern);
    for (auto &entry : table) entry = patternSize + 1;
    for (std::uint32_t i = 0; i < patternSize; ++i) table[bytes[i]] = patternSize - i;
    std::uint32_t j = 0;
    while (j <= size - patternSize) {
        if (std::memcmp(bytes, start + j, patternSize) == 0) return j;
        j += table[start[j + patternSize]];
    }
    return 0;
}
}

bool patchNtrPayload(const NtrPayload &payload, const char *binariesPath, const char *pluginPath,
                     bool isNew3DS, std::vector<unsigned char> &output) {
    if (!payload.data || payload.size == 0 || payload.size > 0x7fffff00u ||
        !binariesPath || !pluginPath || !payload.name)
        return false;
    const std::uint32_t size = static_cast<std::uint32_t>(payload.size);
    std::string fixed[slots];
    fixed[0] = std::string(binariesPath) + payload.name;
    fixed[1] = std::string(pluginPath) + "%s";
    fixed[2] = fixed[0];
    for (std::size_t i = 3; i < slots; ++i) fixed[i] = std::string(binariesPath) + fixedNames[i];
    for (const auto &path : fixed)
        if (path.size() >= slotSize) return false;

    output.assign(payload.data, payload.data + size);
    output.resize(size + slots * slotSize, 0);
    std::uint32_t expand = 0;
    for (std::size_t i = 0; i < slots; ++i) {
        if (i == 2 && !isNew3DS) continue;
        const char *str = original[i];
        const std::uint32_t length = static_cast<std::uint32_t>(std::strlen(str));
        std::uint32_t offset = memfind(output.data(), size, str, length);
        if (offset == 0) continue;
        std::memset(output.data() + offset, 0, length);
        offset += base;
        const std::uint32_t xref = memfind(output.data(), size, &offset, sizeof offset);
        if (xref == 0) break;
        const std::uint32_t patchOffset = size + static_cast<std::uint32_t>(slotSize * expand);
        std::memcpy(output.data() + patchOffset, fixed[i].c_str(), fixed[i].size() + 1);
        ++expand;
        const std::uint32_t rebased = patchOffset + base;
        std::memcpy(output.data() + xref, &rebased, sizeof rebased);
    }
    return true;
}

bool writeNtrPayload(const NtrPayload &payload, const char *outputPath, const char *binariesPath,
                     const char *pluginPath, bool isNew3DS) {
    std::vector<unsigned char> output;
    if (!patchNtrPayload(payload, binariesPath, pluginPath, isNew3DS, output)) return false;
    FILE *file = std::fopen(outputPath, "wb");
    if (!file) return false;
    const bool written = std::fwrite(output.data(), 1, output.size(), file) == output.size();
    return std::fclose(file) == 0 && written;
}
}
