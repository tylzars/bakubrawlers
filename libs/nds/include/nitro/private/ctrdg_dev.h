#pragma once
#include <nitro/private/rtcdev.h>
#include <nitro/private/os_types.h>

#ifdef __cplusplus
extern "C" {
#endif

int CTRDG_IsExisting(void);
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
    u32 mModuleInfoRead, f04;
    u32 init;         // 0x08
    u32 mPulledOut;          // 0x0c
    u32 f10, f14;
    u32 (*cb)(void);  // 0x18
} CTRDGWork;

typedef struct {
    u16 flag;
    u16 id;
} CTRDGState;
extern u32 gCtrdgEnabled;
extern CTRDGState gCartridgeWork;

void MIi_CpuCopy32(const void *src, void *dst, u32 size); // MI word copy (ITCM)
void CTRDGi_ChangeLatestAccessCycle(CTRDGTiming *timing);
void CTRDGi_RestoreAccessCycle(CTRDGTiming *timing);
void CTRDGi_LockByProcessor(u16 id, CTRDGLock *lockState);
void CTRDGi_UnlockByProcessor(u16 id, CTRDGLock *lockState);
void CTRDGi_SendtoPxi(u32 data);
void CTRDG_Enable(u32 enable);
void CTRDGi_CallbackForInitModuleInfo(u32 tag, u32 data);
void CTRDGi_PulledOutCallback(u32 tag, u32 data);
void ReceiveCtrdgPxiReply(u32 tag, u32 data);
void CTRDGi_InitModuleInfo(void);
void CTRDG_TerminateForPulledOut(void);
// The cartridge thread, its busy flag and its task, in one block.
typedef struct CtrdgThread {
    OSThread thread;      // 0x00
    u32 busy;             // 0xc0
    u8 task[0x24];        // 0xc4 a CTRDGTask
} CtrdgThread;
void CTRDGi_InitTaskThread(CtrdgThread *thread);
void CTRDGi_InitTaskInfo(void *task);
void CTRDGi_TaskThread(void *arg);
void CTRDGi_InitCommon(void);

#define EXMEMCNT (*(vu16 *) 0x04000204)

#ifdef __cplusplus
}
#endif
