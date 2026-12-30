#include <nitro/private/sdk_tp.h>

extern int MicSendStartAutoSampling(u32 buf, u32 size, u32 rate, u32 type);
extern int MicSendStopAutoSampling(void);
extern void MicStoreResult(u32 res, void *arg);
extern void MicWaitNotBusy(void);
extern void MicFifoReceive(int tag, u32 data, BOOL err);

void MIC_Init(void) {
    if (micWork.init) {
        return;
    }
    micWork.init = 1;
    micWork.busy = 0;
    micWork.cb = NULL;
    PXI_Init();
    while (!PXI_IsCallbackReady(9, 1)) {
    }
    *(vu32 *) 0x027fff90 = 0;
    PXI_SetFifoRecvCallback(9, MicFifoReceive);
}

u32 MIC_StartAutoSamplingAsync(MICAutoParam *param, void (*cb)(u32, void *), void *arg) {
    u32 type, e;
    if ((u32) param->buffer & 0x1f) {
        return 2;
    }
    if (param->size & 0x1f) {
        return 2;
    }
    if (param->size == 0) {
        return 2;
    }
    if (param->rate < 0x400) {
        return 2;
    }
    switch (param->type) {
        case 0:
            type = 0;
            break;
        case 1:
            type = 1;
            break;
        case 2:
            type = 2;
            break;
        case 3:
            type = 3;
            break;
        case 4:
            type = 5;
            break;
        case 5:
            type = 7;
            break;
        default:
            return 2;
    }
    if (param->loop) {
        type = (u8) (type | 0x10);
    } else {
        type = (u8) type;
    }
    type = (u8) type;
    e = OS_DisableInterrupts();
    if (micWork.busy) {
        OS_RestoreInterrupts(e);
        return 1;
    }
    micWork.busy = 1;
    OS_RestoreInterrupts(e);
    micWork.cb = cb;
    micWork.cbArg = arg;
    micWork.fullCb = param->full;
    micWork.fullArg = param->fullArg;
    return MicSendStartAutoSampling((u32) param->buffer, param->size, param->rate, type) ? 0 : 3;
}

u32 MIC_StartAutoSampling(MICAutoParam *param) {
    micWork.result = MIC_StartAutoSamplingAsync(param, (void (*)(u32, void *)) MicStoreResult, NULL);
    if (micWork.result == 0) {
        MicWaitNotBusy();
    }
    return micWork.result;
}

u32 MIC_StopAutoSamplingAsync(void (*cb)(u32, void *), void *arg) {
    u32 e = OS_DisableInterrupts();
    if (micWork.busy) {
        OS_RestoreInterrupts(e);
        return 1;
    }
    micWork.busy = 1;
    OS_RestoreInterrupts(e);
    micWork.cb = cb;
    micWork.cbArg = arg;
    return MicSendStopAutoSampling() ? 0 : 3;
}

u32 MIC_StopAutoSampling(void) {
    micWork.result = MIC_StopAutoSamplingAsync((void (*)(u32, void *)) MicStoreResult, NULL);
    if (micWork.result == 0) {
        MicWaitNotBusy();
    }
    return micWork.result;
}

u32 MIC_GetLastSamplingAddress(void) {
    return *(vu32 *) 0x027fff90;
}

void MicFifoReceive(int tag, u32 data, BOOL err) {
    u32 res;
    u16 cmd, r;
    if (err) {
        if (micWork.busy) {
            micWork.busy = 0;
        }
        if (micWork.cb) {
            void (*f)(u32, void *) = (void (*)(u32, void *)) micWork.cb;
            micWork.cb = NULL;
            f(6, micWork.cbArg);
        }
    }
    cmd = (data & 0x7f00) >> 8;
    r = data & 0xff;
    switch (r) {
        case 0:
            res = 0;
            break;
        case 1:
            res = 4;
            break;
        case 2:
            res = 2;
            break;
        case 3:
            res = 5;
            break;
        case 4:
            res = 1;
            break;
        default:
            res = 6;
            break;
    }
    if (cmd == 0x51) {
        if (micWork.fullCb) {
            micWork.fullCb(res, micWork.fullArg);
        }
        return;
    }
    if (cmd == 0x40) {
        if (micWork.lastAddr) {
            *micWork.lastAddr = *(vu16 *) 0x027fff94;
        }
    }
    if (micWork.busy) {
        micWork.busy = 0;
    }
    if (micWork.cb) {
        void (*f)(u32, void *) = (void (*)(u32, void *)) micWork.cb;
        micWork.cb = NULL;
        f(res, micWork.cbArg);
    }
}

int MicSendStartAutoSampling(u32 buf, u32 size, u32 rate, u32 type) {
    if (PXI_SendWordByFifo(9, (type | 0x4100) | 0x2000000, 0) < 0) {
        return 0;
    }
    if (PXI_SendWordByFifo(9, (buf >> 16) | 0x10000, 0) < 0) {
        return 0;
    }
    if (PXI_SendWordByFifo(9, (u16) buf | 0x20000, 0) < 0) {
        return 0;
    }
    if (PXI_SendWordByFifo(9, (size >> 16) | 0x30000, 0) < 0) {
        return 0;
    }
    if (PXI_SendWordByFifo(9, (u16) size | 0x40000, 0) < 0) {
        return 0;
    }
    if (PXI_SendWordByFifo(9, (rate >> 16) | 0x50000, 0) < 0) {
        return 0;
    }
    return PXI_SendWordByFifo(9, 0x1060000 | (u16) rate, 0) >= 0;
}

int MicSendStopAutoSampling(void) {
    return PXI_SendWordByFifo(9, 0x3004200, 0) >= 0;
}

void MicStoreResult(u32 res, void *arg) {
    micWork.result = res;
}

extern vu32 gMicWorkBusy;   // micWork.busy as a pool symbol

// Not compiled: keeps the flag's address in ip and the loaded value in r0 while r1-r3 stay unused. No compiled
// function in this build that makes no call or tail jump uses ip without also using r3, and every form tried takes
// r0-r3 first: a plain while loop loads the address into r0 and the value into r1; a do/while through a pointer local
// and `register` locals give r1 and r0. Only with three arguments live across the loop did ip appear (value in ip,
// address in r3); with four, the address took ip and the value lr, which then has to be saved.
// clang-format off
asm void MicWaitNotBusy(void) {
    ldr ip, =gMicWorkBusy
loop:
    ldr r0, [ip, #0]
    cmp r0, #1
    beq loop
    bx lr
}// clang-format on

MICWork micWork;
