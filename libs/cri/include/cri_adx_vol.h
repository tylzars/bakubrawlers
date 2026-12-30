#ifndef CRI_ADX_VOL_H
#define CRI_ADX_VOL_H

#include "cri_mem_blk.h"
#include "cri_fader.h"

typedef struct CriX {
    struct Pool *pool;                       /* 0x00, the owning Pool: its slot[4] are read in func_020511fc */
    CriFader *h;
    CriFader sub;
    int f4c;
    signed char mode;
    int t54, t58, t5c;
} CriX;

void func_020510ac(CriMemBlk *o);
CriX *CriXCreate(CriX *o, unsigned size);
void func_02051110(CriX *o);
int func_02051124(CriX *o);
void func_020511a4(CriX *o);
void func_020511c8(CriX *o);
int func_02051514(int a, int b, char *name, int *s8, int *sc, int *s10);
int func_020511d4(CriX *o);
int func_020511dc(CriX *o);
int func_020511e4(CriX *o);
void func_020511f4(CriX *o, void *pool);
void func_020511fc(CriX *o);
int FindFourBytes(char *s, int n, short *out);
void func_020514f8(void *o);
void func_020514fc(void *o);
void func_02051500(void *o, int v);
void func_02051504(void *o);
void func_02051508(void);
void func_0205150c(void);
void func_02051510(void);
void func_0205151c(void);
void func_02051520(void);
void *func_02051524(void *o);

#endif
