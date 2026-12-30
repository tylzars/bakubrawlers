#include <nitro/private/card_dev.h>

// 32 bytes whose first word is the offset added to every ROM read address; the request follows them.
u8 gRomBaseOffset[0x20];
// Bytes of the ROM page request, 32-byte aligned (its address stays in a register across calls).
u8 gRomReadState[sizeof(CardRomReq)] __attribute__((aligned(32)));
CardCfg *gCardRomHeader = (CardCfg *) 0x027ffe00;

int CARDi_ReadFromCache(CardRomReq *req) {
    CardCommon *c = (CardCommon *) gAccessState;
    u32 page = *(vu32 *) &c->src & ~0x1ff;
    if (page == req->page) {
        u32 off = c->src - page;
        u32 n = 0x200 - off;
        if (n > c->len) {
            n = c->len;
        }
        MI_CpuCopy8(req->cache + off, (void *) c->dst, n);
        c->src += n;
        c->dst += n;
        c->len -= n;
    }
    return c->len != 0;
}

void CARDi_SetRomOp(u32 a, u32 b) {
    volatile u8 *p;
    while (*(vu32 *) 0x40001a4 & 0x80000000) {
    }
    p = (volatile u8 *) 0x40001a1;
    p[0] = 0xc0;
    p[7] = a >> 24;
    p[8] = a >> 16;
    p[9] = a >> 8;
    p[10] = a;
    p[11] = b >> 24;
    p[12] = b >> 16;
    p[13] = b >> 8;
    p[14] = b;
}

void CARDi_SetCardDma(void) {
    CardCommon *c = (CardCommon *) gAccessState;
    CardRomReq *r = (CardRomReq *) gRomReadState;
    MIi_CardDmaCopy32(c->dma, 0x4100010, c->dst, 0x200);
    CARDi_SetRomOp((c->src >> 8) | 0xb7000000, c->src << 24);
    *(vu32 *) 0x40001a4 = r->ctrl;
}

void CARDi_OnReadCard(void) {
    CardCommon *c;
    CardCommon *p;
    u32 more;
    MI_StopDma(((CardCommon *) gAccessState)->dma);
    p = (CardCommon *) gAccessState;
    p->src += 0x200;
    p->dst += 0x200;
    p->len -= 0x200;
    more = p->len != 0;
    if (!more) {
        void (*fn)(void *);
        void *arg;
        u32 e;
        OS_DisableIrqMask(0x80000);
        OS_ResetRequestIrqMask(0x80000);
        c = (CardCommon *) gAccessState;
        CARDi_CheckPulledOutCore(CARDi_ReadRomIDCore());
        c->arg->result = 0;
        fn = c->callback;
        arg = c->cbArg;
        e = OS_DisableInterrupts();
        c->mFlag &= ~0x4c;
        OS_WakeupThread(&c->queue);
        if (c->mFlag & CF_TASKWAIT) {
            OS_WakeupThreadDirect(&c->thread);
        }
        OS_RestoreInterrupts(e);
        if (fn) {
            fn(arg);
        }
    } else {
        CARDi_SetCardDma();
    }
}

int CARDi_TryReadCardDma(CardRomReq *req) {
    CardCommon *c = (CardCommon *) gAccessState;
    u32 len = c->len;
    int ok = 0;
    int pageAligned = 0;
    int noTcm = 0;
    u32 dst = c->dst;
    u32 mis = dst & 0x1f;
    u32 dmaOk = 0;
    if (mis == 0) {
        dmaOk = c->dma <= 3;
    }
    if (dmaOk) {
        u32 dtcm = (u32) OS_GetDTCMAddress();
        u32 tcm = 1;
        u32 inItcm = (dst + len > 0x1ff8000 && dst < 0x2000000);
        u32 end = dst + len;
        if (inItcm == 0) {
            if (dtcm >= end || dtcm + 0x4000 <= dst) {
                tcm = 0;
            }
        }
        if (tcm == 0) {
            noTcm = 1;
        }
    }
    if (noTcm) {
        if (((c->src | len) & 0x1ff) == 0) {
            pageAligned = 1;
        }
    }
    if (pageAligned && len != 0) {
        ok = 1;
    }
    req->ctrl = (gCardRomHeader->romctrl & ~0x7000000) | 0xa1000000;
    if (ok) {
        u32 e;
        e = OS_DisableInterrupts();
        if (len < c->mFlushThresholdIc) {
            IC_InvalidateRange((void *) dst, len);
        } else {
            IC_InvalidateAll();
        }
        if (len < c->mFlushThresholdDc) {
            if (mis != 0) {
                dst -= mis;
                DC_StoreRange((void *) dst, 0x20);
                DC_StoreRange((void *) (dst + len), 0x20);
                len += 0x20;
            }
            DC_InvalidateRange((void *) dst, len);
            DC_WaitWriteBufferEmpty();
        } else {
            DC_FlushAll();
        }
        OS_SetIrqFunction(0x80000, CARDi_OnReadCard);
        OS_ResetRequestIrqMask(0x80000);
        OS_EnableIrqMask(0x80000);
        OS_RestoreInterrupts(e);
        CARDi_SetCardDma();
    }
    return ok;
}

