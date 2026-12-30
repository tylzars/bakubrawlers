#ifndef CRI_SND_PLAY_H
#define CRI_SND_PLAY_H

#include "cri_ahx_bitrd.h"
#include "cri_mpa_l2.h"
#include "cri_mpa_synth.h"
#include "cri_types.h"

#include "cri_snd_tbl.h"

/* ---- player object (0xa2c bytes) ---- */
typedef struct Bytes8 {
    u8 b[8];
} Bytes8;

typedef struct Pair16 {
    u16 a, b;
} Pair16;

typedef struct SndInfo {
    union {
        struct {
            int flag, i04;
        };
        u8 b[8];
    };
    int i08, i0c;
    u8 pad10[0x0c];
    Pair16 p1c, p20, p24, p28, p2c, p30;
    union {
        Bytes8 tail;    /* 0x34 */
        struct {
            u16 w34, w36, w38, w3a;
        };
    };
} SndInfo;

typedef struct SndPlayer {
    u8 *buf0;               /* 0x000 */
    u8 pad04[0x1a0];
    int i1a4;
    signed char b1a8, b1a9, b1aa, b1ab;
    int i1ac;
    CriBits *src;                /* 0x1b0 */
    MpSyn *h;                /* 0x1b4 */
    FrameHdr a1b8;
    SndInfo info;           /* 0x1e8 */
    u8 pad224[0x224 - 0x1e8 - sizeof(SndInfo)];
    u8 a224[0x100];
    u8 a324[0x100];
    u8 a424[0x300];
    u8 a724[0x300];
    Bytes8 tail;            /* 0xa24 */
} SndPlayer;

typedef struct SndHdr {
    u8 b0, b1, b2;
    signed char b3;
    int i4;
    int i8;
    u8 pad0c[0x24 - 0x0c];
    Pair16 p24, p28, p2c, p30, p34, p38;
    u8 pad3c[0x3d - 0x3c];
    signed char b3d;
    u8 pad3e[2];
} SndHdr;

void SndPlayerRelease(SndPlayer *p);
void SndPlayerReset(SndPlayer *p);
void SndPlayerResetAndSetSrc(SndPlayer *p, int src);
void SndPlayerReadHdr(SndPlayer *p);
int func_0204b150(SndPlayer *p);
int func_0204b224(SndPlayer *p);
int func_0204b2dc(SndPlayer *p);
int func_0204b2e8(SndPlayer *p);
int func_0204b2f4(SndPlayer *p);

#endif
