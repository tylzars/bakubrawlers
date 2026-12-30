/* CRI middleware, driver thread control */

/* init configuration passed to func_02047414/CriStartThreads (0x24 bytes) */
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

/* thread control block, data_02217a9c */
typedef struct CriThreadCtl {
    int run2, done2;            /* 0x00, 0x04 */
    int run0, f0c;              /* 0x08, 0x0c */
    int run1, done1;            /* 0x10, 0x14 */
    int f18, f1c;
    int mode;                   /* 0x20 */
    OSThread thread0;            /* 0x24 */
    OSThread thread1;            /* 0xe4 */
    OSThread thread2;            /* 0x1a4 */
    OSThread *arg;              /* 0x264, the thread that started them */
    int cnt0, cnt1, cnt2;       /* 0x268, 0x26c, 0x270 */
    int unused274;
} CriThreadCtl;

CriThreadCtl data_02217a9c;
CriCfg data_02217a78;
int data_02217a70[2];
int data_02217a5c[5];
CriLockCtl data_02217a40;
volatile int data_02217a3c;
extern const char *const data_0209e38c;
const char *volatile const data_0209e388 = "\nADXNITROSDK Ver.";

extern void OS_WaitVBlankIntr(void);
extern void func_020477a8(void);
extern void CriDisableIrqMaskNested(void);
extern void CriEnableIrqMaskNested(void);
extern void CriThread0Func(void *);
extern void CriThread1Func(void *);
extern void CriThread2Func(void *);
extern void CriStartThreads(CriCfg *);
extern void func_020477c0(void);

void func_0204713c(void) {
    const char *v = data_0209e388;
    int f = data_02217a3c;
    if (f == 1) {
        SendErr("E2008011801: already ADXNITRO_SetupFs() called.");
        return;
    }
    func_020479fc();
    CriDevSetCallback((int) func_0204712c, 0);
    CriDevTableAddAndSetCallback("MFS", (void *(*)(void)) CriFilGetDevice, 0);
    CriDevTableAddAndSetCallback("NITRO", (void *(*)(void)) func_020479f0, 0);
    CriDevSetDefaultName("NITRO");
    data_02217a3c = 1;
}

void func_020471d0(void) {
    unsigned m = data_02217a9c.mode;
    if (m <= 1) {
        OS_WaitVBlankIntr();
        return;
    }
    if (m != 2) {
        return;
    }
    func_02047884();
    data_02217a5c[4] = 0;
    OS_WakeupThreadDirect(&data_02217a9c.thread2);
    OS_SleepThread(0);
}

void func_02047224(void) {
    func_0204e854();
}
void func_02047230(void) {
    CriLockEnter1();
}
void func_0204723c(void) {
    CriLockLeave1();
}

void CriDisableIrqMaskNested(void) {
    if (data_02217a40.cnt == 0) {
        int ie = *(volatile int *) 0x4000210;
        OS_DisableIrqMask(1);
        data_02217a70[0] = ie;
    }
    data_02217a40.cnt++;
}

void CriEnableIrqMaskNested(void) {
    int c = data_02217a40.cnt;
    c--;
    data_02217a40.cnt = c;
    if (c != 0) {
        return;
    }
    OS_EnableIrqMask(1);
}

void CriThread0Func(void *unused) {
    if (data_02217a9c.run0 == 1) {
        do {
            if (data_02217a9c.done1 == 1) {
                OS_WakeupThreadDirect(data_02217a9c.arg);
            } else {
                OS_WakeupThreadDirect(&data_02217a9c.thread1);
            }
            CriFuncTableRun1();
            CriFuncTableRun2();
            data_02217a9c.cnt0++;
            OS_SleepThread(0);
        } while (data_02217a9c.run0 == 1);
    }
    CriSetThread0Done();
}

void CriThread1Func(void *unused) {
    if (data_02217a9c.run1 == 1) {
        do {
            OS_WakeupThreadDirect(data_02217a9c.arg);
            CriFuncTableRun4();
            data_02217a9c.cnt1++;
            OS_SleepThread(0);
        } while (data_02217a9c.run1 == 1);
    }
    data_02217a9c.done1 = 1;
}

void CriThread2Func(void *unused) {
    if (data_02217a9c.run2 == 1) {
        do {
            if (CriFuncTableRun6() == 0) {
                CriLockEnter1();
                if (data_02217a5c[4] == 0) {
                    data_02217a5c[4] = 1;
                    func_020478a8();
                }
                CriLockLeave1();
                OS_SleepThread(0);
            }
            data_02217a9c.cnt2++;
        } while (data_02217a9c.run2 == 1);
    }
    data_02217a9c.done2 = 1;
}

