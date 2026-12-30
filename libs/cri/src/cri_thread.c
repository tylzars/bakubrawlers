/* CRI middleware, driver thread control */

/* init configuration passed to CriSetupThreads/CriStartThreads (0x24 bytes) */
#include "cri_state.h"
#include "cri_thread.h"
#include "cri_dev.h"
#include "cri_fs.h"
#include "cri_adx_api.h"
#include "cri_err.h"
#include "cri_adx_err.h"
#include "cri_file.h"
#include <nitro/private/os_types.h>
#include <nitro/private/sdk.h>

/* thread control block, gCriThreadCtl */
typedef struct CriThreadCtl {
    int mRunIdle, mIdleDone;            /* 0x00, 0x04 */
    int mRunVBlank, mVBlankDone;              /* 0x08, 0x0c */
    int mRunFs, mFsDone;            /* 0x10, 0x14 */
    int f18, f1c;
    int mode;                   /* 0x20 */
    OSThread mVBlankThread;            /* 0x24 */
    OSThread mFsThread;            /* 0xe4 */
    OSThread mIdleThread;            /* 0x1a4 */
    OSThread *mCallerThread;              /* 0x264 */
    int mVBlankCount, mFsCount, mIdleCount;       /* 0x268, 0x26c, 0x270 */
    int unused274;
} CriThreadCtl;

CriThreadCtl gCriThreadCtl;
CriCfg gCriThreadCfg;
int gCriSavedIrqMask[2];
int gCriIdleHooks[5];
CriLockCtl gCriThreadLockCtl;
volatile int gCriFsSetupDone;
extern const char *const gCriThreadVersionPtr;
const char *volatile const gCriSdkVersionPtr = "\nADXNITROSDK Ver.";

extern void OS_WaitVBlankIntr(void);
extern void CriThreadAddRef(void);
extern void CriDisableIrqMaskNested(void);
extern void CriEnableIrqMaskNested(void);
extern void CriVBlankThreadFunc(void *);
extern void CriFsThreadFunc(void *);
extern void CriIdleThreadFunc(void *);
extern void CriStartThreads(CriCfg *);
extern void CriThreadReleaseRef(void);

void CriSetupFs(void) {
    const char *version = gCriSdkVersionPtr;
    int done = gCriFsSetupDone;
    if (done == 1) {
        SendErr("E2008011801: already ADXNITRO_SetupFs() called.");
        return;
    }
    FObjInitAll();
    CriDevSetCallback((int) CriDevErrCallback, 0);
    CriDevTableAddAndSetCallback("MFS", (void *(*)(void)) CriFilGetDevice, 0);
    CriDevTableAddAndSetCallback("NITRO", (void *(*) (void) ) FObjGetDevice, 0);
    CriDevSetDefaultName("NITRO");
    gCriFsSetupDone = 1;
}

void CriThreadWaitVBlank(void) {
    unsigned mode = gCriThreadCtl.mode;
    if (mode <= 1) {
        OS_WaitVBlankIntr();
        return;
    }
    if (mode != 2) {
        return;
    }
    CriCallIdleStartHook();
    gCriIdleHooks[4] = 0;
    OS_WakeupThreadDirect(&gCriThreadCtl.mIdleThread);
    OS_SleepThread(0);
}

void CriThreadExecMain(void) {
    CriExecMain();
}
void CriThreadLockEnter(void) {
    CriLockEnter1();
}
void CriThreadLockLeave(void) {
    CriLockLeave1();
}

void CriDisableIrqMaskNested(void) {
    if (gCriThreadLockCtl.cnt == 0) {
        int mask = *(volatile int *) 0x4000210;
        OS_DisableIrqMask(1);
        gCriSavedIrqMask[0] = mask;
    }
    gCriThreadLockCtl.cnt++;
}

void CriEnableIrqMaskNested(void) {
    int count = gCriThreadLockCtl.cnt;
    count--;
    gCriThreadLockCtl.cnt = count;
    if (count != 0) {
        return;
    }
    OS_EnableIrqMask(1);
}

void CriVBlankThreadFunc(void *unused) {
    if (gCriThreadCtl.mRunVBlank == 1) {
        do {
            if (gCriThreadCtl.mFsDone == 1) {
                OS_WakeupThreadDirect(gCriThreadCtl.mCallerThread);
            } else {
                OS_WakeupThreadDirect(&gCriThreadCtl.mFsThread);
            }
            CriFuncTableRun1();
            CriFuncTableRun2();
            gCriThreadCtl.mVBlankCount++;
            OS_SleepThread(0);
        } while (gCriThreadCtl.mRunVBlank == 1);
    }
    CriSetVBlankThreadDone();
}

void CriFsThreadFunc(void *unused) {
    if (gCriThreadCtl.mRunFs == 1) {
        do {
            OS_WakeupThreadDirect(gCriThreadCtl.mCallerThread);
            CriFuncTableRun4();
            gCriThreadCtl.mFsCount++;
            OS_SleepThread(0);
        } while (gCriThreadCtl.mRunFs == 1);
    }
    gCriThreadCtl.mFsDone = 1;
}

void CriIdleThreadFunc(void *unused) {
    if (gCriThreadCtl.mRunIdle == 1) {
        do {
            if (CriFuncTableRun6() == 0) {
                CriLockEnter1();
                if (gCriIdleHooks[4] == 0) {
                    gCriIdleHooks[4] = 1;
                    CriCallIdleEndHook();
                }
                CriLockLeave1();
                OS_SleepThread(0);
            }
            gCriThreadCtl.mIdleCount++;
        } while (gCriThreadCtl.mRunIdle == 1);
    }
    gCriThreadCtl.mIdleDone = 1;
}

