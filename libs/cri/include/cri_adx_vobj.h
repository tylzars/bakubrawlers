#ifndef CRI_ADX_VOBJ_H
#define CRI_ADX_VOBJ_H

#include "cri_adx_vol.h"
typedef struct CriPoolVt {
    int (*f0)();
    void (*destroy)();
    int pad8[6];
    void (*f20)();
    int (*f24)();
    int (*f28)();
    int pad2c[5];
    void *(*f40)();
} CriPoolVt;

typedef struct VObj {
    const CriPoolVt *vt;
} VObj;

typedef struct PoolCfg {
    int w0, w4, w8, wc, w10;
    signed char b14, b15, b16, b17;
    int i18, i1c, i20, i24;
} PoolCfg;

typedef struct PoolEnt {
    VObj *o;
    signed char s4, s5, s6, s7;
    void *buf;
} PoolEnt;

typedef struct PoolObj {
    VObj *slot[2];       /* 0x00 */
    VObj *cur;           /* 0x08 */
    int pad0c;
    int idx;             /* 0x10 */
    int pad14;
    PoolEnt ent[2];          /* 0x18 */
    int i30;             /* 0x30 */
    char *p34;           /* 0x34 */
    int pad38[8];
    int i58, i5c;        /* 0x58 */
    int pad60;
    int i64, i68;        /* 0x64 */
    int pad6c[2];
    char *p74;           /* 0x74 */
    char *p78;           /* 0x78 */
    int pad7c;
    PoolCfg cfg;             /* 0x80 */
    int cnt;             /* 0xa8 */
    int padac;
    int ib0, ib4, ib8, ibc, ic0, ic4;
    char *pc8;
    int padcc[5];
} PoolObj;                   /* 0xe0 */

typedef struct Pool {
    PoolObj *slot[4];        /* 0x00 */
    CriX *h;             /* 0x10 */
    CriX buf;            /* 0x14 */
    int cnt;             /* 0x74 */
    int i78;
    int i7c;
    void (*cb80)(int);
    int a84;
    void (*cb88)(int);
    int a8c;
} Pool;

int PoolObjInit(PoolObj *o, PoolCfg *cfg, char *buf, int size);
void PoolObjReleaseParts(PoolObj *o);
int PoolObjIsInit(PoolObj *o);
void PoolObjStart(PoolObj *o, const char *a);
void PoolObjStop(PoolObj *o);
void func_0204f878(PoolObj *o, int v);
int func_0204f8ec(PoolObj *o);
int PoolObjGetState(PoolObj *o);
int func_0204f98c(PoolObj *o);
void PoolObjSetVolume(PoolObj *o, int v);
void func_0204fa04(PoolObj *o, int v);
void func_0204fa0c(PoolObj *o, int v);
void func_0204fa14(PoolObj *o, int v);
void func_0204fa1c(PoolObj *o, int v);
void func_0204fa24(PoolObj *o, int v);
void func_0204fa2c(PoolObj *o);
void func_0204fad4(PoolObj *o);
void *PoolObjGetAdx(PoolObj *o, int i);
int PoolObjGetAdxCount(PoolObj *o);

#endif
