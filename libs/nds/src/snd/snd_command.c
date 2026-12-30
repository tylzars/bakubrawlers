#include <nitro/private/snd_h.h>

extern void *SNDi_SharedWork;

// The command lists and the ring of finished commands.
static u32 cmdProcCount;
static u32 cmdReplyCount;
static SNDCommand *cmdFreeTail;
static SNDCommand *cmdPendingHead;
static SNDCommand *cmdFreeList;
static SNDCommand *cmdPendingTail;
static int cmdRingRead;
static int cmdRingWrite;
static int cmdPendingCount;

static SNDCommand *cmdRing[9];
static u32 sharedWork[0xa0] __attribute__((aligned(32)));
static SNDCommand cmdPool[256];

void SND_CommandInit(void) {
    SNDCommand *cmd;
    int i; SNDCommand *n;
    InitPXI();
    cmdFreeList = cmdPool;
    i = 0;
    while (i < 255) {
        n = &cmdPool[i + 1];
        cmdPool[i].next = n;
        i++;
    }
    cmdPool[255].next = NULL;
    cmdFreeTail = &cmdPool[255];
    cmdPendingHead = NULL;
    cmdPendingTail = NULL;
    cmdPendingCount = 0;
    cmdRingRead = 0;
    cmdRingWrite = 0;
    cmdReplyCount = 1;
    cmdProcCount = 0;
    SNDi_SharedWork = sharedWork;
    SNDi_InitSharedWork(sharedWork);
    cmd = SND_AllocCommand(1);
    if (cmd == NULL) {
        return;
    }
    cmd->id = 0x1d;
    cmd->arg[0] = (u32) SNDi_SharedWork;
    SND_PushCommand(cmd);
    SND_FlushCommand(1);
}

SNDCommand *SND_RecvCommandReply(u32 flags) {
    OSIntrMode e = OS_DisableInterrupts();
    SNDCommand *node;
    SNDCommand *tail;
    if (flags & 1) {
        if (SNDi_GetFinishedCommandTag() == cmdProcCount) {
            do {
                OS_RestoreInterrupts(e);
                OS_SpinWait(100);
                e = OS_DisableInterrupts();
            } while (SNDi_GetFinishedCommandTag() == cmdProcCount);
        }
    } else {
        if (SNDi_GetFinishedCommandTag() == cmdProcCount) {
            OS_RestoreInterrupts(e);
            return NULL;
        }
    }
    node = cmdRing[cmdRingRead];
    cmdRingRead++;
    if (cmdRingRead > 8) {
        cmdRingRead = 0;
    }
    tail = node;
    if (tail->next != NULL) {
        do {
            tail = tail->next;
        } while (tail->next != NULL);
    }
    if (cmdFreeTail != NULL) {
        cmdFreeTail->next = node;
    } else {
        cmdFreeList = node;
    }
    cmdFreeTail = tail;
    cmdPendingCount--;
    cmdProcCount++;
    OS_RestoreInterrupts(e);
    return node;
}

SNDCommand *SND_AllocCommand(u32 flags) {
    SNDCommand *cmd;
    u32 i;
    if (!IsCommandAvailable()) {
        return NULL;
    }
    cmd = PopFreeCommand();
    if (cmd != NULL) {
        return cmd;
    }
    if (!(flags & 1)) {
        return NULL;
    }
    if ((int) SND_CountWaitingCommand() > 0) {
        while (SND_RecvCommandReply(0) != NULL) {
        }
        cmd = PopFreeCommand();
        if (cmd != NULL) {
            return cmd;
        }
    } else {
        SND_FlushCommand(1);
    }
    RequestCommandProc();
    do {
        SND_RecvCommandReply(1);
        cmd = PopFreeCommand();
    } while (cmd == NULL);
    return cmd;
}

void SND_PushCommand(SNDCommand *cmd) {
    OSIntrMode e = OS_DisableInterrupts();
    SNDCommand *t;
    t = cmdPendingTail;
    if (t == NULL) {
        cmdPendingHead = cmd;
        cmdPendingTail = cmd;
    } else {
        t->next = cmd;
        cmdPendingTail = cmd;
    }
    cmd->next = NULL;
    OS_RestoreInterrupts(e);
}

