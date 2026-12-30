#include <nitro/private/card_dev.h>

u32 data_020bfde0 __attribute__((aligned(32)));
CardArg gRequestBlock __attribute__((aligned(32)));
// Bytes of the CardCommon state.
u8 gAccessState[sizeof(CardCommon)];
// Stack of the card thread.
u8 gCardThreadStack[0x400];

void CARDi_SetTask(void *task) {
    CardCommon *c = (CardCommon *) gAccessState;
    OS_SetThreadPriority(&c->thread, c->priority);
    c->curThread = &c->thread;
    c->task = (void (*)(CardCommon *)) task;
    c->f114 |= CF_TASK;
    OS_WakeupThreadDirect(&c->thread);
}

#pragma optimize_for_size on
#pragma dont_inline on
void CARDi_LockResource(u32 id, u32 type) {
    CardCommon *c = (CardCommon *) gAccessState;
    u32 e = OS_DisableInterrupts();
    if (c->owner == id) {
        if (c->lockTarget != type) {
            OS_Terminate();
        }
    } else {
        while (c->owner != -3) {
            OS_SleepThread(&c->lockQueue);
        }
        c->owner = id;
        c->lockTarget = type;
    }
    c->lockCount++;
    c->arg->result = 0;
    OS_RestoreInterrupts(e);
}
#pragma dont_inline reset
#pragma optimize_for_size reset

void CARDi_UnlockResource(u32 id, u32 type) {
    CardCommon *c = (CardCommon *) gAccessState;
    u32 e = OS_DisableInterrupts();
    u32 n;
    if (c->owner != id || c->lockCount == 0) {
        OS_Terminate();
    } else {
        if (c->lockTarget != type) {
            OS_Terminate();
        }
        n = c->lockCount - 1;
        c->lockCount = n;
        if (n == 0) {
            c->owner = -3;
            c->lockTarget = 0;
            OS_WakeupThread(&c->lockQueue);
        }
    }
    c->arg->result = 0;
    OS_RestoreInterrupts(e);
}

static inline BOOL IsNitro(void) {
    return *(vu16 *) 0x27ffc40 == 2;
}

// Two steps run only when !IsNitro(): the copy of the 0x160-byte ROM header and CARD_Enable(1).
void CARDi_InitCommon(void) {
    CardCommon *c = (CardCommon *) gAccessState;
    c->owner = -3;
    c->lockCount = 0;
    c->lockTarget = 0;
    c->arg = &gRequestBlock;
    MI_CpuClearFast(&gRequestBlock, 0x60);
    DC_FlushRange(&gRequestBlock, 0x60);
    c->f118 = -1;
    c->f11c = -1;
    if (!IsNitro()) {
        MI_CpuCopy8((void *) 0x27ffe00, (void *) 0x27ffa80, 0x160);
    }
    c->priority = 4;
    c->lockQueue.tail = 0;
    c->lockQueue.head = 0;
    c->queue.tail = 0;
    c->queue.head = 0;
    OS_CreateThread(&c->thread, CARDi_TaskThread, 0, &gCardThreadStack[0x400], 0x400, c->priority);
    OS_WakeupThreadDirect(&c->thread);
    PXI_SetFifoRecvCallback(0xb, CARDi_OnFifoRecv);
    if (IsNitro()) {
        return;
    }
    CARD_Enable(1);
}

u32 CARD_IsEnabled(void) {
    return data_020bfde0;
}

void CARD_CheckEnabled(void) {
    if (CARD_IsEnabled() == 0) {
        OS_Terminate();
    }
}

void CARD_Enable(u32 v) {
    data_020bfde0 = v;
}

#pragma optimize_for_size on
#pragma dont_inline on
// Sleeps while CF_BUSY is set; TRUE when arg->result is 0.
int CARDi_WaitAsync(void) {
    CardCommon *c = (CardCommon *) gAccessState;
    u32 e = OS_DisableInterrupts();
    while (c->f114 & CF_BUSY) {
        OS_SleepThread(&c->queue);
    }
    OS_RestoreInterrupts(e);
    return c->arg->result == 0;
}
#pragma dont_inline reset
#pragma optimize_for_size reset

int CARDi_TryWaitAsync(void) {
    return (((CardCommon *) gAccessState)->f114 & CF_BUSY) == 0;
}

u32 CARD_GetResultCode(void) {
    return ((CardCommon *) gAccessState)->arg->result;
}

void CARD_LockRom(u32 id) {
    CARDi_LockResource(id, 1);
    OS_LockCard(id);
}

void CARD_UnlockRom(u32 id) {
    OS_UnlockCard(id);
    CARDi_UnlockResource(id, 1);
}

