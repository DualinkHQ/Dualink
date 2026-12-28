// SPDX-License-Identifier: Zlib
/*
*   This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held liable
*   for any damages arising from the use of this software.
*
*   Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it
*   and redistribute it freely, subject to the following restrictions:
*
*    The origin of this software must not be misrepresented; you must not claim that you wrote the original software.
*    If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
*
*    Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
*    This notice may not be removed or altered from any source distribution.
*/
#pragma once
#include <3ds/types.h>

// Subset of xzn/BootNTR source/csvc.h used by the loader (ntr_bins, c38e48fe).
void svcInvalidateEntireInstructionCache(void);
Result svcMapProcessMemoryExPluginLoader(Handle dstProcessHandle, u32 destAddress, Handle srcProcessHandle, u32 srcAddress, u32 size);
Result svcMapProcessMemoryEx(Handle process, u32 destAddr, u32 srcAddr, u32 size);
Result svcUnmapProcessMemoryEx(Handle process, u32 destAddress, u32 size);

typedef enum ProcessOp
{
    PROCESSOP_GET_ALL_HANDLES = 0,
    PROCESSOP_SET_MMU_TO_RWX,
    PROCESSOP_GET_ON_MEMORY_CHANGE_EVENT,
    PROCESSOP_SIGNAL_ON_EXIT,
    PROCESSOP_GET_PA_FROM_VA,
    PROCESSOP_SCHEDULE_THREADS,
} ProcessOp;

Result svcControlProcess(Handle process, ProcessOp op, u32 varg2, u32 varg3);
