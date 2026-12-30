/* CRI stream objects */
#include "cri_state.h"
#include "cri_sj.h"
#include "cri_stm.h"
#include "cri_stm_c.h"
#include "cri_adx_finish.h"
#include "cri_adx_player.h"
#include "cri_stm_ctl.h"

typedef struct StmCfg {
    int countB;
    int startB;
    int countA;
} StmCfg;

extern StmGlob data_022163d8;
extern Stm data_022163f0[10];
StmCfg data_020acb8c = {4, 6, 6};
extern int data_02215db4;

extern void *memset(void *, int, int);
extern void OS_Sleep(u32 ms);

int func_02041744(CriStm *s) {
    return CriObjGetTotalSamples(s->obj);
}
int func_02041754(CriStm *s) {
    return CriObjGetNumLoops(s->obj);
}
int func_02041764(CriStm *s) {
    return CriObjGetLoopStartSample(s->obj);
}
int func_02041774(CriStm *s) {
    if (s == 0) {
        return 0;
    }
    return CriObjGetLoopStartByte(s->obj);
}
int func_02041790(CriStm *s) {
    return CriObjGetLoopEndSample(s->obj);
}
int func_020417a0(CriStm *s) {
    return CriObjGetLoopEndByte(s->obj);
}

int func_020417b0(CriStm *s) {
    if (CriObjGetAinfLength(s->obj) > 0 && (unsigned char) (signed char) (s->state - 2) <= 1) {
        return CriObjGetDefaultVolume(s->obj);
    }
    return 0;
}

int func_020417f8(CriStm *s, int a) {
    if (CriObjGetAinfLength(s->obj) > 0 && (unsigned char) (signed char) (s->state - 2) <= 1) {
        return CriObjGetDefaultPan(s->obj, a);
    }
    return -128;
}

void *func_02041848(CriStm *s) {
    return s->buf60;
}
void func_02041850(CriStm *s) {
    CriObjSaveSlotValues(s->obj);
}
void func_02041860(CriStm *s) {
    CriObjRestoreSlotValues(s->obj);
}
int func_02041870(CriStm *s) {
    return s->pad_b0;
}

int StmPoolAddRef(void) {
    if (++data_022163d8.refs == 1) {
        __clear(data_022163f0, sizeof(data_022163f0));
    }
    return 1;
}

void StmPoolReleaseRef(void) {
    if (--data_022163d8.refs == 0) {
        __clear(data_022163f0, sizeof(data_022163f0));
    }
}

void StmInit(Stm *s, void *h, int c, int size, CriVObj *io) {
    StmLockEnter();
    s->state = 1;
    s->s2 = 0;
    s->io = io;
    s->h8 = h;
    s->c = c;
    s->size = size;
    s->sectors = size / 2048 + (size % 2048 > 0);
    s->i30 = 64;
    s->i5c = 0;
    s->i60 = 0xfffff;
    s->i34 = s->sectors;
    if (s->io != 0) {
        int a = io->vt->size(io, 0);
        int b = io->vt->size(io, 1);
        int t = a + b;
        s->i44 = t;
        s->i1c = t;
        s->i20 = t;
    }
    s->b48 = 0;
    s->used = 1;
    StmLockLeave();
}

Stm *StmAllocFromA(void *a, int b, int c, CriVObj *d) {
    Stm *p = 0;
    int n;
    int cnt = data_020acb8c.countA;
    for (n = 0; n < cnt; n++) {
        p = &data_022163f0[data_022163d8.idxA + n];
        if (p->used == 0) {
            break;
        }
    }
    if (n == cnt) {
        return 0;
    }
    StmInit(p, a, b, c, d);
    p->s3 = 1;
    return p;
}

/* Never runs in this build: StmAllocInner calls it for n >= 256 and the only StmAlloc call passes 0
   (cri_adx_obj.c). */
Stm *StmAllocFromB(void *a, int b, int c, CriVObj *d) {
    Stm *p = 0;
    int n;
    int cnt = data_020acb8c.countB;
    for (n = 0; n < cnt; n++) {
        p = &data_022163f0[data_020acb8c.startB + n];
        if (p->used == 0) {
            break;
        }
    }
    if (n == cnt) {
        return 0;
    }
    StmInit(p, a, b, c, d);
    p->s3 = 0;
    return p;
}

extern int StmStartInner(Stm *);
extern void StmStopAndWait(Stm *);
extern void StmCloseFileAndWait(Stm *);
extern void StmCloseFileInner(Stm *);
extern void StmCloseFileAndWaitInner(Stm *);
extern void func_02041dc0(Stm *);
extern void StmStopInner(Stm *);
extern void StmStopAndWaitInner(Stm *);
extern Stm *StmAllocInner(CriVObj *, int);
extern void StmDeallocInner(Stm *);
extern void StmRequestOpenFileInner(Stm *, char *, int, int, long long);
extern int StmGetStateInner(Stm *);
extern int StmSetPosInner(Stm *, int);
extern void StmSetReadEndCallbackInner(Stm *, void (*)(void *), void *);

