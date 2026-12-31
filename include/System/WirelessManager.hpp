#pragma once

#include "global.h"
#include "types.h"

// Argument handed to the callbacks of the wireless library (its WM callback structures: the first two
// words are the API id and the error code, the rest depends on the call that completed).
struct WmCallbackArg {
    /* 00 */ u16 mApiId;
    /* 02 */ u16 mResult; // 0 = success
    /* 04 */ u16 mMpStateCode;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mStateCodeOrChannel;
    /* 0a */ u16 mTestResultOrBlockIndex;
    /* 0c */ u8 *mData;
    /* 10 */ u16 mDataSizeOrConnectArg;
    /* 12 */ u16 mSenderIndex;
    /* 14 */ u8 mJoinData[24];
};

#define WM_ENTRY_SIZE 0xc0 // one scanned/listed network record (the wireless library's WMBssDesc with its game info)
#define WM_ENTRY_COUNT 12

// Status of the last wireless library call (WirelessManager::mCallStatus, also written as
// gWirelessStateView.mCallStatus). Update starts the current mState's next call when it is WM_CALL_DONE, and on
// WM_CALL_FAILED (outside mState 9) calls RequestReset and sets mState 9 (unless it is 8). 2 (set with mState 6 by the
// parent callback's event 7) is never read and stays a literal.
#define WM_CALL_DONE                                                                                                   \
    0 // the last call completed (its callback succeeded, or TestNextChannel ran out of
                                   // channels) and nothing is pending
#define WM_CALL_SCAN_REQUESTED 1 // RequestScan issued the scan; Update (mState 4) then runs UpdateScanResultTimers
#define WM_CALL_JOINED                                                                                                 \
    3 // StartMPCallback sets it when it moves mState 5 (Join) to 7; JoinCallback then skips
                                   // RequestStartMP
#define WM_CALL_PENDING 4 // a call was issued and its callback has not run yet
#define WM_CALL_STOPPED 5 // StopCallback succeeded (mState 0); Update in mState 9 sets it every frame
#define WM_CALL_FAILED                                                                                                 \
    6 // a call or its callback failed, or the mExchangeTimer countdown ran out. BattleShoot and
                                   // BattleCommand write it on purpose (mRequest 2 while gGameData.mWireless is
                                   // set) to send Update down this path; nothing has failed there

// Scan result of one beacon (the wireless library's WMBssDesc followed by its game info), as far as it is read.
struct WmEntry {
    /* 00 */ PAD(0x00, 0x04);
    /* 04 */ u8 mBssid[6];
    /* 0a */ PAD(0x0a, 0x3c);
    /* 3c */ u16 mGameInfoSize;
    /* 3e */ PAD(0x3e, 0x44);
    /* 44 */ u32 mGameId;
    /* 48 */ PAD(0x48, 0x4b);
    /* 4b */ u8 mAttribute;
    /* 4c */ PAD(0x4c, 0xc0);
};

// Singleton, constructed on first use. It drives the DS wireless library
// (local multiplayer: scanning for parents, joining; port 0xc carries 4-byte messages and command words (QueueSend /
// SendNext / Send, RecvCallback); port 0xd carries the per-frame exchange of 0x20-byte blocks (SetSendBlock,
// UpdateExchange, GetRecvBlock)); the library calls at
// are the wireless (WM) library, not CARD.
class WirelessManager {
public:
    /* 0000 */ // vptr
    /* 0004 */ u32
        mParentCallback; // set by StartParent, called with (arg->mDataSizeOrConnectArg, arg->mJoinData) on event 7 of
                         // the parent callback ParentEventCallback; the only StartParent call passes 0, so it
    // never runs in this build
    /* 0008 */ WmEntry mScanResults[WM_ENTRY_COUNT]; // collected scan results
    /* 0908 */ WmEntry
        mScanSnapshot[WM_ENTRY_COUNT]; // snapshot handed to the game; ArenaScene reads it as gScanSnapshot
    /* 1208 */ u16 mScanResultTimers[WM_ENTRY_COUNT]; // per mScanResults slot: 300 when stored, counted down by
                                                      // UpdateScanResultTimers; 0 = slot free
    /* 1220 */ u16 mSendBlockIndex;
    /* 1222 */ u16 mTestedChannel; // 1-based channel TestNextChannel last passed to WM_MeasureChannel; StartChannelTest
                                   // resets it to 0
    /* 1224 */ u16 mMinTestResult;
    /* 1226 */ u16 mParentChannel;
    /* 1228 */ volatile u8 mState; // 0 off, 1 started, 2 parent starting, 3 channels measured, 4 scanning, 5 joining,
                                   // 6 connected as parent, 7 joined, 8 stopping, 9 failed; also read as
                                   // gWirelessStateView.mState / gWirelessState (IsWirelessMode tests 6 and 7)
    /* 1229 */ u8 mJoinIndex;
    // WM_CALL_* result of the last library call; also FAILED on the exchange timeout and from BattleShoot /
    // BattleCommand, STOPPED every frame in mState 9, and 2 with mState 6 (ParentEventCallback; never read). Written as
    // gWirelessStateView.mCallStatus by the other units
    /* 122a */ u8 mCallStatus;
    // 1 when SendCallback runs (command-word sends too), on event 0xa and when Send is refused; SendNext clears it
    /* 122b */ u8 mSendIdle;
    /* 122c */ u8 mExchangeStarted;
    /* 122d */ u8 mMaxJoinedCount;
    /* 122e */ u8 mJoinedCount;
    /* 122f */ u8 mPaused; // Update skips UpdateExchange and SendNext while set; QueueSend still sends at once
    /* 1230 */ u8 mResumeNeededMask;
    /* 1231 */ u8 mJoinData[24];
    /* 1249 */ u8 mRecvWriteIndex; // the received ring (sWmWorkB.mRecv) is written but never read in this build
    /* 124a */ u8 mUnk_124a;
    /* 124b */ u8 mSendWriteIndex;
    /* 124c */ u8 mSendReadIndex;
    /* 124d */ u8 mLinkLevel; // WM_GetLinkLevel()'s value, stored by Update; AntennaIndicator draws it as a frame
    /* 124e */ u8 mHasNewRecvBlocks;
    /* 124f */ u8 mResumeReadyMask;
    /* 1250 */ u8 mJoiningOpen;
    /* 1251 */ PAD(0x1251, 0x1254);
    /* 1254 */ s32 mExchangeTimer;
    /* 1258 */

