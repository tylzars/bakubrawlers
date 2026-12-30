/* CRI audio: sound player object (0xa2c bytes) */
#include "cri_snd_tbl.h"
#include "cri_snd_play.h"
#include "cri_ahx_bitrd.h"
#include "cri_mpa_synth.h"
#include "cri_mpa_l2.h"
#include "cri_types.h"

extern SndGlob data_02218d0c;

extern void *memset(void *, int, int);

u8 data_02218d24[508];
u8 data_02218d20[4];
extern int CriHdrParse(u8 *, int, int *, SndHdr *);

CriSndPlayer *SndPlayerCreate(CriSndPlayer *p, u32 size) {
    u8 *a = (u8 *) (((u32) p + 7) & ~7);
    u8 *e;
    memset(a, 0, 0xa2c);
    e = a + 0x22c;
    e = e + 0x800;
    e = (u8 *) (((u32) e + 7) & ~7);
    if ((u32) (e + 0x81c) < size) {
        return 0;
    }
    p->h = func_0204d8fc(e, 0x81c);
    if (p->h == 0) {
        return 0;
    }
    p->buf0 = (u8 *) (((u32) p + 0x23) & ~0x1f);
    p->info.b[0] = 0;
    p->info.b[1] = 0;
    p->info.b[2] = 0;
    p->info.b[3] = 0;
    p->info.b[4] = 0;
    p->info.b[5] = 0;
    p->info.b[6] = 0;
    p->info.b[7] = 0;
    p->i1a4 = data_02218d0c.i0c;
    p->b1ab = 0x10;
    p->b1a8 = 1;
    return p;
}

void SndPlayerRelease(CriSndPlayer *p) {
    MpSyn *h = p->h;
    if (h != 0) {
        p->h = 0;
        func_0204d944(h);
    }
    memset(p, 0, 0xa2c);
}

void SndPlayerReset(CriSndPlayer *p) {
    MpSyn *h = p->h;
    memset(&p->a1b8, 0, 0x30);
    memset(&p->info, 0, 0x3c);
    memset(p->a224, 0, 0x100);
    memset(p->a324, 0, 0x100);
    memset(p->a424, 0, 0x300);
    memset(p->buf0, 0, 0x180);
    memset(p->a724, 0, 0x300);
    p->b1a9 = 0;
    p->i1ac = 0;
    if (p->h == 0) {
        return;
    }
    {
        MpSyn *t = p->h;
        p->h = 0;
        func_0204d944(t);
    }
    p->h = func_0204d8fc(h, 0x81c);
}

void SndPlayerResetAndSetSrc(CriSndPlayer *p, int src) {
    SndPlayerReset(p);
    p->src = src;
}

/* the tail copy is the __memcpy intrinsic: a struct copy swaps the source and destination registers */
void SndPlayerReadHdr(CriSndPlayer *p) {
    u8 *end;
    SndInfo *info = &p->info;
    u8 *q;
    CriBits *h = p->src;
    if (h == 0) {
        return;
    }
    {
        SndHdr hdr = {0};
        int len = 0;
        q = data_02218d20;
        end = data_02218d24;
        while (q != end) {
            *q = CriBitsRead(h, 8);
            q++;
        }
        CriHdrParse(data_02218d20, 4, &len, 0);
        end += len;
        while (q != end) {
            *q = CriBitsRead(h, 8);
            q++;
        }
        if (CriHdrParse(data_02218d20, 0x200, &len, &hdr) < 0) {
            return;
        }
        info->i04 = hdr.b3;
        info->i08 = hdr.i4;
        info->i0c = hdr.i8;
        info->p1c = hdr.p24;
        info->p20 = hdr.p28;
        info->p24 = hdr.p2c;
        info->p28 = hdr.p30;
        info->p2c = hdr.p34;
        info->p30 = hdr.p38;
        info->flag = 1;
        if (hdr.b3d >= 0x10) {
            info->w34 = 0;
            func_0204acac((s16 *) &info->w36, (s16 *) &info->w38, (s16 *) &info->w3a);
            return;
        }
        if (hdr.b3d >= 8) {
            __memcpy(&info->tail, &p->tail, 8);
            return;
        }
        info->tail.b[0] = 0;
        info->tail.b[1] = 0;
        info->tail.b[2] = 0;
        info->tail.b[3] = 0;
        info->tail.b[4] = 0;
        info->tail.b[5] = 0;
        info->tail.b[6] = 0;
        info->tail.b[7] = 0;
    }
}

int func_0204b150(CriSndPlayer *p) {
    if (p->src == 0) {
        return -1;
    }
    {
        int r = func_0204e7a0(p->src);
        if (r == -1) {
            return -1;
        }
        if (r != 1) {
            return 1;
        }
    }
    if (CriBitsCanRead(p->src, 0x14) == 0) {
        return -1;
    }
    if (func_0204b344(p->src, &p->a1b8) < 0) {
        return -1;
    }
    func_0204b44c(&p->a1b8, &p->info);
    func_0204b4f8(p->src, &p->info, p->a224);
    func_0204b5f4(p->src, &p->info, p->a224, p->a324, p->a424);
    p->b1a9 = 1;
    p->i1ac = 0;
    return 0;
}

int func_0204b224(CriSndPlayer *p) {
    return p->i1ac == 12;
}

int func_0204b238(CriSndPlayer *p, u8 *dst) {
    int i, off;
    if (p->i1ac == 12) {
        return 0;
    }
    func_0204b880(p->src, &p->info, p->a224, p->a424, p->i1ac >> 2, p->buf0, p->i1a4);
    for (i = 0, off = 0; i < 3; i++) {
        func_0204d78c(p->h, p->buf0 + off, 0, dst);
        dst += 0x40;
        off += 0x40;
    }
    p->i1ac++;
    return 0x60;
}

int func_0204b2dc(CriSndPlayer *p) {
    return p->b1ab;
}

int func_0204b30c(CriSndPlayer *p);
int func_0204b2e8(CriSndPlayer *p) {
    return func_0204b30c(p);
}

int func_0204b2f4(CriSndPlayer *p) {
    if (p->b1a9 == 0) {
        return 0;
    }
    return p->info.i0c;
}

int func_0204b30c(CriSndPlayer *p) {
    return 0x60;
}
