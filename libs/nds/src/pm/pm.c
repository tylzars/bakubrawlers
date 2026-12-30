#include <nitro/private/sdk_tp.h>
#include "registers.h"

extern void PMi_CommonCallback(int tag, u32 data, BOOL err);
extern int PMi_Lock(void);
extern void SendPmPxiWordsAndWait(u32 *cmd, int n);
extern int SendPmCommandAsync(u32 cmd, u32 data, u16 *res, void (*cb)(u32, u32 *), u32 *arg);
extern int SendPmCommand(u32 cmd, u32 data, u16 *res);
extern int PMi_SetLEDAsync(u32 ledStatus, void (*cb)(u32, u32 *), u32 *arg);
extern int PMi_SetLED(u32 ledStatus);
extern int PM_SetBackLightAsync(u32 target, u32 power, void (*cb)(u32, u32 *), u32 *arg);
extern int PM_ForceToPowerOffAsync(void (*cb)(u32, u32 *), u32 *res);
extern int ForceToPowerOffAndWait(void);
extern int PMi_WriteRegister(u32 status);
extern void PMi_SendPxiData(u32 word);
extern int PMi_SetLCDPower(int a, int b, int c, int d);
extern int PM_GetLCDPower(void);
extern void PMi_ExecuteList(PMCallbackInfo *list);
extern void WaitPowerLockInIrqMode(void);
extern void WaitPowerLockWithIrqOff(void);
extern void WaitPowerLockWithIrqOffOrIrqMode(void);
extern u32 PM_ForceToPowerOff(void);
extern void PMi_PrependList(PMCallbackInfo **head, PMCallbackInfo *node);
extern void PMi_AppendList(PMCallbackInfo **head, PMCallbackInfo *node);
extern void PMi_DeleteList(PMCallbackInfo **head, PMCallbackInfo *node);
extern u32 OS_DisableIrqMask(u32 mask);
extern int OS_IsTickAvailable(void);
extern void OS_WaitVBlankIntr(void);
extern void OS_Halt(void);
extern void MI_StopAllDma(void);
extern int CTRDG_IsExisting(void);
extern void PrepareLcdForPowerOff(void);

#define REG_IME (reg_OS_IME)
#define REG_POWCNT (reg_GX_POWCNT)

void (*pmWaitFunc)(void) = WaitPowerLockInIrqMode;
PMWork pmWork;

int PMi_Lock(void) {
    if (pmWork.lock != 0) {
        return 0;
    }
    pmWork.lock = 1;
    return 1;
}

void WaitPowerLockInIrqMode(void) {
    vu32 *l = (vu32 *) &pmWork.lock;
    if (pmWork.lock == 0) {
        return;
    }
    do {
        if (OS_GetProcMode() == 0x12) {
            PXIi_HandlerRecvFifoNotEmpty();
        }
    } while (*l != 0);
}

void WaitPowerLockWithIrqOff(void) {
    vu32 *l = (vu32 *) &pmWork.lock;
    if (pmWork.lock == 0) {
        return;
    }
    do {
        if (OS_GetCpsrIrqBits() == 0x80 || REG_IME == 0) {
            PXIi_HandlerRecvFifoNotEmpty();
        }
    } while (*l != 0);
}

void WaitPowerLockWithIrqOffOrIrqMode(void) {
    vu32 *l = (vu32 *) &pmWork.lock;
    if (pmWork.lock == 0) {
        return;
    }
    do {
        if (OS_GetCpsrIrqBits() == 0x80 || REG_IME == 0 || OS_GetProcMode() == 0x12) {
            PXIi_HandlerRecvFifoNotEmpty();
        }
    } while (*l != 0);
}

void PMi_DummyCallback(u32 result, u32 *resultOut) {
    if (resultOut != NULL) {
        *resultOut = result;
    }
}

void PMi_CallCallbackAndUnlock(u32 result) {
    void (*cb)(u32, void *) = pmWork.cb;
    void *arg = pmWork.cbArg;
    pmWork.lock = 0;
    if (cb == NULL) {
        return;
    }
    pmWork.cb = NULL;
    cb(result, arg);
}

void PM_Init(void) {
    if (pmWork.init) {
        return;
    }
    pmWork.init = 1;
    pmWork.lock = 0;
    pmWork.cb = NULL;
    PXI_Init();
    if (!PXI_IsCallbackReady(8, 1)) {
        while (1) {
            WaitByLoop(100);
            if (PXI_IsCallbackReady(8, 1)) {
                break;
            }
        }
    }
    PXI_SetFifoRecvCallback(8, PMi_CommonCallback);
    pmWork.vcount4 = pmWork.vcount8 = *(vu32 *) 0x027ffc3c;
}

