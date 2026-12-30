#ifndef CRI_ADX_HDRPARSE_H
#define CRI_ADX_HDRPARSE_H

#include "cri_types.h"

typedef struct CriHdrA {           /* 0x14 bytes */
    short w0, w2;
    int i4, i8, ic, i10;
} CriHdrA;

typedef struct CriHdrB {           /* 0xc bytes */
    short w0, w2;
    signed char b4, b5, b6, b7, b8, b9, ba, bb;
} CriHdrB;

typedef struct CriHdr {
    signed char b0, b1, b2, nb;    /* 0x00 */
    int i4;
    int i8;
    unsigned short wc;
    short na;                      /* 0x0e */
    CriHdrA a[1];                  /* 0x10 */
    union {
        CriHdrB b[2];              /* 0x24 */
        Pair16 pairs[6];           /* the same bytes, copied by pairs into the player */
    } u;
    signed char b3c, b3d;
    short pad3e;
} CriHdr;

int CriHdrParse(unsigned char *src, int size, int *outsize, CriHdr *dst);

#endif
