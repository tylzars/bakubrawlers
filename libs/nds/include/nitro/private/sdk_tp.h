#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// OS / PXI (earlier ranges)
u32  OS_DisableInterrupts(void);
u32  OS_RestoreInterrupts(u32 state);
void OS_Terminate(void); // called as panic path
void PXI_Init(void);
void PXI_SetFifoRecvCallback(u32 tag, void (*cb)(u32 tag, u32 data, int err));
BOOL PXI_IsCallbackReady(u32 tag, u32 proc);
int  PXI_SendWordByFifo(u32 tag, u32 data, int err);

// Touch panel
typedef struct { u16 x, y, touch, validity; } TPData;
typedef struct { u32 x:12; u32 y:12; u32 touch:1; u32 validity:2; u32 pad:5; } TPRawBits;
typedef struct {
    u16 initialized;      // 0x00
    u16 pad02;
    void (*callback)(u32 cmd, u32 arg, u32 arg2); // 0x04
    TPData raw;           // 0x08
    u16 index;            // 0x10
    u16 pad12;
    TPData *buf;          // 0x14
    u16 bufSize;          // 0x18
    u16 pad1a;
    struct { s32 x0, dx, xs, y0, dy, ys; } cal; // 0x1c
    u16 calibrate;        // 0x34
    u16 state;            // 0x36
    u16 err;              // 0x38
    u16 busy;             // 0x3a
} TPWork;
extern TPWork tpWork;     // tpWork

#define REG_DIVCNT   (*(vu16*)0x04000280)
#define REG_DIV_NUMER (*(vu32*)0x04000290)
#define REG_DIV_DENOM (*(vu32*)0x04000298)
#define REG_DIV_DENOM_H (*(vu32*)0x0400029c)
#define REG_DIV_RESULT (*(vu32*)0x040002a0)

// ---- MIC
typedef void (*MICCallback)(u32 type, void *arg);
typedef struct {
    u16 init; u16 pad0;  // 0x00
    vu32 busy;            // 0x04
    void (*cb)(u32 cmd, void *arg);  // 0x08
    void *cbArg;         // 0x0c
    u32 result;          // 0x10
    void (*fullCb)(u32 a, void *arg); // 0x14
    void *fullArg;       // 0x18
    u16 *lastAddr;       // 0x1c
} MICWork;
typedef struct {
    u32 type;            // 0x00
    void *buffer;        // 0x04
    u32 size;            // 0x08
    u32 rate;            // 0x0c
    u32 loop;            // 0x10
    void (*full)(u32, void *); // 0x14
    void *fullArg;       // 0x18
} MICAutoParam;

extern MICWork micWork;  // micWork

// ---- PM
typedef struct PMCallbackInfo PMCallbackInfo;
struct PMCallbackInfo { void (*func)(void *arg); void *arg; PMCallbackInfo *next; };
typedef struct {
    u16 init;            // 0x00
    u32 vcount4;         // 0x04
    u32 vcount8;         // 0x08
    u32 flag;            // 0x0c
    u32 field10;         // 0x10
    PMCallbackInfo *postList; // 0x14
    PMCallbackInfo *preList;  // 0x18
    u32 lock;            // 0x1c
    void (*cb)(u32 result, void *arg); // 0x20
    void *cbArg;         // 0x24
    u16 *resultPtr;      // 0x28
} PMWork;
extern PMWork pmWork;    // pmWork
extern void (*pmWaitFunc)(void); // pmWaitFunc

u32 OS_GetCpsrIrqBits(void); // returns CPSR I-bit mask
u32 OS_GetProcMode(void);
void OS_SpinWait(u32 cycles);
void PXIi_HandlerRecvFifoNotEmpty(void);
void WaitByLoop(u32 n);   // BIOS call
typedef struct { s16 x0, y0, xDotSize, yDotSize; } TPCalibrateParam;

#ifdef __cplusplus
}
#endif
