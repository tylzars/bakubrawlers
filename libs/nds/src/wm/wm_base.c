#include <nitro/private/card_dev.h>
#include <nitro/private/wm_work.h>
void WmFifoReceive(int tag, u32 data, BOOL err);
int InitWirelessCore(void *buf, u32 dma, u32 size);
int WMi_CheckInitialized(void);
int WMi_CheckStateEx(int n, ...);
void *WmGetCommandBuffer4Arm7(void);

typedef struct {
    u16 flag;
    u8 pad[254];
} WMMsgSlot;   // one 0x100-byte PXI message slot

WMDev data_020c06e0;
WMMsgSlot gWirelessRequestBuffers[10] __attribute__((aligned(32)));

int WM_Init(void *buf, u32 dma) {
    int r = InitWirelessCore(buf, dma, 0xf00);
    if (r == 0) {
        data_020c06e0.work->h16 = 0;
    }
    return r;
}

#pragma optimize_for_size on
#pragma dont_inline on
int InitWirelessCore(void *buf, u32 dma, u32 size) {
    u32 e = OS_DisableInterrupts();
    WMWork *w;
    int i;
    int j;
    if (data_020c06e0.h00 != 0) {
        OS_RestoreInterrupts(e);
        return 3;
    }
    if (buf == NULL) {
        OS_RestoreInterrupts(e);
        return 6;
    }
    if (dma > 3) {
        OS_RestoreInterrupts(e);
        return 6;
    }
    if ((u32) buf & 0x1f) {
        OS_RestoreInterrupts(e);
        return 6;
    }
    PXI_Init();
    if (!PXI_IsCallbackReady(0xa, 1)) {
        OS_RestoreInterrupts(e);
        return 4;
    }
    DC_InvalidateRange(buf, size);
    MI_DmaFill32(dma, buf, 0, size);
    data_020c06e0.work = (WMWork *) buf;
    *(u32 *) buf = (u32) buf + 0x200;
    data_020c06e0.work->st = (WMStatus *) (data_020c06e0.work->f00 + 0x300);
    data_020c06e0.work->f0c = (u32) data_020c06e0.work->st + 0x800;
    data_020c06e0.work->recv = (void *) (data_020c06e0.work->f0c + 0x100);
    WmClearFifoRecvFlag();
    data_020c06e0.work->dma = dma;
    data_020c06e0.work->bitmap = 0;
    data_020c06e0.work->h150 = 0;
    for (i = 0; i < 16; i++) {
        data_020c06e0.work->indCb[i] = 0;
        data_020c06e0.work->indArg[i] = 0;
    }
    OS_InitMessageQueue(&data_020c06e0.freeSlots, data_020c06e0.freeSlotMsgs, 10);
    for (j = 0; j < 10; j++) {
        gWirelessRequestBuffers[j].flag = 0x8000;
        DC_StoreRange(&gWirelessRequestBuffers[j], 2);
        OS_SendMessage(&data_020c06e0.freeSlots, &gWirelessRequestBuffers[j], 1);
    }
    PXI_SetFifoRecvCallback(0xa, WmFifoReceive);
    data_020c06e0.h00 = 1;
    OS_RestoreInterrupts(e);
    return 0;
}
#pragma dont_inline reset
#pragma optimize_for_size reset

int WM_Finish(void) {
    u32 e = OS_DisableInterrupts();
    int r;
    if (WMi_CheckInitialized() != 0) {
        OS_RestoreInterrupts(e);
        return 3;
    }
    r = WMi_CheckStateEx(1, 0);
    if (r != 0) {
        return r;
    }
    WmClearFifoRecvFlag();
    PXI_SetFifoRecvCallback(0xa, NULL);
    data_020c06e0.work = NULL;
    data_020c06e0.h00 = 0;
    OS_RestoreInterrupts(e);
    return 0;
}

void WMi_SetCallbackTable(u32 idx, WMCb cb) {
    data_020c06e0.work->cbTable[idx] = cb;
}

void *WmGetCommandBuffer4Arm7(void) {
    void *msg;
    if (!OS_ReceiveMessage(&data_020c06e0.freeSlots, &msg, 0)) {
        return NULL;
    }
    DC_InvalidateRange(msg, 2);
    if (*(u16 *) msg & 0x8000) {
        return msg;
    }
    OS_JamMessage(&data_020c06e0.freeSlots, msg, 1);
    return NULL;
}

int WMi_SendCommand(u32 cmd, u16 argc, ...) {
    char *ap;
    int i;
    int r;
    u32 *msg = (u32 *) WmGetCommandBuffer4Arm7();
    if (msg == NULL) {
        return 8;
    }
    *(u16 *) msg = cmd;
    ap = (char *) (((u32) &argc & ~3) + 4);
    for (i = 0; i < argc; i++) {
        msg[1 + i] = *(u32 *) ((ap += 4) - 4);
    }
    DC_StoreRange(msg, 0x100);
    r = PXI_SendWordByFifo(0xa, (u32) msg, 0);
    OS_SendMessage(&data_020c06e0.freeSlots, msg, 1);
    return r < 0 ? 8 : 2;
}

int WMi_SendCommandDirect(void *src, u32 len) {
    int r;
    void *msg = WmGetCommandBuffer4Arm7();
    if (msg == NULL) {
        return 8;
    }
    MI_CpuCopy8(src, msg, len);
    DC_StoreRange(msg, len);
    r = PXI_SendWordByFifo(0xa, (u32) msg, 0);
    OS_SendMessage(&data_020c06e0.freeSlots, msg, 1);
    return r < 0 ? 8 : 2;
}

WMWork *GetSystemWork(void) {
    return data_020c06e0.work;
}

int WMi_CheckInitialized(void) {
    if (data_020c06e0.h00 != 0) {
        return 0;
    }
    return 3;
}

int WMi_CheckIdle(void) {
    int r = WMi_CheckInitialized();
    if (r != 0) {
        return r;
    }
    DC_InvalidateRange(data_020c06e0.work->st, 2);
    if (data_020c06e0.work->st->h00 <= 1) {
        return 3;
    }
    return 0;
}

int WMi_CheckStateEx(int n, ...) {
    int r = WMi_CheckInitialized();
    char *ap;
    u32 st;
    if (r != 0) {
        return r;
    }
    DC_InvalidateRange(data_020c06e0.work->st, 2);
    st = data_020c06e0.work->st->h00;
    ap = (char *) (((u32) &n & ~3) + 4);
    r = 3;
    if (n == 0) {
        return 3;
    }
    do {
        if (*(u32 *) ((ap += 4) - 4) == st) {
            r = 0;
        }
    } while (--n != 0);
    return r;
}
