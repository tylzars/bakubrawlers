#ifndef CRI_ADX_HDRPARSE_H
#define CRI_ADX_HDRPARSE_H

#include "cri_types.h"

typedef struct CriHdrLoop {           /* 0x14 bytes */
    short w0, w2;
    int mStartSample, mStartByte, mEndSample, mEndByte;
} CriHdrLoop;

typedef struct CriHdrChannel {           /* 0xc bytes */
    short w0, w2;
    signed char b4, b5, b6, b7, b8, b9, ba, bb;
} CriHdrChannel;

typedef struct CriHdr {
    signed char mEncodingType, mBlockSize, mBitsPerSample, mNumChannels;    /* 0x00 */
    int mSampleRate;
    int mTotalSamples;
    unsigned short mCutoffHz;
    short mNumLoops;                      /* 0x0e */
    CriHdrLoop mLoops[1];                  /* 0x10 */
    union {
        CriHdrChannel b[2];              /* 0x24 */
        Pair16 pairs[6];           /* the same bytes, copied by pairs into the player */
    } u;
    signed char mVersion, mKeyType;
    short pad3e;
} CriHdr;

int CriHdrParse(unsigned char *src, int size, int *outsize, CriHdr *dst);

#endif
