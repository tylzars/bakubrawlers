#pragma once

#include "types.h"

// State of the video decoder.
struct Ctx {
    /* 000 */ u8 *ptr; // the data being decoded
    /* 004 */ u32 mWidth;
    /* 008 */ u32 mHeight;
    /* 00c */ void *mPlanesY[6];
    /* 024 */ void *mPlanesC[6];
    /* 03c */ u32 mCodeTable;
    /* 040 */ u32 mAltCodeTable;
    /* 044 */ u32 mClampTable;
    /* 048 */ u8 pad48[0x3b4 - 0x48];
    /* 3b4 */ void *mCoefficientScale;
};
