#ifndef CRI_MEM_BLK_H
#define CRI_MEM_BLK_H

#include "cri_adx.h"

/* CRI audio: CriMemBlk, a 0xc-byte object with a vtable around one Adx object (its other functions are in
   cri_adx_vol.c) */
typedef struct CriMemSrc {
    int mNch;                            /* 0x00 */
    int mTrackCount;                            /* 0x04 */
    int mForceMono;                            /* 0x08 */
} CriMemSrc;

/* vtable gCriMemBlkVt: CriMemBlkAllocAdx, CriMemBlkDeallocAdx, CriMemBlkRequestStartFile,
   CriMemBlkRequestStartFileRange here, then CriMemBlkStartAfs.. CriMemBlkGetAdx (cri_adx_vol.c) */
typedef struct CriMemBlkVt CriMemBlkVt;

typedef struct CriMemBlk {
    const CriMemBlkVt *vt;            /* 0x00, gCriMemBlkVt, set by CriMemBlkReset */
    Adx *adx;                         /* 0x04, the Adx object from AdxAlloc / AdxAllocNch1 */
    int mNch;                          /* 0x08 */
} CriMemBlk;

struct CriMemBlkVt {
    int (*mAllocAdx)(CriMemBlk *, CriMemSrc *, void *, int);
    void (*mDeallocAdx)(CriMemBlk *);
    void (*mRequestStartFile)(CriMemBlk *, const char *);
    void (*mRequestStartFileRange)(CriMemBlk *, const char *, int, int);
    void (*mStartAfs)(CriMemBlk *, int, int);
    void (*mStartBuf)(CriMemBlk *, void *, int);
    void (*mStartHdrEntry)(CriMemBlk *, Hdr *, int);
    void (*mStop)(CriMemBlk *);
    void (*mPause)(CriMemBlk *, int);
    int (*mGetStatePause)(CriMemBlk *);
    int (*mGetState)(CriMemBlk *);
    void (*mSetVolume)(CriMemBlk *, int);
    int (*mGetVolume)(CriMemBlk *);
    void (*mSetTrackVolume)(CriMemBlk *, int, int);
    int (*mGetTrackVolume)(CriMemBlk *, int);
    void (*mSetLoopFlag)(CriMemBlk *, int);
    Adx *(*mGetAdx)(CriMemBlk *);
};

CriMemBlk *CriMemBlkCreate(void *work, unsigned size);
void CriMemBlkDestroy(CriMemBlk *blk);
int CriMemBlkAllocAdx(CriMemBlk *blk, CriMemSrc *cfg, void *work, int size);
void CriMemBlkDeallocAdx(CriMemBlk *blk);
void CriMemBlkRequestStartFile(CriMemBlk *blk, const char *name);
void CriMemBlkRequestStartFileRange(CriMemBlk *blk, const char *name, int offset, int length);

#endif
