#include <nitro/private/os_types.h>
#include <nitro/mi.h>
#include "registers.h"

extern void *OS_GetIrqFunction(u32 mask);
extern void OS_SetIrqFunction(u32 mask, void (*func)(void));
extern u32 OS_EnableIrqMask(u32 mask);
extern u32 OS_DisableIrqMask(u32 mask);
extern u32 OS_ResetRequestIrqMask(u32 mask);
extern void OSi_EnterDmaCallback(int dmaNo, void (*callback)(void *), void *arg);
extern void MIi_CheckAnotherAutoDMA(int dmaNo, u32 mode);
extern void MIi_CheckDma0SourceAddress(int dmaNo, u32 src, u32 size, u32 dir);
extern void MIi_FIFOCallback(void);
extern void MIi_DMACallback(void *arg);
extern void MIi_DMAFastCallback(void *arg);

#define REG_GXSTAT (reg_G3X_GXSTAT)

static struct {
    volatile u32 busy;                // 0x00
    int dmaNo;               // 0x04
    u32 src;                 // 0x08
    u32 remaining;           // 0x0c
    void (*callback)(void *); // 0x10
    void *arg;               // 0x14
    u32 savedIrqMode;        // 0x18
    void *savedIrqFunc;      // 0x1c
} MIi_GXDmaParams;

void MI_SendGXCommandAsync(int dmaNo, const void *src, u32 size, void (*callback)(void *), void *arg) {
    OSIntrMode e;
    if (size == 0) {
        if (callback != NULL) {
            callback(arg);
        }
        return;
    }
    while (MIi_GXDmaParams.busy != 0) {
    }
    while (!(((REG_GXSTAT & 0x7000000) >> 24) & 2)) {
    }
    MIi_GXDmaParams.busy = 1;
    MIi_GXDmaParams.dmaNo = dmaNo;
    MIi_GXDmaParams.src = (u32) src;
    MIi_GXDmaParams.remaining = size;
    MIi_GXDmaParams.callback = callback;
    MIi_GXDmaParams.arg = arg;
    MIi_CheckDma0SourceAddress(dmaNo, (u32) src, size, 0);
    MI_WaitDma(dmaNo);
    e = OS_DisableInterrupts();
    MIi_GXDmaParams.savedIrqMode = (REG_GXSTAT & 0xc0000000) >> 30;
    MIi_GXDmaParams.savedIrqFunc = OS_GetIrqFunction(0x200000);
    REG_GXSTAT = (REG_GXSTAT & ~0xc0000000) | 0x40000000;
    OS_SetIrqFunction(0x200000, MIi_FIFOCallback);
    OS_EnableIrqMask(0x200000);
    MIi_FIFOCallback();
    OS_RestoreInterrupts(e);
}

void MIi_FIFOCallback(void) {
    u32 src;
    u32 count;
    if (MIi_GXDmaParams.remaining == 0) {
        return;
    }
    count = MIi_GXDmaParams.remaining;
    if (count >= 0x1d8) {
        count = 0x1d8;
    }
    src = MIi_GXDmaParams.src;
    MIi_GXDmaParams.remaining -= count;
    MIi_GXDmaParams.src += count;
    if (MIi_GXDmaParams.remaining == 0) {
        OSi_EnterDmaCallback(MIi_GXDmaParams.dmaNo, MIi_DMACallback, NULL);
        MIi_DmaSetParams(MIi_GXDmaParams.dmaNo, (const void *) src, (void *) 0x4000400, 0xc4400000 | (count >> 2));
        OS_ResetRequestIrqMask(0x200000);
    } else {
        MIi_DmaSetParams(MIi_GXDmaParams.dmaNo, (const void *) src, (void *) 0x4000400, 0x84400000 | (count >> 2));
        OS_ResetRequestIrqMask(0x200000);
    }
}

void MIi_DMACallback(void *arg) {
    void (*cb)(void *);
    void *cbArg;
    OS_DisableIrqMask(0x200000);
    REG_GXSTAT = (MIi_GXDmaParams.savedIrqMode << 30) | (REG_GXSTAT & ~0xc0000000);
    OS_SetIrqFunction(0x200000, (void (*)(void)) MIi_GXDmaParams.savedIrqFunc);
    MIi_GXDmaParams.busy = 0;
    cb = MIi_GXDmaParams.callback;
    cbArg = MIi_GXDmaParams.arg;
    if (cb != NULL) {
        cb(cbArg);
    }
}

void MI_SendGXCommandAsyncFast(int dmaNo, const void *src, u32 size, void (*callback)(void *), void *arg) {
    if (size == 0) {
        if (callback != NULL) {
            callback(arg);
        }
        return;
    }
    while (MIi_GXDmaParams.busy != 0) {
    }
    MIi_GXDmaParams.busy = 1;
    MIi_GXDmaParams.dmaNo = dmaNo;
    MIi_GXDmaParams.callback = callback;
    MIi_GXDmaParams.arg = arg;
    MIi_CheckAnotherAutoDMA(dmaNo, 0x38000000);
    MIi_CheckDma0SourceAddress(dmaNo, (u32) src, size, 0);
    MI_WaitDma(dmaNo);
    OSi_EnterDmaCallback(dmaNo, MIi_DMAFastCallback, NULL);
    MIi_DmaSetParams(dmaNo, src, (void *) 0x4000400, 0xfc400000 | (size >> 2));
}

void MIi_DMAFastCallback(void *arg) {
    void (*cb)(void *);
    void *cbArg;
    MIi_GXDmaParams.busy = 0;
    cb = MIi_GXDmaParams.callback;
    cbArg = MIi_GXDmaParams.arg;
    if (cb != NULL) {
        cb(cbArg);
    }
}