void CARD_LockBackup(u32 id) {
    CARDi_LockResource(id, 2);
}

void CARD_UnlockBackup(u32 id) {
    if (!CARD_TryWaitBackupAsync()) {
        CARD_WaitBackupAsync();
    }
    CARDi_UnlockResource(id, 2);
}

// The 4 MB and 8 MB cases set their flag bits with two ORs, like the other cases. The two immediates fold into one
// orr after register allocation, and a block rewritten after allocation is scheduled a second time, which keeps the
// f4c/f44 stores ahead of the literal loads that follow them. Which bits go in which OR is not visible in the binary.
// The chained clear at fail works the same way: the register copy it leaves is dropped after allocation.
void CARDi_IdentifyBackupCore(s32 id) {
    CardArg *a = ((CardCommon *) gAccessState)->arg;
    u32 size;
    u32 type;
    u32 variant;
    MI_CpuFill8(&a->f18, 0, 0x48);
    a->id = id;
    a->f58 = 0x203f;
    if (id == 0) {
        return;
    }
    size = 1 << ((id >> 8) & 0xff);
    type = id & 0xff;
    variant = (id >> 16) & 0xff;
    a->f18 = size;
    a->f54 = 0xff;
    if (type == 1) {
        switch (size) {
            case 0x200:
                a->f24 = 0x10;
                a->f28 = 1;
                a->f2c = 5;
                a->f54 = 0xf0;
                break;
            case 0x2000:
                a->f24 = 0x20;
                a->f28 = 2;
                a->f2c = 5;
                a->f54 = 0;
                break;
            case 0x10000:
                a->f24 = 0x80;
                a->f28 = 2;
                a->f2c = 10;
                a->f54 = 0;
                break;
            case 0x20000:
                a->f24 = 0x100;
                a->f28 = 3;
                a->f2c = 5;
                a->f54 = 0;
                break;
            default:
                goto fail;
        }
        a->f1c = a->f24;
        a->f58 |= 0x40;
        a->f58 |= 0x4300;
        return;
    } else if (type == 2) {
        switch (size) {
            case 0x40000:
            case 0x80000:
            case 0x100000:
                a->f30 = 0x19;
                a->f34 = 0x12c;
                a->f50 = 0x12c;
                a->f40 = 0x1388;
                a->f58 |= 0x480;
                break;
            case 0x200000:
                a->f30 = 0x17;
                a->f34 = 0x12c;
                a->f40 = 0x1f4;
                a->f44 = 0x1388;
                a->f38 = 10000;
                a->f3c = 0xea60;
                a->f54 = 0;
                a->f58 |= 0x80;
                a->f58 |= 0x5400;
                break;
            case 0x400000:
                a->f40 = 0x258;
                a->f44 = 0xbb8;
                a->f48 = 0x46;
                a->f4c = 0x96;
                a->f38 = 0x59d8;
                a->f3c = 0xc3500;
                a->f54 = 0;
                a->f20 = 0x1000;
                a->f58 |= 0x1000;
                a->f58 |= 0xc000;
                break;
            case 0x800000:
                if (variant == 0) {
                    a->f40 = 0x3e8;
                    a->f44 = 0xbb8;
                    a->f38 = 0x109a0;
                    a->f3c = 0x27100;
                    a->f54 = 0;
                    a->f58 |= 0x1000;
                    a->f58 |= 0x4000;
                } else if (variant == 1) {
                    a->f40 = 0x3e8;
                    a->f44 = 0xbb8;
                    a->f38 = 0x109a0;
                    a->f3c = 0x27100;
                    a->f54 = 0x84;
                    a->f58 |= 0x1000;
                    a->f58 |= 0x4000;
                }
                break;
            default:
                goto fail;
        }
        a->f1c = 0x10000;
        a->f24 = 0x100;
        a->f28 = 3;
        a->f2c = 5;
        a->f58 |= 0xb40;
        return;
    } else if (type == 3) {
        if (size == 0x2000 || size == 0x8000) {
            a->f24 = size;
            a->f1c = size;
            a->f28 = 2;
            a->f54 = 0;
            a->f58 |= 0x40;
            a->f58 |= 0x4300;
            return;
        }
    }
fail:
    a->f18 = a->id = 0;
    ((CardCommon *) gAccessState)->arg->result = 3;
}

