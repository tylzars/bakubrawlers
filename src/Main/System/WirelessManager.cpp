#define ALIGN32 __attribute__((aligned(32)))
#include <nitro/mi.h>
#include <nitro/os.h>
#include "System/WirelessManager.hpp"

// Wireless library (SDK WM) entry points, called only from this file.
extern "C" u32 WM_StartParent(void *callback);
extern "C" u32 WM_Initialize(void *buf, void *callback, u32 size);
extern "C" u32 WM_EndDataSharing(void *buf);
extern "C" u32 WM_Reset(void *callback);
extern "C" u16 WM_GetNextTgid();
extern "C" u16 WM_GetDispersionBeaconPeriod();
extern "C" u16 WM_GetDispersionScanPeriod();
extern "C" u32 WM_SetParentParameter(void *callback, void *param);
extern "C" u16 WM_GetAllowedChannel();
extern "C" u32 WM_GetLinkLevel();
extern "C" u32 WmSetMpFrequency(void *callback, u32 enable);
extern "C" u32 WM_StartConnectEx(void *callback, void *desc, void *ssid, u32 a, u32 b);
extern "C" u32 WM_StartScan(void *callback, void *param);
extern "C" u32 WM_SetMPDataToPortEx(void *callback, u32 a, void *data, u32 size, u32 b, u32 c, u32 d);
extern "C" u32 WM_StartDataSharing(void *buf, u32 a, u32 b, u32 c, u32 d);
extern "C" u32 WM_SetPortCallback(u32 port, void *callback, void *arg);
extern "C" u32 WM_StartMP(void *callback, void *a, u32 b, void *c, u32 d, u32 e);
extern "C" u32 WM_StepDataSharing(void *buf, void *a, void *b);
extern "C" u32 WmSetEntry(void *callback, u32 arg);
extern "C" u8 *WM_GetSharedDataAddress(void *buf, void *a, u32 index);
extern "C" u32 WM_MeasureChannel(void *callback, u32 a, u32 b, u32 channel, u32 c);
extern "C" void DC_InvalidateRange(void *p, u32 size);
extern "C" void MI_CpuCopy8(const void *src, void *dst, u32 size);
extern "C" void MIi_CpuCopy32(const void *src, void *dst, u32 size);
extern "C" u32 WM_End(void *callback);

// Parameters of the scan (the wireless library's WMScanParam).
struct WmScanParam {
    /* 00 */ WmEntry *mBuffer;
    /* 04 */ u16 mChannel;
    /* 06 */ u16 mScanPeriod;
    /* 08 */ u8 mBssid[6];
    /* 0e */
};

// Parameters of the hosted network (the wireless library's WMParentParam, 0x40 bytes).
struct WmParentParam {
    /* 00 */ void *mParentData;
    /* 04 */ u16 mParentDataSize;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u32 mGameId;
    /* 0c */ u16 mTgid;
    /* 0e */ u16 mEntryFlag;
    /* 10 */ u16 mMaxJoinedCount;
    /* 12 */ u16 mMultiBootFlag;
    /* 14 */ u16 mKsFlag;
    /* 16 */ u16 mCsFlag;
    /* 18 */ u16 mBeaconPeriod;
    /* 1a */ PAD(0x1a, 0x30);
    /* 30 */ u16 mUnk_30;
    /* 32 */ u16 mChannel;
    /* 34 */ u32 mParentChildMaxSizes;
    /* 38 */ PAD(0x38, 0x40);
};

static u8 sParentData[0x70] ALIGN32;
static WmParentParam sDefaultParentParam = {sParentData, 0x70, 0,   0x400904, 0, 1, 3,        0,
                                            0,           0,    200, {0},      0, 1, 0x28008e, {0}};

static u32 data_0220f560;
static u32 data_0220f564;
static u32 data_0220f57c;
static u32 data_0220f578;
static u32 sCommandWord;
static u32 data_0220f570;
static u32 data_0220f56c;
static u32 data_0220f568;
static u32 data_0220f574;

