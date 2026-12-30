#ifndef CRI_MPA_DEC_H
#define CRI_MPA_DEC_H

#include "cri_ahx_play.h"
typedef struct MpX {             /* decoder state, X */
    int i0;
    int state;                   /* 0x04 */
    int pad8[0x1d];
    int i7c[2];
    int pad84;
    int i88;                     /* 0x88 */
    int pad8c;
    int i90;                     /* 0x90 */
    int i94;                     /* 0x94 */
    int pad98[0x7];
    CriPlay *h;                       /* 0xb4 */
    int padb8;
    int nstep;                   /* 0xbc */
} MpX;

typedef struct MpCtx {
    int i0;
    MpX *x;                      /* 0x04 */
    int pad8[0x14];
    int i5c58[2];                /* 0x58, 0x5c */
} MpCtx;

typedef struct MpObj {
    int i0;
    MpCtx *ctx;                  /* 0x04 */
    int pad8[2];
    CriVObj *h10;                     /* 0x10 */
    int pad14;
    CriVObj *area[1];                /* 0x18 */
} MpObj;

void func_0204bdd4(int *a, int *b);
void func_0204bdfc(MpObj *o, void *buf, int size);
void func_0204bf1c(MpObj *o);

#endif
