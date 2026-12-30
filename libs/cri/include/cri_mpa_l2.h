#ifndef CRI_MPA_L2_H
#define CRI_MPA_L2_H

#include "cri_ahx_bitrd.h"

typedef struct FrameHdr {
    int id, layer, nocrc, bitrate, freq, pad, priv, mode, modeext, copy, orig, emph;
} FrameHdr;

typedef struct QEnt {
    short grp, bits, cls, pad;
    int mul, add;
} QEnt;

typedef struct SbInfo {
    int i0;
    int nch;          /* 0x04 */
    int i8;
    int ic;
    int sblimit;      /* 0x10 */
    int bound;        /* 0x14 */
    QEnt (*alloc)[16]; /* 0x18 */
    int pad1c[6];
    short sel[4];     /* 0x34 */
} SbInfo;

int func_0204b344(CriBits *bs, FrameHdr *h);

#endif