void PMi_CommonCallback(int tag, u32 data, BOOL err) {
    u16 cmd = (data & 0x7f00) >> 8;
    u16 arg = data & 0xff;
    if (err) {
        switch (cmd) {
            case 0x61:
            case 0x62:
                arg = 1;
                break;
            default:
                arg = 2;
                break;
        }
        PMi_CallCallbackAndUnlock(arg);
        return;
    }
    switch (cmd) {
        case 0x61:
            if (pmWork.resultPtr) {
                *pmWork.resultPtr = arg;
            }
            arg = 0;
            break;
        case 0x60:
            arg = 0;
            break;
        case 0x62:
            break;
        case 0x63:
            pmWork.flag = 1;
            break;
    }
    PMi_CallCallbackAndUnlock(arg);
}

void SendPmPxiWordsAndWait(u32 *cmd, int n) {
    vu32 res;
    int i;
    u32 e;
    while (1) {
        e = OS_DisableInterrupts();
        if (!PMi_Lock()) {
            OS_RestoreInterrupts(e);
            continue;
        }
        res = 0xffff0000;
        pmWork.cb = (void (*)(u32, void *)) PMi_DummyCallback;
        pmWork.cbArg = (void *) &res;
        for (i = 0; i < n; i++) {
            PMi_SendPxiData(cmd[i]);
        }
        OS_RestoreInterrupts(e);
        while (res == 0xffff0000) {
            OS_SpinWait(0xa3a47);
        }
        if (res == 0) {
            return;
        }
        OS_SpinWait(0xa3a47);
    }
}

int PMi_SendSleepStart(u32 trigger, u32 keyPattern) {
    u32 cmd[2];
    cmd[0] = 0x3006000;
    SendPmPxiWordsAndWait(cmd, 1);
    while (PMi_SetLCDPower(0, 2, 0, 1) != 1) {
    }
    cmd[0] = (trigger & 0xff) | 0x6200 | 0x2000000;
    cmd[1] = 0x1010000 | (u16) keyPattern;
    SendPmPxiWordsAndWait(cmd, 2);
    return 0;
}

int SendPmCommandAsync(u32 cmd, u32 data, u16 *res, void (*cb)(u32, u32 *), u32 *arg) {
    u32 e = OS_DisableInterrupts();
    if (!PMi_Lock()) {
        OS_RestoreInterrupts(e);
        return 1;
    }
    pmWork.cb = (void (*)(u32, void *)) cb;
    pmWork.cbArg = arg;
    pmWork.resultPtr = res;
    PMi_SendPxiData((cmd & 0xff) | 0x6100 | 0x2000000);
    PMi_SendPxiData(0x1010000 | (u16) data);
    OS_RestoreInterrupts(e);
    return 0;
}

int SendPmCommand(u32 cmd, u32 data, u16 *res) {
    u32 r;
    int ret = SendPmCommandAsync(cmd, data, res, PMi_DummyCallback, &r);
    if (ret != 0) {
        return ret;
    }
    pmWaitFunc();
    return r;
}

int PMi_SetLEDAsync(u32 ledStatus, void (*cb)(u32, u32 *), u32 *arg) {
    u32 cmd;
    switch (ledStatus) {
        case 1:
            cmd = 1;
            break;
        case 3:
            cmd = 2;
            break;
        case 2:
            cmd = 3;
            break;
        default:
            cmd = 0;
            break;
    }
    if (cmd == 0) {
        return 0xffff;
    }
    return SendPmCommandAsync(cmd, 0, 0, cb, arg);
}

int PMi_SetLED(u32 ledStatus) {
    u32 r;
    int ret = PMi_SetLEDAsync(ledStatus, PMi_DummyCallback, &r);
    if (ret != 0) {
        return ret;
    }
    pmWaitFunc();
    return r;
}

int PM_SetBackLightAsync(u32 target, u32 power, void (*cb)(u32, u32 *), u32 *arg) {
    u32 cmd = 0;
    if (target == 0) {
        if (power == 1) {
            cmd = 6;
        }
        if (power == 0) {
            cmd = 7;
        }
    } else if (target == 1) {
        if (power == 1) {
            cmd = 4;
        }
        if (power == 0) {
            cmd = 5;
        }
    } else if (target == 2) {
        if (power == 1) {
            cmd = 8;
        }
        if (power == 0) {
            cmd = 9;
        }
    }
    if (cmd == 0) {
        return 0xffff;
    }
    return SendPmCommandAsync(cmd, 0, 0, cb, arg);
}

int PM_SetBackLight(u32 target, u32 power) {
    u32 r;
    int ret = PM_SetBackLightAsync(target, power, PMi_DummyCallback, &r);
    if (ret != 0) {
        return ret;
    }
    pmWaitFunc();
    return r;
}

