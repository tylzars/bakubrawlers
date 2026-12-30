#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

int func_02011ae8(void);
u32 OS_DisableInterrupts(void);
void OS_RestoreInterrupts(u32 mode);
void OS_SleepThread(void *queue);
void OS_SpinWait(u32 count);
void PXI_Init(void);                // PXI init
BOOL PXI_IsCallbackReady(u32 tag, BOOL port);  // PXI start-up handshake
void PXI_SetFifoRecvCallback(u32 tag, void *cb);   // PXI set callback
int PXI_SendWordByFifo(u32 tag, u32 data, BOOL err); // PXI send
void MI_CpuFill8(void *dst, u8 data, u32 size);
u32 OS_ReadOwnerOfLockWord(void *p);              // OS: read lock word
int OS_TryLockCartridge(u16 id);               // OS_TryLockCartridge-like
void OS_UnLockCartridge(u16 id);              // OS_UnlockCartridge-like
void func_02006860(u32 a, u32 b);        // OS: set cartridge/exmem wait
void OS_CreateThread(void *thread, void *func, void *arg, void *stackTop, u32 stackSize, u32 prio); // OS_CreateThread
void OS_WakeupThreadDirect(void *thread);        // OS_WakeupThreadDirect / resume
void OS_ExitThread(void);                // OS_ExitThread
void DC_InvalidateRange(void *p, u32 size);   // DC_InvalidateRange
void DC_FlushAll(void);
int MI_DmaCopy16(int a, u32 b, void *c, u32 d); // DMA
u32 OS_SetIrqMask(u32 mask);             // OS_SetIrqMask-like
void OS_Terminate(void);                // OS_Terminate
void MIi_CpuCopyFast(const void *src, void *dst, u32 size);

#ifdef __cplusplus
}
#endif
