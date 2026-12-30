/* CRI middleware */
#include "cri_state.h"
#include "cri_sj.h"
#include "cri_err.h"
#include "cri_misc_tail.h"
#include "cri_ring2.h"
typedef struct CriCbPair {
    CriCb fn;
    void *arg;
} CriCbPair;
typedef struct CriCbPair2 {
    CriCb2 fn;
    void *arg;
} CriCbPair2;
typedef struct CriLockSt {
    void *volatile owner;
    volatile int cnt;
    volatile int nest;
} CriLockSt;
typedef struct CriFuncEntry {
    void *fn;
    void *arg;
    void *name;
} CriFuncEntry;   /* 0xc */
typedef struct CriFuncTable {
    CriFuncEntry e[6];
} CriFuncTable;                   /* 0x48 */
typedef struct CriNameEnt {
    void *val;
    char name[12];
} CriNameEnt;       /* 0x10 */
typedef struct CriDevCallbackSlot {
    void *fn;
    void (*cb)(void *, void *, int);
    void *arg;
} CriDevCallbackSlot;

CriDevCallbackSlot gCriDevErrCallback;
struct {
    char text[0x80];
} gCriTextBuf;
CriCbPair gCriLockEnterHook;
CriCbPair gCriLockLeaveHook;
int gCriFuncTableRunCounts[8];
int gCriFuncTableRunning[8];
CriFuncTable gCriFuncTables[8];
CriCbPair2 gCriTextCallback[9];    /* only the first is used */
int (*gCriTrySetFlagHook)(int *);
int data_02217344[2];
int data_0221733c[2];
CriLockSt gLockSt;
int gPool3[0x90];
int gPool3Count;
extern char gCriDevCallbackArg[];
extern CriNameEnt gCriDevTable[32];

extern void CopyBytes(void *, const void *, int);
extern void memset(void *, int, int);
extern int strlen(const char *);
extern int strncmp(const char *, const char *, int);
extern void CriPool3ReleaseRefNoLock(void);
extern void CriLockEnter(void *);
extern void CriLockLeave(void *);
extern void CriSvmClear(void);

int CriFuncTableAddNoLock(int table, void *func, void *arg, void *name);
void CriFuncTableRemoveNoLock(int svType, int slot);
void CriFuncTableSetNoLock(int svType, int slot, void *func, void *arg, void *name);
int CriDevTableAdd(const char *name, void *(*getDevice)(void) );
void CriLockEnter(void *);
void CriLockLeave(void *);
void CriSvmClear(void);

void CriPool3AddRefNoLock(void) {
    if (gPool3Count == 0) {
        __clear(gPool3, sizeof(gPool3));
    }
    gPool3Count++;
}

void CriPool3ReleaseRef(void) {
    CriSjLockEnter();
    CriPool3ReleaseRefNoLock();
    CriSjLockLeave();
    CriSjLockReleaseRef();
}

void CriPool3ReleaseRefNoLock(void) {
    if (--gPool3Count == 0) {
        __clear(gPool3, sizeof(gPool3));
    }
}

void CriSplitSpan(CriSpan *in, int limit, CriSpan *head, CriSpan *tail) {
    int len = in->len;
    char *ptr = in->ptr;
    head->ptr = ptr;
    head->len = len;
    tail->len = len;
    if (head->len > limit) {
        head->len = limit;
    }
    tail->len = tail->len - head->len;
    if (tail->len == 0) {
        tail->ptr = 0;
    } else {
        tail->ptr = head->ptr + head->len;
    }
}

/* CriLockEnter / CriLockLeave do nothing until CriStartThreads installs the hooks (CriSetLockEnterHook /
   CriSetLockLeaveHook). */
void CriLockEnter(void *owner) {
    if (gCriLockEnterHook.fn == 0) {
        return;
    }
    gCriLockEnterHook.fn(gCriLockEnterHook.arg);
    if (gLockSt.nest == 0) {
        gLockSt.owner = owner;
    }
    gLockSt.nest++;
}

void CriLockLeave(void *owner) {
    if (gCriLockLeaveHook.fn == 0) {
        return;
    }
    gLockSt.nest--;
    if (gLockSt.nest == 0) {
        if (gLockSt.owner != owner) {
            CriSendFormattedText("2103102:SVM:svm_unlock:lock type miss match.(type org=%d, type now=%d)",
                                 gLockSt.owner, owner);
        }
        gLockSt.owner = 0;
    }
    gCriLockLeaveHook.fn(gCriLockLeaveHook.arg);
}

