#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Memory fill (mi_memory, placed in ITCM). MIi_CpuClear16 at 0x01ff94c8, MIi_CpuClear32 at 0x01ff94fc.
void MIi_CpuClear16(u16 data, void *dest, u32 size);
void MI_CpuFill8(void *dest, u8 data, u32 size); // 0x01ff9630
void MIi_CpuCopyFast(const void *src, void *dest, u32 size); // 0x01ff958c
void MIi_CpuClear32(u32 data, void *dest, u32 size);
void MIi_CpuClearFast(u32 data, void *dest, u32 size); // 0x01ff9540

void MI_Copy36B(const void *src, volatile void *dst);
void MI_Copy64B(const void *src, void *dst);
void MI_CpuSend32(const void *src, volatile void *dst, u32 size);
void MI_Send48B(const void *src, volatile void *dst);
void MI_Send128B(const void *src, volatile void *dst);

// ITCM DMA start: cnt is the control word; the last two fill from the data word and ce90 also waits.
void func_01ffcdbc(s32 dmaNo, const void *src, void *dst, u32 cnt);
void func_01ffcdfc(s32 dmaNo, const void *src, void *dst, u32 cnt);
void func_01ffce6c(s32 dmaNo, u32 data, void *dst, u32 cnt);
void func_01ffce90(s32 dmaNo, u32 data, void *dst, u32 cnt);
void func_02007cd8(s32 dmaNo, const void *src, void *dst, u32 cnt);

// DMA (mi_dma)
void MI_DmaFill32(s32 dmaNo, void *dest, u32 data, u32 size);
void MI_DmaCopy32(s32 dmaNo, const void *src, void *dest, u32 size);
void MI_DmaCopy16(s32 dmaNo, const void *src, void *dest, u32 size);
void MI_DmaFill32Async(s32 dmaNo, void *dest, u32 data, u32 size, void (*callback)(void *), void *arg);
void MI_DmaCopy32Async(s32 dmaNo, const void *src, void *dest, u32 size, void (*callback)(void *), void *arg);
void func_02007804(s32 dmaNo); // MI_WaitDma
void MI_StopDma(s32 dmaNo);

static inline void MI_CpuClear8(void *dest, u32 size) {
    MI_CpuFill8(dest, 0, size);
}

static inline void MI_CpuClear16(void *dest, u32 size) {
    MIi_CpuClear16(0, dest, size);
}

static inline void MI_CpuClear32(void *dest, u32 size) {
    MIi_CpuClear32(0, dest, size);
}

static inline void MI_CpuClearFast(void *dest, u32 size) {
    MIi_CpuClearFast(0, dest, size);
}

#ifdef __cplusplus
}
#endif
