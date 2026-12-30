/* stream objects (cri_stm.c) and their control (cri_stm_ctl.c) */
#ifndef CRI_STM_H
#define CRI_STM_H

#include "cri_state.h"
#include "cri_sj.h"
#include "cri_stm_c.h"

typedef struct Stm {
    signed char used;      /* 0x00 */
    signed char state;     /* 0x01 */
    signed char mReading;
    signed char s3;
    CriVObj *io;           /* 0x04 */
    void *mFile;              /* 0x08 */
    int mStartSector;                 /* 0x0c */
    long long size;        /* 0x10 */
    int sectors;           /* 0x18 */
    int mMaxGetBytes, mReadThresholdBytes, mReadSectors;
    CriSpan span;          /* 0x28 */
    int mMaxReadSectors, mReadEndSector;
    int mReadBytes;
    void (*cb)(void *);    /* 0x3c */
    void *cbarg;
    int mRingBytes;
    signed char mReadSuspended, mOpenRequested, mCloseRequested, mStartPending, mStopRequested, mFileOpened;
    short pad4e;
    int mRetryCount;
    char *mFileName;
    int mOpenArg, mSectorPos;
    unsigned mReadSectorLimit;
} Stm;

typedef struct StmGlob {
    int pad0;
    int mAdvancing;
    int idxA;
    int refs;
    int mRetryLimit;
    int mBadRingCount;
} StmGlob;

int CriStmGetTotalSamples(CriStm *stm);
int CriStmGetNumLoops(CriStm *stm);
int CriStmGetLoopStartSample(CriStm *stm);
int CriStmGetLoopStartByte(CriStm *stm);
int CriStmGetLoopEndSample(CriStm *stm);
int CriStmGetLoopEndByte(CriStm *stm);
int CriStmGetDefaultVolume(CriStm *stm);
int CriStmGetDefaultPan(CriStm *stm, int channel);
void *CriStmGetHeaderCopy(CriStm *stm);
void CriStmSaveSlotValues(CriStm *stm);
void CriStmRestoreSlotValues(CriStm *stm);
int CriStmGetIgnoreTotalSamples(CriStm *stm);
int StmPoolAddRef(void);
void StmPoolReleaseRef(void);
Stm *StmAlloc(CriVObj *ring, int select);
void StmDealloc(Stm *stm);
void StmRequestOpenFile(Stm *stm, char *name, int openArg, int startSector, long long size);
void StmCloseFile(Stm *stm);
int StmGetState(Stm *stm);
int StmSetPos(Stm *stm, int pos);
int StmStart(Stm *stm);
void StmStop(Stm *stm);
void StmSetReadEndCallback(Stm *stm, void (*func)(void *), void *arg);

#endif
