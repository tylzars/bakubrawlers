/* CRI ADX player control */
#include "cri_sj.h"
#include "cri_adx.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_vol.h"
#include "cri_ring2.h"
#include "cri_misc_tail.h"
#include "cri_stm_c.h"
#include "cri_adx_err.h"
#include "cri_stm.h"
#include "cri_stm_ctl.h"
#include "cri_adx_obj.h"
#include "cri_adx_buf.h"
#include "cri_fs.h"
#include "cri_slot.h"
#pragma dont_inline on

extern Adx gCriDrv[4];
extern int data_0221683c_unused;

extern void func_02043554(Adx *, int, int);
extern void func_02043558(Adx *, int *, int *);
extern void func_020435c8(Adx *, int, int);
extern void AdxRequestStartFileRangeInner(Adx *, const char *, int, int);
extern void AdxStartBufInner(Adx *, char *, int);
extern void AdxStartHdrEntryInner(Adx *, Hdr *, int);
extern void AdxRequestStartFileInner(Adx *, const char *);
extern void func_0204349c(Adx *, int);
extern int func_020434d0(Adx *);
extern void func_02043290(void);
extern void func_0204339c(Adx *, int);
extern void func_02043268(int);
extern void func_020439e0(void *);

extern Glob data_022167d8;
int AdxGetVolumeInner(Adx *p) {
    if (p != 0) {
        return p->s40;
    }
    SendErr("E02080824 adxt_GetOutVol: parameter error");
    return 0;
}

void func_02043244(Adx *p, int v) {
    p->ba9 = v;
}

void func_0204324c(int v) {
    func_0203edbc();
    func_02043268(v);
    func_0203edc0();
}

void func_02043268(int v) {
    data_022167d8.i28 = v;
    data_022167d8.i2c = v;
}

void func_0204327c(void) {
    func_0203edbc();
    func_02043290();
    func_0203edc0();
}

void func_02043290(void) {
    int i;
    Adx *p;
    func_0203eda4();
    if (data_022167d8.st != 0) {
        func_0203edb0();
        return;
    }
    data_022167d8.st = 1;
    func_0203edb0();
    if (data_022167d8.f18 != 0) {
        data_022167d8.f18(data_022167d8.a14);
    }
    CriStmAdvanceAll();
    data_022167d8.st = 2;
    p = gCriDrv;
    for (i = 0; i < 4; i++) {
        if (p->used == 1) {
            AdxAdvance(p);
        }
        p++;
    }
    data_022167d8.st = 3;
    if (data_022167d8.f8 != 0) {
        data_022167d8.f8(data_022167d8.a4);
    }
    func_02047950();
    if (data_022167d8.f0 != 0) {
        data_022167d8.f0(data_022167d8.a1c);
    }
    data_022167d8.st = 0;
    if (data_022167d8.f10 != 0) {
        data_022167d8.f10(data_022167d8.ac);
    }
}

void func_02043378(Adx *p, int v) {
    func_0203edbc();
    func_0204339c(p, v);
    func_0203edc0();
}

void func_0204339c(Adx *o, int flag) {
    int a, r5, r4, r8;
    if (o == 0) {
        SendErr("E02080828 adxt_SetLpFlg: parameter error");
        return;
    }
    if (o->io == 0) {
        a = 0;
    } else {
        a = o->io->vt->size(o->io, 1);
    }
    if (o->mode != 4 && o->b6c == 1 && flag == 0) {
        r5 = a + func_020416b0(o->h);
        r4 = (func_02041774(o->h) + 0x7ff) / 2048;
        r8 = ((func_020417a0(o->h) + 0x7ff) / 2048) * 2048 - r4 * 2048;
        if (r8 <= 0) {
            o->ic0 = 0;
        } else {
            o->ic0 = r8 * ((r5 - r4 * 2048) / r8) + r4 * 2048;
        }
    }
    o->b6c = flag;
}

