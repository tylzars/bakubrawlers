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
Pool *gGlobalPool = &data_02218f40;
char gCriAdxcsVersion[] = "\nADXCS/NITRO Ver.1.24 Build:Apr 28 2008 14:12:48\n";

int func_0204ecf0(PoolObj *a) {
    return PoolObjGetAdxCount(a);
}

void func_0204ecfc(void) {
    func_0204ed44();
    func_0204ed10();
    func_0204ed48();
}

void func_0204ed10(void) {
    CriDuckDisable(func_0204f2e4(gGlobalPool));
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
    if (PoolHasRef(p) == 0 && p->mInitializing == 0) {
        PoolClear(p);
        p->mInitializing = 1;
        CriInit();
        CriFuncTableSet(2, 4, func_0204f338, p, "adxcs_exec_svr");
        p->mDuck = CriDuckCreate(&p->mDuckBuf, 0x60);
        if (CriDuckInit(p->mDuck) == 0) {
            SendErrWrapper("E2003053001 ACSSVR_Init : Failed to initialize VHL.");
            PoolReleaseRef(p);
            return 0;
        }
        CriDuckSetPool(p->mDuck, p);
        p->mInitializing = 0;
    }
    p->cnt++;
    return 1;
}

void PoolReleaseRef(Pool *p) {
    int i;
    if (p->mInitializing == 0) {
        p->cnt--;
    }
    if (p->cnt < 0) {
        SendErrWrapper("E2003090800 ACSSVR_Finish : Too many Finish was called.");
        return;
    }
    if (p->cnt != 0 && p->mInitializing != 1) {
        return;
    }
    for (i = 0; i < 4; i++) {
        PoolDeallocObj(p, p->slot[i]);
    }
    if (p->mDuck != 0) {
        CriDuckRelease(p->mDuck);
        CriDuckDestroy(p->mDuck);
        p->mDuck = 0;
    }
    CriFuncTableRemove(2, 4);
    CriFuncTableRemove(5, p->mExecMainId);
    CriExit();
    p->mInitializing = 0;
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

int PoolComputeWorkSize(Pool *unused, PoolCfg *c) {
    int base = 0;
    int r0 = 0;
    int has = c->mUseAix;
    r0 += 0xe0;
    if (has != 0) {
        base += 0x10;
        if (c->mForceMono != 0) {
            base += c->mTrackCount *
                        (((((c->w8 / 1000) * 2500) / 16 * (c->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24 + 0x28c0u) +
                    0x40;
        } else {
            base +=
                c->mTrackCount * (((((c->w8 / 1000) * (c->mNch * 2500)) / 16 * (c->w0 + 1) + 0x800) / 0x800) * 0x800 +
                                  0x24 + ((c->mNch * 0x1460) << 1)) +
                0x40;
        }
    } else {
        base += 0xc;
        if (c->mForceMono != 0) {
            base += c->w10 * (((((c->w8 / 1000) * 2500) / 16 * (c->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24) + 0x2900;
        } else {
            base +=
                c->w10 * (((((c->w8 / 1000) * (c->mNch * 2500)) / 16 * (c->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24) +
                ((c->mNch * 0x1460) << 1) + 0x40;
        }
    }
    if (c->mUseAhx != 0) {
        base += 0x1800;
    }
    base += 0x44;
    if (c->mUseCrossFade != 0) {
        base <<= 1;
    }
    r0 += base;
    r0 += 0x100;
    if (has != 0) {
        r0 += c->mTrackCount * 4;
    }
    return r0;
}

void PoolAdvance(Pool *p) {
    int i;
    if (PoolHasRef(p) == 0) {
        return;
    }
    if (p->mBeforeCallback != 0) {
        p->mBeforeCallback(p->mBeforeArg);
    }
    if (CriDuckIsEnabled(p->mDuck) != 0) {
        CriDuckAdvance(p->mDuck);
    }
    for (i = 0; i < 4; i++) {
        if (p->slot[i] != 0) {
            PoolAdvanceObj(p, p->slot[i]);
        }
    }
    if (p->mAfterCallback != 0) {
        p->mAfterCallback(p->mAfterArg);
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
    if (CriDuckIsEnabled(p->mDuck) != 0 && CriDuckGetState(p->mDuck) != 0 && PoolObjGetDuckRole(o) == 1) {
        func_0204fc64(o, CriDuckGetVolume(p->mDuck));
    }
    CriFadeGrpAdvance(o);
}

CriDuck *func_0204f2e4(Pool *p) {
    return p->mDuck;
}

/* Zeroes every member except mDuck and mDuckBuf. */
void PoolClear(Pool *p) {
    int i;
    for (i = 0; i < 4; i++) {
        p->slot[i] = 0;
    }
    p->cnt = 0;
    p->mInitializing = 0;
    p->mExecMainId = 0;
    p->mBeforeCallback = 0;
    p->mBeforeArg = 0;
    p->mAfterCallback = 0;
    p->mAfterArg = 0;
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
    CriFadeGrpReset(o);
    return o;
}

void func_0204f3b4(PoolObj *o) {
    if (o == 0) {
        return;
    }
    CriFadeGrpReset(o);
}