void CARDi_ReadCard(CardRomReq *req) {
    CardCommon *c = (CardCommon *) gAccessState;
    u32 t;
    for (;;) {
        u32 page = c->src & ~0x1ff;
        u32 *dst;
        u32 st;
        u32 i;
        u32 n;
        if (page != c->src || ((u32) (dst = (u32 *) c->dst) & 3) || c->len < 0x200) {
            req->page = page;
            dst = (u32 *) req->cache;
        }
        CARDi_SetRomOp((page >> 8) | 0xb7000000, page << 24);
        i = 0;
        *(vu32 *) 0x40001a4 = req->ctrl;
        n = 0;
        do {
            st = *(vu32 *) 0x40001a4;
            if (st & 0x800000) {
                u32 w = *(vu32 *) 0x4100010;
                if (n < 0x200) {
                    dst[i] = w;
                    n += 4;
                    i++;
                }
            }
        } while (st & 0x80000000);
        if ((u32) dst == c->dst) {
            t = ((CardCommon *) gAccessState)->src + 0x200;
            ((CardCommon *) gAccessState)->src = t;
            t = ((CardCommon *) gAccessState)->dst + 0x200;
            ((CardCommon *) gAccessState)->dst = t;
            t = ((CardCommon *) gAccessState)->len - 0x200;
            ((CardCommon *) gAccessState)->len = t;
            if (t == 0) {
                break;
            }
        } else {
            if (!CARDi_ReadFromCache(req)) {
                return;
            }
        }
    }
}

u32 CARDi_ReadRomIDCore(void) {
    u32 ctrl;
    CARDi_SetRomOp(0xb8000000, 0);
    ctrl = (gCardRomHeader->romctrl & ~0x7000000) | 0xa7000000;
    *(vu32 *) 0x40001a4 = ctrl & ~0x1fff;
    while (!(*(vu32 *) 0x40001a4 & 0x800000)) {
    }
    return *(vu32 *) 0x4100010;
}

void CARDi_ReadRomSyncCore(CardCommon *unused) {
    CardCommon *c;
    CardRomReq *r = (CardRomReq *) gRomReadState;
    void (*fn)(void *);
    void *arg;
    u32 e;
    if (CARDi_ReadFromCache(r)) {
        r->func(r);
    }
    c = (CardCommon *) gAccessState;
    CARDi_CheckPulledOutCore(CARDi_ReadRomIDCore());
    c->arg->result = 0;
    fn = c->callback;
    arg = c->cbArg;
    e = OS_DisableInterrupts();
    c->mFlag &= ~0x4c;
    OS_WakeupThread(&c->queue);
    if (c->mFlag & CF_TASKWAIT) {
        OS_WakeupThreadDirect(&c->thread);
    }
    OS_RestoreInterrupts(e);
    if (fn) {
        fn(arg);
    }
}

#pragma optimize_for_size on
void CARDi_ReadRom(u32 dma, u32 src, void *dst, u32 len, void (*cb)(void *), void *cbarg, int async) {
    CardRomReq *r = (CardRomReq *) gRomReadState;
    CardCommon *c = (CardCommon *) gAccessState;
    u32 e;
    CARD_CheckEnabled();
    e = OS_DisableInterrupts();
    while (c->mFlag & CF_BUSY) {
        OS_SleepThread(&c->queue);
    }
    c->mFlag |= CF_BUSY;
    c->callback = cb;
    c->cbArg = cbarg;
    OS_RestoreInterrupts(e);
    c->dma = dma;
    c->dst = (u32) dst;
    c->src = src + *(u32 *) gRomBaseOffset;
    c->len = len;
    if (dma <= 3) {
        MI_StopDma(dma);
    }
    if (CARDi_TryReadCardDma(r)) {
        if (async) {
            return;
        }
        CARD_WaitRomAsync();
        return;
    }
    if (async) {
        CARDi_SetTask(CARDi_ReadRomSyncCore);
        return;
    }
    c->curThread = OSi_ThreadInfo.current;
    CARDi_ReadRomSyncCore(c);
}

#pragma optimize_for_size reset

void CARD_Init(void) {
    CardCommon *c = (CardCommon *) gAccessState;
    if (c->mFlag != 0) {
        return;
    }
    c->mFlag = 1;
    c->len = 0;
    c->dst = 0;
    c->src = 0;
    c->dma = -1;
    c->callback = NULL;
    c->cbArg = NULL;
    *(u32 *) gRomBaseOffset = 0;
    CARDi_InitCommon();
    ((CardRomReq *) (gRomBaseOffset + sizeof(gRomBaseOffset)))->func = CARDi_GetRomAccessor();
    CARD_InitPulledOutCallback();
}

int CARD_WaitRomAsync(void) {
    return CARDi_WaitAsync();
}

void *CARDi_GetRomAccessor(void) {
    return CARDi_ReadCard;
}