void func_02043478(Adx *p, int v) {
    func_0203edbc();
    func_0204349c(p, v);
    func_0203edc0();
}

void func_0204349c(Adx *p, int v) {
    func_020479b0(p->ic, v);
}

int func_020434ac(Adx *p) {
    int r;
    func_0203edbc();
    r = func_020434d0(p);
    func_0203edc0();
    return r;
}

int func_020434d0(Adx *p) {
    if (p == 0) {
        SendErr("E02080847 adxt_GetStatPause: parameter error");
        return 0;
    }
    return func_020479a4(p->ic);
}

void func_020434fc(Adx *p, int a, int b) {
    func_0203edbc();
    func_02043554(p, a, b);
    func_0203edc0();
}

void func_02043528(Adx *p, int *a, int *b) {
    func_0203edbc();
    func_02043558(p, a, b);
    func_0203edc0();
}

void func_02043554(Adx *p, int a, int b) {}
void func_02043558(Adx *p, int *a, int *b) {}

void func_0204355c(Adx *p, int v) {
    func_0203edbc();
    func_02043580(p, v);
    func_0203edc0();
}

void func_02043580(Adx *p, int v) {
    p->b98 = v;
    if (p->h == 0) {
        return;
    }
    func_020416c8(p->h, v);
}

void func_0204359c(Adx *p, int a, int b) {
    func_0203edbc();
    func_020435c8(p, a, b);
    func_0203edc0();
}

void func_020435c8(Adx *o, int a, int b) {
    char buf[16];
    int sc, s10, s8;
    if (o == 0) {
        SendErr("E02080811 adxt_StartAfs: parameter error");
        return;
    }
    AdxStop(o);
    if (func_02051514(a, b, o->iac, &s8, &sc, &s10) != 0) {
        return;
    }
    if (o->stm == 0) {
        func_020402f0(a, b, buf, 16);
        SendErrConcat("E8101202 adxt_StartAfs: can't open ", buf);
        *(short *) ((char *) o + 0x60) = -1;
        o->state = 6;
        return;
    }
    o->ib0 = o->iac;
    o->ib4 = s8;
    o->ib8 = sc;
    o->ibc = s10;
    o->state = 1;
    o->ba8 = 1;
    o->mode = 1;
    func_0204355c(o, 0);
}

void AdxRequestStartFileRange(Adx *p, const char *a, int b, int c) {
    func_0203edbc();
    AdxRequestStartFileRangeInner(p, a, b, c);
    func_0203edc0();
}

void AdxRequestStartFileRangeInner(Adx *o, const char *a, int b, int c) {
    if (o == 0 || a == 0) {
        SendErr("E02080807 adxt_StartFnameRange: parameter error");
        return;
    }
    AdxStop(o);
    CriCopyString(o->iac, 0x100, a);
    o->ib0 = o->iac;
    o->ib4 = 0;
    o->ib8 = b;
    o->ibc = c;
    o->state = 1;
    o->ba8 = 1;
    o->mode = 0;
    func_0204355c(o, 0);
}

void AdxRequestStartFile(Adx *p, const char *a) {
    func_0203edbc();
    AdxRequestStartFileInner(p, a);
    func_0203edc0();
}

void AdxRequestStartFileInner(Adx *p, const char *a) {
    AdxRequestStartFileRangeInner(p, a, 0, 0xfffff);
}

void AdxStartBuf(Adx *p, char *a, int b) {
    func_0203edbc();
    AdxStartBufInner(p, a, b);
    func_0203edc0();
}

void AdxStartBufInner(Adx *o, char *a, int b) {
    CriVObj *r;
    if (o == 0 || a == 0 || b < 0) {
        SendErr("E02080809 adxt_StartMem2: parameter error");
        return;
    }
    AdxStop(o);
    func_0203eda4();
    r = CriBufAlloc(a, b);
    if (r == 0) {
        func_0203edb0();
        SendErr("E8101207: can't create sj (adxt_StartMem)");
        return;
    }
    o->mode = 2;
    AdxStart(o, r);
    func_0204355c(o, 0);
    func_0203edb0();
}

