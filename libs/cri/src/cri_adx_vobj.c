/* CRI ADX voice object (create/destroy/control) */
#include "cri_adx_vobj.h"
#include "cri_misc_tail.h"
#include "cri_err.h"
#include "cri_adx_vol.h"
#include "cri_adx_err.h"
#include "cri_mpa_dec.h"
#include "cri_adx_pool.h"
#pragma dont_inline on

                   /* 0xe0 */

extern Pool *data_020afa5c;

extern void *memset(void *, int, int);
extern VObj *CriMemBlkCreate(void *, int);
extern void func_02050ea8(void *);
extern void *CriFaderCreate(void *, int);
extern void func_020506e0(void *);
extern int CriFaderGetState(void *);
extern void func_0204fc7c(PoolObj *), CriFadeGrpAdvance(PoolObj *), func_0204fc64(PoolObj *, int);
extern void CriFadeGrpReset();
extern void func_0204fe20(PoolObj *, void *);
extern void func_0205012c(PoolObj *, PoolEnt *, int, int);
extern void func_02050268(PoolObj *, PoolEnt *, int, int, int);
extern void *func_0204fc00(PoolObj *, int);

typedef struct Par {
    int a, b, c;
} Par;

/* The same 0xe0 object is declared CriFadeGrp in cri_fade_grp.c (w58 / w5c = i58 / i5c). */
int PoolObjInit(PoolObj *o, PoolCfg *cfg, char *buf, int size) {
    unsigned long i;
    int off;
    Par par;
    int n;
    off = 0;
    if (o->i58 == 1 || o->i5c == 1) {
        SendErrWrapper("E2003052806 ACSSND_Init : Already initialized.");
        return 0;
    }
    CriFadeGrpReset(o);
    o->i5c = 1;
    o->cfg = *cfg;
    __clear(&par, sizeof(Par));
    par.a = cfg->w4;
    if (cfg->i1c == 1) {
        par.b = cfg->wc;
    } else {
        par.b = 1;
    }
    par.c = cfg->i24;
    if (cfg->i18 == 1) {
        o->i64 = 1;
        o->cnt = 2;
    } else {
        o->i64 = 0;
        o->cnt = 1;
    }
    for (i = 0; (int) i < o->cnt; i++) {
        if (cfg->i1c == 0) {
            VObj *v = CriMemBlkCreate(buf + off, 0xc);
            o->slot[i] = v;
            if (v == 0) {
                SendErrWrapper("E2003091204 ACSSND_Init : Failed to create ACSSBADX.");
                PoolObjReleaseParts(o);
                return 0;
            }
            off += 0xc;
            if (cfg->i24 != 0) {
                n = cfg->w10 * (((((cfg->w8 / 1000) * 2500) / 16 * (cfg->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24) +
                    0x2900;
            } else {
                n = cfg->w10 * (((((cfg->w8 / 1000) * (cfg->w4 * 2500)) / 16 * (cfg->w0 + 1) + 0x800) / 0x800) * 0x800 +
                                0x24) +
                    ((cfg->w4 * 0x1460) << 1) + 0x40;
            }
            if (v->vt->f0(v, &par, buf + off, n) == 0) {
                SendErrWrapper("E2003052808 ACSSND_Init : Failed to create ADXT handle.");
                PoolObjReleaseParts(o);
                return 0;
            }
            off += n;
            o->ent[i].o = o->slot[i];
        }
        o->ent[i].buf = CriFaderCreate(buf + off, 0x44);
        if (o->ent[i].buf == 0) {
            SendErrWrapper("E2003091203 ACSSND_Init : Failed to create fader handle.");
            PoolObjReleaseParts(o);
            return 0;
        }
        off += 0x44;
    }
    o->idx = 0;
    o->cur = o->ent[o->idx].o;
    if (cfg->i20 == 1) {
        o->p74 = buf + off;
        off += o->cnt * 0x1800;
    }
    o->p34 = o->p78 = buf + off;
    off += 0x100;
    if (cfg->i1c == 1) {
        o->pc8 = buf + off;
        off += cfg->wc * 4;
        memset(o->pc8, 0, cfg->wc * 4);
    }
    if (off > size) {
        SendErrWrapper("E2003052809 ACSSND_Init : Specified work area size is too small.");
        PoolObjReleaseParts(o);
        return 0;
    }
    o->i58 = 1;
    o->i5c = 0;
    return 1;
}

/* slot[] and ent[].buf are not cleared; CriFadeGrpReset clears them on the next PoolObjInit. */
void PoolObjReleaseParts(PoolObj *o) {
    int i;
    if (o->i58 != 1 && o->i5c != 1) {
        return;
    }
    o->i58 = 0;
    o->i5c = 0;
    for (i = 0; i < o->cnt; i++) {
        func_020506e0(o->ent[i].buf);
        if (o->slot[i] != 0) {
            o->slot[i]->vt->destroy(o->slot[i]);
            if (o->cfg.i1c == 0) {
                func_02050ea8(o->slot[i]);
            }
        }
    }
}

int PoolObjIsInit(PoolObj *o) {
    return o->i58;
}

void PoolObjStart(PoolObj *o, const char *a) {
    if (o->i58 == 0) {
        SendErrWrapper("E2003052810 ACSSND_StartFname : Not initialized.");
        return;
    }
    o->i30 = 0;
    CriCopyStringN(o->p34, 0x100, a, 0x100);
    func_0204fe20(o, &o->i30);
}

/* Nothing while the current voice reports state 0; else func_0205012c (mode 2): a fade-out first when the voice
   reports state 2 (and w68 is 0), else an immediate stop. */
void PoolObjStop(PoolObj *o) {
    if (o->i58 == 0) {
        SendErrWrapper("E2003052901 ACSSND_Stop : Not initialized.");
        return;
    }
    if (o->cur->vt->f28(o->cur) == 0) {
        return;
    }
    func_0204ed2c();
    func_0205012c(o, &o->ent[o->idx], 0, 2);
    func_0204ed38();
}

void func_0204f878(PoolObj *o, int v) {
    int i;
    if (o->i58 == 0) {
        SendErrWrapper("E2003052902 ACSSND_Pause : Not initialized.");
        return;
    }
    func_0204ed2c();
    for (i = 0; i < o->cnt; i++) {
        o->ent[i].o->vt->f20(o->ent[i].o, v);
    }
    o->i68 = v;
    func_0204ed38();
}

int func_0204f8ec(PoolObj *o) {
    if (o->i58 == 0) {
        SendErrWrapper("E2003062001 ACSSND_GetStatPause : Not initialized.");
        return 4;
    }
    return o->cur->vt->f24(o->cur);
}

int PoolObjGetState(PoolObj *o) {
    int r;
    if (o->i58 == 0) {
        SendErrWrapper("E2003060200 ACSSND_GetStat : Not initialized.");
        return 4;
    }
    r = o->cur->vt->f28(o->cur);
    if (r == 3) {
        if (CriFaderGetState(o->ent[o->idx].buf) != 0) {
            r = 2;
        }
    }
    return r;
}

int func_0204f98c(PoolObj *o) {
    return o->cfg.b14;
}

/* ic4 (the target of the next fade-in) is always set; while the slot's fade-out runs (s4 == 1) only that is stored. */
void PoolObjSetVolume(PoolObj *o, int v) {
    PoolEnt *base;
    PoolEnt *e;
    if (o->i58 == 0) {
        SendErrWrapper("E2003052903 ACSSND_SetOutVol : Not initialized.");
        return;
    }
    func_0204ed2c();
    base = o->ent;
    e = &base[o->idx];
    o->ic4 = v;
    if (e->s4 != 1) {
        func_02050268(o, &base[o->idx], 0, 0, v);
    }
    func_0204ed38();
}

void func_0204fa04(PoolObj *o, int v) {
    o->ib0 = v;
}
void func_0204fa0c(PoolObj *o, int v) {
    o->ib4 = v;
}
void func_0204fa14(PoolObj *o, int v) {
    o->ib8 = v;
}
void func_0204fa1c(PoolObj *o, int v) {
    o->ibc = v;
}
void func_0204fa24(PoolObj *o, int v) {
    o->ic0 = v;
}

/* when cfg.i1c is 1, x is passed on unset */
void func_0204fa2c(PoolObj *o) {
    int i;
    void *x;
    int off;
    if (o->i58 == 0) {
        SendErrWrapper("E2003052911 ACSSND_AttachAhx : Not initialized.");
        return;
    }
    if (o->cfg.i20 == 0) {
        SendErrWrapper("E2003052912 ACSSND_AttachAhx : Can't use AHX.");
        return;
    }
    for (i = 0; i < o->cnt; i++) {
        off = i * 0x1800;
        if (o->cfg.i1c == 1) {
            func_0204fc00(o, i);
        } else {
            x = PoolObjGetAdx(o, i);
        }
        func_0204bdfc(x, o->p74 + off, 0x1800);
    }
}

void func_0204fad4(PoolObj *o) {
    int i;
    void *x;
    if (o->i58 == 0) {
        SendErrWrapper("E2003052913 ACSSND_DetachAhx : Not initialized.");
        return;
    }
    if (o->cfg.i20 == 0) {
        SendErrWrapper("E2003052914 ACSSND_DetachAhx : Can't use AHX.");
        return;
    }
    i = 0;
    if (o->cnt <= 0) {
        return;
    }
    for (; i < o->cnt; i++) {
        if (o->cfg.i1c == 1) {
            func_0204fc00(o, i);
        } else {
            x = PoolObjGetAdx(o, i);
        }
        func_0204bf1c(x);
    }
}

void *PoolObjGetAdx(PoolObj *o, int i) {
    if (o->i58 == 0) {
        SendErrWrapper("E2003052906 ACSSND_GetAdxt : Not initialized.");
        return 0;
    }
    if (o->cfg.i1c == 1) {
        return 0;
    }
    if (i < 0 || i >= o->cnt) {
        return 0;
    }
    return o->slot[i]->vt->f40(o->slot[i]);
}

int PoolObjGetAdxCount(PoolObj *o) {
    if (o->i58 == 0) {
        SendErrWrapper("E2003052907 ACSSND_GetNumAdxt : Not initialized.");
        return 0;
    }
    if (o->cfg.i1c == 1) {
        return 0;
    }
    return o->cnt;
}
