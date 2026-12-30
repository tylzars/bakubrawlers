#ifndef CRI_MEM_BLK_H
#define CRI_MEM_BLK_H

/* CRI audio: CriMemBlk, a 0xc-byte object with a vtable around one Adx object (its other functions are in
   cri_adx_vol.c) */
typedef struct CriMemSrc {
    int a;                            /* 0x00 */
    int b;                            /* 0x04 */
    int c;                            /* 0x08 */
} CriMemSrc;

/* vtable data_0209e4ac: CriMemBlkAllocAdx, CriMemBlkDeallocAdx, CriMemBlkRequestStartFile,
   CriMemBlkRequestStartFileRange here, then func_02050f68.. func_020510a4 (cri_adx_vol.c) */
typedef struct CriMemBlk {
    void *vt;                         /* 0x00, data_0209e4ac, set by func_020510ac */
    void *adx;                        /* 0x04, the Adx object from AdxAlloc / AdxAllocNch1 */
    int src;                          /* 0x08 */
} CriMemBlk;

typedef struct CriMemBlkVt {
    int (*unk00)(CriMemBlk *, CriMemSrc *, int, int);
    void (*unk04)(CriMemBlk *);
    void (*unk08)(CriMemBlk *, int);
    void (*unk0c)(CriMemBlk *, int, int, int);
    void (*unk10)(CriMemBlk *, int, int);
    void (*unk14)(CriMemBlk *, int, int);
    void (*unk18)(CriMemBlk *, int, int);
    void (*unk1c)(CriMemBlk *);
    void (*unk20)(CriMemBlk *, int);
    int (*unk24)(CriMemBlk *);
    int (*unk28)(CriMemBlk *);
    void (*unk2c)(CriMemBlk *, int);
    int (*unk30)(CriMemBlk *);
    void (*unk34)(CriMemBlk *, int, int);
    int (*unk38)(CriMemBlk *, int);
    void (*unk3c)(CriMemBlk *, int);
    void *(*unk40)(CriMemBlk *);
} CriMemBlkVt;

int CriMemBlkAllocAdx(CriMemBlk *m, CriMemSrc *s, int a, int b);
void CriMemBlkDeallocAdx(CriMemBlk *m);
void CriMemBlkRequestStartFile(CriMemBlk *m, int a);
void CriMemBlkRequestStartFileRange(CriMemBlk *m, int a, int b, int c);

#endif
