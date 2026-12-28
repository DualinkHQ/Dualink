// SPDX-License-Identifier: MIT
// Adapted from xzn/BootNTR source/config.h (ntr_bins, c38e48fe) for Dualink.
#ifndef NTR_CONFIG_H
#define NTR_CONFIG_H

#include "main.h"
#include <time.h>

#ifndef SYSTEM_VERSION
#define SYSTEM_VERSION(major, minor, revision) \
    (((major)<<24)|((minor)<<16)|((revision)<<8))
#endif

typedef struct config_s
{
    char binariesPath[0x100];
    char pluginPath[0x100];
} config_t;

/* This layout is passed to the NTR-HR payload and must not change. */
typedef struct ntrConfig_s
{
    u32 bootNTRVersion;
    u32 isNew3DS;
    u32 firmVersion;

    u32 IoBasePad;
    u32 IoBaseLcd;
    u32 IoBasePdc;
    u32 PMSvcRunAddr;
    u32 PMPid;
    u32 HomeMenuPid;

    u32 HomeMenuVersion;
    u32 HomeMenuInjectAddr;
    u32 HomeFSReadAddr;
    u32 HomeFSUHandleAddr;
    u32 HomeCardUpdateInitAddr;
    u32 HomeAptStartAppletAddr;

    u32 KProcessHandleDataOffset;
    u32 KProcessPIDOffset;
    u32 KProcessCodesetOffset;
    u32 ControlMemoryPatchAddr1;
    u32 ControlMemoryPatchAddr2;
    u32 KernelFreeSpaceAddr_Optional;
    u32 KMMUHaxAddr;
    u32 KMMUHaxSize;
    u32 InterProcessDmaFinishState;
    u32 fsUserHandle;
    u32 arm11BinStart;
    u32 arm11BinSize;
    u32 ShowDbgFunc;
    u32 memorymode;
    char path[0x100];
} ntrConfig_t;

typedef struct bootNtrConfig_s
{
    u32 FSPatchAddr;
    u32 SMPatchAddr;
    u32 SvcPatchAddr;
    u32 FSPid;
    u32 SMPid;
    u32 requireKernelHax;
    version_t versionToLaunch;
    config_t *config;
    bool checkForUpdate;
    bool isMode3;
    bool isDebug;
    bool isNew3DS;
} bootNtrConfig_t;

#endif
