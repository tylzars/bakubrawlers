#include <nitro/private/card_dev.h>

// 32 bytes whose first word is the offset added to every ROM read address; the request follows them.
u8 data_020c0480[0x20];
// Bytes of the ROM page request, 32-byte aligned (its address stays in a register across calls).
u8 data_020c04a0[sizeof(CardRomReq)] __attribute__((aligned(32)));
CardCfg *data_020a506c = (CardCfg *) 0x027ffe00;

int CopyFromPageCache(CardRomReq *r) {
    CardCommon *c = (CardCommon *) data_020bfe60;
    u32 page = *(vu32 *) &c->src & ~0x1ff;
    if (page == r->page) {
        u32 off = c->src - page;
        u32 n = 0x200 - off;
        if (n > c->len) {
            n = c->len;
        }
        MI_CpuCopy8(r->cache + off, (void *) c->dst, n);
        c->src += n;
        c->dst += n;
        c->len -= n;
    }
    return c->len != 0;
}

void func_0200eedc(u32 a, u32 b) {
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

void func_0200ef3c(void) {
    CardCommon *c = (CardCommon *) data_020bfe60;
    CardRomReq *r = (CardRomReq *) data_020c04a0;
    func_02007cd8(c->dma, 0x4100010, c->dst, 0x200);
    func_0200eedc((c->src >> 8) | 0xb7000000, c->src << 24);
    *(vu32 *) 0x40001a4 = r->ctrl;
}

void func_0200ef90(void) {
    CardCommon *c;
    CardCommon *p;
    u32 more;
    MI_StopDma(((CardCommon *) data_020bfe60)->dma);
    p = (CardCommon *) data_020bfe60;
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
        c = (CardCommon *) data_020bfe60;
        func_0200f838(func_0200f2dc());
        c->arg->result = 0;
        fn = c->callback;
        arg = c->cbArg;
        e = OS_DisableInterrupts();
        c->f114 &= ~0x4c;
        OS_WakeupThread(&c->queue);
        if (c->f114 & CF_TASKWAIT) {
            OS_WakeupThreadDirect(&c->thread);
        }
        OS_RestoreInterrupts(e);
        if (fn) {
            fn(arg);
        }
    } else {
        func_0200ef3c();
    }
}

int func_0200f060(CardRomReq *r) {
    CardCommon *c = (CardCommon *) data_020bfe60;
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
        u32 dtcm = (u32) func_0200682c();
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
    r->ctrl = (data_020a506c->romctrl & ~0x7000000) | 0xa1000000;
    if (ok) {
        u32 e;
        e = OS_DisableInterrupts();
        if (len < c->f118) {
            IC_InvalidateRange((void *) dst, len);
        } else {
            IC_InvalidateAll();
        }
        if (len < c->f11c) {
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
        OS_SetIrqFunction(0x80000, func_0200ef90);
        OS_ResetRequestIrqMask(0x80000);
        OS_EnableIrqMask(0x80000);
        OS_RestoreInterrupts(e);
        func_0200ef3c();
    }
    return ok;
}

void func_0200f1ec(CardRomReq *r) {
    CardCommon *c = (CardCommon *) data_020bfe60;
    u32 t;
    for (;;) {
        u32 page = c->src & ~0x1ff;
        u32 *dst;
        u32 st;
        u32 i;
        u32 n;
        if (page != c->src || ((u32) (dst = (u32 *) c->dst) & 3) || c->len < 0x200) {
            r->page = page;
            dst = (u32 *) r->cache;
        }
        func_0200eedc((page >> 8) | 0xb7000000, page << 24);
        i = 0;
        *(vu32 *) 0x40001a4 = r->ctrl;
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
            t = ((CardCommon *) data_020bfe60)->src + 0x200;
            ((CardCommon *) data_020bfe60)->src = t;
            t = ((CardCommon *) data_020bfe60)->dst + 0x200;
            ((CardCommon *) data_020bfe60)->dst = t;
            t = ((CardCommon *) data_020bfe60)->len - 0x200;
            ((CardCommon *) data_020bfe60)->len = t;
            if (t == 0) {
                break;
            }
        } else {
            if (!CopyFromPageCache(r)) {
                return;
            }
        }
    }
}

u32 func_0200f2dc(void) {
    u32 ctrl;
    func_0200eedc(0xb8000000, 0);
    ctrl = (data_020a506c->romctrl & ~0x7000000) | 0xa7000000;
    *(vu32 *) 0x40001a4 = ctrl & ~0x1fff;
    while (!(*(vu32 *) 0x40001a4 & 0x800000)) {
    }
    return *(vu32 *) 0x4100010;
}

void func_0200f338(CardCommon *unused) {
    CardCommon *c;
    CardRomReq *r = (CardRomReq *) data_020c04a0;
    void (*fn)(void *);
    void *arg;
    u32 e;
    if (CopyFromPageCache(r)) {
        r->func(r);
    }
    c = (CardCommon *) data_020bfe60;
    func_0200f838(func_0200f2dc());
    c->arg->result = 0;
    fn = c->callback;
    arg = c->cbArg;
    e = OS_DisableInterrupts();
    c->f114 &= ~0x4c;
    OS_WakeupThread(&c->queue);
    if (c->f114 & CF_TASKWAIT) {
        OS_WakeupThreadDirect(&c->thread);
    }
    OS_RestoreInterrupts(e);
    if (fn) {
        fn(arg);
    }
}

#pragma optimize_for_size on
void ReadCardRom(u32 dma, u32 src, void *dst, u32 len, void (*cb)(void *), void *cbarg, int async) {
    CardRomReq *r = (CardRomReq *) data_020c04a0;
    CardCommon *c = (CardCommon *) data_020bfe60;
    u32 e;
    func_0200e57c();
    e = OS_DisableInterrupts();
    while (c->f114 & CF_BUSY) {
        OS_SleepThread(&c->queue);
    }
    c->f114 |= CF_BUSY;
    c->callback = cb;
    c->cbArg = cbarg;
    OS_RestoreInterrupts(e);
    c->dma = dma;
    c->dst = (u32) dst;
    c->src = src + *(u32 *) data_020c0480;
    c->len = len;
    if (dma <= 3) {
        MI_StopDma(dma);
    }
    if (func_0200f060(r)) {
        if (async) {
            return;
        }
        func_0200f52c();
        return;
    }
    if (async) {
        StartCardTask(func_0200f338);
        return;
    }
    c->curThread = OSi_ThreadInfo.current;
    func_0200f338(c);
}

#pragma optimize_for_size reset

void InitCard(void) {
    CardCommon *c = (CardCommon *) data_020bfe60;
    if (c->f114 != 0) {
        return;
    }
    c->f114 = 1;
    c->len = 0;
    c->dst = 0;
    c->src = 0;
    c->dma = -1;
    c->callback = NULL;
    c->cbArg = NULL;
    *(u32 *) data_020c0480 = 0;
    InitCardCommon();
    ((CardRomReq *) (data_020c0480 + sizeof(data_020c0480)))->func = func_0200f538();
    InitCardPullout();
}

int func_0200f52c(void) {
    return WaitCardNotBusy();
}

void *func_0200f538(void) {
    return func_0200f1ec;
}
