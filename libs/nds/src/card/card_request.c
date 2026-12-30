#include <nitro/private/card_dev.h>

void CardFifoReceive(int tag, u32 data, BOOL err) {
    CardCommon *c;
    if (tag != 0xb) {
        return;
    }
    if (err == 0) {
        return;
    }
    c = (CardCommon *) data_020bfe60;
    c->f114 &= ~CF_PXIWAIT;
    OS_WakeupThreadDirect(c->curThread);
}

void CardTaskThread(void *arg) {
    CardCommon *c = (CardCommon *) data_020bfe60;
    for (;;) {
        u32 e = OS_DisableInterrupts();
        while (!(c->f114 & CF_TASK)) {
            OS_SleepThread(NULL);
        }
        OS_RestoreInterrupts(e);
        c->task(c);
    }
}

// Sends cmd and waits for the reply, again while arg->result is 4 (at most `tries` sends); TRUE when result is 0.
// The first call also waits for the PXI callback and sends command 0.
int SendCardCommand(CardCommon *c, u32 cmd, int tries) {
    u32 e;
    if (!(c->f114 & CF_PXI)) {
        c->f114 |= CF_PXI;
        if (!PXI_IsCallbackReady(0xb, 1)) {
            do {
                OS_SpinWait(100);
            } while (!PXI_IsCallbackReady(0xb, 1));
        }
        SendCardCommand(c, 0, 1);
    }
    DC_FlushRange(c->arg, 0x60);
    DC_WaitWriteBufferEmpty();
    for (;;) {
        c->f04 = cmd;
        c->f114 |= CF_PXIWAIT;
        while (PXI_SendWordByFifo(0xb, cmd, 1) < 0) {
        }
        if (cmd == 0) {
            CardArg *a = c->arg;
            while (PXI_SendWordByFifo(0xb, (u32) a, 1) < 0) {
            }
        }
        e = OS_DisableInterrupts();
        while (c->f114 & CF_PXIWAIT) {
            OS_SleepThread(NULL);
        }
        OS_RestoreInterrupts(e);
        DC_InvalidateRange(c->arg, 0x60);
        if (c->arg->result != 4) {
            break;
        }
        if (--tries <= 0) {
            break;
        }
    }
    return c->arg->result == 0;
}
