#ifndef CRI_STATE_H
#define CRI_STATE_H

#include "cri_sj.h"
#include "cri_snd_out.h"

typedef struct CriLock {
    int pad0;
    int f4;
    volatile int cnt;
} CriLock;
typedef struct CriHook {
    void (*post)(int);           /* 0x00 */
    int preArg;                  /* 0x04 */
    void (*pre)(int);            /* 0x08 */
    int postArg;                 /* 0x0c */
} CriHook;
typedef struct Ch {
    signed char used;
    unsigned char flags;
    signed char nch, ncnt, mMonoToStereo;
    unsigned char mResizePercent, mState;
    signed char mRateCode;
    int pad8;
    short mSampleRate, mOutputBits;
    CriVObj *src[2];      /* 0x10 */
    short mVolume;
    short mPan[2];
    short pad1e;
    SndOut *pl[2];        /* 0x20 */
    short *mResizeBuf;           /* 0x28 */
    unsigned short mBufferedBytes, mBufReadPos, mBufWritePos, mResizeSamples;
} Ch;
typedef struct ChGlob {
    Ch ch[4];
    short *tmp;           /* 0xd0 */
    int mNumChannelIds;                /* 0xd4 */
    unsigned char ids[8]; /* 0xd8 */
    unsigned char use[8]; /* 0xe0 */
    void (*mAllocIdCallback)(unsigned char *); /* 0xe8 */
} ChGlob;
typedef struct CriLockCtl {
    int pad0, pad4;
    volatile int cnt;
    int active;
    int unused10[3];
} CriLockCtl;
#endif
