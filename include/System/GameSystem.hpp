#pragma once

#include "global.h"
#include "types.h"

// Game system singleton. main() calls Init (one-time start-up) and then
// Run (the endless main loop); mFrame counts scene updates since Run started.
// CheckSleepAndCardPull, called every pass of Run and in its halt loop, tests bit 15 of PAD_KEY_EXT_SHARED: while
// it is set, if a save is running (SaveManager::mBusy) or WirelessManager::mState is non-zero it calls
// PM_SetBackLight(2, 0) once and clears mInputEnabled, otherwise it calls PM_GoSleepMode(0xc, 0, 0); when the bit is
// clear and mInputEnabled is 0 it passes mBackLight0 / mBackLight1 back to PM_SetBackLight(0 / 1, ...) and sets
// mInputEnabled; then it calls CARD_TerminateForPulledOut if CARD_IsPulledOut (card_pullout.c) returns non-zero.
class GameSystem {
public:
    /* 00 */ s32 mBackLight0; // (st & 8) != 0 of the status PM_GetBackLight reads in Init (stored through this);
 // CheckSleepAndCardPull passes it back as PM_SetBackLight(0, mBackLight0)
    /* 04 */ s32 mBackLight1; // (st & 4) != 0 of the same read; CheckSleepAndCardPull passes it back as
 // PM_SetBackLight(1, mBackLight1)
    /* 08 */ u8 mResetHoldFrames; // passes of Run with every RESET_KEYS key down (IsDown), capped at 3; at 3 Run resets
                                  // (see RESET_KEYS)
    /* 09 */ u8 mInputEnabled; // passed to InputManager/TouchManager::Update (0 = no keys or touch);
                               // CheckSleepAndCardPull also clears and sets it (see above)
    /* 0a */ u8 mExtraFrames; // extra frames (full scene updates) done this pass before the regular one, up to
                              // mFrameInterval - 1; never runs in this build (mMinInterval = mMaxInterval = 1)
    /* 0b */ u8 mMinInterval; // lower bound of mFrameInterval; Init sets this and mMaxInterval to 1 and nothing writes
                              // them again, so mFrameInterval is always 1
    /* 0c */ u8 mMaxInterval; // upper bound of mFrameInterval (1 in this build, see mMinInterval)
    /* 0d */ u8 mFrameInterval;
    /* 0e */ PAD(0x0e, 0x10);
    /* 10 */ u32 mFrame;
    /* 14 */ u8 mHalted; // set by MessageScreen's constructor (kinds 0 and 1); Run then stops updating scenes and loops
                         // on CheckSleepAndCardPull, the frame wait and the wireless and sound updates
    /* 15 */ u8 mWirelessWaitFrames; // frame waits (FrameTask::WaitFrame) Run spent this pass for
                                     // WirelessManager::mHasNewRecvBlocks in a wireless mode; BattleCardModel::Update
                                     // runs this + 1 passes
    /* 16 */ PAD(0x16, 0x18);
    /* 18 */

#ifdef GAME_SINGLETON_CTORS
    // As Game.cpp saw the class: an empty constructor, so its copies of the singleton objects join guard first.
    GameSystem() {}
#endif
    ~GameSystem(); // out of line in Game.cpp

    static GameSystem &Get() {
        static GameSystem instance;
        return instance;
    }
    const char *GetLanguageSuffix(); // suffix appended to file names ("%s_%s"): gLanguageSuffixes[gGameData.mLanguage],
                                     // NULL (no suffix) for 0
    void Init();
    void Run();
    void CheckSleepAndCardPull();
};
