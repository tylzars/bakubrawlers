#pragma once

#include "Battle/BattleBase.hpp"
#include "Battle/BattleBlend.hpp"

class ConfrontBg01 : public BattleBase {
public:
    /* 68 */ u8 mSoundTimer;
    /* 69 */ u8 mTouchHoldTimer;
    /* 6a */ u16 mSoundPitch;
    /* 6c */ u32 mDistanceSum; // stylus distance summed over hit frames; zeroed at the limit and on frames with no hit
    /* 70 */ BattleData *mData;
    /* 74 */ BattleBlend *mBlend;
    /* 78 */

    ConfrontBg01();
    virtual ~ConfrontBg01();
    /* 24 */ virtual void Init(BattleData *data, u32 mode);
    /* 28 */ virtual void LoadGraphics();
    /* 2c */ virtual void InitSubScreen();
    /* 30 */ virtual BOOL UpdateIntro();
    /* 34 */ virtual void UpdateEmblems();
    /* 38 */ virtual BOOL UpdateOutro();
    /* 3c */ virtual void Draw();
    /* 40 */ virtual u8 UpdateTouch(int pushBelowHalf);
    /* 44 */ virtual void OnPush(int index, u16 count);
};
