#pragma once
#include "types.h"
#include <nitro/mi.h>
#include <nitro/private/os_types.h>

#ifdef __cplusplus
extern "C" {
#endif

int CTRDG_IsOptionCartridge(void);
void MI_CpuFill8(void *dst, u8 data, u32 size);
int OS_TryLockCartridge(u16 id);               // OS_TryLockCartridge-like
void OS_UnLockCartridge(u16 id);              // OS_UnlockCartridge-like
void OS_SetDPermissionsForProtectionRegion(u32 a, u32 b);        // OS: set cartridge/exmem wait
void DC_InvalidateRange(void *p, u32 size);   // DC_InvalidateRange
void DC_FlushAll(void);
void MIi_CpuCopyFast(const void *src, void *dst, u32 size);

#ifdef __cplusplus
}
#endif
