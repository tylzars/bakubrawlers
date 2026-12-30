/* CRI stream objects */
#include "cri_state.h"
#include "cri_sj.h"
#include "cri_stm.h"
#include "cri_stm_c.h"
#include "cri_adx_finish.h"
#include "cri_adx_player.h"
#include "cri_stm_ctl.h"

typedef struct StmCfg {
    int countB;
    int startB;
    int countA;
} StmCfg;

extern StmGlob gStmGlob;
extern Stm gStmPool[10];
StmCfg gStmPoolRanges = {4, 6, 6};
extern int gCriFsServerStage;

extern void *memset(void *, int, int);
extern void OS_Sleep(u32 ms);

int CriStmGetTotalSamples(CriStm *stm) {
    return CriObjGetTotalSamples(stm->obj);
}
int CriStmGetNumLoops(CriStm *stm) {
    return CriObjGetNumLoops(stm->obj);
}
int CriStmGetLoopStartSample(CriStm *stm) {
    return CriObjGetLoopStartSample(stm->obj);
}
int CriStmGetLoopStartByte(CriStm *stm) {
    if (stm == 0) {
        return 0;
    }
    return CriObjGetLoopStartByte(stm->obj);
}
int CriStmGetLoopEndSample(CriStm *stm) {
    return CriObjGetLoopEndSample(stm->obj);
}
int CriStmGetLoopEndByte(CriStm *stm) {
    return CriObjGetLoopEndByte(stm->obj);
}

int CriStmGetDefaultVolume(CriStm *stm) {
    if (CriObjGetAinfLength(stm->obj) > 0 && (unsigned char) (signed char) (stm->state - 2) <= 1) {
        return CriObjGetDefaultVolume(stm->obj);
    }
    return 0;
}

int CriStmGetDefaultPan(CriStm *stm, int channel) {
    if (CriObjGetAinfLength(stm->obj) > 0 && (unsigned char) (signed char) (stm->state - 2) <= 1) {
        return CriObjGetDefaultPan(stm->obj, channel);
    }
    return -128;
}

void *CriStmGetHeaderCopy(CriStm *stm) {
    return stm->mHeaderCopy;
}
void CriStmSaveSlotValues(CriStm *stm) {
    CriObjSaveSlotValues(stm->obj);
}
void CriStmRestoreSlotValues(CriStm *stm) {
    CriObjRestoreSlotValues(stm->obj);
}
int CriStmGetIgnoreTotalSamples(CriStm *stm) {
    return stm->mIgnoreTotalSamples;
}

int StmPoolAddRef(void) {
    if (++gStmGlob.refs == 1) {
        __clear(gStmPool, sizeof(gStmPool));
    }
    return 1;
}

void StmPoolReleaseRef(void) {
    if (--gStmGlob.refs == 0) {
        __clear(gStmPool, sizeof(gStmPool));
    }
}

void StmInit(Stm *stm, void *handle, int startSector, int size, CriVObj *ring) {
    StmLockEnter();
    stm->state = 1;
    stm->mReading = 0;
    stm->io = ring;
    stm->mFile = handle;
    stm->mStartSector = startSector;
    stm->size = size;
    stm->sectors = size / 2048 + (size % 2048 > 0);
    stm->mMaxReadSectors = 64;
    stm->mSectorPos = 0;
    stm->mReadSectorLimit = 0xfffff;
    stm->mReadEndSector = stm->sectors;
    if (stm->io != 0) {
        int freeBytes = ring->vt->size(ring, 0);
        int dataBytes = ring->vt->size(ring, 1);
        int ringBytes = freeBytes + dataBytes;
        stm->mRingBytes = ringBytes;
        stm->mMaxGetBytes = ringBytes;
        stm->mReadThresholdBytes = ringBytes;
    }
    stm->mReadSuspended = 0;
    stm->used = 1;
    StmLockLeave();
}

Stm *StmAllocFromA(void *handle, int startSector, int size, CriVObj *ring) {
    Stm *stm = 0;
    int slot;
    int count = gStmPoolRanges.countA;
    for (slot = 0; slot < count; slot++) {
        stm = &gStmPool[gStmGlob.idxA + slot];
        if (stm->used == 0) {
            break;
        }
    }
    if (slot == count) {
        return 0;
    }
    StmInit(stm, handle, startSector, size, ring);
    stm->s3 = 1;
    return stm;
}

/* Never runs in this build: StmAllocInner calls it for n >= 256 and the only StmAlloc call passes 0
   (cri_adx_obj.c). */
Stm *StmAllocFromB(void *handle, int startSector, int size, CriVObj *ring) {
    Stm *stm = 0;
    int slot;
    int count = gStmPoolRanges.countB;
    for (slot = 0; slot < count; slot++) {
        stm = &gStmPool[gStmPoolRanges.startB + slot];
        if (stm->used == 0) {
            break;
        }
    }
    if (slot == count) {
        return 0;
    }
    StmInit(stm, handle, startSector, size, ring);
    stm->s3 = 0;
    return stm;
}

extern int StmStartInner(Stm *);
extern void StmStopAndWait(Stm *);
extern void StmCloseFileAndWait(Stm *);
extern void StmCloseFileInner(Stm *);
extern void StmCloseFileAndWaitInner(Stm *);
extern void StmSetStartState(Stm *);
extern void StmStopInner(Stm *);
extern void StmStopAndWaitInner(Stm *);
extern Stm *StmAllocInner(CriVObj *, int);
extern void StmDeallocInner(Stm *);
extern void StmRequestOpenFileInner(Stm *, char *, int, int, long long);
extern int StmGetStateInner(Stm *);
extern int StmSetPosInner(Stm *, int);
extern void StmSetReadEndCallbackInner(Stm *, void (*)(void *), void *);

