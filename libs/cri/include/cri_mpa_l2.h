#ifndef CRI_MPA_L2_H
#define CRI_MPA_L2_H

#include "cri_ahx_bitrd.h"
#include "cri_types.h"

typedef struct FrameHdr {
    int id, layer, nocrc, bitrate, freq, pad, priv, mode, modeext, copy, orig, emph;
} FrameHdr;

typedef struct QEnt {
    short grp, bits, cls, pad;
    int mul, add;
} QEnt;

typedef struct Bytes8 {
    u8 b[8];
} Bytes8;

/* the stream and subband information of a player */
typedef struct SbInfo {
    union {
        struct {
            int i0;                /* 0x00, the information is set */
            int nch;               /* 0x04 */
        };
        u8 b[8];
    };
    int i8;                        /* 0x08, sample rate */
    int ic;                        /* 0x0c, total samples */
    int sblimit;                   /* 0x10 */
    int bound;                     /* 0x14 */
    QEnt (*alloc)[16];             /* 0x18 */
    Pair16 p1c, p20, p24, p28, p2c, p30;
    union {
        Bytes8 tail;               /* 0x34 */
        short sel[4];
    };
} SbInfo;                          /* 0x3c */

void func_0204b314(void *p, void *key);
int func_0204b344(CriBits *bs, FrameHdr *h);
void func_0204b44c(FrameHdr *h, SbInfo *si);
void func_0204b4f8(CriBits *bs, SbInfo *si, int (*out)[32]);
void func_0204b5f4(CriBits *bs, SbInfo *si, int (*alloc)[32], int (*sfsel)[32], int (*scf)[3][32]);
void func_0204b880(CriBits *bs, SbInfo *si, int (*alloc)[32], int (*scf)[3][32], long part, short (*out)[3][32], int *mtab);

#endif
