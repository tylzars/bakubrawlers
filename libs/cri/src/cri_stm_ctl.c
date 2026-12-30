/* CRI stream control */
#include "cri_sj.h"
#include "cri_stm.h"
#include "cri_stm_ctl.h"
#include "cri_dev.h"
#include "cri_err.h"
#include "cri_adx_err.h"
#include "cri_adx_buf.h"

extern int gStmAdvancing;
Stm gStmPool[10];
StmGlob gStmGlob;

extern void StmCountBadRing(void);
extern void StmAdvance(Stm *);
extern void StmAdvanceRead(Stm *);
extern int StmTrySetFlag(void *);
extern int StmSetReadLimitsInner(Stm *, int, int);
extern void StmAdvanceAllInner(void);
extern void StmAdvanceDevsInner(void);

static void StmSetReadEndInner(Stm *stm, int sector);

void StmSetReadEnd(Stm *stm, int sector) {
    StmEnterApi();
    StmSetReadEndInner(stm, sector);
    StmLeaveApi();
}

static void StmSetReadEndInner(Stm *stm, int sector) {
    if (sector < 0) {
        sector = stm->sectors;
    }
    stm->mReadEndSector = sector;
}

void StmCountBadRing(void) {
    gStmGlob.mBadRingCount++;
}

static inline int tail(Stm *stm) {
    int limit = gStmGlob.mRetryLimit;
    if (limit >= 0 && stm->mRetryCount >= limit) {
        stm->state = 4;
        return 1;
    }
    if (stm->mRetryCount < 0x7fffffff) {
        stm->mRetryCount++;
    }
    return 0;
}

void StmAdvanceRead(Stm *stm) {
    void *handle = stm->mFile;
    CriVObj *io = stm->io;
    int state = CriDevGetState(handle);
    StmLockEnter();
    if (stm->mReading == 1) {
        if (state == 1) {
            int sectors;
            int sectorCount;
            CriSpan unused;
            CriSpan filled;
            CriSpan rest;
            stm->mReading = 0;
            StmLockLeave();
            sectors = stm->mReadSectors;
            CriSplitSpan(&stm->span, sectors << 11, &filled, &rest);
            io->vt->commit(io, 1, &filled);
            io->vt->put(io, 0, &rest);
            stm->mSectorPos += stm->mReadSectors;
            stm->mReadBytes += sectors << 11;
            stm->span.ptr = 0;
            stm->span.len = 0;
            sectorCount = stm->sectors;
            if (stm->mSectorPos == stm->mReadEndSector && stm->cb) {
                stm->cb(stm->cbarg);
            }
            if (stm->mSectorPos >= sectorCount) {
                stm->state = 3;
            } else if (!(stm->mReadSectorLimit > (unsigned) stm->mReadBytes >> 11)) {
                if (stm->mReadSectorLimit < 0xfffff) {
                    stm->state = 3;
                }
            }
            stm->mRetryCount = 0;
        } else if (state == 3) {
            stm->mReading = 0;
            StmLockLeave();
            io->vt->put(io, 0, &stm->span);
            stm->span.ptr = 0;
            stm->span.len = 0;
            if (CriDevIsAvailableRetry(stm->mFile) == 0) {
                stm->state = 4;
            } else {
                tail(stm);
            }
        } else {
            StmLockLeave();
        }
    } else {
        StmLockLeave();
    }
    if (stm->state == 4) {
        return;
    }
    StmLockEnter();
    if (stm->mReading == 0) {
        stm->mReading = 1;
        stm->span.ptr = 0;
        stm->span.len = 0;
        StmLockLeave();
        if (stm->mReadSuspended == 1 || stm->mStopRequested == 1) {
            stm->mReading = 0;
            return;
        }
        if (stm->sectors == 0) {
            stm->mReading = 0;
            stm->mReadSectors = 0;
            stm->state = 3;
            return;
        }
        if (io == 0 || io->vt == 0) {
            stm->mReading = 0;
            StmCountBadRing();
            return;
        }
        {
            int room = io->vt->size(io, 0);
            int count;
            CriSpan chunk;
            if (stm->mRingBytes - room >= stm->mReadThresholdBytes) {
                stm->mReading = 0;
                return;
            }
            io->vt->get(io, 0, stm->mMaxGetBytes, &chunk);
            count = chunk.len / 2048;
            if (stm->mReadEndSector - stm->mSectorPos <= count) {
                count = stm->mReadEndSector - stm->mSectorPos;
            }
            if (count >= stm->sectors - stm->mSectorPos) {
                count = stm->sectors - stm->mSectorPos;
            }
            if (count >= stm->mMaxReadSectors) {
                count = stm->mMaxReadSectors;
            }
            CriDevSetPos(stm->mFile, stm->mStartSector + stm->mSectorPos, 0);
            if (stm->mReadSectorLimit != 0xfffff) {
                int left = stm->mReadSectorLimit - stm->mReadBytes / 2048;
                if (count >= left) {
                    count = left;
                }
            }
            stm->mReadSectors = CriDevRead(stm->mFile, count, chunk.ptr);
            stm->span.ptr = chunk.ptr;
            stm->span.len = chunk.len;
            if (stm->mReadSectors > 0) {
                return;
            }
            io->vt->put(io, 0, &stm->span);
            stm->span.ptr = 0;
            stm->span.len = 0;
            stm->mReading = 0;
            if (CriDevGetState(stm->mFile) != 3) {
                return;
            }
            if (CriDevIsAvailableRetry(stm->mFile) == 0) {
                stm->state = 4;
                return;
            }
            tail(stm);
        }
    } else {
        StmLockLeave();
    }
}

