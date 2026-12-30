#pragma once

#include "global.h"
#include "types.h"

// Sub-screen alpha-blend fade helper (0x10 bytes).
class BattleBlend {
public:
    /* 04 */ u8 mRaiseCount;
    /* 05 */ u8 mLevel;
    /* 06 */ u16 mLowerCount;
    /* 08 */ s16 mWobble;
    /* 0a */ u8 mWobbleFrames;
    /* 0b */ u8 mFalling;
    /* 0c */ u16 mPeriod;
    /* 0e */ u8 mMin;
    /* 0f */ u8 mMax;
    /* 10 */

    BattleBlend(u16 period, u8 min, u8 max);
    virtual ~BattleBlend();
    void RaiseLevel(); // mLevel + 1 on every mPeriod-th call, capped at mMax
    void UpdateWobble();
    BOOL LowerLevel(); // mLevel - 1 down to mMin; TRUE on every call; also zeroes mRaiseCount
    void WriteBlendAlpha();
};