// Never called: clears eight statics that nothing else uses.
void WirelessManager_StrippedStatics() {
    data_0220f570 = data_0220f57c = data_0220f578 = data_0220f574 = 0;
    data_0220f568 = data_0220f56c = data_0220f560 = data_0220f564 = 0;
}
static u32 sSendQueue[4] ALIGN32; // messages waiting to be sent
static WmScanParam sScanParam ALIGN32;
static u32 sRecvQueue[4] ALIGN32; // received 4-byte messages; written, never read in this build
static u32 sSendMessage[4] ALIGN32; // the message being sent; only the first word is used

static u8 sSendBlock[0x20] ALIGN32;
static u8 sParentParam[0x40] ALIGN32;
static u8 sMpSendBuffer[0xa0] ALIGN32;
static u8 sEntryBuffer[0xc0] ALIGN32;
static u8 sMpRecvBuffer[0x1c0] ALIGN32;
static u8 sRecvBlocks[0x200] ALIGN32;
static u8 sExchangeBuffer[0x820] ALIGN32;
// The wireless library's work buffer (WM_Initialize -> WM_Init), cleared as a whole by
// the library (wm_base.c).
static u8 sWmWork[0xf00] ALIGN32;
#define SCAN_ENTRY ((WmEntry *) sEntryBuffer)
#define PARENT_PARAM ((WmParentParam *) sParentParam)

// callbacks defined below
void RecvCallback(WmCallbackArg *arg);
void StartCallback(WmCallbackArg *arg);
void ResetCallback(WmCallbackArg *arg);
void StopCallback(WmCallbackArg *arg);
void ParentParamCallback(WmCallbackArg *arg);
void ParentEventCallback(WmCallbackArg *arg);
void ScanCallback(WmCallbackArg *arg);
void TestChannelCallback(WmCallbackArg *arg);
void SendCallback(WmCallbackArg *arg);
void StartMPCallback(WmCallbackArg *arg);
void JoinCallback(WmCallbackArg *arg);
void SetJoinAllowedCallback(WmCallbackArg *arg);
void SetPausedCallback(WmCallbackArg *arg);

void RecvCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult != 0) {
        return;
    }
    switch (arg->mMpStateCode) {
        case 0x15:
            if (arg->mDataSizeOrConnectArg == 4) {
                u8 *p = arg->mData;
                u32 cmd = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
                switch (cmd) {
                    case 0:
                        if (mgr.mState == 6) {
                            u32 v = mgr.mResumeReadyMask | (1 << arg->mSenderIndex);
                            mgr.mResumeReadyMask = v;
                            if (mgr.mResumeNeededMask == (u8) ((v & 0xff) & mgr.mResumeNeededMask)) {
                                mgr.SetPausedAndSend(0);
                            }
                        } else {
                            mgr.SetPaused(0);
                        }
                        break;
                    case 1:
                        if (mgr.mState == 6) {
                            mgr.SetPausedAndSend(1);
                            mgr.mResumeReadyMask = 1;
                        } else {
                            mgr.SetPaused(1);
                        }
                        break;
                    case 2:
                        mgr.mResumeNeededMask |= 1 << arg->mSenderIndex;
                        break;
                    case 3:
                        mgr.OnCommand3();
                        break;
                }
            } else {
                MI_CpuCopy8(arg->mData, &sRecvQueue[mgr.mRecvWriteIndex], 4);
                mgr.mRecvWriteIndex = (mgr.mRecvWriteIndex + 1) % 4;
            }
            break;
        case 7:
        case 9:
        case 0x1a:
            break;
    }
}

void StartCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult == 0) {
        mgr.mState = 1;
        mgr.mCallStatus = WM_CALL_DONE;
        return;
    }
    mgr.mCallStatus = WM_CALL_FAILED;
}

void ResetCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult == 0) {
        mgr.mCallStatus = WM_CALL_DONE;
    } else {
        mgr.mCallStatus = WM_CALL_FAILED;
    }
}

void StopCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult != 0) {
        mgr.mCallStatus = WM_CALL_FAILED;
        return;
    }
    mgr.mCallStatus = WM_CALL_STOPPED;
    mgr.mState = 0;
}

void ParentParamCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult != 0) {
        mgr.mCallStatus = WM_CALL_FAILED;
        return;
    }
    WM_StartParent((void *) ParentEventCallback);
    mgr.mCallStatus = WM_CALL_PENDING;
}

void ParentEventCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult == 0) {
        switch (arg->mStateCodeOrChannel) {
            case 0:
                mgr.RequestStartMP();
                break;
            case 2:
                break;
            case 7: {
                mgr.mState = 6;
                mgr.mCallStatus = 2;
                mgr.mJoinedCount++;
                if (mgr.mJoinedCount >= mgr.mMaxJoinedCount) {
                    mgr.SetJoinAllowed(0);
                }
                if (mgr.mParentCallback != 0) {
                    ((void (*)(u8, void *)) mgr.mParentCallback)(arg->mDataSizeOrConnectArg, arg->mJoinData);
                }
                if (mgr.mResumeNeededMask != 0) {
                    mgr.SendResumeNeededCommand();
                }
                break;
            }
            case 9:
                if (mgr.mJoiningOpen == 1) {
                    if (mgr.mJoinedCount != 0) {
                        mgr.mJoinedCount--;
                    }
                    mgr.SetJoinAllowed(1);
                } else {
                    mgr.mCallStatus = WM_CALL_FAILED;
                }
                break;
            case 0x1a:
                mgr.mCallStatus = WM_CALL_FAILED;
                break;
        }
    } else {
        mgr.mCallStatus = WM_CALL_FAILED;
    }
}

void ScanCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult == 0) {
        switch (arg->mStateCodeOrChannel) {
            case 5:
                DC_InvalidateRange(sEntryBuffer, 0xc0);
                if ((SCAN_ENTRY->mAttribute & 3) == 1) {
                    bool big = SCAN_ENTRY->mGameInfoSize >= 8;
                    bool equal = SCAN_ENTRY->mGameId == sDefaultParentParam.mGameId;
                    if (big & equal) {
                        mgr.StoreScanResult();
                    }
                }
            case 4:
                if (mgr.mState == 4) {
                    mgr.SelectNextScanChannel();
                    mgr.RequestScan();
                }
                break;
            default:
                mgr.mCallStatus = WM_CALL_FAILED;
                break;
        }
    } else {
        mgr.mCallStatus = WM_CALL_FAILED;
    }
}

void TestChannelCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult != 0) {
        mgr.mCallStatus = WM_CALL_FAILED;
        return;
    }
    u16 a = arg->mTestResultOrBlockIndex;
    if (mgr.mMinTestResult >= a) {
        mgr.mMinTestResult = a;
        mgr.mParentChannel = arg->mStateCodeOrChannel;
    }
    mgr.TestNextChannel();
}

void SendCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    mgr.mSendIdle = 1;
}

void StartMPCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult == 0) {
        switch (arg->mMpStateCode) {
            case 0xa:
                mgr.StartExchange();
                mgr.mSendIdle = 1;
                switch (mgr.mState) {
                    case 3:
                        mgr.SetRecvCallback();
                        break;
                    case 5:
                        mgr.mState = 7;
                        mgr.mCallStatus = WM_CALL_JOINED;
                        mgr.SetRecvCallback();
                        break;
                }
                break;
            case 0xb:
            case 0xc:
                break;
        }
    } else {
        u16 e = arg->mResult;
        if (e != 9 && e != 0xd && e != 0xf) {
            mgr.mCallStatus = WM_CALL_FAILED;
        }
    }
}

void JoinCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult == 0) {
        switch (arg->mStateCodeOrChannel) {
            case 0:
            case 1:
            case 2:
                break;
            case 7: {
                mgr.mSendBlockIndex = arg->mTestResultOrBlockIndex;
                if (mgr.mCallStatus != WM_CALL_JOINED) {
                    mgr.RequestStartMP();
                }
                break;
            }
            case 9:
                mgr.mCallStatus = WM_CALL_FAILED;
                break;
            case 0x1a:
                mgr.mCallStatus = WM_CALL_FAILED;
                break;
        }
    } else {
        mgr.mCallStatus = WM_CALL_FAILED;
    }
}

void SetJoinAllowedCallback(WmCallbackArg *arg) {
    WirelessManager &mgr = WirelessManager::Get();
    if (arg->mResult != 0) {
        mgr.mCallStatus = WM_CALL_FAILED;
    }
}

void SetPausedCallback(WmCallbackArg *arg) {} // empty: the callback SetPaused passes to WmSetMpFrequency

void WirelessManager::RequestStart() {
    WM_Initialize(sWmWork, (void *) StartCallback, 2);
    mCallStatus = WM_CALL_PENDING;
    mExchangeStarted = 0;
}

void WirelessManager::RequestStop() {
    mCallStatus = WM_CALL_PENDING;
    WM_End((void *) StopCallback);
}

void WirelessManager::RequestReset() {
    mCallStatus = WM_CALL_PENDING;
    if (mExchangeStarted != 0) {
        WM_EndDataSharing(sExchangeBuffer);
        mExchangeStarted = 0;
    }
    if (WM_Reset((void *) ResetCallback) != 2) {
        mCallStatus = WM_CALL_FAILED;
    }
}

void WirelessManager::RequestParent() {
    MIi_CpuCopy32(&sDefaultParentParam, sParentParam, 0x40);
    PARENT_PARAM->mMaxJoinedCount = mMaxJoinedCount;
    PARENT_PARAM->mTgid = WM_GetNextTgid();
    PARENT_PARAM->mChannel = mParentChannel;
    PARENT_PARAM->mBeaconPeriod = WM_GetDispersionBeaconPeriod();
    mJoinedCount = 0;
    WM_SetParentParameter((void *) ParentParamCallback, sParentParam);
    mCallStatus = WM_CALL_PENDING;
}

void WirelessManager::TestNextChannel() {
    u32 mask = WM_GetAllowedChannel();
    if (mask == 0x8000) {
        mCallStatus = WM_CALL_FAILED;
        return;
    }
    if (mask == 0) {
        mCallStatus = WM_CALL_FAILED;
        return;
    }
    do {
        mTestedChannel++;
        if (mask & (1 << (mTestedChannel - 1))) {
            if (WM_MeasureChannel((void *) TestChannelCallback, 3, 0x11, mTestedChannel, 0x1e) == 2) {
                mCallStatus = WM_CALL_PENDING;
                break;
            }
            mCallStatus = WM_CALL_FAILED;
        }
    } while (mTestedChannel < 0x10);
    if (mTestedChannel < 0x10) {
        return;
    }
    mState = 3;
    mCallStatus = WM_CALL_DONE;
}

void WirelessManager::StartChannelTest() {
    mTestedChannel = 0;
    mMinTestResult = 0x65;
    TestNextChannel();
}

void WirelessManager::SetupScanParam() {
    sScanParam.mBuffer = SCAN_ENTRY;
    sScanParam.mChannel = sDefaultParentParam.mChannel;
    sScanParam.mScanPeriod = WM_GetDispersionScanPeriod();
    sScanParam.mBssid[0] = 0xff;
    sScanParam.mBssid[1] = 0xff;
    sScanParam.mBssid[2] = 0xff;
    sScanParam.mBssid[3] = 0xff;
    sScanParam.mBssid[4] = 0xff;
    sScanParam.mBssid[5] = 0xff;
}

void WirelessManager::SelectNextScanChannel() {
    u16 mask = WM_GetAllowedChannel();
    if (mask == 0) {
        return;
    }
    int start;
    int one;
    int i;
    i = 0;
    start = sScanParam.mChannel;
    one = 1;
    do {
        int ch = (start + i) % 16;
        if (mask & (one << ch)) {
            sScanParam.mChannel = ch + 1;
            return;
        }
        i++;
    } while (i < 16);
}

