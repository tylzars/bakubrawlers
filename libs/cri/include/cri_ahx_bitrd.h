#ifndef CRI_AHX_BITRD_H
#define CRI_AHX_BITRD_H

#include "cri_sj.h"

typedef struct CriBits {
    int used;                      /* 0x00 */
    CriVObj *src;                  /* 0x04 */
    int acc;                       /* 0x08 */
    int bits;                      /* 0x0c */
    int pos;                       /* 0x10 */
    int total;                     /* 0x14 */
    int chunk;                     /* 0x18 */
    unsigned char *base;           /* 0x1c */
    int len;                       /* 0x20 */
    int avail;                     /* 0x24 */
    unsigned char *cur;            /* 0x28 */
} CriBits;

CriBits *CriBitsCreate(CriVObj *src, char *buf, int size);
void CriBitsClear(CriBits *r);
void CriBitsReset(CriBits *r, CriVObj *src);
int CriBitsCanRead(CriBits *r, int n);
int CriBitsRead(CriBits *r, int n);
int CriBitsGetPos(CriBits *r);
int CriBitsIsEmpty(CriBits *r);
int func_0204e7a0(CriBits *r);

#endif
