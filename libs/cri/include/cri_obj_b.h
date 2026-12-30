/* shared declarations of the CRI objects */
#ifndef CRI_OBJ_B_H
#define CRI_OBJ_B_H

#include "cri_adx_player.h"
#include "cri_slot.h"
#include "cri_ahx_play.h"

struct CriObj {
    short used;                       /* 0x00 */
    short s2;
    int state;                        /* 0x04 */
    struct CriSlot *h;                /* 0x08 */
    signed char c;                    /* 0x0c */
    signed char d, e, f;              /* 0x0d.. */
    int i10, i14, i18;
    short s1c;
    short pad1e;
    int i20;
    short s24, s26;
    int i28, i2c, i30, i34;
    int i38;
    short *i3c;                       /* 0x3c, the decoded samples */
    int i40, i44;
    unsigned char *i48;               /* 0x48, the input data */
    int i4c;
    int i50, i54, i58;
    short *i5c;                       /* 0x5c */
    int i60, i64;
    int i68, i6c, i70;
    int i74;
    CriObjPrepareCb cb78;             /* 0x78 */
    void *i7c;
    CriObjDoneCb cb80;                /* 0x80 */
    void *i84;
    int i88, i8c, i90, i94;
    short s98, s9a;
    short pad9c[2];
    short sa0, sa2, sa4, sa6, sa8, saa;
    short iac[2];                     /* 0xac */
    short ib0[2];                     /* 0xb0 */
    CriPlay *ib4;                     /* 0xb4, the AHX player attached by func_0204bdfc */
    int ib8;
    int nstep;                        /* 0xbc */
    int ic0;
    signed char bc4[16];
    short sd4, sd6, sd8;
    short padda;
    int idc, ie0;
    void (*cbe4)(int, int, int);
    int ie8;
};                                    /* 0xec */

#endif