Stm *StmAlloc(CriVObj *a, int n) {
    Stm *r;
    func_02042748();
    r = StmAllocInner(a, n);
    func_02042754();
    return r;
}

Stm *StmAllocInner(CriVObj *a, int n) {
    if (n < 256) {
        return StmAllocFromA(0, 0, 0, a);
    }
    return StmAllocFromB(0, 0, 0, a);
}

void StmDealloc(Stm *s) {
    func_02042748();
    StmDeallocInner(s);
    func_02042754();
}

/* Blocks in StmStopAndWait until the stream is stopped, then calls StmCloseFileAndWait and clears the entry. */
void StmDeallocInner(Stm *s) {
    if (s == 0) {
        return;
    }
    StmStopAndWait(s);
    StmCloseFileAndWait(s);
    s->used = 0;
    memset(s, 0, 100);
}

void StmRequestOpenFile(Stm *s, char *a, int b, int c, long long x) {
    func_02042748();
    StmRequestOpenFileInner(s, a, b, c, x);
    func_02042754();
}

void StmRequestOpenFileInner(Stm *s, char *a, int b, int c, long long x) {
    StmLockEnter();
    s->c = c;
    s->size = x;
    s->sectors = (x + 0x7ff) / 0x800;
    s->i54 = a;
    s->i58 = b;
    s->b49 = 1;
    StmLockLeave();
}

void StmCloseFile(Stm *s) {
    func_02042748();
    StmCloseFileInner(s);
    func_02042754();
}

void StmCloseFileInner(Stm *s) {
    StmStop(s);
    StmLockEnter();
    if (s->b4d == 1) {
        s->b4a = 1;
    }
    s->b49 = 0;
    StmLockLeave();
}

void StmCloseFileAndWait(Stm *s) {
    func_02042748();
    StmCloseFileAndWaitInner(s);
    func_02042754();
}

void StmCloseFileAndWaitInner(Stm *s) {
    StmStopAndWait(s);
    StmCloseFile(s);
    for (;;) {
        if (s->b4d == 0 && s->b4a == 0) {
            return;
        }
        func_0204035c();
        if (data_02215db4 != 0) {
            OS_Sleep(1);
        }
    }
}

int StmGetState(Stm *s) {
    int r;
    func_02042748();
    r = StmGetStateInner(s);
    func_02042754();
    return r;
}

int StmGetStateInner(Stm *s) {
    return s->state;
}

int StmSetPos(Stm *s, int v) {
    int r;
    func_02042748();
    r = StmSetPosInner(s, v);
    func_02042754();
    return r;
}

int StmSetPosInner(Stm *s, int v) {
    s->i5c = v;
    if (v > s->sectors) {
        s->i5c = s->sectors;
    }
    return s->i5c;
}

void func_02041dc0(Stm *s) {
    s->i38 = 0;
    s->i50 = 0;
    s->state = (s->sectors == 0) ? 3 : 2;
    s->s2 = 0;
    s->span.ptr = 0;
    s->span.len = 0;
    s->b4b = 1;
}

int StmStart(Stm *s) {
    int r;
    func_02042748();
    r = StmStartInner(s);
    func_02042754();
    return r;
}

int StmStartInner(Stm *s) {
    StmLockEnter();
    func_02041dc0(s);
    s->i60 = 0xfffff;
    StmLockLeave();
    return 1;
}

void StmStop(Stm *s) {
    func_02042748();
    StmStopInner(s);
    func_02042754();
}

/* In state 2 with s2 == 1 the stop is only flagged (b4c = 1, b4b cleared); otherwise state 1 at once. */
void StmStopInner(Stm *s) {
    StmLockEnter();
    if (s->state == 2 && s->s2 == 1) {
        s->b4c = 1;
        if (s->b4b == 1) {
            s->b4b = 0;
        }
    } else {
        s->state = 1;
    }
    StmLockLeave();
}

void StmStopAndWait(Stm *s) {
    func_02042748();
    StmStopAndWaitInner(s);
    func_02042754();
}

/* Stops, then waits for state 1 with i28 == 0, stepping func_0204035c (and OS_Sleep(1) while data_02215db4). */
void StmStopAndWaitInner(Stm *s) {
    StmStop(s);
    for (;;) {
        if (s->state == 1 && s->span.ptr == 0) {
            return;
        }
        func_0204035c();
        if (data_02215db4 != 0) {
            OS_Sleep(1);
        }
    }
}

void StmSetReadEndCallback(Stm *s, void (*a)(void *), void *b) {
    func_02042748();
    StmSetReadEndCallbackInner(s, a, b);
    func_02042754();
}

void StmSetReadEndCallbackInner(Stm *s, void (*a)(void *), void *b) {
    s->cb = a;
    s->cbarg = b;
}

