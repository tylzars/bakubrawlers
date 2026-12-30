#include <nitro/private/card_dev.h>
extern u8 gCardPullout[];
void CARDi_PulledOutCallback(int tag, u32 data, BOOL err);
void CARD_TerminateForPulledOut(void);
void CARDi_SendtoPxi(u32 a, u32 b);

u8 gCardPullout[32];

void CARD_InitPulledOutCallback(void) {
    PXI_Init();
    PXI_SetFifoRecvCallback(0xe, CARDi_PulledOutCallback);
    ((CardPullout *) gCardPullout)->callback = NULL;
}

#define PO ((CardPullout *) gCardPullout)
// Also called directly by CARDi_CheckPulledOutCore with (0xe, 0x11, 0).
void CARDi_PulledOutCallback(int tag, u32 data, BOOL err) {
    if ((data & 0x3f) == 0x11) {
        BOOL r;
        if (PO->pulledOut != 0) {
            return;
        }
        PO->pulledOut = 1;
        r = 1;
        if (PO->callback != NULL) {
            r = PO->callback();
        }
        if (r == 0) {
            return;
        }
        CARD_TerminateForPulledOut();
    } else {
        OS_Terminate();
    }
}

BOOL CARD_IsPulledOut(void) {
    return ((CardPullout *) gCardPullout)->pulledOut;
}

void CARD_TerminateForPulledOut(void) {
    int doit = 1;
    MI_StopDma(0);
    MI_StopDma(1);
    MI_StopDma(2);
    MI_StopDma(3);
    if (((s32) (*(vu16 *) 0x27fffa8 & 0x8000)) >> 15) {
        u32 r = PM_ForceToPowerOff();   // never returns (pm.c): the tests of r below never run
        if (r == 4) {
            do {
                OS_SpinWait(0xa3a47);
                r = PM_ForceToPowerOff();
            } while (r == 4);
        }
        if (r == 0) {
            doit = 0;
        }
    }
    if (doit) {
        CARDi_SendtoPxi(1, 1);
    }
    OS_Terminate();
}

void CARDi_CheckPulledOutCore(u32 id) {
    vu32 cur;
    u32 e;
    u32 *p;
    if (*(vu16 *) 0x27ffc10 == 0) {
        p = (u32 *) 0x27ff800;
    } else {
        p = (u32 *) 0x27ffc00;
    }
    cur = *p;
    if (id == cur) {
        return;
    }
    e = OS_DisableInterrupts();
    CARDi_PulledOutCallback(0xe, 0x11, 0);
    OS_RestoreInterrupts(e);
}

void CARDi_SendtoPxi(u32 a, u32 b) {
    if (PXI_SendWordByFifo(0xe, a, 0) == 0) {
        return;
    }
    do {
        WaitByLoop(b);
    } while (PXI_SendWordByFifo(0xe, a, 0) != 0);
}
