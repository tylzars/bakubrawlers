#ifndef CRI_RING_H
#define CRI_RING_H

#include "cri_sj.h"

typedef struct CriRing {
    void *vt;           /* 0x00 */
    int used;           /* 0x04 */
    void *mUuid;           /* 0x08 */
    int mDataBytes, mFreeBytes;         /* 0x0c, 0x10 */
    int mFreePos, mDataPos;         /* 0x14, 0x18 */
    char *buf;          /* 0x1c */
    int size;           /* 0x20 */
    int extra;          /* 0x24 */
    int mTotalFreeTaken, mTotalFreeCommitted, mTotalDataTaken, mTotalDataCommitted;
    void (*mErrorCallback)(void *, int);   /* 0x38 */
    void *mErrorArg;        /* 0x3c */
    void (*mCommitCallback)(void *, void *);  /* 0x40 */
    void *mCommitArg;      /* 0x44 */
} CriRing;

/* 0x24-byte object (6-entry pool) */
typedef struct CriBuf {
    void *vt;           /* 0x00 */
    int used;           /* 0x04 */
    void *mUuid;           /* 0x08 */
    int mDataBytes, mReadPos;         /* 0x0c, 0x10 */
    char *buf;          /* 0x14 */
    int size;           /* 0x18 */
    void (*mErrorCallback)(void *, int);   /* 0x1c */
    void *mErrorArg;        /* 0x20 */
} CriBuf;

typedef struct CriUuid {
    unsigned int d1;
    unsigned short d2, d3;
    unsigned char d4[8];
} CriUuid;

void CriRingSendJoinedText(const char *code, const char *msg);
void CriRingPoolAddRef(void);
void CriRingPoolReleaseRef(void);
void *CriRingAlloc(char *buf, int size, int extra);

#endif
