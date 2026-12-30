/* CRI ADX player decode/stream-state code */
#include "cri_sj.h"
#include "cri_adx.h"
#include "cri_adx_ctrl2.h"
#include "cri_adx_obj.h"
#include "cri_err.h"
#include "cri_adx_vol.h"
#include "cri_adx_hdr.h"
#include "cri_adx_err.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_buf.h"
#include "cri_fs.h"
#include "cri_stm.h"
#include "cri_stm_c.h"
#include "cri_stm_ctl.h"
#pragma dont_inline on

extern Adx gCriDrv[4];
extern int data_02215dc0;
struct MpObj;
int data_02216848;
int data_02216844;
int data_02216840;
void (*data_0221683c)(Adx *, int, int, int);
int data_0221680c[12];
void (*data_02216808)(struct MpObj *);

extern void *memset(void *, int, int);
extern void func_02043c14(void *);
extern int func_02051530(int);

void func_02043c14(void *p) {
    Adx *o = p;
    int r4, r5;
    CriStm *h = o->h;
    CriVObj *io = o->io;
    short s2, s0;
    CriSpan A, C, B, D;
    int r8, r0, r9, r11;
    if (o->b98 == 0) {
        return;
    }
    s0 = 0;
    s2 = 0;
    func_0203eda4();
    io->vt->get(io, 1, 0x7fffffff, &A);
    io->vt->get(io, 1, 0x7fffffff, &B);
    r11 = 0;
    r9 = 0;
    if (func_020416f4(h) == 0 && func_0203f69c(A.ptr, A.len, &s2) != 0) {
        func_0204355c(o, r11);
        io->vt->put(io, 1, &B);
        io->vt->put(io, 1, &A);
        func_0203edb0();
        return;
    }
    r9 += s2;
    if (func_020416f4(h) == 1) {
        r8 = FindFourBytes(A.ptr + r9, A.len - r9, &s2);
        if (r8 == 0) {
            r0 = -1;
        } else {
            r0 = FindFourBytes(B.ptr, B.len, &s0);
        }
    } else {
        r8 = FindHalfword0x80(A.ptr + r9, A.len - r9, &s2);
        if (r8 == 0) {
            r0 = -1;
        } else {
            r0 = FindHalfword0x80(B.ptr, B.len, &s0);
        }
    }
    r5 = s2;
    r4 = s0;
    if (r8 != 0 && r0 != 0) {
        io->vt->put(io, 1, &B);
        io->vt->put(io, 1, &A);
        func_0204355c(o, 0);
        func_0203edb0();
        return;
    }
    if (r8 == 0) {
        io->vt->put(io, 1, &B);
        r9 += r5;
        CriSplitSpan(&A, r9, &A, &C);
        io->vt->commit(io, 0, &A);
        io->vt->put(io, 1, &C);
    } else {
        io->vt->commit(io, 0, &A);
        r11 += r4;
        CriSplitSpan(&B, r11, &B, &D);
        io->vt->commit(io, 0, &B);
        io->vt->put(io, 1, &D);
    }
    func_0203edb0();
    o->ia4 += func_020416b8(h);
    CriStmStop(h);
    CriStmStart(h);
    CriStmAdvance(h);
    if (CriStmGetState(h) != 2) {
        func_0204355c(o, 0);
        return;
    }
    func_02040964(h, o->i48);
    CriStmSetEnd(h, func_02041744(h));
    func_020416ec(h, 0);
    func_020416e4(h, 0);
}

