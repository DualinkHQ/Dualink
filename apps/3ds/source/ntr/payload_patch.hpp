// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <cstddef>
#include <vector>

namespace pad {
struct NtrPayload {
    const char *name;
    const unsigned char *data;
    std::size_t size;
};
// Applies BootNTR's path relocation to an unmodified NTR-HR payload.
bool patchNtrPayload(const NtrPayload &payload, const char *binariesPath, const char *pluginPath,
                     bool isNew3DS, std::vector<unsigned char> &output);
bool writeNtrPayload(const NtrPayload &payload, const char *outputPath, const char *binariesPath,
                     const char *pluginPath, bool isNew3DS);
}
