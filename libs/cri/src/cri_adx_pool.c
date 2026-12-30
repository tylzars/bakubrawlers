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

Pool gGlobalPoolStorage;
Pool *gGlobalPool = &gGlobalPoolStorage;
char gCriAdxcsVersion[] = "\nADXCS/NITRO Ver.1.24 Build:Apr 28 2008 14:12:48\n";

int GlobalPoolGetObjAdxCountInner(PoolObj *obj) {
    return PoolObjGetAdxCount(obj);
}

void GlobalPoolDisableDuck(void) {
    GlobalPoolApiEnter();
    GlobalPoolDisableDuckInner();
    GlobalPoolApiLeave();
}

void GlobalPoolDisableDuckInner(void) {
    CriDuckDisable(PoolGetDuck(gGlobalPool));
}

void PoolLockEnter(void) {
    CriLockEnter3();
}
void PoolLockLeave(void) {
    CriLockLeave3();
}
void GlobalPoolApiEnter(void) {}
void GlobalPoolApiLeave(void) {}

int PoolAddRef(Pool *pool, const void *version) {
    if (PoolHasRef(pool) == 0 && pool->mInitializing == 0) {
        PoolClear(pool);
        pool->mInitializing = 1;
        CriInit();
        CriFuncTableSet(2, 4, PoolExecServer, pool, "adxcs_exec_svr");
        pool->mDuck = CriDuckCreate(&pool->mDuckBuf, 0x60);
        if (CriDuckInit(pool->mDuck) == 0) {
            SendErrWrapper("E2003053001 ACSSVR_Init : Failed to initialize VHL.");
            PoolReleaseRef(pool);
            return 0;
        }
        CriDuckSetPool(pool->mDuck, pool);
        pool->mInitializing = 0;
    }
    pool->cnt++;
    return 1;
}

void PoolReleaseRef(Pool *pool) {
    int i;
    if (pool->mInitializing == 0) {
        pool->cnt--;
    }
    if (pool->cnt < 0) {
        SendErrWrapper("E2003090800 ACSSVR_Finish : Too many Finish was called.");
        return;
    }
    if (pool->cnt != 0 && pool->mInitializing != 1) {
        return;
    }
    for (i = 0; i < 4; i++) {
        PoolDeallocObj(pool, pool->slot[i]);
    }
    if (pool->mDuck != 0) {
        CriDuckRelease(pool->mDuck);
        CriDuckDestroy(pool->mDuck);
        pool->mDuck = 0;
    }
    CriFuncTableRemove(2, 4);
    CriFuncTableRemove(5, pool->mExecMainId);
    CriExit();
    pool->mInitializing = 0;
}

PoolObj *PoolAllocObj(Pool *pool, PoolCfg *cfg, char *buf, int size) {
    int i;
    PoolObj *obj = 0;
    if (PoolHasRef(pool) == 0) {
        SendErrWrapper("E2003053002 ACSSVR_CreatSnd : Not initialized.");
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (pool->slot[i] == 0) {
            obj = pool->slot[i] = PoolObjCreate(buf, size);
            buf += 0xe0;
            size -= 0xe0;
            break;
        }
    }
    if (i == 4) {
        SendErrWrapper("E2003053003 ACSSVR_CreatSnd : Can't create sound any more.");
        PoolDeallocObj(pool, obj);
        return 0;
    }
    if (PoolObjInit(obj, cfg, buf, size) != 0) {
        return obj;
    }
    SendErrWrapper("E2003053004 ACSSVR_CreatSnd : Failed to create sound.");
    PoolDeallocObj(pool, obj);
    return 0;
}

void PoolDeallocObj(Pool *pool, PoolObj *obj) {
    int i;
    if (obj == 0) {
        return;
    }
    PoolObjReleaseParts(obj);
    for (i = 0; i < 4; i++) {
        if (pool->slot[i] == obj) {
            PoolObjDestroy(pool->slot[i]);
            pool->slot[i] = 0;
            return;
        }
    }
}

