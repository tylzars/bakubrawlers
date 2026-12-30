/* CRI ADX player object create/destroy/accessors */
#include "cri_adx.h"
#include "cri_adx_obj.h"
#include "cri_stm_c.h"
#include "cri_adx_err.h"
#include "cri_stm.h"
#include "cri_misc_tail.h"
#include "cri_stm_ctl.h"
#include "cri_adx_buf.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_vol.h"
#include "cri_fs.h"
#include "cri_ring.h"
typedef struct AdxGlob {
    int pad[10];
    int i28;
    int i2c;
    void (*fn30)(void *);
} AdxGlob;

extern AdxGlob data_022167d8;
extern Adx gCriDrv[4];
extern int gCriSys, data_02215dc0;
extern int data_020acbf0[2];

int data_020acbf0[2] = {25, 1};

extern void *memset(void *, int, int);
extern void *func_02051524(void *);
extern void func_02043580(Adx *);
extern void func_02043378(Adx *);
extern Adx *AdxAllocInner(int, int, int);
extern void AdxDeallocInner(Adx *);
extern void func_02042b04(Adx *);
extern void AdxStopInner(Adx *);
extern void AdxDeallocAllInner(void);
extern void func_02042e94(Adx *);
extern Adx *AdxAllocNch1Inner(int, int);
extern int AdxGetStateInner(Adx *);
extern int func_02043000(Adx *);
extern void func_02043068(Adx *, int, int);
extern void func_020431ac(Adx *, int);

Adx *AdxAlloc(int a, int b, int c) {
    Adx *r;
    func_0203edbc();
    r = AdxAllocInner(a, b, c);
    func_0203edc0();
    return r;
}

Adx *AdxAllocInner(int nch, int buf, int size) {
    Adx *o;
    int rem, base;
    int i, k;
    base = (buf + 0x3f) & ~0x3f;
    rem = size - (base - buf);
    if (nch < 0 || buf == 0 || size < 0) {
        SendErr("E02080804 adxt_Create: parameter error");
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (gCriDrv[i].used == 0) {
            break;
        }
    }
    if (i == 4) {
        SendErr("E03100801 adxt_Create: Too many handles.");
        return 0;
    }
    o = &gCriDrv[i];
    memset(o, 0, 0xc4);
    o->nch = nch;
    k = nch * 0x1460;
    o->i20 = base + k * 2;
    o->i24 = ((rem - k * 2 - 0x124) / 2048) << 11;
    if (o->i24 < 0) {
        SendErr("E06022201 adxt_Create: Work size is too short.");
        return 0;
    }
    o->i28 = 0x24;
    o->iac = o->i20 + (o->i24 + o->i28);
    o->i2c = base;
    o->i30 = 0x800;
    o->i34 = 0x860;
    o->io = 0;
    o->io10 = CriRingAlloc(o->i20, o->i24, o->i28);
    if (o->io10 == 0) {
        AdxDeallocInner(o);
        return 0;
    }
    o->stm = StmAlloc(o->io10, 0);
    if (o->stm == 0) {
        AdxDeallocInner(o);
        return 0;
    }
    i = 0;
    if (nch > 0) {
        do {
            o->ch[i] = CriRingAlloc(o->i2c + o->i34 * i * 2, o->i30 * 2, (o->i34 - o->i30) * 2);
            if (o->ch[i] == 0) {
                AdxDeallocInner(o);
                return 0;
            }
            i++;
        } while (i < nch);
    }
    o->h = CriStmAlloc(o->io10, nch, o->ch);
    if (o->h == 0) {
        AdxDeallocInner(o);
        return 0;
    }
    o->ic = func_020478f0(o->ch, nch, nch * 0x10c0 + base);
    if (o->ic == 0) {
        AdxDeallocInner(o);
        return 0;
    }
    o->p94 = func_02051524(o->io10);
    if (o->p94 == 0) {
        AdxDeallocInner(o);
        return 0;
    }
    func_02051534(o->p94, o->stm);
    func_0203eda4();
    o->i38 = data_022167d8.i28;
    o->s3c = o->i24 / 2048;
    o->s3e = 0.85f * (float) o->s3c;
    o->s40 = 0;
    for (i = 0; i < nch; i++) {
        o->s42[i] = -128;
    }
    o->s46 = 0;
    o->b6c = 1;
    o->i54 = 0;
    o->i58 = 0;
    o->i5c = 0;
    o->s60 = 0;
    o->i64 = 0;
    o->s68 = 0;
    o->s6a = 0;
    o->b6d = 1;
    o->b72 = 0;
    o->i88 = 0;
    func_02043580(o);
    func_02043244(o, 1);
    o->used = 1;
    func_0203edb0();
    return o;
}

