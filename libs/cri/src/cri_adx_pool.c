/* CRI ADX handle pool and work-size calc */
#include "cri_adx_vobj.h"
#include "cri_adx_pool.h"
#include "cri_misc_tail.h"
#include "cri_fade_grp.h"
#include "cri_err.h"
#include "cri_mem_blk.h"
#include "cri_adx_err.h"
#include "cri_mpa_dec.h"
#include "cri_adx_vol.h"
#include "cri_init.h"
#pragma dont_inline on

                   /* 0xe0 */

Pool data_02218f40;
Pool *data_020afa5c = &data_02218f40;
char data_020afa60[] = "\nADXCS/NITRO Ver.1.24 Build:Apr 28 2008 14:12:48\n";

extern int func_02051124(void);
extern void func_020511c8(void);
extern void *memset(void *, int, int);
extern void func_0204fc7c(PoolObj *), CriFadeGrpAdvance(PoolObj *), func_0204fc64(PoolObj *, int);
extern void CriFadeGrpReset();

int func_0204ecf0(PoolObj *a) {
    return PoolObjGetAdxCount(a);
}

void func_0204ecfc(void) {
    func_0204ed44();
    func_0204ed10();
    func_0204ed48();
}

void func_0204ed10(void) {
    func_0204f2e4(data_020afa5c);
    func_020511c8();
}

void func_0204ed2c(void) {
    CriLockEnter3();
}
void func_0204ed38(void) {
    CriLockLeave3();
}
void func_0204ed44(void) {}
void func_0204ed48(void) {}

int PoolAddRef(Pool *p, const void *ver) {
    if (PoolHasRef(p) == 0 && p->i78 == 0) {
        PoolClear(p);
        p->i78 = 1;
        CriInit();
        CriFuncTableSet(2, 4, func_0204f338, p, "adxcs_exec_svr");
        p->h = CriXCreate(&p->buf, 0x60);
        if (func_02051124() == 0) {
            SendErrWrapper("E2003053001 ACSSVR_Init : Failed to initialize VHL.");
            PoolReleaseRef(p);
            return 0;
        }
        func_020511f4(p->h, p);
        p->i78 = 0;
    }
    p->cnt++;
    return 1;
}

void PoolReleaseRef(Pool *p) {
    int i;
    if (p->i78 == 0) {
        p->cnt--;
    }
    if (p->cnt < 0) {
        SendErrWrapper("E2003090800 ACSSVR_Finish : Too many Finish was called.");
        return;
    }
    if (p->cnt != 0 && p->i78 != 1) {
        return;
    }
    for (i = 0; i < 4; i++) {
        PoolDeallocObj(p, p->slot[i]);
    }
    if (p->h != 0) {
        func_020511a4(p->h);
        func_02051110(p->h);
        p->h = 0;
    }
    CriFuncTableRemove(2, 4);
    CriFuncTableRemove(5, p->i7c);
    CriExit();
    p->i78 = 0;
}

PoolObj *PoolAllocObj(Pool *p, PoolCfg *cfg, char *buf, int size) {
    int i;
    PoolObj *o = 0;
    if (PoolHasRef(p) == 0) {
        SendErrWrapper("E2003053002 ACSSVR_CreatSnd : Not initialized.");
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (p->slot[i] == 0) {
            o = p->slot[i] = PoolObjCreate(buf, size);
            buf += 0xe0;
            size -= 0xe0;
            break;
        }
    }
    if (i == 4) {
        SendErrWrapper("E2003053003 ACSSVR_CreatSnd : Can't create sound any more.");
        PoolDeallocObj(p, o);
        return 0;
    }
    if (PoolObjInit(o, cfg, buf, size) != 0) {
        return o;
    }
    SendErrWrapper("E2003053004 ACSSVR_CreatSnd : Failed to create sound.");
    PoolDeallocObj(p, o);
    return 0;
}

