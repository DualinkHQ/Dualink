// SPDX-License-Identifier: MIT
// Dualink glue for the BootNTR loader port (xzn/BootNTR ntr_bins, c38e48fe).
#include "config.h"
#include "ntr_glue.h"
#include <errno.h>

ntrConfig_t *ntrConfig;
bootNtrConfig_t *bnConfig;
u8 *tmpBuffer;
char *g_primary_error;
char *g_secondary_error;
char *g_third_error;
char *g_error;
bool g_exit;
bool g_modified;

const char *outNtrVersionStrings[SELECT_V36HR_MAX] =
{
    "",
    "",
    "ntr.bin",
    "ntr.hr.boot.bin",
    "ntr.hr.menu.bin",
    "ntr.hr.pm.bin",
    "ntr.hr.nwm.bin",
    "ntr.hr.game.bin",
    "ntr.hr.nwm.o3ds.bin",
    "",
    "ntr.hr.csnd.bin",
};

static ntrConfig_t g_ntrConfig;
static bootNtrConfig_t g_bnConfig;
static config_t g_config;

void ntrInit(void)
{
    memset(&g_ntrConfig, 0, sizeof(g_ntrConfig));
    memset(&g_bnConfig, 0, sizeof(g_bnConfig));
    memset(&g_config, 0, sizeof(g_config));
    ntrConfig = &g_ntrConfig;
    bnConfig = &g_bnConfig;
    strcpy(g_config.binariesPath, "sdmc:/3ds/Dualink/ntr/");
    strcpy(g_config.pluginPath, "sdmc:/3ds/Dualink/ntr/plugin/");
    bnConfig->config = &g_config;
    bnConfig->isMode3 = false;
    bnConfig->isDebug = false;
    bool newer = false;
    if (R_SUCCEEDED(APT_CheckNew3DS(&newer))) bnConfig->isNew3DS = newer;
    bnConfig->versionToLaunch = SELECT_V36HR;
    ntrConfig->fsUserHandle = *fsGetSessionHandle();
    tmpBuffer = NULL;
    g_primary_error = g_secondary_error = g_third_error = g_error = NULL;
    g_exit = false;
    g_modified = false;
}

bool ntrIsNew3DS(void)
{
    return bnConfig && bnConfig->isNew3DS;
}

u32 getCurrentProcessHandle(void)
{
    u32 handle = 0;
    u32 pid = 0;
    if (svcGetProcessId(&pid, CURRENT_PROCESS_HANDLE) != 0) return 0;
    if (svcOpenProcess(&handle, pid) != 0) return 0;
    return handle;
}

void strJoin(char *dst, const char *s1, const char *s2)
{
    if (!dst || !s1 || !s2) return;
    while (*s1) *dst++ = *s1++;
    while (*s2) *dst++ = *s2++;
    *dst = '\0';
}

int createDir(const char *path)
{
    u32 len = strlen(path);
    char buf[0x100];
    if (len > sizeof(buf) - 1) return -1;
    strcpy(buf, path);
    for (char *p = buf + 1; *p; ++p) {
        if (*p != '/') continue;
        *p = '\0';
        if (mkdir(buf, 0777) != 0 && errno != EEXIST) return -1;
        *p = '/';
    }
    if (mkdir(buf, 0777) != 0 && errno != EEXIST) return -1;
    return 0;
}
