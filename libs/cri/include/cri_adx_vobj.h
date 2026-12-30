#ifndef CRI_ADX_VOBJ_H
#define CRI_ADX_VOBJ_H

#include "cri_adx_vol.h"
#include "cri_mem_blk.h"
#include "cri_fader.h"
typedef struct PoolCfg {
    int w0, mNch, w8, mTrackCount, w10;
    signed char mDuckRole, b15, b16, b17;
    int mUseCrossFade, mUseAix, mUseAhx, mForceMono;
} PoolCfg;

typedef struct PoolEnt {
    CriMemBlk *mBlk;                     /* 0x00 */
    signed char mFadeState;                   /* 0x04 */
    signed char mode;                 /* 0x05 */
    short pad6;
    CriFader *mFader;                      /* 0x08 */
} PoolEnt;

/* a start request: kind picks the CriMemBlkVt start function and the members it takes */
typedef struct CriStartReq {
    int kind;                         /* 0x00 */
    char *name;                       /* 0x04, kinds 0 and 1 */
    int part, no;                     /* 0x08, kind 2 */
    void *buf;                        /* 0x10, kind 3 */
    int size;                         /* 0x14, kind 3 */
    Hdr *hdr;                         /* 0x18, kind 4 */
    int idx;                          /* 0x1c, kind 4 */
    int off, len;                     /* 0x20, kind 1 */
} CriStartReq;                        /* 0x28 */

/* the sound object (PoolObjInit, cri_adx_vobj.c; its fades are in cri_fade_grp.c) */
struct PoolObj {
    CriMemBlk *slot[2];               /* 0x00 */
    CriMemBlk *cur;                   /* 0x08 */
    CriMemBlk *prev;                  /* 0x0c */
    int idx;                          /* 0x10 */
    int prevIdx;                      /* 0x14 */
    PoolEnt ent[2];                   /* 0x18 */
    CriStartReq req;                  /* 0x30 */
    int mInitialized, mInitializing;                     /* 0x58 */
    int i60;
    int mUseCrossFade, mPaused;                     /* 0x64 */
    int mStartHeld, i70;
    char *mAhxWork;                        /* 0x74 */
    char *mNameBuf;                        /* 0x78 */
    int i7c;
    PoolCfg cfg;                      /* 0x80 */
    int cnt;                          /* 0xa8 */
    signed char state;                /* 0xac */
    int mFadeOutFrameCount, mFadeInFrameCount, mVolumeFrameCount, mFadeDelay, mFadeHoldFrameCount, mVolume;
    int *mTrackVolumes;                         /* 0xc8 */
    int mVolumeOffset, mOffsetChanged;
    int mNextVolume, mHasNextVolume;
    PoolObjCb mFadeCallback;                     /* 0xdc */
};                                    /* 0xe0 */

typedef struct Pool {
    PoolObj *slot[4];        /* 0x00 */
    CriDuck *mDuck;             /* 0x10 */
    CriDuck mDuckBuf;            /* 0x14 */
    int cnt;             /* 0x74 */
    int mInitializing;
    int mExecMainId;
    void (*mBeforeCallback)(int);
    int mBeforeArg;
    void (*mAfterCallback)(int);
    int mAfterArg;
} Pool;

int PoolObjInit(PoolObj *obj, PoolCfg *cfg, char *buf, int size);
void PoolObjReleaseParts(PoolObj *obj);
int PoolObjIsInit(PoolObj *obj);
void PoolObjStart(PoolObj *obj, const char *fileName);
void PoolObjStop(PoolObj *obj);
void PoolObjPause(PoolObj *obj, int paused);
int PoolObjGetStatePause(PoolObj *obj);
int PoolObjGetState(PoolObj *obj);
int PoolObjGetDuckRole(PoolObj *obj);
void PoolObjSetVolume(PoolObj *obj, int volume);
void PoolObjSetFadeOutFrames(PoolObj *obj, int frames);
void PoolObjSetFadeInFrames(PoolObj *obj, int frames);
void PoolObjSetVolumeFrames(PoolObj *obj, int frames);
void PoolObjSetFadeDelay(PoolObj *obj, int delay);
void PoolObjSetFadeHoldFrames(PoolObj *obj, int frames);
void PoolObjAttachAhx(PoolObj *obj);
void PoolObjDetachAhx(PoolObj *obj);
Adx *PoolObjGetAdx(PoolObj *obj, int index);
int PoolObjGetAdxCount(PoolObj *obj);

#endif