Adx *AdxAllocNch1(int a, int b) {
    Adx *r;
    func_0203edbc();
    r = AdxAllocNch1Inner(a, b);
    func_0203edc0();
    return r;
}

Adx *AdxAllocNch1Inner(int a, int b) {
    Adx *r = AdxAllocInner(1, a, b);
    if (r == 0) {
        return 0;
    }
    return r;
}

void func_02042b04(Adx *o) {
    if (data_022167d8.fn30) {
        data_022167d8.fn30(o);
    }
}

void AdxDealloc(Adx *o) {
    func_0203edbc();
    AdxDeallocInner(o);
    func_0203edc0();
}

void AdxDeallocInner(Adx *o) {
    CriVObj *p;
    void *q;
    int i;
    if (o == 0) {
        SendErr("E02080805 adxt_Destroy: parameter error");
        return;
    }
    func_02042b04(o);
    if (o->used == 1) {
        AdxStopInner(o);
    }
    if (o->ic) {
        q = o->ic;
        o->ic = 0;
        func_020478fc(q);
    }
    if (o->h) {
        q = o->h;
        o->h = 0;
        CriStmDealloc(q);
    }
    q = o->stm;
    if (q) {
        o->stm = 0;
        StmSetReadEndCallback(q, 0, 0);
        StmDealloc(q);
    }
    if (o->p94) {
        q = o->p94;
        o->p94 = 0;
        func_02051528(q);
    }
    func_0203eda4();
    p = o->io10;
    if (p) {
        o->io10 = 0;
        p->vt->destroy(p);
    }
    for (i = 0; i < o->nch; i++) {
        p = o->ch[i];
        if (p) {
            o->ch[i] = 0;
            p->vt->destroy(p);
        }
        p = o->p78[i];
        if (p) {
            o->p78[i] = 0;
            p->vt->destroy(p);
        }
        p = o->p80[i];
        if (p) {
            o->p80[i] = 0;
            p->vt->destroy(p);
        }
    }
    if (o->p74) {
        q = o->p74;
        o->p74 = 0;
        func_02051504(q);
    }
    memset(o, 0, 0xc4);
    o->used = 0;
    func_0203edb0();
}

void AdxDeallocAll(void) {
    func_0203edbc();
    AdxDeallocAllInner();
    func_0203edc0();
}

void AdxDeallocAllInner(void) {
    int i;
    Adx *p = gCriDrv;
    for (i = 0; i < 4; i++, p++) {
        if (p->used == 1) {
            AdxDeallocInner(p);
        }
    }
}

/* Also reached from AdxAdvanceState1 (cri_adx_ctrl2.c, the type-1 step of AdxAdvanceInner) through AdxStartFile while
   ba8 == 1: the cri_adx_ctrl.c set-ups that only store state 1 and ba8 = 1 start there. */
void AdxStart(Adx *o, int v) {
    int i;
    for (i = 0; i < o->nch; i++) {
        o->ch[i]->vt->reset(o->ch[i]);
    }
    CriStmSetSrc(o->h, v);
    o->io = (CriVObj *) v;
    CriStmStart(o->h);
    o->state = 1;
    o->i4c = 0;
    o->b71 = 0;
    o->i8c = 0x7fffffff;
    o->i90 = -1;
    o->i9c = 0;
    o->ia4 = 0;
    o->ia0 = data_02215dc0;
    o->ic0 = 0;
    if (o->mode == 4) {
        func_02043378(o);
    }
    if (o->p74) {
        func_020514f8(o->p74);
    }
}

