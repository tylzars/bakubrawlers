#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Memory fill (mi_memory, placed in ITCM). MIi_CpuClear16, MIi_CpuClear32.
void MIi_CpuClear16(u16 data, void *dest, u32 size);
void MI_CpuFill8(void *dest, u8 data, u32 size);
void MIi_CpuCopyFast(const void *src, void *dest, u32 size);
void MIi_CpuClear32(u32 data, void *dest, u32 size);
void MIi_CpuClearFast(u32 data, void *dest, u32 size);

void MI_Copy36B(const void *src, volatile void *dst);
void MI_Copy64B(const void *src, void *dst);
void MIi_CpuSend32(const void *src, volatile void *dst, u32 size);
void GX_SendFifo48B(const void *src, volatile void *dst);
void MI_Send128B(const void *src, volatile void *dst);

// ITCM DMA start: cnt is the control word; the last two fill from the data word and ce90 also waits.
void MIi_DmaSetParams(s32 dmaNo, const void *src, void *dst, u32 cnt);
void MIi_DmaSetParams_wait(s32 dmaNo, const void *src, void *dst, u32 cnt);
void MIi_DmaSetParams_noInt(s32 dmaNo, u32 data, void *dst, u32 cnt);
void MIi_DmaSetParams_wait_noInt(s32 dmaNo, u32 data, void *dst, u32 cnt);
void MIi_CardDmaCopy32(s32 dmaNo, const void *src, void *dst, u32 cnt);

// DMA (mi_dma)
void MI_DmaFill32(s32 dmaNo, void *dest, u32 data, u32 size);
void MI_DmaCopy32(s32 dmaNo, const void *src, void *dest, u32 size);
void MI_DmaCopy16(s32 dmaNo, const void *src, void *dest, u32 size);
void MI_DmaFill32Async(s32 dmaNo, void *dest, u32 data, u32 size, void (*callback)(void *), void *arg);
void MI_DmaCopy32Async(s32 dmaNo, const void *src, void *dest, u32 size, void (*callback)(void *), void *arg);
void MI_WaitDma(s32 dmaNo); // MI_WaitDma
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
