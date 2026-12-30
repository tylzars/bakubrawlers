#pragma once

#include "global.h"
#include "types.h"

// Parameters of the microphone's automatic sampling (same layout as the microphone library's MICAutoParam).
struct MicAutoParam {
    /* 00 */ u32 mType;
    /* 04 */ void *mBuffer;
    /* 08 */ u32 mSize;
    /* 0c */ u32 mRate;
    /* 10 */ u32 mLoop;
    /* 14 */ void *mCallback;
    /* 18 */ void *mArg;
    /* 1c */
};

// Microphone input: starts sampling and turns the level into a blow flag with edge events.
class MicManager {
public:
    /* 00 */ u32 mTime;
    /* 04 */ MicAutoParam mParam;
    /* 20 */ u8 mActive;
    /* 21 */ u8 mHold;
    /* 22 */ u8 mBlowing;
    /* 23 */ u8 mPrevBlowing;
    /* 24 */ u8 mEvents;
    /* 25 */ PAD(0x25, 0x28);

    MicManager() {
        mActive = 0;
    }
    ~MicManager();

    static MicManager &Get() {
        static MicManager instance;
        return instance;
    }

    void Init();
    u8 StartSampling();
    void StopSampling();
    void ResetTimeAndEvents();
    void Update();
};