void WirelessManager::RequestScan() {
    if (WM_StartScan((void *) ScanCallback, &sScanParam) != 2) {
        mCallStatus = WM_CALL_FAILED;
    } else {
        mCallStatus = WM_CALL_SCAN_REQUESTED;
    }
}

void WirelessManager::Join(u32 index) {
    MI_CpuCopy8(&mScanSnapshot[index], sEntryBuffer, 0xc0);
    if (WM_StartConnectEx((void *) JoinCallback, sEntryBuffer, mJoinData, 1, 0) != 2) {
        mCallStatus = WM_CALL_FAILED;
    } else {
        mCallStatus = WM_CALL_PENDING;
    }
}

void WirelessManager::StoreScanResult() {
    WmEntry *scan = (WmEntry *) sEntryBuffer;
    u8 i = 0;
    do {
        if (mScanResultTimers[i] != 0) {
            bool m4 = false;
            bool m3 = false;
            bool m2 = false;
            bool m1 = false;
            bool m0 = false;
            if (scan->mBssid[0] == mScanResults[i].mBssid[0]) {
                if (scan->mBssid[1] == mScanResults[i].mBssid[1]) {
                    m0 = true;
                }
            }
            if (m0) {
                if (scan->mBssid[2] == mScanResults[i].mBssid[2]) {
                    m1 = true;
                }
            }
            if (m1) {
                if (scan->mBssid[3] == mScanResults[i].mBssid[3]) {
                    m2 = true;
                }
            }
            if (m2) {
                if (scan->mBssid[4] == mScanResults[i].mBssid[4]) {
                    m3 = true;
                }
            }
            if (m3) {
                if (scan->mBssid[5] == mScanResults[i].mBssid[5]) {
                    m4 = true;
                }
            }
            if (m4) {
                MI_CpuCopy8(sEntryBuffer, &mScanResults[i], 0xc0);
                mScanResultTimers[i] = 300;
                return;
            }
        }
        i++;
    } while (i < WM_ENTRY_COUNT);
    i = 0;
    do {
        if (mScanResultTimers[i] == 0) {
            MI_CpuCopy8(sEntryBuffer, &mScanResults[i], 0xc0);
            mScanResultTimers[i] = 300;
            return;
        }
        i++;
    } while (i < WM_ENTRY_COUNT);
}

void WirelessManager::UpdateScanResultTimers() {
    for (u8 i = 0; i < WM_ENTRY_COUNT; i++) {
        if (mScanResultTimers[i] != 0) {
            mScanResultTimers[i]--;
        }
    }
}

void WirelessManager::SetRecvCallback() {
    WM_SetPortCallback(0xc, (void *) RecvCallback, 0);
}

void WirelessManager::RequestStartMP() {
    WM_StartMP((void *) StartMPCallback, sMpRecvBuffer, 0x1c0, sMpSendBuffer, 0xa0, 1);
    mCallStatus = WM_CALL_PENDING;
}

void WirelessManager::SendNext() {
    if (mSendIdle == 0 || mSendWriteIndex == mSendReadIndex) {
        return;
    }
    mSendIdle = 0;
    MI_CpuCopy8(&sSendQueue[mSendReadIndex], sSendMessage, 4);
    if (Send(sSendMessage, 4) == 0) {
        return;
    }
    mSendReadIndex = (mSendReadIndex + 1) % 4;
}

u32 WirelessManager::Send(void *data, u32 size) {
    if (WM_SetMPDataToPortEx((void *) SendCallback, 0, data, size, 0xffff, 0xc, 2) == 2) {
        return 1;
    }
    mSendIdle = 1;
    return 0;
}

void WirelessManager::StartExchange() {
    u32 two = 0xf;
    u32 one = 0xd;
    if (WM_StartDataSharing(sExchangeBuffer, one, two, 0x20, 1) == 0) {
        mExchangeStarted = 1;
    }
    mExchangeTimer = 0x708;
}

