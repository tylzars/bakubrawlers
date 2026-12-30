#pragma once
#include <nitro/private/os_types.h>
#include <nitro/mi.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Local definitions for the CARD and WM units (not part of the public headers). */

/* Command/argument block shared with the ARM7 (gRequestBlock, 0x60 bytes) */
typedef struct CardArg {
    u32 result;   // 0x00
    u32 id;       // 0x04
    u32 f08, mTransferSrc, mTransferDst, mLength;
    u32 mTotalSize, mSectSize, mSubSectorSize, mPageSize, mAddressBytes, mPageProgramTime;
    u32 mPageWriteTime, mPageWriteTimeMax, mChipEraseTime, mChipEraseTimeMax, mSectorEraseTime, mSectorEraseTimeMax,
        mSubSectorEraseTime, mSubSectorEraseTimeMax, mUnused50;
    u8 mInitialStatus;
    u8 pad55[3];
    u32 mSupportedRequests;
    u32 f5c;
} CardArg;

/* gAccessState */
typedef struct CardCommon {
    CardArg *arg;     // 0x00
    u32 mCommand;          // last word sent
    vu32 owner;       // 0x08 lock owner (-3 = free)
    vu32 lockCount;   // 0x0c
    OSThreadQueue lockQueue; // 0x10
    u32 lockTarget;   // 0x18
    u32 src;          // 0x1c
    u32 dst;          // 0x20
    u32 len;          // 0x24
    u32 dma;          // 0x28
    u32 cmd;          // 0x2c
    u32 retry;        // 0x30
    u32 mode;         // 0x34
    void (*callback)(void *); // 0x38
    void *cbArg;      // 0x3c
    void (*task)(struct CardCommon *); // 0x40
    OSThread thread;  // 0x44
    OSThread *curThread; // 0x104
    u32 priority;     // 0x108
    OSThreadQueue queue;     // 0x10c
    vu32 mFlag;         // flags
    u32 mFlushThresholdIc, mFlushThresholdDc;
    u8 buf[0x100];    // 0x120
} CardCommon;
#define CF_READY 1
#define CF_PXI 2
#define CF_BUSY 4
#define CF_TASK 8
#define CF_TASKWAIT 0x10
#define CF_PXIWAIT 0x20
#define CF_CANCEL 0x40

/* gRomReadState: ROM read request (page cache) */
typedef struct CardRomReq {
    void (*func)(struct CardRomReq *); // 0
    u32 ctrl;   // 4
    u32 page;   // 8
    u8 pad[0x14];
    u8 cache[0x200]; // 0x20
} CardRomReq;

typedef struct { u8 pad[0x60]; u32 romctrl; } CardCfg;      /* *gCardRomHeader */

/* gCardPullout */
typedef struct { BOOL pulledOut; BOOL (*callback)(void); } CardPullout;

extern CardArg gRequestBlock;
extern CardCfg *gCardRomHeader;
extern u32 gCardEnabled;

/* card_common.c, card_rom.c, card_request.c */
extern u8 gAccessState[];
int CARDi_WaitAsync(void);
int CARDi_TryWaitAsync(void);
u32 CARD_IsEnabled(void);
void CARD_CheckEnabled(void);
void CARDi_LockResource(u32 id, u32 type);
void CARDi_UnlockResource(u32 id, u32 type);
void CARDi_SetTask(void *task);
void CARDi_IdentifyBackupCore(s32 id);
void CARDi_RequestStreamCommandCore(CardCommon *common);
u32 CARD_GetBackupSectorSize(void);
int CARD_TryWaitBackupAsync(void);
int CARD_WaitBackupAsync(void);
int CARDi_ReadFromCache(CardRomReq *req);
void CARDi_SetRomOp(u32 a, u32 b);
void CARDi_SetCardDma(void);
void CARDi_OnReadCard(void);
int CARDi_TryReadCardDma(CardRomReq *req);
void CARDi_ReadCard(CardRomReq *req);
u32 CARDi_ReadRomIDCore(void);
void CARDi_ReadRomSyncCore(CardCommon *unused);
int CARD_WaitRomAsync(void);
void *CARDi_GetRomAccessor(void);
void CARDi_OnFifoRecv(int tag, u32 data, BOOL err);
void CARDi_TaskThread(void *arg);
int CARDi_Request(CardCommon *common, u32 cmd, int tries);
void CARD_InitPulledOutCallback(void);
void CARDi_CheckPulledOutCore(u32 id);
void CARDi_InitCommon(void);
void CARD_Enable(u32);

/* OS / MI externs */
void OSi_ReferSymbol(const void *);               // stub taking a string
void MI_CpuCopy8(const void *src, void *dst, u32 size);
void MI_CpuFill8(void *dst, u8 data, u32 size);
void DC_InvalidateRange(void *p, u32 n);
void DC_StoreRange(void *p, u32 n);
void DC_FlushRange(void *p, u32 n);
void DC_WaitWriteBufferEmpty(void);
void IC_InvalidateAll(void);
void IC_InvalidateRange(void *p, u32 n);
void DC_FlushAll(void);
u32 OS_GetDTCMAddress(void);
void OS_LockCard(u32); void OS_UnlockCard(u32);
u32 PM_ForceToPowerOff(void);
void WmClearFifoRecvFlag(void);

#ifdef __cplusplus
}
#endif
