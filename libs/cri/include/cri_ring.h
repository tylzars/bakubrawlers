#ifndef CRI_RING_H
#define CRI_RING_H

#include "cri_sj.h"

typedef struct CriRing {
    void *vt;           /* 0x00 */
    int used;           /* 0x04 */
    void *p8;           /* 0x08 */
    int c, d10;         /* 0x0c, 0x10 */
    int rd, wr;         /* 0x14, 0x18 */
    char *buf;          /* 0x1c */
    int size;           /* 0x20 */
    int extra;          /* 0x24 */
    int tot28, tot2c, tot30, tot34;
    void (*cb)(void *, int);   /* 0x38 */
    void *cbarg;        /* 0x3c */
    void (*peek)(void *, void *);  /* 0x40 */
    void *peekarg;      /* 0x44 */
} CriRing;

/* 0x24-byte object (6-entry pool) */
typedef struct CriBuf {
    void *vt;           /* 0x00 */
    int used;           /* 0x04 */
    void *p8;           /* 0x08 */
    int c, d10;         /* 0x0c, 0x10 */
    char *buf;          /* 0x14 */
    int size;           /* 0x18 */
    void (*cb)(void *, int);   /* 0x1c */
    void *cbarg;        /* 0x20 */
} CriBuf;

typedef struct CriUuid {
    unsigned int d1;
    unsigned short d2, d3;
    unsigned char d4[8];
} CriUuid;

void CriRingSendJoinedText(const char *a, const char *b);
void CriRingPoolAddRef(void);
void CriRingPoolReleaseRef(void);
void *CriRingAlloc(char *a, int b, int c);

#endif