void WirelessManager::UpdateExchange() {
    switch (WM_StepDataSharing(sExchangeBuffer, sSendBlock, sRecvBlocks)) {
        case 0:
            mHasNewRecvBlocks = 1;
            break;
        case 5:
            mHasNewRecvBlocks = 0;
            break;
        case 1:
        case 3:
            mCallStatus = WM_CALL_FAILED;
            mHasNewRecvBlocks = 0;
            break;
    }
    if (mHasNewRecvBlocks != 0) {
        mExchangeTimer = 0x708;
    } else {
        if (--mExchangeTimer == 0) {
            mCallStatus = WM_CALL_FAILED;
        }
    }
}

void WirelessManager::SetJoinAllowed(u32 allowed) {
    if (WmSetEntry((void *) SetJoinAllowedCallback, allowed) != 2) {
        mCallStatus = WM_CALL_FAILED;
    }
}

void WirelessManager::SetPaused(u32 paused) {
    if (paused != 0) {
        if (mPaused == 0) {
            WmSetMpFrequency((void *) SetPausedCallback, 0);
            mPaused = 1;
        }
    } else {
        if (mPaused == 1) {
            WmSetMpFrequency((void *) SetPausedCallback, 1);
            mPaused = 0;
        }
    }
}

void WirelessManager::SendResumeNeededCommand() {
    sCommandWord = 2;
    Send(&sCommandWord, 4);
}

void WirelessManager::OnCommand3() {}

void WirelessManager::Init() {
    mState = 0;
}

u32 WirelessManager::Start() {
    if (mState != 0) {
        return 0;
    }
    RequestStart();
    mRecvWriteIndex = 0;
    mUnk_124a = 0;
    mSendWriteIndex = 0;
    mSendReadIndex = 0;
    mSendBlockIndex = 0;
    MI_CpuFill8(sExchangeBuffer, 0, 0x820);
    MI_CpuFill8(sRecvBlocks, 0, 0x200);
    MI_CpuFill8(sSendBlock, 0, 0x20);
    mParentCallback = 0;
    mLinkLevel = 0;
    mResumeNeededMask = 0;
    return 1;
}

u32 WirelessManager::Stop() {
    u8 mode = mState;
    if (mode == 0) {
        return 1;
    }
    if (mode == 8) {
        return 1;
    }
    RequestReset();
    mState = 8;
    return 1;
}

u32 WirelessManager::StartParent(u32 maxJoined, void *parentData, u32 parentDataSize, u32 callback) {
    if (mState == 0) {
        return 0;
    }
    if (maxJoined > 3) {
        return 0;
    }
    mMaxJoinedCount = maxJoined;
    mJoiningOpen = 1;
    if (parentDataSize > 0x70) {
        parentDataSize = 0x70;
    }
    MI_CpuFill8(sParentData, 0, 0x70);
    if (parentData != 0 && parentDataSize != 0) {
        MI_CpuCopy8(parentData, sParentData, parentDataSize);
    }
    RequestReset();
    mParentCallback = callback;
    mState = 2;
    mPaused = 0;
    return 1;
}

u32 WirelessManager::StartScan() {
    if (mState == 0) {
        return 0;
    }
    MI_CpuFill8(mScanResultTimers, 0, 0x18);
    RequestReset();
    mState = 4;
    return 1;
}

u32 WirelessManager::StartJoin(u32 index, void *data, u32 size) {
    if (mState == 0) {
        return 0;
    }
    if (size > 0x18) {
        size = 0x18;
    }
    MI_CpuFill8(mJoinData, 0, 0x18);
    if (data != 0 && size != 0) {
        MI_CpuCopy8(data, mJoinData, size);
    }
    RequestReset();
    mState = 5;
    mJoinIndex = index;
    return 1;
}

