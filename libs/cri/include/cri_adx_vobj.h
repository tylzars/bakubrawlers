#ifndef CRI_ADX_VOBJ_H
#define CRI_ADX_VOBJ_H

#include "cri_adx_vol.h"
#include "cri_mem_blk.h"
#include "cri_fader.h"
typedef struct PoolCfg {
    int w0, w4, w8, wc, w10;
    signed char b14, b15, b16, b17;
    int i18, i1c, i20, i24;
} PoolCfg;

typedef struct PoolEnt {
    CriMemBlk *o;                     /* 0x00 */
    signed char st;                   /* 0x04 */
    signed char mode;                 /* 0x05 */
    short pad6;
    CriFader *f;                      /* 0x08 */
} PoolEnt;

/* a start request: kind picks the CriMemBlkVt start function and the members it takes */
typedef struct CriStartReq {
    int kind;                         /* 0x00 */
    char *name;                       /* 0x04, kinds 0 and 1 */
    int part, no;                     /* 0x08, kind 2 */
    void *buf;                        /* 0x10, kind 3 */
    int size;                         /* 0x14, kind 3 */
    Hdr *hdr;                         /* 0x18, kind 4 */
    int idx;                          /* 0x1c, kind 4 */
    int off, len;                     /* 0x20, kind 1 */
} CriStartReq;                        /* 0x28 */

/* the sound object (PoolObjInit, cri_adx_vobj.c; its fades are in cri_fade_grp.c) */
struct PoolObj {
    CriMemBlk *slot[2];               /* 0x00 */
    CriMemBlk *cur;                   /* 0x08 */
    CriMemBlk *prev;                  /* 0x0c */
    int idx;                          /* 0x10 */
    int prevIdx;                      /* 0x14 */
    PoolEnt ent[2];                   /* 0x18 */
    CriStartReq req;                  /* 0x30 */
    int i58, i5c;                     /* 0x58 */
    int i60;
    int i64, i68;                     /* 0x64 */
    int i6c, i70;
    char *p74;                        /* 0x74 */
    char *p78;                        /* 0x78 */
    int i7c;
    PoolCfg cfg;                      /* 0x80 */
    int cnt;                          /* 0xa8 */
    signed char state;                /* 0xac */
    int ib0, ib4, ib8, ibc, ic0, ic4;
    int *pc8;                         /* 0xc8 */
    int cc, d0;
    int d4, d8;
    PoolObjCb dc;                     /* 0xdc */
};                                    /* 0xe0 */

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
Adx *PoolObjGetAdx(PoolObj *o, int i);
int PoolObjGetAdxCount(PoolObj *o);

#endif
