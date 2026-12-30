#pragma once
#include <nitro/private/os_types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Local definitions for the CARD and WM units (not part of the public headers). */

/* Command/argument block shared with the ARM7 (data_020bfe00, 0x60 bytes) */
typedef struct CardArg {
    u32 result;   // 0x00
    u32 id;       // 0x04
    u32 f08, f0c, f10, f14;
    u32 f18, f1c, f20, f24, f28, f2c;
    u32 f30, f34, f38, f3c, f40, f44, f48, f4c, f50;
    u8 f54;
    u8 pad55[3];
    u32 f58;
    u32 f5c;
} CardArg;

typedef struct { u8 b[0xc0]; } CardThread;
/* data_020bfe60 */
typedef struct CardCommon {
    CardArg *arg;     // 0x00
    u32 f04;          // last word sent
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
    CardThread thread; // 0x44
    void *curThread;  // 0x104
    u32 priority;     // 0x108
    OSThreadQueue queue;     // 0x10c
    vu32 f114;         // flags
    u32 f118, f11c;
    u8 buf[0x100];    // 0x120
} CardCommon;
#define CF_READY 1
#define CF_PXI 2
#define CF_BUSY 4
#define CF_TASK 8
#define CF_TASKWAIT 0x10
#define CF_PXIWAIT 0x20
#define CF_CANCEL 0x40

/* data_020c04a0: ROM read request (page cache) */
typedef struct CardRomReq {
    void (*func)(struct CardRomReq *); // 0
    u32 ctrl;   // 4
    u32 page;   // 8
    u8 pad[0x14];
    u8 cache[0x200]; // 0x20
} CardRomReq;

typedef struct { u8 pad[0x60]; u32 romctrl; } CardCfg;      /* *data_020a506c */

/* data_020c06c0 */
typedef struct { BOOL pulledOut; BOOL (*callback)(void); } CardPullout;

extern CardArg data_020bfe00;
extern CardCfg *data_020a506c;
extern u32 data_020bfde0;

/* card_common.c, card_rom.c, card_request.c */
extern u8 data_020bfe60[];
int WaitCardNotBusy(void);
int IsCardNotBusy(void);
u32 func_0200e56c(void);
void func_0200e57c(void);
void LockCardCommon(u32 id, u32 type);
void UnlockCardCommon(u32 id, u32 type);
void StartCardTask(void *task);
void func_0200e690(s32 id);
void func_0200ea14(CardCommon *c);
u32 func_0200ecec(void);
int func_0200ee44(void);
int func_0200ee38(void);
int CopyFromPageCache(CardRomReq *r);
void func_0200eedc(u32 a, u32 b);
void func_0200ef3c(void);
void func_0200ef90(void);
int func_0200f060(CardRomReq *r);
void func_0200f1ec(CardRomReq *r);
u32 func_0200f2dc(void);
void func_0200f338(CardCommon *c);
int func_0200f52c(void);
void *func_0200f538(void);
void CardFifoReceive(u32 tag, u32 data, int err);
void CardTaskThread(void);
int SendCardCommand(CardCommon *c, u32 cmd, int tries);
void InitCardPullout(void);
void func_0200f838(u32 id);
void InitCardCommon(void);
void func_0200e594(u32);

/* OS / MI externs */
void OS_WakeupThreadDirect(void *thread);
void OS_SetThreadPriority(void *thread, u32 p);
void OS_CreateThread(void *t, void *f, void *arg, void *stack, u32 size, u32 prio);
void OS_Terminate(void);
void func_02000b9c(const void *);               // stub taking a string
void MI_CpuCopy8(const void *src, void *dst, u32 n);
void MI_CpuFill8(void *dst, u8 v, u32 n);
void MIi_CpuClearFast(u32 v, void *dst, u32 n);
static inline void MI_CpuClearFast(void *d, u32 n) { MIi_CpuClearFast(0, d, n); }
void DC_InvalidateRange(void *p, u32 n);
void DC_StoreRange(void *p, u32 n);
void DC_FlushRange(void *p, u32 n);
void DC_WaitWriteBufferEmpty(void);
void IC_InvalidateAll(void);
void IC_InvalidateRange(void *p, u32 n);
void DC_FlushAll(void);
void PXI_Init(void);
void PXI_SetFifoRecvCallback(u32 tag, void *cb);
int PXI_IsCallbackReady(u32 tag, int);
int PXI_SendWordByFifo(u32 tag, u32 data, int err);
void OS_InitMessageQueue(void *q, void *buf, u32 n);
int OS_SendMessage(void *q, void *msg, int flag);
int OS_ReceiveMessage(void *q, void *msg, int flag);
int OS_JamMessage(void *q, void *msg, int flag);
void func_02007cd8(u32 dma, u32 src, u32 dst, u32 n); // DMA recv
void MI_StopDma(u32 dma);                    // stop DMA
void OS_DisableIrqMask(u32);  void OS_ResetRequestIrqMask(u32); void OS_EnableIrqMask(u32);
void OS_SetIrqFunction(u32, void *);
void OS_LockCard(u32); void OS_UnlockCard(u32);
void *func_0200682c(void);
void MI_DmaFill32(u32 dma, void *dst, u32 v, u32 n);
u32 func_0200d2b4(void);
void func_020101a8(void);

#ifdef __cplusplus
}
#endif
