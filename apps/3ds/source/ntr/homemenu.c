// SPDX-License-Identifier: MIT
// Adapted from xzn/BootNTR source/homemenu.c (ntr_bins, c38e48fe) for Dualink.
// The inactive pre-11.0 lookup table and on-screen debug output were removed.
#include "main.h"
#include "config.h"

extern ntrConfig_t      *ntrConfig;

#define MAX_MAP_SIZE (0x00400000)

u32     translateAddr(u32 mappedAddr)
{
    if (mappedAddr < 0x0f000000)
    {
        return (0);
    }
    return (mappedAddr - 0x0f000000 + 0x00100000);
}

u32     locateSwapBuffer(u32 startAddr, u32 endAddr)
{
    static u32 pat[] = { 0xe1833000, 0xe2044cff, 0xe3c33cff, 0xe1833004, 0xe1824f93 };
    static u32 pat2[] = { 0xe8830e60, 0xee078f9a, 0xe3a03001, 0xe7902104 };
    static u32 pat3[] = { 0xee076f9a, 0xe3a02001, 0xe7901104, 0xe1911f9f, 0xe3c110ff };

    u32 addr = searchBytes(startAddr, endAddr, (u8 *)pat, sizeof(pat), 4);
    if (!addr)
    {
        addr = searchBytes(startAddr, endAddr, (u8 *)pat2, sizeof(pat2), 4);
    }
    if (!addr)
    {
        addr = searchBytes(startAddr, endAddr, (u8 *)pat3, sizeof(pat3), 4);
    }
    return (findNearestSTMFD(startAddr, addr));
}

static const u8 patFsRead[] = { 0xC2, 0x00, 0x02, 0x08 };
static const u8 patFsHandle[] = { 0xf9, 0x67, 0xa0, 0x08 };
static const u8 patCartUpdate[] = { 0x42, 0x00, 0x07, 0x00 };
static const u8 patStartApplet[] = { 0x40, 0x01, 0x15, 0x00 };

Result  analyseHomeMenu(void)
{
    Result  ret = 0;
    u32     text = 0x0f000000;
    u32     mapSize = MAX_MAP_SIZE;

    MemInfo     meminfo;
    PageInfo    pageinfo;

    memset(&meminfo, 0, sizeof(meminfo));
    memset(&pageinfo, 0, sizeof(pageinfo));

    ret = svcQueryMemory(&meminfo, &pageinfo, (u32)text);
    if (R_FAILED(ret))
    {
        return (RESULT_ERROR);
    }

    if (meminfo.size < mapSize)
        mapSize = meminfo.size;

    ntrConfig->HomeFSReadAddr = translateAddr(findNearestSTMFD(text, searchBytes(text, text + mapSize, (u8 *)patFsRead, sizeof(patFsRead), 4)));

    u32 t = searchBytes(text, text + mapSize, (u8 *)patFsHandle, sizeof(patFsHandle), 4);
    if (t > 0)
    {
        ntrConfig->HomeFSUHandleAddr = *(u32 *)(t - 4);
    }

    ntrConfig->HomeCardUpdateInitAddr = translateAddr(findNearestSTMFD(text, searchBytes(text, text + mapSize, (u8 *)patCartUpdate, sizeof(patCartUpdate), 4)));
    ntrConfig->HomeAptStartAppletAddr = translateAddr(findNearestSTMFD(text, searchBytes(text, text + mapSize, (u8 *)patStartApplet, sizeof(patStartApplet), 4)));
    ntrConfig->HomeMenuInjectAddr = translateAddr(locateSwapBuffer(text, text + mapSize));
    return (0);
}

Result bnInitParamsByHomeMenu(void)
{
    u32     hProcess = 0;
    u32     ret;

again:
    ret = svcOpenProcess(&hProcess, ntrConfig->HomeMenuPid);
    if (ret)
    {
        svcSleepThread(2000000000);
        goto again;
    }

    // Map .text+0 (0x00100000) up to 4 MiB to 0x0f000000 in this process.
    ret = svcMapProcessMemory(hProcess, 0x0f000000, MAX_MAP_SIZE);
    if (ret != 0)
    {
        svcCloseHandle(hProcess);
        return (RESULT_ERROR);
    }
    ret = analyseHomeMenu();
    svcUnmapProcessMemory(hProcess, 0x0f000000, MAX_MAP_SIZE);
    svcCloseHandle(hProcess);
    ntrConfig->HomeMenuVersion = SYSTEM_VERSION(1, 0, 0);
    return (ret);
}