Stm *StmAlloc(CriVObj *ring, int select) {
    Stm *stm;
    StmEnterApi();
    stm = StmAllocInner(ring, select);
    StmLeaveApi();
    return stm;
}

Stm *StmAllocInner(CriVObj *ring, int select) {
    if (select < 256) {
        return StmAllocFromA(0, 0, 0, ring);
    }
    return StmAllocFromB(0, 0, 0, ring);
}

void StmDealloc(Stm *stm) {
    StmEnterApi();
    StmDeallocInner(stm);
    StmLeaveApi();
}

/* Blocks in StmStopAndWait until the stream is stopped, then calls StmCloseFileAndWait and clears the entry. */
void StmDeallocInner(Stm *stm) {
    if (stm == 0) {
        return;
    }
    StmStopAndWait(stm);
    StmCloseFileAndWait(stm);
    stm->used = 0;
    memset(stm, 0, 100);
}

void StmRequestOpenFile(Stm *stm, char *name, int openArg, int startSector, long long size) {
    StmEnterApi();
    StmRequestOpenFileInner(stm, name, openArg, startSector, size);
    StmLeaveApi();
}

void StmRequestOpenFileInner(Stm *stm, char *name, int openArg, int startSector, long long size) {
    StmLockEnter();
    stm->mStartSector = startSector;
    stm->size = size;
    stm->sectors = (size + 0x7ff) / 0x800;
    stm->mFileName = name;
    stm->mOpenArg = openArg;
    stm->mOpenRequested = 1;
    StmLockLeave();
}

void StmCloseFile(Stm *stm) {
    StmEnterApi();
    StmCloseFileInner(stm);
    StmLeaveApi();
}

void StmCloseFileInner(Stm *stm) {
    StmStop(stm);
    StmLockEnter();
    if (stm->mFileOpened == 1) {
        stm->mCloseRequested = 1;
    }
    stm->mOpenRequested = 0;
    StmLockLeave();
}

void StmCloseFileAndWait(Stm *stm) {
    StmEnterApi();
    StmCloseFileAndWaitInner(stm);
    StmLeaveApi();
}

void StmCloseFileAndWaitInner(Stm *stm) {
    StmStopAndWait(stm);
    StmCloseFile(stm);
    for (;;) {
        if (stm->mFileOpened == 0 && stm->mCloseRequested == 0) {
            return;
        }
        CriExecFsServer();
        if (gCriFsServerStage != 0) {
            OS_Sleep(1);
        }
    }
}

int StmGetState(Stm *stm) {
    int state;
    StmEnterApi();
    state = StmGetStateInner(stm);
    StmLeaveApi();
    return state;
}

int StmGetStateInner(Stm *stm) {
    return stm->state;
}

int StmSetPos(Stm *stm, int pos) {
    int result;
    StmEnterApi();
    result = StmSetPosInner(stm, pos);
    StmLeaveApi();
    return result;
}

int StmSetPosInner(Stm *stm, int pos) {
    stm->mSectorPos = pos;
    if (pos > stm->sectors) {
        stm->mSectorPos = stm->sectors;
    }
    return stm->mSectorPos;
}

void StmSetStartState(Stm *stm) {
    stm->mReadBytes = 0;
    stm->mRetryCount = 0;
    stm->state = (stm->sectors == 0) ? 3 : 2;
    stm->mReading = 0;
    stm->span.ptr = 0;
    stm->span.len = 0;
    stm->mStartPending = 1;
}

int StmStart(Stm *stm) {
    int result;
    StmEnterApi();
    result = StmStartInner(stm);
    StmLeaveApi();
    return result;
}

int StmStartInner(Stm *stm) {
    StmLockEnter();
    StmSetStartState(stm);
    stm->mReadSectorLimit = 0xfffff;
    StmLockLeave();
    return 1;
}

void StmStop(Stm *stm) {
    StmEnterApi();
    StmStopInner(stm);
    StmLeaveApi();
}

/* In state 2 with mReading == 1 the stop is only flagged (mStopRequested); otherwise state 1 at once. */
void StmStopInner(Stm *stm) {
    StmLockEnter();
    if (stm->state == 2 && stm->mReading == 1) {
        stm->mStopRequested = 1;
        if (stm->mStartPending == 1) {
            stm->mStartPending = 0;
        }
    } else {
        stm->state = 1;
    }
    StmLockLeave();
}

void StmStopAndWait(Stm *stm) {
    StmEnterApi();
    StmStopAndWaitInner(stm);
    StmLeaveApi();
}

/* Stops, then waits for state 1 with no span held, stepping CriExecFsServer (and OS_Sleep(1) while gCriFsServerStage).
 */
void StmStopAndWaitInner(Stm *stm) {
    StmStop(stm);
    for (;;) {
        if (stm->state == 1 && stm->span.ptr == 0) {
            return;
        }
        CriExecFsServer();
        if (gCriFsServerStage != 0) {
            OS_Sleep(1);
        }
    }
}

void StmSetReadEndCallback(Stm *stm, void (*func)(void *), void *arg) {
    StmEnterApi();
    StmSetReadEndCallbackInner(stm, func, arg);
    StmLeaveApi();
}

void StmSetReadEndCallbackInner(Stm *stm, void (*func)(void *), void *arg) {
    stm->cb = func;
    stm->cbarg = arg;
}