void CriLockEnter1(void) {
    CriLockEnter((void *) 1);
}
void CriLockLeave1(void) {
    CriLockLeave((void *) 1);
}
void CriLockEnter3(void) {
    CriLockEnter((void *) 3);
}
void CriLockLeave3(void) {
    CriLockLeave((void *) 3);
}

/* The 0x80 size is not enforced: CriFormatStringV ignores it and calls vsprintf. */
void CriSendFormattedText(const char *fmt, ...) {
    char *ap = (char *) (((unsigned) &fmt & ~3u) + 4);
    memset(gCriTextBuf.text, 0, 0x80);
    CriFormatStringV(gCriTextBuf.text, 0x80, fmt, ap);
    if (gCriTextCallback[0].fn) {
        gCriTextCallback[0].fn(gCriTextCallback[0].arg, gCriTextBuf.text);
    }
}

/* A null msg calls gCriTextCallback[0].fn without the null check the other path makes. */
void CriSendText(const char *msg) {
    if (msg == 0) {
        gCriTextCallback[0].fn(gCriTextCallback[0].arg, 0);
        return;
    }
    CriCopyStringN(gCriTextBuf.text, 0x80, msg, 0x7f);
    if (gCriTextCallback[0].fn) {
        gCriTextCallback[0].fn(gCriTextCallback[0].arg, gCriTextBuf.text);
    }
}

int CriFuncTableAdd(int svType, void *func, void *arg, void *name) {
    int slot;
    CriLockEnter1();
    slot = CriFuncTableAddNoLock(svType, func, arg, name);
    CriLockLeave1();
    return slot;
}

int CriFuncTableAddNoLock(int table, void *func, void *arg, void *name) {
    CriFuncEntry *entry;
    int i;
    if (table < 0 || table >= 8) {
        CriSendText("1071205:SVM_SetCbSvrId:illegal svtype");
        return -1;
    }
    entry = gCriFuncTables[table].e;
    i = 0;
    do {
        if (entry->fn == 0) {
            entry->fn = func;
            entry->arg = arg;
            if (name != 0) {
                entry->name = name;
            } else {
                entry->name = "Unknown";
            }
            break;
        }
        i++;
        entry++;
    } while (i < 6);
    if (i == 6) {
        CriSendText("1051001:SVM_SetCbSvr:too many server function");
        return -1;
    }
    return i;
}

void CriFuncTableRemove(int svType, int slot) {
    CriLockEnter1();
    CriFuncTableRemoveNoLock(svType, slot);
    CriLockLeave1();
}

void CriFuncTableRemoveNoLock(int svType, int slot) {
    if (slot < 0 || slot >= 6) {
        CriSendText("1051002:SVM_DelCbSvr:illegal id");
        return;
    }
    if (svType < 0 || svType >= 8) {
        CriSendText("1071206:SVM_SetCbSvrId:illegal svtype");
        return;
    }
    gCriFuncTables[svType].e[slot].fn = 0;
    gCriFuncTables[svType].e[slot].arg = 0;
    gCriFuncTables[svType].e[slot].name = 0;
}

void CriFuncTableSet(int svType, int slot, void *func, void *arg, void *name) {
    CriLockEnter1();
    CriFuncTableSetNoLock(svType, slot, func, arg, name);
    CriLockLeave1();
}

void CriFuncTableSetNoLock(int svType, int slot, void *func, void *arg, void *name) {
    CriFuncEntry *entry;
    if (slot < 0 || slot >= 6) {
        CriSendText("1071201:SVM_SetCbSvrId:illegal id");
        return;
    }
    if (svType < 0 || svType >= 8) {
        CriSendText("1071202:SVM_SetCbSvrId:illegal svtype");
        return;
    }
    entry = &gCriFuncTables[svType].e[slot];
    if (entry->fn != 0) {
        CriSendText("2100801:SVM_SetCbSvrId:over write callback function.");
    }
    entry->fn = func;
    entry->arg = arg;
    if (name != 0) {
        entry->name = name;
    } else {
        entry->name = "Unknown";
    }
}

void CriSetTextCallback(CriCb2 func, void *arg) {
    CriLockEnter1();
    gCriTextCallback[0].fn = func;
    gCriTextCallback[0].arg = arg;
    CriLockLeave1();
}

void CriSetLockEnterHook(CriCb func, void *arg) {
    gCriLockEnterHook.fn = func;
    gCriLockEnterHook.arg = arg;
}

void CriSetLockLeaveHook(CriCb func, void *arg) {
    gCriLockLeaveHook.fn = func;
    gCriLockLeaveHook.arg = arg;
}

