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
    short (*mSamples)[3][32];    /* 0x000, two channels, in pad04 */
    u8 pad04[0x1a0];
    int *mScaleTable;               /* 0x1a4 */
    signed char b1a8, mFrameRead, b1aa, mBitsPerSample;
    int mBlockIndex;
    CriBits *src;                /* 0x1b0 */
    MpSyn *mSynth;                /* 0x1b4 */
    FrameHdr mFrameHdr;
    SbInfo info;            /* 0x1e8 */
    u8 pad224[0x224 - 0x1e8 - sizeof(SbInfo)];
    int mAlloc[2][32];
    int mScaleSelect[2][32];
    int mScaleFactors[2][3][32];
    u8 a724[0x300];
    Bytes8 mKey;            /* 0xa24 */
} CriSndPlayer;

CriSndPlayer *SndPlayerCreate(void *work, u32 size);
void SndPlayerRelease(CriSndPlayer *player);
void SndPlayerReset(CriSndPlayer *player);
void SndPlayerResetAndSetSrc(CriSndPlayer *player, CriBits *src);
void SndPlayerReadHdr(CriSndPlayer *player);
int SndPlayerDecodeBlock(CriSndPlayer *player, short *out, int channel, int numSamples);
int SndPlayerReadFrame(CriSndPlayer *player);
int SndPlayerIsFrameDone(CriSndPlayer *player);
int SndPlayerGetBitsPerSample(CriSndPlayer *player);
int SndPlayerGetBlockSamples(CriSndPlayer *player);
int SndPlayerGetTotalSamples(CriSndPlayer *player);

#endif
