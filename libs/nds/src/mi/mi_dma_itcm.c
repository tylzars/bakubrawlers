// MI DMA register setup helpers in ITCM.
#include <nitro/internal.h>
#include "registers.h"


void MIi_DmaSetParams(s32 n, const void *src, void *dst, u32 cnt) {
    u32 old = OS_DisableInterrupts();
    vu32 *d = (vu32 *) (0x40000b0 + n * 12);
    d[0] = (u32) src;
    d[1] = (u32) dst;
    d[2] = cnt;
    OS_RestoreInterrupts(old);
}

void MIi_DmaSetParams_wait(s32 n, const void *src, void *dst, u32 cnt) {
    u32 old = OS_DisableInterrupts();
    vu32 *d = (vu32 *) (0x40000b0 + n * 12);
    d[0] = (u32) src;
    d[1] = (u32) dst;
    d[2] = cnt;
    (void) reg_MI_DMA0SAD;
    (void) reg_MI_DMA0SAD;
    if (n == 0) {
        d[0] = 0;
        d[1] = 0;
        d[2] = 0x81400001;
    }
    OS_RestoreInterrupts(old);
}

void MIi_DmaSetParams_noInt(s32 n, u32 data, void *dst, u32 cnt) {
    vu32 *d = (vu32 *) (0x40000b0 + n * 12);
    d[0] = data;
    d[1] = (u32) dst;
    d[2] = cnt;
}

void MIi_DmaSetParams_wait_noInt(s32 n, u32 data, void *dst, u32 cnt) {
    vu32 *d = (vu32 *) (0x40000b0 + n * 12);
    d[0] = data;
    d[1] = (u32) dst;
    d[2] = cnt;
    (void) reg_MI_DMA0SAD;
    (void) reg_MI_DMA0SAD;
    if (n == 0) {
        d[0] = 0;
        d[1] = 0;
        d[2] = 0x81400001;
    }
    (void) reg_MI_DMA0SAD;
    (void) reg_MI_DMA0SAD;
}