    virtual void OnCommand3();
    virtual ~WirelessManager() {}

    static WirelessManager &Get() {
        static WirelessManager instance;
        return instance;
    }

    void RequestStart(); // the library call's result is not checked
    void RequestStop(); // the library call's result is not checked
    void RequestReset();
    void RequestParent(); // also resets mJoinedCount
    // next channel after mTestedChannel in WM_GetAllowedChannel's mask (mask 0 / 0x8000: WM_CALL_FAILED); once
    // mTestedChannel reaches 16, even after a pending call, mState 3 and WM_CALL_DONE
    void TestNextChannel();
    void StartChannelTest();
    void SetupScanParam();
    void SelectNextScanChannel();
    void RequestScan();
    void Join(u32 index);
    void StoreScanResult();
    void UpdateScanResultTimers();
    void SetRecvCallback();
    void RequestStartMP();
    void SendNext();
    u32 Send(void *data, u32 size);
    void StartExchange(); // sets mExchangeTimer even when WM_StartDataSharing refuses (mExchangeStarted stays 0)
    void UpdateExchange();
    void SetJoinAllowed(u32 allowed);
    void SetPaused(u32 paused); // only on a change: WmSetMpFrequency gets 0 when pausing, 1 when resuming
    void SendResumeNeededCommand();
    void Init();
    void SetPausedAndSend(u32 paused);
    u32 GetResumeNeededMask();
    void Update();

    u32 Start();
    u32 Stop();
    u32 StartParent(u32 maxJoined, void *parentData, u32 parentDataSize, u32 callback);
    u32 StartJoin(u32 index, void *data, u32 size);
    u32 TakeScanSnapshot();
    u32 StartScan();
    u32 QueueSend(void *message);
    u32 SetSendBlock(void *block);
    u8 *GetRecvBlock(u32 index);
    u32 GetRecvBlockCount(); // unlike GetRecvBlock, no mState / mPaused test
    void CloseJoining();
};

struct WirelessStateView {
    /* 000 */ PAD(0x000, 0x228);
    /* 228 */ u8 mState; // the same byte as WirelessManager::mState
    /* 229 */ PAD(0x229, 0x22a);
    /* 22a */ u8 mCallStatus; // the same byte as WirelessManager::mCallStatus
    /* 22b */ PAD(0x22b, 0x24d);
    /* 24d */ u8 mLinkLevel; // the same byte as WirelessManager::mLinkLevel
};

extern WirelessStateView gWirelessStateView;
extern u8 gWirelessState; // the same byte as gWirelessStateView.mState (WirelessManager::mState)
// TRUE for WirelessManager::mState 6 (connected as parent) and 7 (joined).
static inline BOOL IsWirelessMode(const u8 *mode) {
    switch (*mode) {
        case 6:
        case 7:
            return TRUE;
    }
    return FALSE;
}

struct NetMessage {
    /* 00 */ u8 mType;
    /* 01 */ u8 mSendBlockIndex;
    /* 02 */ PAD(0x02, 0x04);
    union {
        /* 04 */ u32 mValue;
        struct {
            /* 04 */ u8 mTouchDown;
            /* 05 */ u8 mTouchX;
            /* 06 */ u8 mTouchY;
        };
        // battle command cursor message (BattleCommand)
        struct {
            /* 04 */ u8 mCursorX;
            /* 05 */ u8 mCursorY;
        };
        struct {
            /* 04 */ u16 mKeys;
            /* 06 */ u8 mInputReleased;
            /* 07 */ u8 mInputTouchX;
            /* 08 */ u8 mMarkerCellXOrPushZ;
            /* 09 */ u8 mMarkerCellY;
            /* 0a */ PAD(0x0a, 0x0b);
            /* 0b */ u8 mWindowSelection;
            /* 0c */ u8 mMicEvent;
            /* 0d */ u8 mRulePageRequested;
            /* 0e */ u8 mRules;
            /* 0f */ u8 mCreditsDone;
            /* 10 */ PAD(0x10, 0x1f);
            /* 1f */ u8 mStartRequested;
        };
    };
    /* 20 */ PAD(0x20, 0x40); // the slot-message stores at 0x1c/0x1d schedule like an object of at least 0x3c bytes
};

extern NetMessage gSendMessage;
