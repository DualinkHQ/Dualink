// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
// Sets the fixed Dualink paths and resets per-launch loader state.
void ntrInit(void);
// True only after a supported NTR-HR payload run was requested.
bool ntrIsNew3DS(void);
#ifdef __cplusplus
}
#endif