int PM_ForceToPowerOffAsync(void (*cb)(u32, u32 *), u32 *arg) {
    void (*old)(void) = pmWaitFunc;
    pmWaitFunc = WaitPowerLockWithIrqOffOrIrqMode;
    PrepareLcdForPowerOff();
    pmWaitFunc = old;
    return SendPmCommandAsync(0xe, 0, 0, cb, arg);
}

int ForceToPowerOffAndWait(void) {
    u32 r;
    int ret = PM_ForceToPowerOffAsync(PMi_DummyCallback, &r);
    if (ret != 0) {
        return ret;
    }
    pmWaitFunc = WaitPowerLockWithIrqOff;
    pmWaitFunc();
    pmWaitFunc = WaitPowerLockInIrqMode;
    return r;
}

// Never returns: once ForceToPowerOffAndWait reports 0 it disables interrupts, calls MI_StopAllDma and loops on OS_Halt.
// Declared u32 as in card_dev.h because CARD_TerminateForPulledOut (card_pullout.c) tests a result; those tests
// never run.
u32 PM_ForceToPowerOff(void) {
    if (ForceToPowerOffAndWait() != 0) {
        do {
            OS_SpinWait(0xa3a47);
        } while (ForceToPowerOffAndWait() != 0);
    }
    OS_DisableInterrupts();
    MI_StopAllDma();
    while (1) {
        OS_Halt();
    }
}

int PMi_WriteRegister(u32 status);
int PM_SetAmp(u32 status) {
    pmWork.field10 = status;
    return PMi_WriteRegister(status);
}

int PMi_WriteRegister(u32 status) {
    if (!PM_GetLCDPower()) {
        return 0;
    }
    return SendPmCommand(0x10, (u16) status, 0);
}

int PM_SetAmpGain(u32 gain) {
    return SendPmCommand(0x11, (u16) gain, 0);
}

int PM_GetBackLight(u32 *top, u32 *bottom) {
    u16 st;
    int ret = SendPmCommand(0xf, 1, &st);
    if (ret != 0) {
        return ret;
    }
    if (top) {
        *top = (st & 8) != 0;
    }
    if (bottom) {
        *bottom = (st & 4) != 0;
    }
    return ret;
}

void PMi_SendPxiData(u32 word) {
    while (PXI_SendWordByFifo(8, word, 0) != 0) {
    }
}

void PM_GoSleepMode(u32 flags, u32 a, u32 b) {
    int ok = 0;
    u32 dispA;
    u32 led0;
    u32 e;
    u32 mask;
    u32 led1;
    u32 dispB;
    u32 lcd;
    vu32 tick;
    u32 cur;
    u16 ime;
    u32 t;
    PMi_ExecuteList(pmWork.preList);
    ime = REG_IME;
    REG_IME = 0;
    e = OS_DisableInterrupts();
    mask = OS_DisableIrqMask(0x3fffff);
    OS_SetIrqMask((OS_IsTickAvailable() ? 8 : 0) | 0x40000);
    OS_RestoreInterrupts(e);
    t = REG_IME;
    REG_IME = 1;
    if (flags & 8) {
        if (*(vu16 *) 0x027ffc40 == 2) {
            flags &= ~8;
        }
    }
    if (flags & 0x10) {
        if (CTRDG_IsExisting() == 0) {
            flags &= ~0x10;
        }
    }
    dispA = reg_GX_DISPCNT;
    dispB = reg_GXS_DB_DISPCNT;
    lcd = PM_GetLCDPower();
    while (PM_GetBackLight(&led0, &led1)) {
        OS_SpinWait(0xa3a47);
    }
    while (PM_SetBackLight(2, 0)) {
        OS_SpinWait(0xa3a47);
    }
    tick = *(vu32 *) 0x027ffc3c;
    do {
        cur = *(vu32 *) 0x027ffc3c;
    } while (tick == cur);
    tick = *(vu32 *) 0x027ffc3c;
    reg_GX_DISPCNT &= ~0x30000;
    reg_GXS_DB_DISPCNT &= ~0x10000;
    do {
        cur = *(vu32 *) 0x027ffc3c;
    } while (tick == cur);
    tick = *(vu32 *) 0x027ffc3c;
    do {
        cur = *(vu32 *) 0x027ffc3c;
    } while (tick == cur);
    pmWork.flag = 0;
    PMi_SendSleepStart((u16) (flags | (led0 ? 0x40 : 0) | (led1 ? 0x80 : 0)), (u16) (a | b));
    while (pmWork.flag == 0) {
        OS_Halt();
    }
    if (flags & 8) {
        if (reg_OS_IF & 0x100000) {
            ok = 1;
        }
    }
    if (!ok) {
        if (lcd == 1) {
            while (PMi_SetLCDPower(1, 1, 1, 1) != 1) {
            }
        } else {
            if (PMi_SetLED(1)) {
                do {
                    OS_SpinWait(0xa3a47);
                } while (PMi_SetLED(1));
            }
        }
        reg_GX_DISPCNT = dispA;
        reg_GXS_DB_DISPCNT = dispB;
    }
    OS_SpinWait(0x360000);
    OS_DisableInterrupts();
    OS_SetIrqMask(mask);
    OS_RestoreInterrupts(e);
    t = REG_IME;
    REG_IME = ime;
    if (ok) {
        PM_ForceToPowerOff();
    }
    PMi_ExecuteList(pmWork.postList);
}