void func_02047408(void *f, void *arg) {
    CriSetTextCallback(f, arg);
}

int func_02047414(unsigned mode, CriCfg *cfg) {
    data_02217a9c.mode = mode;
    __clear(data_02217a5c, sizeof(data_02217a5c));
    if ((unsigned) data_02217a9c.mode <= 1) {
        func_0204e844(1);
        return 1;
    }
    if (data_02217a9c.mode == 2) {
        func_0204e844(2);
    }
    CriStartThreads(cfg);
    return 1;
}

int data_020add1c = 15;
char data_020add20[] = "\nADXNITRO Ver.1.04 Build:Apr 28 2008 14:12:43\n";

/* Counted: only the first start passes. Installs the lock hooks; data_020add1c is always 15 (the name lookup
   fails); the final else (mode != 2) cannot run, mode is set to 2 above. */
void CriStartThreads(CriCfg *cfg) {
    int tmp;
    (void) *(volatile int *) &data_0209e38c;
    if (cfg == 0) {
        CriSendFormattedText("ADXM_SetupThrd: It is necessary to set up a thread parameter.");
        return;
    }
    func_020477a8();
    if (func_02047798() != 1) {
        return;
    }
    data_02217a9c.arg = OSi_ThreadInfo.current;
    if (data_02217a9c.mode != 2) {
        data_02217a9c.mode = 2;
    }
    func_0204668c();
    CriSetLockEnterHook((void *) CriDisableIrqMaskNested, 0);
    CriSetLockLeaveHook((void *) CriEnableIrqMaskNested, 0);
    if (CriNameTableGetValue("IMASK_LVL", &tmp) == 0) {
        data_020add1c = tmp;
    } else {
        data_020add1c = 15;
    }
    data_02217a78 = *cfg;
    data_02217a9c.f18 = 0;
    data_02217a9c.f1c = 0;
    data_02217a9c.run0 = 1;
    CriClearThread0Done();
    {
        int stk = (int) cfg->stk0;
        int sz = cfg->size0;
        stk = (stk + 3) & ~3;
        OS_CreateThread(&data_02217a9c.thread0, CriThread0Func, 0, (void *) (stk + sz), sz, data_02217a78.prio0);
    }
    data_02217a9c.run1 = 1;
    data_02217a9c.done1 = 0;
    OS_CreateThread(&data_02217a9c.thread1, CriThread1Func, 0, (void *) ((((int) cfg->stk1 + 3) & ~3) + cfg->size1),
                    cfg->size1, data_02217a78.prio1);
    if (data_02217a9c.mode == 2) {
        data_02217a9c.run2 = 1;
        data_02217a9c.done2 = 0;
        OS_CreateThread(&data_02217a9c.thread2, CriThread2Func, 0, (void *) ((((int) cfg->stk2 + 3) & ~3) + cfg->size2),
                        cfg->size2, data_02217a78.prio2);
    } else {
        data_02217a9c.run2 = 0;
        data_02217a9c.done2 = 1;
    }
}

int func_02047680(void) {
    int r;
    if (func_02047798() != 0) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

int CriStopThreads(void) {
    if (func_02047680() == 0) {
        return 0;
    }
    func_020477c0();
    if (func_02047798() == 0) {
        data_02217a9c.run2 = 0;
        OS_SetThreadPriority(&data_02217a9c.thread2, 0);
        while (data_02217a9c.done2 == 0) {
            OS_WakeupThreadDirect(&data_02217a9c.thread2);
        }
        data_02217a9c.run1 = 0;
        OS_SetThreadPriority(&data_02217a9c.thread1, 0);
        while (data_02217a9c.done1 == 0) {
            OS_WakeupThreadDirect(&data_02217a9c.thread1);
        }
        data_02217a9c.run0 = 0;
        OS_SetThreadPriority(&data_02217a9c.thread0, 0);
        if (CriGetThread0Done() == 0) {
            do {
                OS_WakeupThreadDirect(&data_02217a9c.thread0);
            } while (CriGetThread0Done() == 0);
        }
        func_020466bc();
        data_02217a9c.mode = 1;
        func_0204e844(1);
    }
    return 1;
}

int func_02047798(void) {
    return data_02217a40.active;
}

void func_020477a8(void) {
    data_02217a40.active++;
}

void func_020477c0(void) {
    data_02217a40.active--;
}