void AdxStartHdrEntry(Adx *p, Hdr *a, int b) {
    func_0203edbc();
    AdxStartHdrEntryInner(p, a, b);
    func_0203edc0();
}

#define BSWAP(x) ((((x) >> 24) & 0xff) | (((x) >> 8) & 0xff00) | (((x) << 8) & 0xff0000) | ((x) << 24))

void AdxStartHdrEntryInner(Adx *o, Hdr *h, int idx) {
    CriVObj *r;
    int off;
    if (o == 0 || h == 0 || idx < 0) {
        SendErr("E02080810 adxt_StartMemIdx: parameter error");
        return;
    }
    AdxStop(o);
    if (idx >= BSWAP(h->w4)) {
        return;
    }
    if (idx < 0) {
        return;
    }
    func_0203eda4();
    off = h->e[idx].a;
    r = CriBufAlloc((char *) h + BSWAP(off), 0x40000000);
    if (r == 0) {
        func_0203edb0();
        SendErr("E8101207: can't create sj (adxt_StartMemIdx)");
        return;
    }
    o->mode = 2;
    AdxStart(o, r);
    func_0204355c(o, 0);
    func_0203edb0();
}

void func_0204395c(void *p) {
    Adx *o = p;
    CriStm *h = o->h;
    int a = func_02041764(h);
    int b = func_02041774(h);
    int c = func_02041790(h);
    int d;
    func_02041850(h);
    func_020416e4(h, 0);
    d = c - a;
    o->i90 = d;
    CriStmSetEnd(h, d);
    func_020416ec(h, b);
    func_020416c0(h, a);
    CriStmSetEndCallback(h, func_020439e0, o);
}

void func_020439e0(void *p) {
    Adx *o = p;
    CriSpan out;
    CriStm *h = o->h;
    CriVObj *io = o->io;
    int a = func_02041764(h);
    int b = func_02041774(h);
    int c = func_02041790(h);
    if ((unsigned char) (signed char) (o->mode - 2) <= 1 && o->b6c == 0) {
        CriStmSetEnd(o->h, -1);
        return;
    }
    io->vt->get(io, 1, o->i50, &out);
    if (out.len < o->i50) {
        SendErr("E8101201 adxt_trap_entry: not enough data");
    }
    io->vt->commit(io, 0, &out);
    func_020416e4(h, 0);
    CriStmSetEnd(h, o->i90 = c - a);
    func_020416ec(h, b);
    func_020416c0(h, a);
    if (o->mode == 2) {
        io->vt->reset(io);
        io->vt->get(io, 1, b, &out);
        io->vt->commit(io, 0, &out);
    }
    func_02041860(h);
    o->i4c++;
}

void func_02043b44(void *p) {
    Adx *o = p;
    CriStm *h = o->h;
    Stm *io8 = o->stm;
    int r;
    if (io8 == 0 || h == 0) {
        return;
    }
    r = func_02041774(h);
    if (o->mode == 4) {
        StmSetReadEnd(o->stm, 0x7fffffff);
        return;
    }
    if (o->b6c == 0) {
        if (func_020416b0(o->h) >= o->ic0) {
            CriStmSetEnd(o->h, -1);
        }
        StmSetReadEnd(o->stm, 0x7fffffff);
        return;
    }
    StmSetPos(io8, r / 2048);
}

void func_02043bd0(Adx *o) {
    if (func_02041714(o->h) == 1) {
        func_0204303c(o, 0, o->s42[0]);
    } else {
        func_0204303c(o, 0, o->s42[0]);
        func_0204303c(o, 1, o->s42[1]);
    }
}

Glob data_022167d8;