u32 WirelessManager::TakeScanSnapshot() {
    if (mState != 4) {
        return 0;
    }
    vu16 *ime = (vu16 *) 0x04000208;
    u16 old = *ime;
    *ime = 0;
    u8 n = 0;
    u8 i = 0;
    for (i = 0; i < WM_ENTRY_COUNT; i++) {
        if (mScanResultTimers[i] != 0) {
            MI_CpuCopy8(&mScanResults[i], &mScanSnapshot[n++], WM_ENTRY_SIZE);
        }
    }
    u16 tmp = *ime;
    *ime = old;
    return n;
}

u32 WirelessManager::QueueSend(void *message) {
    MI_CpuCopy8(message, &sSendQueue[mSendWriteIndex], 4);
    mSendWriteIndex = (mSendWriteIndex + 1) % 4;
    SendNext();
    return 1;
}

u32 WirelessManager::SetSendBlock(void *block) {
    if ((mState != 6) & (mState != 7)) {
        return 0;
    }
    MI_CpuCopy8(block, sSendBlock, 0x20);
    return 1;
}

u8 *WirelessManager::GetRecvBlock(u32 index) {
    if ((mState != 6) & (mState != 7)) {
        return 0;
    }
    if (mPaused != 0) {
        return 0;
    }
    return WM_GetSharedDataAddress(sExchangeBuffer, sRecvBlocks, index);
}

u32 WirelessManager::GetRecvBlockCount() {
    u8 count = 0;
    u8 i = 0;
    do {
        if (WM_GetSharedDataAddress(sExchangeBuffer, sRecvBlocks, i) != 0) {
            count++;
        }
        i++;
    } while (i <= 3);
    return count;
}

void WirelessManager::CloseJoining() {
    SetJoinAllowed(0);
    mJoiningOpen = 0;
}

void WirelessManager::SetPausedAndSend(u32 paused) {
    if (!((mState == 6) | (mState == 7))) {
        return;
    }
    if (paused != mPaused && mState == 6) {
        SetPaused(paused);
    }
    sCommandWord = paused != 0 ? 1 : 0;
    Send(&sCommandWord, 4);
}

u32 WirelessManager::GetResumeNeededMask() {
    return mResumeNeededMask;
}

void WirelessManager::Update() {
    if (mCallStatus == WM_CALL_FAILED && mState != 9) {
        RequestReset();
        if (mState != 8) {
            mState = 9;
        }
    }
    switch (mState) {
        case 8:
            switch (mCallStatus) {
                case WM_CALL_DONE:
                    RequestStop();
                    break;
                case WM_CALL_STOPPED:
                    break;
            }
            break;
        case 2:
            mLinkLevel = WM_GetLinkLevel();
            if (mCallStatus == WM_CALL_DONE) {
                StartChannelTest();
            }
            break;
        case 3:
            mLinkLevel = WM_GetLinkLevel();
            if (mCallStatus == WM_CALL_DONE) {
                RequestParent();
            }
            break;
        case 4:
            mLinkLevel = WM_GetLinkLevel();
            switch (mCallStatus) {
                case WM_CALL_DONE:
                    SetupScanParam();
                    RequestScan();
                case WM_CALL_SCAN_REQUESTED:
                    UpdateScanResultTimers();
                    break;
            }
            break;
        case 5:
            mLinkLevel = WM_GetLinkLevel();
            if (mCallStatus == WM_CALL_DONE) {
                Join(mJoinIndex);
            }
            break;
        case 6:
            mLinkLevel = WM_GetLinkLevel();
            if (mPaused != 0) {
                mHasNewRecvBlocks = 1;
                break;
            }
            UpdateExchange();
            SendNext();
            break;
        case 7:
            mLinkLevel = WM_GetLinkLevel();
            if (mPaused != 0) {
                mHasNewRecvBlocks = 1;
                break;
            }
            UpdateExchange();
            SendNext();
            break;
        case 9:
            mLinkLevel = WM_GetLinkLevel();
            mCallStatus = WM_CALL_STOPPED;
            break;
    }
}
