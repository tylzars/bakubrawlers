#ifndef CRI_MEM_BLK_H
#define CRI_MEM_BLK_H

#include "cri_adx.h"

/* CRI audio: CriMemBlk, a 0xc-byte object with a vtable around one Adx object (its other functions are in
   cri_adx_vol.c) */
typedef struct CriMemSrc {
    int a;                            /* 0x00 */
    int b;                            /* 0x04 */
    int c;                            /* 0x08 */
} CriMemSrc;

/* vtable gCriMemBlkVt: CriMemBlkAllocAdx, CriMemBlkDeallocAdx, CriMemBlkRequestStartFile,
   CriMemBlkRequestStartFileRange here, then CriMemBlkStartAfs.. CriMemBlkGetAdx (cri_adx_vol.c) */
typedef struct CriMemBlkVt CriMemBlkVt;

typedef struct CriMemBlk {
    const CriMemBlkVt *vt;            /* 0x00, gCriMemBlkVt, set by CriMemBlkReset */
    Adx *adx;                         /* 0x04, the Adx object from AdxAlloc / AdxAllocNch1 */
    int src;                          /* 0x08 */
} CriMemBlk;

struct CriMemBlkVt {
    int (*unk00)(CriMemBlk *, CriMemSrc *, void *, int);
    void (*unk04)(CriMemBlk *);
    void (*unk08)(CriMemBlk *, const char *);
    void (*unk0c)(CriMemBlk *, const char *, int, int);
    void (*unk10)(CriMemBlk *, int, int);
    void (*unk14)(CriMemBlk *, void *, int);
    void (*unk18)(CriMemBlk *, Hdr *, int);
    void (*unk1c)(CriMemBlk *);
    void (*unk20)(CriMemBlk *, int);
    int (*unk24)(CriMemBlk *);
    int (*unk28)(CriMemBlk *);
    void (*unk2c)(CriMemBlk *, int);
    int (*unk30)(CriMemBlk *);
    void (*unk34)(CriMemBlk *, int, int);
    int (*unk38)(CriMemBlk *, int);
    void (*unk3c)(CriMemBlk *, int);
    Adx *(*unk40)(CriMemBlk *);
};

CriMemBlk *CriMemBlkCreate(void *work, unsigned size);
void func_02050ea8(CriMemBlk *m);
int CriMemBlkAllocAdx(CriMemBlk *m, CriMemSrc *s, void *work, int size);
void CriMemBlkDeallocAdx(CriMemBlk *m);
void CriMemBlkRequestStartFile(CriMemBlk *m, const char *name);
void CriMemBlkRequestStartFileRange(CriMemBlk *m, const char *name, int off, int len);

#endif
