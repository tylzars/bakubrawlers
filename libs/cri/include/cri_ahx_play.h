#ifndef CRI_AHX_PLAY_H
#define CRI_AHX_PLAY_H

#include "cri_sj.h"

typedef struct CriPlay {
    struct CriSndPlayer *dec;  /* 0x00 */
    struct CriBits *bits;      /* 0x04 */
    signed char used;          /* 0x08 */
    signed char state;         /* 0x09 */
    signed char nch;           /* 0x0a */
    signed char f0b;           /* 0x0b */
    int i0c;
    CriVObj *src;              /* 0x10 */
    CriVObj *ch[2];            /* 0x14 */
    int i1c, i20, i24, i28, i2c;
    int i30, i34, i38, i3c, i40;
    void (*cb44)(int);
    int arg48;
    void (*cb4c)(int, int, void *, int);
    int arg50;
} CriPlay;

void func_0204d98c(void);
void func_0204da34(void);
CriPlay *CriPlayCreate(CriVObj *h, int n, CriVObj **arr, char *buf, int size);
void CriPlayRelease(CriPlay *o);
int CriPlayGetState(CriPlay *o);
void CriPlaySetSrc(CriPlay *o, CriVObj *s);
void CriPlayStart(CriPlay *o);
void CriPlayStop(CriPlay *o);
void CriPlayAdvance(CriPlay *o);
int func_0204df6c(CriPlay *o);
int func_0204df74(CriPlay *o);
void func_0204df7c(CriPlay *o, void (*cb)(int, int, void *, int), int arg);
void func_0204dfa8(CriPlay *o, short *key);
void func_0204dfb8(CriPlay *o, int v);
void func_0204dfc0(CriPlay *o);

#endif