void StmAdvance(Stm *stm) {
    if (stm->mReading == 0) {
        if (stm->mStopRequested == 1) {
            stm->mStopRequested = 0;
            if (stm->mStartPending == 0) {
                stm->state = 1;
            }
        }
        if (stm->mCloseRequested == 1) {
            if (stm->mFile) {
                void *oldHandle = stm->mFile;
                stm->mFile = 0;
                CriDevDeallocHandle(oldHandle);
            }
            StmLockEnter();
            stm->mCloseRequested = 0;
            stm->mFileOpened = 0;
            StmLockLeave();
        }
        {
            int justOpened;
            StmLockEnter();
            justOpened = 0;
            if (stm->mOpenRequested == 1) {
                if (stm->mOpenRequested == 1 && stm->mCloseRequested == 1) {
                    return;
                }
                if (stm->mFileOpened == 0) {
                    stm->mFileOpened = 1;
                    StmLockLeave();
                    justOpened = 1;
                    if (stm->mFile == 0) {
                        stm->mFile = CriDevAllocHandle(stm->mFileName, stm->mOpenArg, 0);
                        if (stm->mFile == 0) {
                            SendErrConcat("E02110501 adxstmf_stat_exec: can't open ", stm->mFileName);
                            stm->state = 4;
                            stm->mFileOpened = 0;
                            stm->mOpenRequested = 0;
                            return;
                        }
                    }
                }
                if (stm->mFileOpened == 1) {
                    long long size;
                    int nsec;
                    if (justOpened == 0) {
                        StmLockLeave();
                    }
                    if (stm->mOpenRequested == 1 && stm->mCloseRequested == 1) {
                        return;
                    }
                    if (stm->mOpenArg == 0) {
                        size = CriDevGetSize(stm->mFile);
                        if (size < 0) {
                            size = CriDevGetSizeByPath(stm->mFileName);
                        }
                        nsec = (size + 0x7ff) / 0x800;
                    } else {
                        CriDevSetPos(stm->mFile, 0, 2);
                        nsec = CriDevGetPos(stm->mFile);
                        size = nsec << 11;
                        CriDevSetPos(stm->mFile, 0, 0);
                    }
                    if (stm->size == 0x7ffff800LL) {
                        stm->size = size;
                        stm->sectors = nsec;
                    }
                    if (stm->mStartSector > nsec) {
                        stm->mStartSector = nsec;
                    }
                    if (stm->sectors + stm->mStartSector > nsec) {
                        int sectors = nsec - stm->mStartSector;
                        stm->sectors = sectors;
                        stm->size = (long long) sectors << 11;
                    }
                    StmSetPos(stm, 0);
                    stm->mOpenRequested = 0;
                    if (CriDevGetState(stm->mFile) == 3) {
                        SendErrConcat("E05072801 adxstmf_stat_exec: can't open ", stm->mFileName);
                        if (stm->mFile) {
                            void *failedHandle = stm->mFile;
                            stm->mFile = 0;
                            CriDevDeallocHandle(failedHandle);
                        }
                        stm->state = 4;
                        stm->mFileOpened = 0;
                        stm->mOpenRequested = 0;
                        return;
                    }
                }
            } else {
                StmLockLeave();
            }
        }
        if (stm->mStartPending == 1) {
            stm->mStartPending = 0;
        }
    }
    if (stm->state == 2 && stm->mFileOpened == 1 && stm->mOpenRequested == 0) {
        StmAdvanceRead(stm);
    }
}

void StmAdvanceAll(void) {
    StmEnterApi();
    StmAdvanceAllInner();
    StmLeaveApi();
}

void StmAdvanceAllInner(void) {
    int i;
    Stm *stm;
    if (StmTrySetFlag(&gStmAdvancing) == 0) {
        return;
    }
    stm = gStmPool;
    for (i = 0; i < 10; i++, stm++) {
        if (stm->used == 1) {
            StmAdvance(stm);
        }
    }
    gStmGlob.mAdvancing = 0;
}

void StmAdvanceDevs(void) {
    StmEnterApi();
    StmAdvanceDevsInner();
    StmLeaveApi();
}

void StmAdvanceDevsInner(void) {
    CriDevAdvanceAll();
}
void StmNopAdvanceHook(void) {}

int StmSetReadLimits(Stm *stm, int threshold, int maxBytes) {
    int result;
    StmEnterApi();
    result = StmSetReadLimitsInner(stm, threshold, maxBytes);
    StmLeaveApi();
    return result;
}

int StmSetReadLimitsInner(Stm *stm, int threshold, int maxBytes) {
    stm->mReadThresholdBytes = threshold;
    stm->mMaxGetBytes = maxBytes;
    return 1;
}

/* The shared CRI lock: CriAdxLockEnter / CriAdxLockLeave are CriLockEnter1 / CriLockLeave1 (cri_adx_buf.c). */
void StmLockEnter(void) {
    CriAdxLockEnter();
}
void StmLockLeave(void) {
    CriAdxLockLeave();
}
int StmTrySetFlag(void *flag) {
    return CriTrySetFlag(flag);
}
void StmEnterApi(void) {
    CriAdxApiEnter();
}
void StmLeaveApi(void) {
    CriAdxApiLeave();
}
