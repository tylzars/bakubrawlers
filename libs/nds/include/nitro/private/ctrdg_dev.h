#pragma once
#include <nitro/private/rtcdev.h>
#include <nitro/private/os_types.h>

#ifdef __cplusplus
extern "C" {
#endif

int func_02011b28(void);
void WaitByLoop(u32 n);

typedef struct CTRDGTiming {
    s32 rom1st;
    s32 rom2nd;
} CTRDGTiming;
typedef struct CTRDGLock {
    s32 locked;
    u32 irq;
} CTRDGLock;

typedef struct CTRDGTask {
    void *func;       // 0x00
    void (*cb)(struct CTRDGTask *); // 0x04
    u32 result;       // 0x08
    u32 pad[6];
} CTRDGTask;          // 0x24

typedef struct CTRDGWork {
    u32 f00, f04;
    u32 init;         // 0x08
    u32 f0c;          // 0x0c
    u32 f10, f14;
    u32 (*cb)(void);  // 0x18
} CTRDGWork;

typedef struct {
    u16 flag;
    u16 id;
} CTRDGState;
extern u32 data_020c1180;
extern CTRDGState data_020c1184;

void MIi_CpuCopy32(const void *src, void *dst, u32 size); // MI word copy (ITCM)
void func_02011c34(CTRDGTiming *t);
void func_02011c7c(CTRDGTiming *t);
void LockCtrdg(u16 id, CTRDGLock *l);
void UnlockCtrdg(u16 id, CTRDGLock *l);
void CtrdgFifoSend(u32 data);
void func_02011d80(u32 v);
void func_02012070(u32 tag, u32 data);
void func_0201209c(u32 tag, u32 data);
void func_0201210c(u32 tag, u32 data);
void func_02011e7c(void);
void func_020120f8(void);
// The cartridge thread, its busy flag and its task, in one block.
typedef struct CtrdgThread {
    OSThread thread;      // 0x00
    u32 busy;             // 0xc0
    u8 task[0x24];        // 0xc4 a CTRDGTask
} CtrdgThread;
void CreateCtrdgTaskThread(CtrdgThread *p);
void func_020121ac(void *p);
void CtrdgTaskThread(void *arg);
void func_02011ab0(void);

#define EXMEMCNT (*(vu16 *) 0x04000204)

#ifdef __cplusplus
}
#endif
