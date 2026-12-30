/* the ADX player object (cri_adx_obj.c, cri_adx_ctrl.c, cri_adx_ctrl2.c) */
#ifndef CRI_ADX_H
#define CRI_ADX_H

#include "cri_sj.h"
#include "cri_state.h"
#include "cri_stm.h"
#include "cri_stm_c.h"

typedef struct Adx {
    signed char used;      /* 0x00 */
    signed char state;     /* 0x01 */
    signed char mode;      /* 0x02 */
    signed char nch;       /* 0x03 */
    CriStm *mDecoder;             /* 0x04 */
    Stm *stm;              /* 0x08 */
    Ch *mOutput;                /* 0x0c */
    CriVObj *mStreamRing;         /* 0x10 */
    CriVObj *mSource;           /* 0x14 */
    CriVObj *ch[2];        /* 0x18 */
    char *mStreamBuf;             /* 0x20 */
    int mStreamBufSize, mStreamBufExtra;
    char *mDecodeBuf;             /* 0x2c */
    int mDecodeRingSamples, mDecodeStrideSamples, mExecRate;
    short mStreamBufSectors, mReadThresholdSectors, mVolume, mPan[2], s46;
    int mMaxDecodeSamples, mLoopCount, mLoopPadBytes;
    int i54, i58, i5c;
    short mErrorCode, pad62;
    int i64;
    short s68, s6a;
    signed char mLoopFlag, b6d, b6e, b6f;
    signed char mHoldStart, mReady, mHoldOutput, b73;
    void *p74;
    CriVObj *p78[2];
    CriVObj *p80[2];
    int i88, mLoopEndSector, mEndSample;
    void *mStmHook;
    signed char mChainFlag, b99, b9a, b9b;
    int i9c, ia0, mChainedSamples;
    signed char mOpenPending, mUseHeaderLevels, baa, bab;
    char *mNameBuf;             /* 0xac */
    char *mFileName;             /* 0xb0 */
    int mOpenArg, mStartSector, mSectorCount, mLoopStopBytes;
} Adx;                     /* 0xc4 */

typedef struct Hdr {
    int w0;
    int mEntryCount;
    struct {
        int mOffset, b;
    } mEntries[1];
} Hdr;

typedef struct Glob {
    void (*mOutputDoneCallback)(int);
    int mAdxDoneArg;
    void (*mAdxDoneCallback)(int);
    int mEndArg;
    void (*mEndCallback)(int);
    int mStartArg;
    void (*mStartCallback)(int);
    int mOutputDoneArg;
    int pad20;
    int mStage;
    int mExecRate, i2c;
} Glob;

#endif
