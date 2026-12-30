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
void CriBitsClear(CriBits *reader);
void CriBitsReset(CriBits *reader, CriVObj *src);
int CriBitsCanRead(CriBits *reader, int count);
int CriBitsRead(CriBits *reader, int count);
int CriBitsGetPos(CriBits *reader);
int CriBitsIsEmpty(CriBits *reader);
int CriBitsFindSync(CriBits *reader);

#endif
