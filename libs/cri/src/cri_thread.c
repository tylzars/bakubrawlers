/* CRI middleware, driver thread control, 0x0204713c-0x020477d8 */

/* init configuration passed to func_02047414/CriStartThreads (0x24 bytes) */
#include "cri_state.h"

typedef struct CriCfg {
    int prio0, prio1, prio2;    /* 0x00, 0x04, 0x08 */
    void *stk0;                 /* 0x0c */
    void *stk1;                 /* 0x10 */
    void *stk2;                 /* 0x14 */
    int size0, size1, size2;    /* 0x18, 0x1c, 0x20 */
} CriCfg;

/* thread control block, data_02217a9c */
typedef struct CriThreadCtl {
    int run2, done2;            /* 0x00, 0x04 */
    int run0, f0c;              /* 0x08, 0x0c */
    int run1, done1;            /* 0x10, 0x14 */
    int f18, f1c;
    int mode;                   /* 0x20 */
    char pad24[0x264 - 0x24];
    int arg;                    /* 0x264 */
    int cnt0, cnt1, cnt2;       /* 0x268, 0x26c, 0x270 */
} CriThreadCtl;

extern CriThreadCtl data_02217a9c;
extern CriCfg data_02217a78;
extern CriLockCtl data_02217a40;
extern int data_02217a5c[5];
extern int data_02217a70;
extern volatile int data_02217a3c;
extern const char *const data_0209e38c;
const char *volatile const data_0209e388 = "\nADXNITROSDK Ver.";
extern int OSi_ThreadInfo[2];
extern char data_02217a3c_dummy;
char data_020adcd8[] = "E2008011801: already ADXNITRO_SetupFs() called.";
char data_020add08[] = "MFS";
char data_020add0c[] = "NITRO";
char data_020add14[] = "NITRO";
int data_020add1c = 15;
char data_020add50[] = "ADXM_SetupThrd: It is necessary to set up a thread parameter.";
char data_020add90[] = "IMASK_LVL";
extern char data_02217ac0[], data_02217b80[], data_02217c40[];

extern void SendErr(const char *, ...);
extern void func_020479fc(void);
extern void CriDevSetCallback(int, int);
extern void func_0204712c(int, int);
extern void CriDevTableAddAndSetCallback(int *, void *, int);
extern void CriFilGetDevice(void);
extern void func_020479f0(void);
extern void CriDevSetDefaultName(int *);
extern void SleepUntilVBlank(void);
extern void func_02047884(void);
extern void OS_WakeupThreadDirect(void *);
extern void OS_SleepThread(int);
extern void func_0204e854(void);
extern void CriLockEnter1(void);
extern void CriLockLeave1(void);
extern void OS_DisableIrqMask(int);
extern void OS_EnableIrqMask(int);
extern void CriFuncTableRun1(void);
extern void CriFuncTableRun2(void);
extern void CriSetThread0Done(void);
extern void CriFuncTableRun4(void);
extern int CriFuncTableRun6(void);
extern void func_020478a8(void);
extern void CriSetTextCallback(void *, void *);
extern void func_0204e844(int);
extern void CriSendFormattedText(char *);
extern void func_020477a8(void);
extern int func_02047798(void);
extern void func_0204668c(void);
extern void CriSetLockEnterHook(void *, int);
extern void CriSetLockLeaveHook(void *, int);
extern int CriNameTableGetValue(int *, int *);
extern void CriClearThread0Done(void);
extern void OS_CreateThread(void *, void *, int, int, int, int);
extern void CriDisableIrqMaskNested(void);
extern void CriEnableIrqMaskNested(void);
extern void CriThread0Func(void);
extern void CriThread1Func(void);
extern void CriThread2Func(void);
extern void CriStartThreads(CriCfg *);
extern int func_02047680(void);
extern void func_020477c0(void);
extern void OS_SetThreadPriority(void *, unsigned);
extern int CriGetThread0Done(void);
extern void func_020466bc(void);

