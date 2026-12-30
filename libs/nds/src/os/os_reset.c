#include <nitro/private/os_types.h>
#include <nitro/mi.h>

extern void WaitByLoop(u32 count);
extern void CARD_LockRom(u32 lockId);
extern void WaitForResetThenReadCardAndBoot(void);          // ITCM
extern void ResetFifoReceive(int tag, u32 data, BOOL err);
extern void ResetFifoSend(u32 command);


struct {
    u16 state;
    u16 initialized;
} resetState;

/* The V_BLANK check bit is set by the game's UpdateFrame (OS_SetIrqFunction(1, ...)) once every sFrameInterval
   vblanks. */
void OS_WaitVBlankIntr(void) {
    WaitByLoop(1);
    OS_WaitIrq(1, 1);
}

void OS_InitReset(void) {
    if (resetState.initialized != 0) {
        return;
    }
    resetState.initialized = 1;
    PXI_Init();
    while (!PXI_IsCallbackReady(12, 1)) {
    }
    PXI_SetFifoRecvCallback(12, ResetFifoReceive);
}

void ResetFifoReceive(int tag, u32 data, BOOL err) {
    if ((((data & 0x7f00) << 8) >> 16) == 0x10) {
        resetState.state = 1;
    } else {
        OS_Terminate();
    }
}

void ResetFifoSend(u32 command) {
    while (PXI_SendWordByFifo(12, command << 8, FALSE) != 0) {
    }
}

static inline BOOL BootTypeIsTwo(void) {
    return *(vu16 *) 0x27ffc40 == 2;
}

void OS_ResetSystem(u32 parameter) {
    if (BootTypeIsTwo()) {
        OS_Terminate();
    }
    CARD_LockRom((u16) OS_GetLockID());
    OS_SetIrqMask(0x40000);
    OS_ResetRequestIrqMask(0xfffbffff);
    MI_StopDma(0);
    MI_StopDma(1);
    MI_StopDma(2);
    MI_StopDma(3);
    *(vu32 *) 0x27ffc20 = parameter;
    ResetFifoSend(0x10);
    asm {
        ldr r0, =0x27e3f80
        ldr r1, =0x1000
        sub r0, r0, r1
        mov sp, r0
    }
    WaitForResetThenReadCardAndBoot();
}
