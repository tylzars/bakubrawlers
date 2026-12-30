/* the ADX player object (cri_adx_obj.c, cri_adx_ctrl.c, cri_adx_ctrl2.c) */
#ifndef CRI_ADX_H
#define CRI_ADX_H

#include "cri_sj.h"
#include "cri_state.h"
#include "cri_stm.h"
#include "cri_stm_c.h"

typedef struct Adx {
    signed char used;      /* 0x00 */
    signed char state;     /* 0x01 */
    signed char mode;      /* 0x02 */
    signed char nch;       /* 0x03 */
    CriStm *h;             /* 0x04 */
    Stm *stm;              /* 0x08 */
    Ch *ic;                /* 0x0c */
    CriVObj *io10;         /* 0x10 */
    CriVObj *io;           /* 0x14 */
    CriVObj *ch[2];        /* 0x18 */
    char *i20;             /* 0x20, the stream buffer */
    int i24, i28;
    char *i2c;             /* 0x2c, the decode buffers */
    int i30, i34, i38;
    short s3c, s3e, s40, s42[2], s46;
    int i48, i4c, i50;
    int i54, i58, i5c;
    short s60, pad62;
    int i64;
    short s68, s6a;
    signed char b6c, b6d, b6e, b6f;
    signed char b70, b71, b72, b73;
    void *p74;
    CriVObj *p78[2];
    CriVObj *p80[2];
    int i88, i8c, i90;
    void *p94;
    signed char b98, b99, b9a, b9b;
    int i9c, ia0, ia4;
    signed char ba8, ba9, baa, bab;
    char *iac;             /* 0xac, the file name buffer */
    char *ib0;             /* 0xb0, the file name to open */
    int ib4, ib8, ibc, ic0;
} Adx;                     /* 0xc4 */

typedef struct Hdr {
    int w0;
    int w4;
    struct {
        int a, b;
    } e[1];
} Hdr;

typedef struct Glob {
    void (*f0)(int);
    int a4;
    void (*f8)(int);
    int ac;
    void (*f10)(int);
    int a14;
    void (*f18)(int);
    int a1c;
    int pad20;
    int st;
    int i28, i2c;
} Glob;

#endif