int CriFuncTableRun(int table) {
    int i;
    int result = 0;
    CriFuncEntry *entry = gCriFuncTables[table].e;
    for (i = 0; i < 6; i++, entry++) {
        int (*fn)(void *) = entry->fn;
        void *arg = entry->arg;
        if (fn != 0) {
            gCriFuncTableRunning[table] = 1;
            result |= fn(arg);
            gCriFuncTableRunning[table] = 0;
        }
    }
    gCriFuncTableRunCounts[table]++;
    return result;
}

int CriFuncTableRun0(void) {
    return CriFuncTableRun(0);
}
int CriFuncTableRun1(void) {
    return CriFuncTableRun(1);
}
int CriFuncTableRun2(void) {
    return CriFuncTableRun(2);
}
int CriFuncTableRun3(void) {
    return CriFuncTableRun(3);
}
int CriFuncTableRun4(void) {
    return CriFuncTableRun(4);
}
int CriFuncTableRun5(void) {
    return CriFuncTableRun(5);
}
int CriFuncTableRun6(void) {
    return CriFuncTableRun(6);
}
int CriFuncTableRun7(void) {
    return CriFuncTableRun(7);
}

void CriSvmClear(void) {
    int i;
    __clear(gCriFuncTableRunning, sizeof(gCriFuncTableRunning));
    __clear(&gCriLockEnterHook, 8);
    __clear(&gCriLockLeaveHook, 8);
    __clear(data_02217344, 8);
    __clear(data_0221733c, 8);
    for (i = 0; i < 6; i++) {
        gCriFuncTableRunCounts[i] = 0;
    }
    gCriTrySetFlagHook = 0;
}

void CriSvmAddRef(void) {
    if (gLockSt.cnt == 0) {
        CriSvmClear();
    }
    gLockSt.cnt++;
}

void CriSvmReleaseRef(void) {
    gLockSt.cnt--;
    if (gLockSt.cnt != 0) {
        return;
    }
    CriSvmClear();
    __clear(&gCriTextCallback[0], sizeof(gCriTextCallback[0]));
}

/* 1 when this call set *p to 1 (it was not 1 before), else 0. The hook gCriTrySetFlagHook is only ever zeroed. */
int CriTrySetFlag(int *flag) {
    int wasClear;
    if (gCriTrySetFlagHook != 0) {
        wasClear = gCriTrySetFlagHook(flag);
    } else {
        CriLockEnter1();
        if (*flag != 1) {
            wasClear = 1;
        } else {
            wasClear = 0;
        }
        *flag = 1;
        CriLockLeave1();
    }
    return wasClear;
}

void CriDevCallCallback(void *unused, void *msg, int code) {
    if (gCriDevErrCallback.cb == 0) {
        return;
    }
    gCriDevErrCallback.cb(gCriDevErrCallback.arg, msg, code);
}

void CriDevSendText(char *msg) {
    CriDevCallCallback(gCriDevCallbackArg, msg, 0);
}

void CriDevTableAddAndSetCallback(const char *devName, void *(*getDevice)(void), int unused) {
    void **dev;
    if (devName == 0) {
        CriDevSendText("cvFsAddDev #1:illegal device name");
        return;
    }
    if (getDevice == 0) {
        CriDevSendText("cvFsAddDev #2:illegal I/F func name");
        return;
    }
    dev = (void **) CriDevTableAdd(devName, getDevice);
    if (dev == 0) {
        CriDevSendText("cvFsAddDev #3:can not add device");
        return;
    }
    if (dev[1] == 0) {
        return;
    }
    ((void (*)(void *, void *)) dev[1])(CriDevCallCallback, 0);
}

int CriDevTableAdd(const char *name, void *(*getDevice)(void) ) {
    int i;
    void *dev;
    CriStrToUpper((char *) name);
    dev = getDevice();
    if (CriDevTableFind(name) != 0) {
        return (int) dev;
    }
    for (i = 0; i < 32; i++) {
        if (gCriDevTable[i].name[0] == 0) {
            break;
        }
    }
    if (i == 32) {
        return 0;
    }
    gCriDevTable[i].val = dev;
    CopyBytes(gCriDevTable[i].name, name, strlen(name) + 1);
    return (int) dev;
}

void *CriDevTableFind(const char *name) {
    unsigned i;
    CriNameEnt *entry;
    int len = strlen(name);
    entry = gCriDevTable;
    for (i = 0; i < 32; i++, entry++) {
        if (strncmp(name, entry->name, len) == 0) {
            return gCriDevTable[i].val;
        }
    }
    return 0;
}

void CriStrToUpper(char *str) {
    unsigned count = strlen(str) + 1;
    unsigned i = 0;
    if (count == 0) {
        return;
    }
    do {
        if (str[i] >= 'a' && str[i] <= 'z') {
            str[i] -= 0x20;
        }
        i++;
    } while (i < count);
}