void AdxStartFile(Adx *o, int a, int b, int c, int d) {
    func_020426e0(o->stm, o->s3e << 11, o->s3c << 11);
    StmSetReadEnd(o->stm, data_020acbf0[0]);
    StmSetReadEndCallback(o->stm, 0, 0);
    StmSetPos(o->stm, 0);
    StmStop(o->stm);
    StmCloseFile(o->stm);
    StmRequestOpenFile(o->stm, a, b, c, (long long) d << 11);
    StmStart(o->stm);
    AdxStart(o, (int) o->io10);
}

void func_02042e94(Adx *o) {
    func_0203eda4();
    func_02047914(o->ic, 0);
    func_02047920(o->ic, 0);
    CriStmStop(o->h);
    if (o->mode == 2 && o->io) {
        CriVObj *p = o->io;
        o->io = 0;
        p->vt->destroy(p);
    }
    if (o->p74) {
        func_020514fc(o->p74);
    }
    o->io = 0;
    o->state = 0;
    o->ba8 = 0;
    func_0203edb0();
}

void AdxStop(Adx *o) {
    func_0203edbc();
    AdxStopInner(o);
    func_0203edc0();
}

void AdxStopInner(Adx *o) {
    if (o == 0) {
        SendErr("E02080813 adxt_Stop: parameter error");
        return;
    }
    if (o->stm) {
        StmCloseFile(o->stm);
    }
    if (o->mode == 4) {
        func_02051538(o->p94);
        if (o->io) {
            o->io->vt->reset(o->io);
        }
    }
    func_02042e94(o);
}

int AdxGetState(Adx *o) {
    int r;
    func_0203edbc();
    r = AdxGetStateInner(o);
    func_0203edc0();
    return r;
}

/* -1 and a report when o is 0. */
int AdxGetStateInner(Adx *o) {
    if (o) {
        return o->state;
    }
    SendErr("E02080814 adxt_GetStat: parameter error");
    return -1;
}

int func_02042fdc(Adx *o) {
    int r;
    func_0203edbc();
    r = func_02043000(o);
    func_0203edc0();
    return r;
}

int func_02043000(Adx *o) {
    if (o == 0) {
        SendErr("E02080820 adxt_GetNumChan: parameter error");
        return -1;
    }
    if (o->state < 2) {
        return 0;
    }
    return func_02041714(o->h);
}

void func_0204303c(Adx *o, int ch, int vol) {
    func_0203edbc();
    func_02043068(o, ch, vol);
    func_0203edc0();
}

void func_02043068(Adx *o, int ch, int vol) {
    int a, r;
    if (o == 0) {
        SendErr("E02080825 adxt_SetOutPan: Null pointer is passed");
        return;
    }
    if (ch != 0 && ch != 1) {
        SendErr("E07041801 adxt_SetOutPan: parameter error");
        return;
    }
    if (vol != -128) {
        if (vol < -15) {
            vol = -15;
        } else if (vol > 15) {
            vol = 15;
        }
    }
    if (o->ba9 == 1) {
        a = func_020417f8(o->h, ch);
        if (a == -128) {
            a = 0;
        }
    } else {
        a = 0;
    }
    if (gCriSys == 0) {
        if (vol == -128) {
            if (func_02041714(o->h) == 2) {
                r = (ch == 0) ? -15 : 15;
            } else {
                r = 0;
            }
            r += a;
        } else {
            r = vol + a;
        }
    } else {
        r = 0;
    }
    o->s42[ch] = vol;
    if (ch < o->nch) {
        func_02047980(o->ic, ch, r);
        return;
    }
    SendErr("E8101208 adxt_SetOutPan: parameter error");
}

void func_02043188(Adx *o, int v) {
    func_0203edbc();
    func_020431ac(o, v);
    func_0203edc0();
}

void func_020431ac(Adx *o, int v) {
    int a;
    if (o == 0) {
        SendErr("E02080823 adxt_SetOutVol: parameter error");
        return;
    }
    o->s40 = v;
    if (o->ba9 == 1) {
        a = func_020417b0(o->h);
    } else {
        a = 0;
    }
    func_02047974(o->ic, o->s40 + a);
}

int func_020431fc(Adx *o) {
    int r;
    func_0203edbc();
    r = AdxGetVolumeInner(o);
    func_0203edc0();
    return r;
}
