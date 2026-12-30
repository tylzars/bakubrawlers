#ifndef CRI_SND_PLAY_H
#define CRI_SND_PLAY_H

#include "cri_ahx_bitrd.h"
#include "cri_mpa_l2.h"
#include "cri_mpa_synth.h"
#include "cri_adx_hdrparse.h"
#include "cri_types.h"

#include "cri_snd_tbl.h"

/* ---- player object (0xa2c bytes) ---- */
typedef struct CriSndPlayer {
    short (*buf0)[3][32];    /* 0x000, two channels, in pad04 */
    u8 pad04[0x1a0];
    int *i1a4;               /* 0x1a4 */
    signed char b1a8, b1a9, b1aa, b1ab;
    int i1ac;
    CriBits *src;                /* 0x1b0 */
    MpSyn *h;                /* 0x1b4 */
    FrameHdr a1b8;
    SbInfo info;            /* 0x1e8 */
    u8 pad224[0x224 - 0x1e8 - sizeof(SbInfo)];
    int a224[2][32];         /* allocation */
    int a324[2][32];         /* scalefactor selection */
    int a424[2][3][32];      /* scalefactors */
    u8 a724[0x300];
    Bytes8 tail;            /* 0xa24 */
} CriSndPlayer;

CriSndPlayer *SndPlayerCreate(void *work, u32 size);
void SndPlayerRelease(CriSndPlayer *p);
void SndPlayerReset(CriSndPlayer *p);
void SndPlayerResetAndSetSrc(CriSndPlayer *p, CriBits *src);
void SndPlayerReadHdr(CriSndPlayer *p);
int func_0204b238(CriSndPlayer *p, short *dst, int ch, int nblk);
int func_0204b150(CriSndPlayer *p);
int func_0204b224(CriSndPlayer *p);
int func_0204b2dc(CriSndPlayer *p);
int func_0204b2e8(CriSndPlayer *p);
int func_0204b2f4(CriSndPlayer *p);

#endif
