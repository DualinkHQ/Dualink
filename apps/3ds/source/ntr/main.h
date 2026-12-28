// SPDX-License-Identifier: MIT
// Adapted from xzn/BootNTR source/main.h (ntr_bins, c38e48fe) for Dualink.
#ifndef NTR_MAIN_H
#define NTR_MAIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/stat.h>
#include <3ds.h>

#define check_prim(result, err) if ((result) != 0) {g_primary_error = err; \
    goto error; }
#define check_sec(result, err) if ((result) != 0) {g_secondary_error = err; \
    goto error; }
#define check_third(result, err) if ((result) != 0) {g_third_error = err; \
    goto error; }

typedef uint32_t  u32;
typedef uint8_t   u8;
#define CURRENT_PROCESS_HANDLE  (0xffff8001)
#define RESULT_ERROR            (1)
#define TMPBUFFER_SIZE          (0x20000)

#define READREMOTEMEMORY_TIMEOUT    (char *)s_error[0]
#define OPENPROCESS_FAILURE         (char *)s_error[1]
#define PROTECTMEMORY_FAILURE       (char *)s_error[2]
#define REMOTECOPY_FAILURE          (char *)s_error[3]
#define CFGU_INIT_FAILURE           (char *)s_error[4]
#define CFGU_SECURE_FAILURE         (char *)s_error[5]
#define WRONGREGION                 (char *)s_error[6]
#define SMPATCH_FAILURE             (char *)s_error[7]
#define FSPATCH_FAILURE             (char *)s_error[8]
#define FILEOPEN_FAILURE            (char *)s_error[9]
#define NULLSIZE                    (char *)s_error[10]
#define LINEARMEMALIGN_FAILURE      (char *)s_error[11]
#define ACCESSPATCH_FAILURE         (char *)s_error[12]
#define UNKNOWN_FIRM                (char *)s_error[13]
#define UNKNOWN_HOMEMENU            (char *)s_error[14]
#define USER_ABORT                  (char *)s_error[15]
#define FILE_COPY_ERROR             (char *)s_error[16]
#define LOAD_FAILED                 (char *)s_error[17]
#define NTR_ALREADY_LAUNCHED        (char *)s_error[18]
#define CUSTOM_PM_PATCH_FAIL        (char *)s_error[19]
#define LUMA_3GX_NOT_INSTALLED      (char *)s_error[20]

static const char * const s_error[] =
{
    "READREMOTEMEMORY_TIMEOUT",
    "OPENPROCESS_FAILURE",
    "PROTECTMEMORY_FAILURE",
    "REMOTECOPY_FAILURE",
    "CFGU_INIT_FAILURE",
    "CFGU_SECURE_FAILURE",
    "WRONGREGION",
    "SMPATCH_FAILURE",
    "FSPATCH_FAILURE",
    "FILEOPEN_FAILURE",
    "NULL SIZE",
    "LINEARMEMALIGN_FAILURE",
    "ACCESSPATCH_FAILURE",
    "UNKNOWN_FIRM",
    "UNKNOWN_HOMEMENU",
    "USER_ABORT",
    "FILE_COPY_ERROR",
    "LOAD_AND_EXECUTE",
    "NTR is already running",
    "CUSTOM_PM_PATCH_FAIL",
    "Luma3DS 3GX\nnot installed"
};

typedef void(*funcType)();

typedef enum version_e
{
    SELECT_V36 = 2,
    SELECT_V36HR = 3,
    SELECT_V36HR_MENU,
    SELECT_V36HR_PM,
    SELECT_V36HR_NWM,
    SELECT_V36HR_GAME,
    SELECT_V36HR_NWM_O3DS,
    SELECT_V36HR_NWM_MEM3,
    SELECT_V36HR_CSND,
    SELECT_V36HR_MAX
} version_t;

/* misc.s */
void kFlushDataCache(void *, u32);
s32 backdoorHandler();

/* glue.c */
int createDir(const char *path);
void strJoin(char *dst, const char *s1, const char *s2);
u32 getCurrentProcessHandle(void);

/* ntr_launcher.c */
bool isPluginLoaderLuma(void);
Result bnPatchAccessCheck(void);
Result bnLoadAndExecuteNTR(void);
Result bnBootNTR(void);

/* memory_functions.c */
u32 protectRemoteMemory(Handle hProcess, u32 addr, u32 size);
u32 copyRemoteMemory(Handle hDst, u32 ptrDst, Handle hSrc, u32 ptrSrc, u32 size);
u32 patchRemoteProcess(u32 pid, u32 addr, u8 *buf, u32 len);
u32 rtAlignToPageSize(u32 size);
u32 rtGetPageOfAddress(u32 addr);
u32 rtCheckRemoteMemoryRegionSafeForWrite(Handle hProcess, u32 addr, u32 size);
u32 findNearestSTMFD(u32 base, u32 pos);
u32 searchBytes(u32 startAddr, u32 endAddr, u8 *pat, int patlen, int step);

/* firmware.c */
Result bnInitParamsByFirmware(void);

/* kernel.c */
void kernelCallback(void);

/* homemenu.c */
Result bnInitParamsByHomeMenu(void);

#endif
