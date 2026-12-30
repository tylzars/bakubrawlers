#ifndef CRI_ADX_VOL_H
#define CRI_ADX_VOL_H

#include "cri_mem_blk.h"
#include "cri_fader.h"

typedef struct CriDuck {
    struct Pool *pool;                       /* 0x00, the owning Pool: its slot[4] are read in CriDuckAdvance */
    CriFader *mFader;
    CriFader mFaderWork;
    int mEnabled;
    signed char mState;
    int mDuckFrameCount, mReleaseFrameCount, mDuckDepth;
} CriDuck;

void CriMemBlkReset(CriMemBlk *blk);
CriDuck *CriDuckCreate(CriDuck *duck, unsigned size);
void CriDuckDestroy(CriDuck *duck);
int CriDuckInit(CriDuck *duck);
void CriDuckRelease(CriDuck *duck);
void CriDuckDisable(CriDuck *duck);
int CriAfsGetFileRange(int part, int fileNo, char *name, int *openArg, int *startSector, int *sectorCount);
int CriDuckIsEnabled(CriDuck *duck);
int CriDuckGetState(CriDuck *duck);
int CriDuckGetVolume(CriDuck *duck);
void CriDuckSetPool(CriDuck *duck, void *pool);
void CriDuckAdvance(CriDuck *duck);
int FindFourBytes(char *buf, int length, short *out);
void AdxNopStartHook(void *o);
void AdxNopStopHook(void *o);
void AdxNopRateHook(void *o, int rate);
void AdxNopDeallocHook(void *o);
void CriNopInitHookBeforeRna(void);
void CriNopFinishHookBeforePool(void);
void CriNopFsServerHook(void);
void CriNopInitHookAfterRna(void);
void CriNopFinishHookAfterPool(void);
void *AdxNopCreateStmHook(void *o);

#endif
