#include <nitro/private/card_dev.h>

void CARDi_OnFifoRecv(int tag, u32 data, BOOL err) {
    CardCommon *c;
    if (tag != 0xb) {
        return;
    }
    if (err == 0) {
        return;
    }
    c = (CardCommon *) gAccessState;
    c->mFlag &= ~CF_PXIWAIT;
    OS_WakeupThreadDirect(c->curThread);
}

void CARDi_TaskThread(void *arg) {
    CardCommon *c = (CardCommon *) gAccessState;
    for (;;) {
        u32 e = OS_DisableInterrupts();
        while (!(c->mFlag & CF_TASK)) {
            OS_SleepThread(NULL);
        }
        OS_RestoreInterrupts(e);
        c->task(c);
    }
}

// Sends cmd and waits for the reply, again while arg->result is 4 (at most `tries` sends); TRUE when result is 0.
// The first call also waits for the PXI callback and sends command 0.
int CARDi_Request(CardCommon *common, u32 cmd, int tries) {
    u32 e;
    if (!(common->mFlag & CF_PXI)) {
        common->mFlag |= CF_PXI;
        if (!PXI_IsCallbackReady(0xb, 1)) {
            do {
                OS_SpinWait(100);
            } while (!PXI_IsCallbackReady(0xb, 1));
        }
        CARDi_Request(common, 0, 1);
    }
    DC_FlushRange(common->arg, 0x60);
    DC_WaitWriteBufferEmpty();
    for (;;) {
        common->mCommand = cmd;
        common->mFlag |= CF_PXIWAIT;
        while (PXI_SendWordByFifo(0xb, cmd, 1) < 0) {
        }
        if (cmd == 0) {
            CardArg *a = common->arg;
            while (PXI_SendWordByFifo(0xb, (u32) a, 1) < 0) {
            }
        }
        e = OS_DisableInterrupts();
        while (common->mFlag & CF_PXIWAIT) {
            OS_SleepThread(NULL);
        }
        OS_RestoreInterrupts(e);
        DC_InvalidateRange(common->arg, 0x60);
        if (common->arg->result != 4) {
            break;
        }
        if (--tries <= 0) {
            break;
        }
    }
    return common->arg->result == 0;
}
