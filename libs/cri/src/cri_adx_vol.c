/* Two objects live in this unit.
   CriMemBlk (0xc bytes, as in cri_mem_blk.c): its vtable gCriMemBlkVt lists
   CriMemBlkAllocAdx..CriMemBlkRequestStartFileRange (cri_mem_blk.c) and CriMemBlkStartAfs..CriMemBlkGetAdx below;
   CriMemBlkReset sets it up. Those below work on the Adx object at +4 (the AdxAlloc / AdxAllocNch1 result stored by
   CriMemBlkAllocAdx): most hand it and their other arguments, unchanged, to a cri_adx_ctrl.c / cri_adx_obj.c function;
   CriMemBlkGetState maps AdxGetState's result, CriMemBlkSetVolume raises the value to at least -960 first,
   CriMemBlkSetTrackVolume / CriMemBlkGetTrackVolume act only when their first argument is 0, and CriMemBlkGetAdx
   returns the object. CriDuck (0x60 bytes, CriDuckCreate checks the size): the pool's ducking object, created by
   PoolAddRef in a Pool's buf (cri_adx_pool.c); CriDuckSetPool stores the owning Pool. */
#include "cri_mem_blk.h"
#include "cri_adx_vol.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_vobj.h"
#include "cri_adx_obj.h"
#include "cri_adx_pool.h"
#include "cri_fade_grp.h"
extern const CriMemBlkVt gCriMemBlkVt;

extern void memset(void *, int, int);
extern int memcmp(void *, void *, int);
void CriDuckSetState(CriDuck *duck, int state);
int CriDuckComputeReleaseFrames(CriDuck *duck);
int CriDuckComputeDuckFrames(CriDuck *duck);
void CriDuckReset(CriDuck *duck);

void CriMemBlkStartAfs(CriMemBlk *blk, int part, int fileNo) {
    AdxStartAfs(blk->adx, part, fileNo);
}
void CriMemBlkStartBuf(CriMemBlk *blk, void *buf, int size) {
    AdxStartBuf(blk->adx, buf, size);
}
void CriMemBlkStartHdrEntry(CriMemBlk *blk, Hdr *header, int index) {
    AdxStartHdrEntry(blk->adx, header, index);
}
void CriMemBlkStop(CriMemBlk *blk) {
    AdxStop(blk->adx);
}
void CriMemBlkPause(CriMemBlk *blk, int paused) {
    AdxPause(blk->adx, paused);
}
int CriMemBlkGetStatePause(CriMemBlk *blk) {
    return AdxGetStatePause(blk->adx);
}

int CriMemBlkGetState(CriMemBlk *blk) {
    switch (AdxGetState(blk->adx)) {
        case 0:
            return 0;
        case 1:
        case 2:
            return 1;
        case 3:
        case 4:
            return 2;
        case 5:
            return 3;
        case 6:
            return 4;
        default:
            return 4;
    }
}

void CriMemBlkSetVolume(CriMemBlk *blk, int volume) {
    if (volume < -960) {
        volume = -960;
    }
    AdxSetVolume(blk->adx, volume);
}

int CriMemBlkGetVolume(CriMemBlk *blk) {
    return AdxGetVolume(blk->adx);
}

void CriMemBlkSetTrackVolume(CriMemBlk *blk, int track, int volume) {
    if (track != 0) {
        return;
    }
    AdxSetVolume(blk->adx, volume);
}

int CriMemBlkGetTrackVolume(CriMemBlk *blk, int track) {
    if (track != 0) {
        return 0;
    }
    return AdxGetVolume(blk->adx);
}

void CriMemBlkSetLoopFlag(CriMemBlk *blk, int loop) {
    AdxSetLoopFlag(blk->adx, loop);
}
Adx *CriMemBlkGetAdx(CriMemBlk *blk) {
    return blk->adx;
}

void CriMemBlkReset(CriMemBlk *blk) {
    blk->vt = &gCriMemBlkVt;
    blk->adx = 0;
    blk->mNch = 0;
}

CriDuck *CriDuckCreate(CriDuck *duck, unsigned size) {
    if (duck == 0) {
        SendErrWrapper("E2003091209 ACSVHL_Create : Work pointor is NULL.");
        return 0;
    }
    if (size < 0x60) {
        SendErrWrapper("E2003091210 ACSVHL_Create : Work size is too small.");
        return 0;
    }
    CriDuckReset(duck);
    return duck;
}

void CriDuckDestroy(CriDuck *duck) {
    if (duck == 0) {
        return;
    }
    CriDuckReset(duck);
}

int CriDuckInit(CriDuck *duck) {
    if (duck->mFader != 0) {
        SendErrWrapper("E2003091600 ACSVHL_Init : Already initialized.");
        return 0;
    }
    duck->mFader = CriFaderCreate(&duck->mFaderWork, 0x44);
    if (duck->mFader == 0) {
        SendErrWrapper("E2003091601 ACSVHL_Init : Failed to initialize ACSFDR.");
        return 0;
    }
    CriFaderStart(duck->mFader, 0, 0, 0, 0);
    return 1;
}

void CriDuckRelease(CriDuck *duck) {
    if (duck->mFader == 0) {
        return;
    }
    CriFaderDestroy(duck->mFader);
    duck->mFader = 0;
}

