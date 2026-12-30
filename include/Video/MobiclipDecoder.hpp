#pragma once
// Mobiclip player internals shared by MobiclipDecoder.cpp and MobiclipFile.cpp.
#include "types.h"
#include "Video/MobiclipCodeTable.hpp"
#include "Video/MobiclipContext.hpp"

extern "C" {
struct Src;
struct Src {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual int read(u8 *, u32);
    virtual void adv();
};
struct Chan {
    u8 d[0x14f8];
};
struct P {
    Src *src;
    int pad4;
    s8 mFormatLetter;              // 0x08
    s8 mFormatDigit;              // 0x09
    u8 pada[2];
    u32 frames;         // 0x0c
    u32 mWidth;
    u32 mHeight;
    u8 pad18[4];
    u16 mAudioType;
    u16 mChannels;
    u32 mAudioRate;
    u8 pad24[0x34 - 0x24];
    Ctx *ctx;           // 0x34
    int (*mDecodeFunc)(Ctx *);
    void *mConvertPlaneY, *mConvertPlaneC, *mConvertDest;
    u32 mConvertStride;
    u32 mConvertWidth, mConvertHeight, mConvertTable;
    u8 *mAudio;
    void **mPlaneY, **mPlaneC, **mPlaneCoefficientScales;
    void *mFilteredPlaneY, *mFilteredPlaneC;
    u8 *mBuf[2];
    u32 mFrameSize[2];
    u32 mFrameOffset[2];
    u32 mAudioBlockCount[2];
    int mBufIndex;
    u32 pad94;
    u32 mAdvancedFrames, mConsumedFrames, mDecodedFrames, mAdpcmStatePending, mNumPlanes;
    u32 mPlaneIndices[6];
    u32 mConvertPlaneIndex, mFrameAudioBlockCount, mAudioBlocksRead, mAudioChannelIndex;
};
}
