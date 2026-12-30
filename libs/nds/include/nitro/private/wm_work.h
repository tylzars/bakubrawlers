#pragma once
/* The wireless manager's work area and state, shared by its units. */

#include <nitro/private/os_types.h>

typedef void (*WMCb)();

/* shared status block (0x800 bytes read from ARM7) */
typedef struct WMStatus {
    u16 mState;
    u8 pad02[0xa];
    u32 mMpFlag;
    u8 pad10[0x2c];
    u16 mMpMaxSendSize;
    u16 mMpRecvBufSize;
    u8 pad40[0x32];
    u16 mMpRecvBufEntrySize;
    u8 pad74[0x8];
    u32 mMpSendData;
    u8 pad80[6];
    u16 mMpReadyBitmap;
    u8 pad88[0x14];
    u16 mSkipSizeCheck;
    u8 pad9e[0x1e];
    u16 mLinkLevel;
    u8 padbe[0x8];
    u16 mPwrMgtMode;
    u8 padc8[0x30];
    u16 mMaxEntry;
    u8 padfa[0x88];
    u16 mConnectedChildren;
    u8 pad184[0x2];
    u16 h186;
    u16 mOwnMemberIndex;
    u8 pad18a[0x6];
} WMStatus;

/* ARM9 work area (pointed to by WMDev.work) */
typedef struct WMWork {
    u32 mWM7;
    WMStatus *st;          /* 0x04 */
    u32 pad08;
    u32 mRequestArea;
    void *recv;            /* 0x10 receive buffer (0x100 bytes) */
    u16 dma;               /* 0x14 */
    u16 mScanOnlyFlag;
    WMCb cbTable[0x2c];    /* 0x18 per-command callbacks */
    WMCb cbInd;            /* 0xc8 */
    WMCb indCb[16];        /* 0xcc */
    u32 indArg[16];        /* 0x10c */
    u32 bitmap;            /* 0x14c */
    u16 mMyAid;
} WMWork;

/* indication / callback argument block (0x44 bytes) */
typedef struct WMInd {
    u16 id;     /* 0x00 */
    u16 mResultCode;
    u16 mState;
    u16 mPort;
    u32 mRecvBuf;
    u32 mData;
    u16 mLength;
    u16 mAid;
    u8 mac[6];  /* 0x14 */
    u16 mSeqNo;
    u32 mArg;
    u16 mOwnIndex;
    u16 mConnectedBitmap;
    u8 data[0x18]; /* 0x24 */
    u16 h3c;
    u16 pad3e;
    u16 mMaxSendDataSize;
    u16 mMaxRecvDataSize;
} WMInd;

/* ARM9 global (gWmDev) */
typedef struct WMDev {
    u16 mInitialized;
    u16 pad02;
    WMWork *work;          /* 0x04 */
    OSMessageQueue freeSlots; /* 0x08 */
    void *freeSlotMsgs[10]; /* 0x28 */
    WMInd ind;             /* 0x50 */
} WMDev;
extern WMDev gWmDev;