void func_0204713c(void) {
    int v = data_0209e388;
    int f = data_02217a3c;
    if (f == 1) {
        SendErr((const char *) data_020adcd8, v);
        return;
    }
    func_020479fc();
    CriDevSetCallback((int) func_0204712c, 0);
    CriDevTableAddAndSetCallback(data_020add08, (void *) CriFilGetDevice, 0);
    CriDevTableAddAndSetCallback(data_020add0c, (void *) func_020479f0, 0);
    CriDevSetDefaultName(data_020add14);
    data_02217a3c = 1;
}

void func_020471d0(void) {
    unsigned m = data_02217a9c.mode;
    if (m <= 1) {
        SleepUntilVBlank();
        return;
    }
    if (m != 2) {
        return;
    }
    func_02047884();
    data_02217a5c[4] = 0;
    OS_WakeupThreadDirect(data_02217c40);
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
        data_02217a70 = ie;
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

void CriThread0Func(void) {
    if (data_02217a9c.run0 == 1) {
        do {
            if (data_02217a9c.done1 == 1) {
                OS_WakeupThreadDirect((void *) data_02217a9c.arg);
            } else {
                OS_WakeupThreadDirect(data_02217b80);
            }
            CriFuncTableRun1();
            CriFuncTableRun2();
            data_02217a9c.cnt0++;
            OS_SleepThread(0);
        } while (data_02217a9c.run0 == 1);
    }
    CriSetThread0Done();
}

void CriThread1Func(void) {
    if (data_02217a9c.run1 == 1) {
        do {
            OS_WakeupThreadDirect((void *) data_02217a9c.arg);
            CriFuncTableRun4();
            data_02217a9c.cnt1++;
            OS_SleepThread(0);
        } while (data_02217a9c.run1 == 1);
    }
    data_02217a9c.done1 = 1;
}

void CriThread2Func(void) {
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

/* Counted: only the first start passes. Installs the lock hooks; data_020add1c is always 15 (the name lookup
   fails); the final else (mode != 2) cannot run, mode is set to 2 above. */
void CriStartThreads(CriCfg *cfg) {
    int tmp;
    (void) *(volatile int *) &data_0209e38c;
    if (cfg == 0) {
        CriSendFormattedText((char *) data_020add50);
        return;
    }
    func_020477a8();
    if (func_02047798() != 1) {
        return;
    }
    data_02217a9c.arg = OSi_ThreadInfo[1];
    if (data_02217a9c.mode != 2) {
        data_02217a9c.mode = 2;
    }
    func_0204668c();
    CriSetLockEnterHook((void *) CriDisableIrqMaskNested, 0);
    CriSetLockLeaveHook((void *) CriEnableIrqMaskNested, 0);
    if (CriNameTableGetValue(data_020add90, &tmp) == 0) {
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
        OS_CreateThread(data_02217ac0, (void *) CriThread0Func, 0, stk + sz, sz, data_02217a78.prio0);
    }
    data_02217a9c.run1 = 1;
    data_02217a9c.done1 = 0;
    OS_CreateThread(data_02217b80, (void *) CriThread1Func, 0, (((int) cfg->stk1 + 3) & ~3) + cfg->size1, cfg->size1,
                    data_02217a78.prio1);
    if (data_02217a9c.mode == 2) {
        data_02217a9c.run2 = 1;
        data_02217a9c.done2 = 0;
        OS_CreateThread(data_02217c40, (void *) CriThread2Func, 0, (((int) cfg->stk2 + 3) & ~3) + cfg->size2,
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
        OS_SetThreadPriority(data_02217c40, 0);
        while (data_02217a9c.done2 == 0) {
            OS_WakeupThreadDirect(data_02217c40);
        }
        data_02217a9c.run1 = 0;
        OS_SetThreadPriority(data_02217b80, 0);
        while (data_02217a9c.done1 == 0) {
            OS_WakeupThreadDirect(data_02217b80);
        }
        data_02217a9c.run0 = 0;
        OS_SetThreadPriority(data_02217ac0, 0);
        if (CriGetThread0Done() == 0) {
            do {
                OS_WakeupThreadDirect(data_02217ac0);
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