int PMi_SetLCDPower(int a, int b, int c, int d) {
    switch (a) {
        case 1:
            if (c == 0) {
                if (*(vu32 *) 0x027ffc3c - pmWork.vcount4 <= 7) {
                    return 0;
                }
            }
            if (b) {
                if (d) {
                    if (PMi_SetLED(b)) {
                        do {
                            OS_SpinWait(0xa3a47);
                        } while (PMi_SetLED(b));
                    }
                } else {
                    if (PMi_SetLEDAsync(b, 0, 0)) {
                        do {
                            OS_SpinWait(0xa3a47);
                        } while (PMi_SetLEDAsync(b, 0, 0));
                    }
                }
            }
            REG_POWCNT |= 1;
            if (PMi_WriteRegister(pmWork.field10)) {
                do {
                    OS_SpinWait(0xa3a47);
                } while (PMi_WriteRegister(pmWork.field10));
            }
            break;
        case 0:
            if (PMi_WriteRegister(0)) {
                do {
                    OS_SpinWait(0xa3a47);
                } while (PMi_WriteRegister(0));
            }
            if (*(vu32 *) 0x027ffc3c - pmWork.vcount8 <= 2) {
                OS_WaitVBlankIntr();
                OS_WaitVBlankIntr();
            }
            REG_POWCNT &= ~1;
            pmWork.vcount4 = *(vu32 *) 0x027ffc3c;
            if (b) {
                if (d) {
                    if (PMi_SetLED(b)) {
                        do {
                            OS_SpinWait(0xa3a47);
                        } while (PMi_SetLED(b));
                    }
                } else {
                    if (PMi_SetLEDAsync(b, 0, 0)) {
                        do {
                            OS_SpinWait(0xa3a47);
                        } while (PMi_SetLEDAsync(b, 0, 0));
                    }
                }
            }
            break;
    }
    return 1;
}

int PM_SetLCDPower(int power) {
    return PMi_SetLCDPower(power == 1 ? power : 0, 0, 0, 1);
}

int PM_GetLCDPower(void) {
    return (REG_POWCNT & 1) != 0;
}

void PMi_PrependList(PMCallbackInfo **head, PMCallbackInfo *node) {
    if (head != NULL) {
        node->next = *head;
        *head = node;
    }
}

void PMi_AppendList(PMCallbackInfo **head, PMCallbackInfo *node) {
    PMCallbackInfo *cur, *nx;
    if (head == NULL) {
        return;
    }
    cur = *head;
    if (cur == NULL) {
        node->next = NULL;
        *head = node;
        return;
    }
    nx = cur->next;
    while (nx != NULL) {
        cur = nx;
        nx = nx->next;
    }
    node->next = nx;
    cur->next = node;
}

void PMi_DeleteList(PMCallbackInfo **head, PMCallbackInfo *node) {
    PMCallbackInfo *cur, *prev;
    u32 e;
    if (head == NULL) {
        return;
    }
    e = OS_DisableInterrupts();
    cur = *head;
    prev = cur;
    while (cur != NULL) {
        if (cur == node) {
            if (cur == prev) {
                *head = cur->next;
            } else {
                prev->next = cur->next;
            }
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    OS_RestoreInterrupts(e);
}

void PMi_ExecuteList(PMCallbackInfo *list) {
    if (list == NULL) {
        return;
    }
    do {
        list->func(list->arg);
        list = list->next;
    } while (list != NULL);
}

void PM_PrependPreSleepCallback(PMCallbackInfo *node) {
    PMi_PrependList(&pmWork.preList, node);
}

void PM_AppendPostSleepCallback(PMCallbackInfo *node) {
    PMi_AppendList(&pmWork.postList, node);
}

void PM_DeletePreSleepCallback(PMCallbackInfo *node) {
    PMi_DeleteList(&pmWork.preList, node);
}

void PM_DeletePostSleepCallback(PMCallbackInfo *node) {
    PMi_DeleteList(&pmWork.postList, node);
}