void PoolDeallocObj(Pool *p, PoolObj *o) {
    int i;
    if (o == 0) {
        return;
    }
    PoolObjReleaseParts(o);
    for (i = 0; i < 4; i++) {
        if (p->slot[i] == o) {
            func_0204f3b4(p->slot[i]);
            p->slot[i] = 0;
            return;
        }
    }
}

int PoolComputeWorkSize(int unused, PoolCfg *c) {
    int base = 0;
    int r0 = 0;
    int has = c->i1c;
    r0 += 0xe0;
    if (has != 0) {
        base += 0x10;
        if (c->i24 != 0) {
            base += c->wc * (((((c->w8 / 1000) * 2500) / 16 * (c->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24 + 0x28c0u) +
                    0x40;
        } else {
            base += c->wc * (((((c->w8 / 1000) * (c->w4 * 2500)) / 16 * (c->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24 +
                             ((c->w4 * 0x1460) << 1)) +
                    0x40;
        }
    } else {
        base += 0xc;
        if (c->i24 != 0) {
            base += c->w10 * (((((c->w8 / 1000) * 2500) / 16 * (c->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24) + 0x2900;
        } else {
            base += c->w10 * (((((c->w8 / 1000) * (c->w4 * 2500)) / 16 * (c->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24) +
                    ((c->w4 * 0x1460) << 1) + 0x40;
        }
    }
    if (c->i20 != 0) {
        base += 0x1800;
    }
    base += 0x44;
    if (c->i18 != 0) {
        base <<= 1;
    }
    r0 += base;
    r0 += 0x100;
    if (has != 0) {
        r0 += c->wc * 4;
    }
    return r0;
}

void PoolAdvance(Pool *p) {
    int i;
    if (PoolHasRef(p) == 0) {
        return;
    }
    if (p->cb80 != 0) {
        p->cb80(p->a84);
    }
    if (func_020511d4(p->h) != 0) {
        func_020511fc(p->h);
    }
    for (i = 0; i < 4; i++) {
        if (p->slot[i] != 0) {
            PoolAdvanceObj(p, p->slot[i]);
        }
    }
    if (p->cb88 != 0) {
        p->cb88(p->a8c);
    }
}

void PoolAdvanceObj(Pool *p, PoolObj *o) {
    if (PoolHasRef(p) == 0) {
        return;
    }
    if (PoolObjIsInit(o) == 0) {
        return;
    }
    func_0204fc7c(o);
    if (func_020511d4(p->h) != 0 && func_020511dc(p->h) != 0 && func_0204f98c(o) == 1) {
        func_0204fc64(o, func_020511e4(p->h));
    }
    CriFadeGrpAdvance(o);
}

CriX *func_0204f2e4(Pool *p) {
    return p->h;
}

/* Zeroes every member except h and buf. */
void PoolClear(Pool *p) {
    int i;
    for (i = 0; i < 4; i++) {
        p->slot[i] = 0;
    }
    p->cnt = 0;
    p->i78 = 0;
    p->i7c = 0;
    p->cb80 = 0;
    p->a84 = 0;
    p->cb88 = 0;
    p->a8c = 0;
}

int PoolHasRef(Pool *p) {
    if (p->cnt > 0) {
        return 1;
    }
    return 0;
}

int func_0204f338(Pool *p) {
    if (p == 0) {
        return 0;
    }
    func_0204ed44();
    PoolAdvance(p);
    func_0204ed48();
    return 0;
}

void SendErrWrapper(const char *s) {
    SendErr(s);
}

PoolObj *PoolObjCreate(char *buf, unsigned size) {
    PoolObj *o = (PoolObj *) buf;
    if (o == 0) {
        SendErrWrapper("E2003091205 ACSSND_Create : Work pointor is NULL.");
        return 0;
    }
    if (size < 0xe0) {
        SendErrWrapper("E2003091206 ACSSND_Create : Work size is too small.");
        return 0;
    }
    CriFadeGrpReset(o, size);
    return o;
}

void func_0204f3b4(PoolObj *o) {
    if (o == 0) {
        return;
    }
    CriFadeGrpReset(o);
}

