/* stream objects (cri_stm.c) and their control (cri_stm_ctl.c) */
#ifndef CRI_STM_H
#define CRI_STM_H

#include "cri_state.h"
#include "cri_sj.h"
#include "cri_stm_c.h"

typedef struct Stm {
    signed char used;      /* 0x00 */
    signed char state;     /* 0x01 */
    signed char s2;
    signed char s3;
    CriVObj *io;           /* 0x04 */
    void *h8;              /* 0x08 */
    int c;                 /* 0x0c */
    long long size;        /* 0x10 */
    int sectors;           /* 0x18 */
    int i1c, i20, i24;
    CriSpan span;          /* 0x28 */
    int i30, i34;
    int i38;
    void (*cb)(void *);    /* 0x3c */
    void *cbarg;
    int i44;
    signed char b48, b49, b4a, b4b, b4c, b4d;
    short pad4e;
    int i50;
    char *i54;             /* file name */
    int i58, i5c;
    unsigned i60;
} Stm;

typedef struct StmGlob {
    int pad0;
    int idxB;
    int idxA;
    int refs;
    int i10;
    int i14;
} StmGlob;

int func_02041744(CriStm *s);
int func_02041754(CriStm *s);
int func_02041764(CriStm *s);
int func_02041774(CriStm *s);
int func_02041790(CriStm *s);
int func_020417a0(CriStm *s);
int func_020417b0(CriStm *s);
int func_020417f8(CriStm *s, int a);
void *func_02041848(CriStm *s);
void func_02041850(CriStm *s);
void func_02041860(CriStm *s);
int func_02041870(CriStm *s);
int StmPoolAddRef(void);
void StmPoolReleaseRef(void);
Stm *StmAlloc(CriVObj *a, int n);
void StmDealloc(Stm *s);
void StmRequestOpenFile(Stm *s, char *a, int b, int c, long long x);
void StmCloseFile(Stm *s);
int StmGetState(Stm *s);
int StmSetPos(Stm *s, int v);
int StmStart(Stm *s);
void StmStop(Stm *s);
void StmSetReadEndCallback(Stm *s, void (*a)(void *), void *b);

#endif