void AdxAdvanceState1(Adx *o) {
    CriStm *h = o->h;
    int a, b, n, r5, r6, t, q, p;
    char buf[32];
    int st;
    a = 0;
    b = 0;
    if ((unsigned char) o->mode <= 1 && o->ba8 == 1) {
        if (StmGetState(o->stm) == 2) {
            return;
        }
        if (o->io10 != 0) {
            o->io10->vt->reset(o->io10);
        }
        AdxStartFile(o, o->ib0, o->ib4, o->ib8, o->ibc);
        o->ba8 = 0;
    }
    st = CriStmGetState(h);
    if (st == 2) {
        n = func_02041714(h);
        if (n > o->nch) {
            func_020402f0(n, o->nch, buf, 16);
            SendErrConcat("E9081001 adxt_stat_decinfo: can't play this number of channels", buf);
            AdxStop(o);
            return;
        }
        r6 = func_02041704(h);
        r5 = func_02041754(h);
        if (func_020416f4(h) == 10) {
            o->i48 = r6 / o->i38;
            r6 = func_02041734(h);
        } else {
            if (r5 > 0) {
                o->i48 = (r6 / o->i38) * 3;
            } else {
                o->i48 = (int) (r6 / o->i38) * 3 / 2;
            }
            r6 = func_02041734(h) * 2;
        }
        o->i48 = r6 * ((o->i48 + r6) / r6);
        func_02040964(h, o->i48);
        if (r5 > 0) {
            if (o->mode == 2) {
                o->i50 = 0;
            } else {
                int x = func_020417a0(h);
                o->i50 = 2048 - x % 2048;
                o->i50 %= 2048;
                n = (x + 0x7ff) / 2048;
                o->i8c = n;
                StmSetReadEnd(o->stm, n);
                StmSetReadEndCallback(o->stm, func_02043b44, o);
            }
            func_02041790(h);
            o->i90 = func_02041764(h);
            CriStmSetEnd(h, o->i90);
            func_020416ec(h, 0);
            func_020416e4(h, 0);
            CriStmSetEndCallback(h, func_0204395c, o);
        } else {
            if (o->stm != 0) {
                StmSetReadEnd(o->stm, 0x7fffffff);
            }
            CriStmSetEnd(h, func_02041744(h));
            func_020416ec(h, 0);
            func_020416e4(h, 0);
            CriStmSetEndCallback(h, func_02043c14, o);
        }
        p = func_02041704(h);
        q = func_02041714(h);
        t = func_02041744(h);
        func_0204798c(o->ic, func_02041724(h));
        func_02047968(o->ic, p);
        func_0204795c(o->ic, q);
        func_020479bc(o->ic, t);
        func_02043188(o, o->s40);
        func_02043528(o, &a, &b);
        if (a != 0 || b != 0) {
            func_020434fc(o, a, b);
        }
        func_02043bd0(o);
        if (o->p74 != 0) {
            func_02051500(o->p74, p);
        }
        if (func_020416f4(h) == 2) {
            func_020479c0(o->ic, func_02041848(h));
        }
        func_02047914(o->ic, 1);
        if (data_0221683c != 0) {
            data_0221683c(o, p, q, t);
        }
        o->state = 2;
    } else if (st == 4) {
        o->state = 6;
    }
}

void AdxAdvanceState2(Adx *o) {
    Ch *ic;
    int r5, r6;
    CriStm *h;
    int lim, n, i, sz;
    CriSpan out;
    ic = o->ic;
    h = o->h;
    r5 = func_0204792c(ic);
    r6 = func_02047938(ic);
    lim = o->i48;
    if (lim >= 0x800) {
        lim = 0x800;
    }
    if (r5 >= lim || r6 <= func_02041734(h) || CriStmGetState(o->h) == 3) {
        if (o->b70 == 0) {
            if (o->b72 == 0) {
                func_02047920(ic, 1);
                o->i9c = 0;
                o->ia0 = data_02215dc0;
            }
            o->state = 3;
        }
        o->b71 = 1;
    }
    if (CriStmGetState(o->h) != 3) {
        return;
    }
    n = func_02042fdc(o);
    sz = o->i48 * n * 2;
    for (i = 0; i < n; i++) {
        CriVObj *ch = o->ch[i];
        ch->vt->get(ch, 0, sz, &out);
        memset((void *) out.ptr, 0, out.len);
        ch->vt->commit(ch, 1, &out);
    }
}

void AdxAdvanceState3(Adx *o) {
    int i, n, v;
    if (o->b6c == 0 && o->ic0 != 0) {
        if (func_020416b0(o->h) >= o->ic0) {
            CriStmSetEnd(o->h, -1);
        }
    }
    if (CriStmGetState(o->h) != 3) {
        return;
    }
    n = func_02041714(o->h);
    data_02216848 = n;
    func_02047998(o->ic);
    for (i = 0; i < n; i++) {
        v = o->ch[i]->vt->size(o->ch[i], 1);
        data_02216844 = v;
        if (v >= 0x40) {
            break;
        }
    }
    if (i != n) {
        return;
    }
    func_02047914(o->ic, 0);
    o->state = 4;
}

void AdxAdvanceState4(Adx *o) {
    data_02216840 = func_0204792c(o->ic);
    if (func_02047944(o->ic) != 2) {
        o->state = 5;
    }
}

void func_02044548(Adx *o) {}

void func_0204454c(Adx *o) {
    if (o->stm != 0 && StmGetState(o->stm) == 4) {
        *(short *) ((char *) o + 0x60) = -1;
        o->state = 6;
    }
    if (o->p94 == 0) {
        return;
    }
    if (func_02051530(o->p94) != 3) {
        return;
    }
    *(short *) ((char *) o + 0x60) = -1;
    o->state = 6;
}

void func_020445a8(Adx *o) {
    if (o->stm == 0) {
        return;
    }
    if (AdxGetState(o) == 0) {
        return;
    }
    switch (o->mode) {
        case 0:
        case 1:
            if (StmGetState(o->stm) == 3) {
                func_02040978(o->h);
            }
            break;
        case 2:
            func_02040978(o->h);
            break;
        case 3:
        case 4:
            break;
    }
}