void CriDuckDisable(CriDuck *duck) {
    duck->mEnabled = 0;
}
int CriDuckIsEnabled(CriDuck *duck) {
    return duck->mEnabled;
}
int CriDuckGetState(CriDuck *duck) {
    return duck->mState;
}
int CriDuckGetVolume(CriDuck *duck) {
    return CriFaderGetValue(duck->mFader);
}
void CriDuckSetPool(CriDuck *duck, void *pool) {
    duck->pool = pool;
}

void CriDuckAdvance(CriDuck *duck) {
    int i;
    int busy = 0;
    for (i = 0; i < 4; i++) {
        PoolObj *obj = duck->pool->slot[i];
        if (obj != 0 && PoolObjIsInit(obj) != 0 && PoolObjGetDuckRole(obj) == 2) {
            switch (PoolObjGetState(obj)) {
                case 0:
                case 3:
                case 4:
                    break;
                case 1:
                case 2:
                    if (PoolObjGetStatePause(obj) == 0) {
                        busy = 1;
                    }
                    break;
            }
        }
    }
    switch (duck->mState) {
        case 0:
            if (busy == 1) {
                CriFaderStart(duck->mFader, -duck->mDuckDepth, duck->mDuckFrameCount, 0, 0);
                CriDuckSetState(duck, 1);
            }
            break;
        case 1:
            if (busy == 0) {
                CriFaderStart(duck->mFader, 0, CriDuckComputeReleaseFrames(duck), 0, 0);
                CriDuckSetState(duck, 3);
            } else if (CriFaderGetState(duck->mFader) == 0) {
                CriDuckSetState(duck, 2);
            }
            break;
        case 2:
            if (busy == 0) {
                CriFaderStart(duck->mFader, 0, duck->mReleaseFrameCount, 0, 0);
                CriDuckSetState(duck, 3);
            }
            break;
        case 3:
            if (busy == 1) {
                CriFaderStart(duck->mFader, -duck->mDuckDepth, CriDuckComputeDuckFrames(duck), 0, 0);
                CriDuckSetState(duck, 1);
            } else if (CriFaderGetState(duck->mFader) == 0) {
                CriDuckSetState(duck, 0);
            }
            break;
    }
    CriFaderAdvance(duck->mFader);
}

void CriDuckReset(CriDuck *duck) {
    duck->pool = 0;
    duck->mFader = 0;
    memset(&duck->mFaderWork, 0, 0x44);
    duck->mEnabled = 0;
    duck->mState = 0;
    duck->mDuckFrameCount = 30;
    duck->mReleaseFrameCount = 60;
    duck->mDuckDepth = 120;
}

void CriDuckSetState(CriDuck *duck, int state) {
    duck->mState = state;
}

int CriDuckComputeReleaseFrames(CriDuck *duck) {
    int frames = duck->mDuckFrameCount;
    unsigned volume = CriFaderGetValue(duck->mFader);
    return frames - frames * (int) volume / -duck->mDuckDepth;
}

int CriDuckComputeDuckFrames(CriDuck *duck) {
    unsigned volume = CriFaderGetValue(duck->mFader);
    return duck->mDuckFrameCount - duck->mReleaseFrameCount * (int) volume / -duck->mDuckDepth;
}

/* Against the fixed 4 bytes at "RIFF"; 0 when found, -1 when not; *out = the byte offset. */
int FindFourBytes(char *buf, int length, short *out) {
    int limit = length - 3;
    int found = 0x7fffffff;
    int i = 0;
    if (limit > 0) {
        do {
            if (memcmp(buf + i, "RIFF", 4) == 0) {
                if (i >= 0x7fffffff) {
                    i = 0x7fffffff;
                }
                found = i;
                break;
            }
            i++;
        } while (i < limit);
    }
    if (found != 0x7fffffff) {
        *out = found;
        return 0;
    }
    *out = 0;
    return -1;
}

void AdxNopStartHook(void *o) {}
void AdxNopStopHook(void *o) {}
void AdxNopRateHook(void *o, int rate) {}
void AdxNopDeallocHook(void *o) {}
void CriNopInitHookBeforeRna(void) {}
void CriNopFinishHookBeforePool(void) {}
void CriNopFsServerHook(void) {}
int CriAfsGetFileRange(int part, int fileNo, char *name, int *openArg, int *startSector, int *sectorCount) {
    return 0;
}
void CriNopInitHookAfterRna(void) {}
void CriNopFinishHookAfterPool(void) {}
void *AdxNopCreateStmHook(void *o) {
    return o;
}

const CriMemBlkVt gCriMemBlkVt = {
    CriMemBlkAllocAdx,  CriMemBlkDeallocAdx,     CriMemBlkRequestStartFile, CriMemBlkRequestStartFileRange,
    CriMemBlkStartAfs,  CriMemBlkStartBuf,       CriMemBlkStartHdrEntry,    CriMemBlkStop,
    CriMemBlkPause,     CriMemBlkGetStatePause,  CriMemBlkGetState,         CriMemBlkSetVolume,
    CriMemBlkGetVolume, CriMemBlkSetTrackVolume, CriMemBlkGetTrackVolume,   CriMemBlkSetLoopFlag,
    CriMemBlkGetAdx,
};
