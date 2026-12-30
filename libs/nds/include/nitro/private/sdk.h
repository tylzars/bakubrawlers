#pragma once
#include "types.h"

#define REG_IME (*(vu16 *) 0x4000208)
#define REG_IE  (*(vu32 *) 0x4000210)
#define REG_IF  (*(vu32 *) 0x4000214)
#define REG_EXMEMCNT (*(vu16 *) 0x4000204)
extern char SDK_AUTOLOAD_DTCM_START[];
#define HW_DTCM ((u32) SDK_AUTOLOAD_DTCM_START)
extern char SDK_IRQ_STACKSIZE[];
extern char SDK_SYS_STACKSIZE[];

typedef u32 OSIntrMode;
typedef struct {
    u32 lockFlag;
    u16 ownerID;
    u16 extension;
} OSLockWord;

// asm functions
extern OSIntrMode OS_DisableInterrupts(void);
extern OSIntrMode OS_RestoreInterrupts(OSIntrMode);
extern OSIntrMode OS_DisableInterrupts_IrqAndFiq(void);
extern OSIntrMode OS_RestoreInterrupts_IrqAndFiq(OSIntrMode);
extern OSIntrMode OS_EnableInterrupts(void);
extern void WaitByLoop(u32 count); // BIOS thunk
extern void OS_SpinWait(u32 cycles);
extern u32 MI_SwapWord(u32 setData, vu32 *destp);
extern void OS_Terminate(void);
extern s32 OS_GetLockID(void);
extern u16 OS_ReadOwnerOfLockWord(OSLockWord *lockp);

// interrupts
extern u32 OS_SetIrqMask(u32 mask);
extern u32 OS_EnableIrqMask(u32 mask);
extern u32 OS_DisableIrqMask(u32 mask);
extern u32 OS_ResetRequestIrqMask(u32 mask);
extern void OS_SetIrqFunction(u32 mask, void (*fn)(void));
extern void OS_WaitIrq(BOOL clear, u32 mask);

// power management (pm)
extern int PM_SetBackLight(u32 target, u32 power);
extern int PM_GetBackLight(u32 *top, u32 *bottom);

// PXI
typedef void (*PXIFifoCallback)(int tag, u32 data, BOOL err);
extern void PXI_Init(void);
extern void PXI_SetFifoRecvCallback(int fifoTag, PXIFifoCallback callback);
extern BOOL PXI_IsCallbackReady(int fifoTag, int proc);
extern int PXI_SendWordByFifo(int fifoTag, u32 data, BOOL err);