void CARDi_RequestStreamCommandCore(CardCommon *c) {
    u32 mode;
    u32 chunk;
    u32 buf;
    u32 cmd;
    u32 len;
    u32 retry;
    u32 e;
    void *cbarg;
    void (*fn)(void *);
    cmd = c->cmd;
    mode = c->mode;
    retry = c->retry;
    chunk = 0x100;
    OSi_ReferSymbol((void *) 0x2000bc4);
    if (cmd == 0xb) {
        chunk = CARD_GetBackupSectorSize();
    } else if (cmd == 0xf) {
        chunk = ((CardCommon *) gAccessState)->arg->f20;
    }
    buf = (u32) c->buf;
    do {
        len = c->len;
        if (chunk < len) {
            len = chunk;
        }
        c->arg->f14 = len;
        if (c->f114 & CF_CANCEL) {
            c->f114 &= ~CF_CANCEL;
            c->arg->result = 7;
            break;
        }
        switch (mode) {
            case 0:
                DC_InvalidateRange((void *) buf, len);
                c->arg->f0c = c->src;
                c->arg->f10 = buf;
                break;
            case 1:
            case 2:
                MI_CpuCopy8((void *) c->src, (void *) buf, len);
                DC_FlushRange((void *) buf, len);
                DC_WaitWriteBufferEmpty();
                c->arg->f0c = buf;
                c->arg->f10 = c->dst;
                break;
            case 3:
                c->arg->f0c = c->src;
                c->arg->f10 = c->dst;
                break;
        }
        if (!CARDi_Request(c, cmd, retry)) {
            break;
        }
        if (mode == 2) {
            if (!CARDi_Request(c, 9, 1)) {
                break;
            }
        } else if (mode == 0) {
            MI_CpuCopy8((void *) buf, (void *) c->dst, len);
        }
        c->src += len;
        c->dst += len;
        c->len -= len;
    } while (c->len != 0);
    fn = c->callback;
    cbarg = c->cbArg;
    e = OS_DisableInterrupts();
    c->f114 &= ~0x4c;
    OS_WakeupThread(&c->queue);
    if (c->f114 & CF_TASKWAIT) {
        OS_WakeupThreadDirect(&c->thread);
    }
    OS_RestoreInterrupts(e);
    if (fn) {
        fn(cbarg);
    }
}

int CARDi_RequestStreamCommand(u32 src, void *dst, u32 len, void (*cb)(void *), void *cbarg, int async, u32 cmd, u32 retry,
                  u32 mode) {
    CardCommon *c = (CardCommon *) gAccessState;
    u32 e;
    OSi_ReferSymbol((void *) 0x2000bc4);
    e = OS_DisableInterrupts();
    while (c->f114 & CF_BUSY) {
        OS_SleepThread(&c->queue);
    }
    c->f114 |= CF_BUSY;
    c->callback = cb;
    c->cbArg = cbarg;
    OS_RestoreInterrupts(e);
    c->src = src;
    c->dst = (u32) dst;
    c->len = len;
    c->cmd = cmd;
    c->retry = retry;
    c->mode = mode;
    if (async) {
        CARDi_SetTask(CARDi_RequestStreamCommandCore);
        return 1;
    }
    ((CardCommon *) gAccessState)->curThread = OSi_ThreadInfo.current;
    CARDi_RequestStreamCommandCore(c);
    return c->arg->result == 0;
}

u32 CARD_GetBackupSectorSize(void) {
    return ((CardCommon *) gAccessState)->arg->f1c;
}

int CARD_IdentifyBackup(u32 id) {
    CardCommon *c = (CardCommon *) gAccessState;
    u32 e;
    u32 e2;
    void *arg;
    void (*fn)(void *);
    OSi_ReferSymbol((void *) 0x2000bc4);
    if (id == 0) {
        OS_Terminate();
    }
    CARD_CheckEnabled();
    e = OS_DisableInterrupts();
    while (c->f114 & CF_BUSY) {
        OS_SleepThread(&c->queue);
    }
    c->f114 |= CF_BUSY;
    c->callback = NULL;
    c->cbArg = NULL;
    OS_RestoreInterrupts(e);
    CARDi_IdentifyBackupCore(id);
    ((CardCommon *) gAccessState)->curThread = OSi_ThreadInfo.current;
    CARDi_Request(c, 2, 1);
    c->arg->f0c = 0;
    c->arg->f10 = (u32) c->buf;
    c->arg->f14 = 1;
    CARDi_Request(c, 6, 1);
    fn = c->callback;
    arg = c->cbArg;
    e2 = OS_DisableInterrupts();
    c->f114 &= ~0x4c;
    OS_WakeupThread(&c->queue);
    if (c->f114 & CF_TASKWAIT) {
        OS_WakeupThreadDirect(&c->thread);
    }
    OS_RestoreInterrupts(e2);
    if (fn) {
        fn(arg);
    }
    return c->arg->result == 0;
}

int CARD_WaitBackupAsync(void) {
    return CARDi_WaitAsync();
}

int CARD_TryWaitBackupAsync(void) {
    return CARDi_TryWaitAsync();
}
