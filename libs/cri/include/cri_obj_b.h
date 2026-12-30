/* shared declarations of the CRI objects */
#ifndef CRI_OBJ_B_H
#define CRI_OBJ_B_H

#include "cri_adx_player.h"
#include "cri_slot.h"
#include "cri_ahx_play.h"

struct CriObj {
    short used;                       /* 0x00 */
    short s2;
    int state;                        /* 0x04 */
    struct CriSlot *mSlot;                /* 0x08 */
    signed char mEncodingType;                    /* 0x0c */
    signed char mBitsPerSample, mChannelCount, mBlockSize;              /* 0x0d.. */
    int mBlockSamples, mSampleRate, mTotalSamples;
    short mCutoffHz;
    short pad1e;
    int i20;
    short mLoopCount, s26;
    int mLoopStartSample, mLoopStartByte, mLoopEndSample, mLoopEndByte;
    int i38;
    short *mPcmBuf;                       /* 0x3c */
    int mPcmBufSamples, mPcmStride;
    unsigned char *mInput;               /* 0x48 */
    int mInputBlocks;
    int mJobChannels, mJobBlockSize, mJobBlockSamples;
    short *mJobPcm;                       /* 0x5c */
    int mJobPcmSamples, mJobPcmStride;
    int mWritePos, mWriteSpace, mSamplesRemaining;
    int i74;
    CriObjPrepareCb mPrepareCallback;             /* 0x78 */
    void *mPrepareArg;
    CriObjDoneCb mDoneCallback;                /* 0x80 */
    void *mDoneArg;
    int mDecodedTotal, mNextWritePos, mDecodedSamples, mDecodedBytes;
    short mFormat, mDefaultFormat;
    short pad9c[2];
    short mKeySeed, mKeyMul, mKeyAdd, mSavedKeySeed, mSavedKeyMul, mSavedKeyAdd;
    short mSavedHistory[2];                     /* 0xac */
    short mSavedHistory2[2];                     /* 0xb0 */
    CriPlay *mAhx;                     /* 0xb4, the AHX player attached by func_0204bdfc */
    int mMaxSamples;
    int nstep;                        /* 0xbc */
    int mAinfLength;
    signed char mAinfData[16];
    short mDefaultVolume, mDefaultPan, mDefaultPan2;
    short padda;
    int mReportedBytes, ie0;
    void (*mProgressCallback)(int, int, int);
    int mProgressArg;
};                                    /* 0xec */

#endif