int PoolComputeWorkSize(Pool *unused, PoolCfg *cfg) {
    int partsSize = 0;
    int size = 0;
    int useAix = cfg->mUseAix;
    size += 0xe0;
    if (useAix != 0) {
        partsSize += 0x10;
        if (cfg->mForceMono != 0) {
            partsSize +=
                cfg->mTrackCount *
                    (((((cfg->w8 / 1000) * 2500) / 16 * (cfg->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24 + 0x28c0u) +
                0x40;
        } else {
            partsSize += cfg->mTrackCount *
                             (((((cfg->w8 / 1000) * (cfg->mNch * 2500)) / 16 * (cfg->w0 + 1) + 0x800) / 0x800) * 0x800 +
                              0x24 + ((cfg->mNch * 0x1460) << 1)) +
                         0x40;
        }
    } else {
        partsSize += 0xc;
        if (cfg->mForceMono != 0) {
            partsSize +=
                cfg->w10 * (((((cfg->w8 / 1000) * 2500) / 16 * (cfg->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24) + 0x2900;
        } else {
            partsSize +=
                cfg->w10 *
                    (((((cfg->w8 / 1000) * (cfg->mNch * 2500)) / 16 * (cfg->w0 + 1) + 0x800) / 0x800) * 0x800 + 0x24) +
                ((cfg->mNch * 0x1460) << 1) + 0x40;
        }
    }
    if (cfg->mUseAhx != 0) {
        partsSize += 0x1800;
    }
    partsSize += 0x44;
    if (cfg->mUseCrossFade != 0) {
        partsSize <<= 1;
    }
    size += partsSize;
    size += 0x100;
    if (useAix != 0) {
        size += cfg->mTrackCount * 4;
    }
    return size;
}

void PoolAdvance(Pool *pool) {
    int i;
    if (PoolHasRef(pool) == 0) {
        return;
    }
    if (pool->mBeforeCallback != 0) {
        pool->mBeforeCallback(pool->mBeforeArg);
    }
    if (CriDuckIsEnabled(pool->mDuck) != 0) {
        CriDuckAdvance(pool->mDuck);
    }
    for (i = 0; i < 4; i++) {
        if (pool->slot[i] != 0) {
            PoolAdvanceObj(pool, pool->slot[i]);
        }
    }
    if (pool->mAfterCallback != 0) {
        pool->mAfterCallback(pool->mAfterArg);
    }
}

void PoolAdvanceObj(Pool *pool, PoolObj *obj) {
    if (PoolHasRef(pool) == 0) {
        return;
    }
    if (PoolObjIsInit(obj) == 0) {
        return;
    }
    CriFadeGrpClearVolumeOffset(obj);
    if (CriDuckIsEnabled(pool->mDuck) != 0 && CriDuckGetState(pool->mDuck) != 0 && PoolObjGetDuckRole(obj) == 1) {
        CriFadeGrpAddVolumeOffset(obj, CriDuckGetVolume(pool->mDuck));
    }
    CriFadeGrpAdvance(obj);
}

CriDuck *PoolGetDuck(Pool *pool) {
    return pool->mDuck;
}

/* Zeroes every member except mDuck and mDuckBuf. */
void PoolClear(Pool *pool) {
    int i;
    for (i = 0; i < 4; i++) {
        pool->slot[i] = 0;
    }
    pool->cnt = 0;
    pool->mInitializing = 0;
    pool->mExecMainId = 0;
    pool->mBeforeCallback = 0;
    pool->mBeforeArg = 0;
    pool->mAfterCallback = 0;
    pool->mAfterArg = 0;
}

int PoolHasRef(Pool *pool) {
    if (pool->cnt > 0) {
        return 1;
    }
    return 0;
}

int PoolExecServer(Pool *pool) {
    if (pool == 0) {
        return 0;
    }
    GlobalPoolApiEnter();
    PoolAdvance(pool);
    GlobalPoolApiLeave();
    return 0;
}

void SendErrWrapper(const char *msg) {
    SendErr(msg);
}

PoolObj *PoolObjCreate(char *buf, unsigned size) {
    PoolObj *obj = (PoolObj *) buf;
    if (obj == 0) {
        SendErrWrapper("E2003091205 ACSSND_Create : Work pointor is NULL.");
        return 0;
    }
    if (size < 0xe0) {
        SendErrWrapper("E2003091206 ACSSND_Create : Work size is too small.");
        return 0;
    }
    CriFadeGrpReset(obj);
    return obj;
}

void PoolObjDestroy(PoolObj *obj) {
    if (obj == 0) {
        return;
    }
    CriFadeGrpReset(obj);
}