BOOL SND_FlushCommand(u32 flags) {
    OSIntrMode e = OS_DisableInterrupts();
    if (cmdPendingHead == NULL) {
        OS_RestoreInterrupts(e);
        return TRUE;
    }
    if (cmdPendingCount >= 8) {
        if (!(flags & 1)) {
            OS_RestoreInterrupts(e);
            return FALSE;
        }
        do {
            SND_RecvCommandReply(1);
        } while (cmdPendingCount >= 8);
        if (cmdPendingHead == NULL) {
            OS_RestoreInterrupts(e);
            return TRUE;
        }
    }
    DC_FlushRange(cmdPool, 0x1800);
    if (PXI_SendWordByFifo(7, (u32) cmdPendingHead, FALSE) < 0) {
        if (!(flags & 1)) {
            OS_RestoreInterrupts(e);
            return FALSE;
        }
        while (cmdPendingCount >= 8 || PXI_SendWordByFifo(7, (u32) cmdPendingHead, FALSE) < 0) {
            OS_RestoreInterrupts(e);
            SND_RecvCommandReply(0);
            e = OS_DisableInterrupts();
            DC_FlushRange(cmdPool, 0x1800);
            if (cmdPendingHead == NULL) {
                OS_RestoreInterrupts(e);
                return TRUE;
            }
        }
    }
    {
        cmdRing[cmdRingWrite] = cmdPendingHead;
        cmdRingWrite++;
        if (cmdRingWrite > 8) {
            cmdRingWrite = 0;
        }
    }
    cmdPendingHead = NULL;
    cmdPendingTail = NULL;
    cmdPendingCount++;
    cmdReplyCount++;
    OS_RestoreInterrupts(e);
    if (flags & 2) {
        RequestCommandProc();
    }
    return TRUE;
}

void SND_WaitForCommandProc(u32 tag) {
    if (SND_IsFinishedCommandTag(tag)) {
        return;
    }
    while (SND_RecvCommandReply(0) != NULL) {
    }
    if (SND_IsFinishedCommandTag(tag)) {
        return;
    }
    RequestCommandProc();
    if (SND_IsFinishedCommandTag(tag)) {
        return;
    }
    do {
        SND_RecvCommandReply(1);
    } while (!SND_IsFinishedCommandTag(tag));
}

u32 SND_GetCurrentCommandTag(void) {
    OSIntrMode e = OS_DisableInterrupts();
    u32 tag;
    if (cmdPendingHead == NULL) {
        tag = cmdProcCount;
    } else {
        tag = cmdReplyCount;
    }
    OS_RestoreInterrupts(e);
    return tag;
}

BOOL SND_IsFinishedCommandTag(u32 tag) {
    OSIntrMode e = OS_DisableInterrupts();
    if (tag > cmdProcCount) {
        if ((tag - cmdProcCount) < 0x80000000) tag = FALSE; else tag = TRUE;
    } else {
        tag = (cmdProcCount - tag) < 0x80000000 ? TRUE : FALSE;
    }
    OS_RestoreInterrupts(e);
    return tag;
}

u32 SND_CountFreeCommand(void) {
    OSIntrMode e = OS_DisableInterrupts();
    u32 count = 0;
    SNDCommand *c = cmdFreeList;
    for (; c != NULL; c = c->next) {
        count++;
    }
    OS_RestoreInterrupts(e);
    return count;
}

u32 SND_CountReservedCommand(void) {
    OSIntrMode e = OS_DisableInterrupts();
    u32 count = 0;
    SNDCommand *c = cmdPendingHead;
    for (; c != NULL; c = c->next) {
        count++;
    }
    OS_RestoreInterrupts(e);
    return count;
}

u32 SND_CountWaitingCommand(void) {
    u32 a = SND_CountFreeCommand();
    return 256 - a - SND_CountReservedCommand();
}

void SndFifoReceive(int tag, u32 data, BOOL err) {
    OSIntrMode e = OS_DisableInterrupts();
    SNDi_CallAlarmHandler(data);
    OS_RestoreInterrupts(e);
}

void InitPXI(void) {
    PXI_SetFifoRecvCallback(7, SndFifoReceive);
    if (!IsCommandAvailable()) {
        return;
    }
    if (PXI_IsCallbackReady(7, 1)) {
        return;
    }
    do {
        OS_SpinWait(100);
    } while (!PXI_IsCallbackReady(7, 1));
}

void RequestCommandProc(void) {
    while (PXI_SendWordByFifo(7, 0, FALSE) < 0) {
    }
}

SNDCommand *PopFreeCommand(void) {
    OSIntrMode e = OS_DisableInterrupts();
    SNDCommand *cmd = cmdFreeList;
    if (cmd == NULL) {
        OS_RestoreInterrupts(e);
        return NULL;
    }
    {
        SNDCommand *next = cmd->next;
        cmdFreeList = next;
        if (next == NULL) {
            cmdFreeTail = NULL;
        }
    }
    OS_RestoreInterrupts(e);
    return cmd;
}

BOOL IsCommandAvailable(void) {
    u32 v;
    OSIntrMode e;
    if (OS_IsRunOnEmulator() == 0) {
        return TRUE;
    }
    e = OS_DisableInterrupts();
    *(vu32 *) 0x4fff200 = 0x10;
    v = *(vu32 *) 0x4fff200;
    OS_RestoreInterrupts(e);
    return v != 0;
}