void CriThreadSetTextCallback(void *func, void *arg) {
    CriSetTextCallback(func, arg);
}

int CriSetupThreads(unsigned mode, CriCfg *cfg) {
    gCriThreadCtl.mode = mode;
    __clear(gCriIdleHooks, sizeof(gCriIdleHooks));
    if ((unsigned) gCriThreadCtl.mode <= 1) {
        CriSetRunMode(1);
        return 1;
    }
    if (gCriThreadCtl.mode == 2) {
        CriSetRunMode(2);
    }
    CriStartThreads(cfg);
    return 1;
}

int gCriIrqMaskLevel = 15;
char gCriThreadVersion[] = "\nADXNITRO Ver.1.04 Build:Apr 28 2008 14:12:43\n";

/* Counted: only the first start passes. Installs the lock hooks; gCriIrqMaskLevel is always 15 (the name lookup
   fails); the final else (mode != 2) cannot run, mode is set to 2 above. */
void CriStartThreads(CriCfg *cfg) {
    int level;
    (void) *(volatile int *) &gCriThreadVersionPtr;
    if (cfg == 0) {
        CriSendFormattedText("ADXM_SetupThrd: It is necessary to set up a thread parameter.");
        return;
    }
    CriThreadAddRef();
    if (CriThreadGetRefCount() != 1) {
        return;
    }
    gCriThreadCtl.mCallerThread = OSi_ThreadInfo.current;
    if (gCriThreadCtl.mode != 2) {
        gCriThreadCtl.mode = 2;
    }
    CriSvmAddRef();
    CriSetLockEnterHook((void *) CriDisableIrqMaskNested, 0);
    CriSetLockLeaveHook((void *) CriEnableIrqMaskNested, 0);
    if (CriNameTableGetValue("IMASK_LVL", &level) == 0) {
        gCriIrqMaskLevel = level;
    } else {
        gCriIrqMaskLevel = 15;
    }
    gCriThreadCfg = *cfg;
    gCriThreadCtl.f18 = 0;
    gCriThreadCtl.f1c = 0;
    gCriThreadCtl.mRunVBlank = 1;
    CriClearVBlankThreadDone();
    {
        int stack = (int) cfg->mVBlankStack;
        int stackSize = cfg->mVBlankStackSize;
        stack = (stack + 3) & ~3;
        OS_CreateThread(&gCriThreadCtl.mVBlankThread, CriVBlankThreadFunc, 0, (void *) (stack + stackSize), stackSize,
                        gCriThreadCfg.mVBlankPriority);
    }
    gCriThreadCtl.mRunFs = 1;
    gCriThreadCtl.mFsDone = 0;
    OS_CreateThread(&gCriThreadCtl.mFsThread, CriFsThreadFunc, 0,
                    (void *) ((((int) cfg->mFsStack + 3) & ~3) + cfg->mFsStackSize), cfg->mFsStackSize,
                    gCriThreadCfg.mFsPriority);
    if (gCriThreadCtl.mode == 2) {
        gCriThreadCtl.mRunIdle = 1;
        gCriThreadCtl.mIdleDone = 0;
        OS_CreateThread(&gCriThreadCtl.mIdleThread, CriIdleThreadFunc, 0,
                        (void *) ((((int) cfg->mIdleStack + 3) & ~3) + cfg->mIdleStackSize), cfg->mIdleStackSize,
                        gCriThreadCfg.mIdlePriority);
    } else {
        gCriThreadCtl.mRunIdle = 0;
        gCriThreadCtl.mIdleDone = 1;
    }
}

int CriThreadIsStarted(void) {
    int started;
    if (CriThreadGetRefCount() != 0) {
        started = 1;
    } else {
        started = 0;
    }
    return started;
}

int CriStopThreads(void) {
    if (CriThreadIsStarted() == 0) {
        return 0;
    }
    CriThreadReleaseRef();
    if (CriThreadGetRefCount() == 0) {
        gCriThreadCtl.mRunIdle = 0;
        OS_SetThreadPriority(&gCriThreadCtl.mIdleThread, 0);
        while (gCriThreadCtl.mIdleDone == 0) {
            OS_WakeupThreadDirect(&gCriThreadCtl.mIdleThread);
        }
        gCriThreadCtl.mRunFs = 0;
        OS_SetThreadPriority(&gCriThreadCtl.mFsThread, 0);
        while (gCriThreadCtl.mFsDone == 0) {
            OS_WakeupThreadDirect(&gCriThreadCtl.mFsThread);
        }
        gCriThreadCtl.mRunVBlank = 0;
        OS_SetThreadPriority(&gCriThreadCtl.mVBlankThread, 0);
        if (CriGetVBlankThreadDone() == 0) {
            do {
                OS_WakeupThreadDirect(&gCriThreadCtl.mVBlankThread);
            } while (CriGetVBlankThreadDone() == 0);
        }
        CriSvmReleaseRef();
        gCriThreadCtl.mode = 1;
        CriSetRunMode(1);
    }
    return 1;
}

int CriThreadGetRefCount(void) {
    return gCriThreadLockCtl.active;
}

void CriThreadAddRef(void) {
    gCriThreadLockCtl.active++;
}

void CriThreadReleaseRef(void) {
    gCriThreadLockCtl.active--;
}
