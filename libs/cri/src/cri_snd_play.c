/* CRI audio: sound player object (0xa2c bytes) */
#include "cri_snd_tbl.h"
#include "cri_snd_play.h"
#include "cri_ahx_bitrd.h"
#include "cri_mpa_synth.h"
#include "cri_mpa_l2.h"
#include "cri_types.h"

extern SndGlob gCriSndGlob;

extern void *memset(void *, int, int);

u8 gCriSndHdrBufBody[508];
u8 gCriSndHdrBuf[4];

CriSndPlayer *SndPlayerCreate(void *work, u32 size) {
    CriSndPlayer *player = work;
    u8 *aligned = (u8 *) (((u32) player + 7) & ~7);
    u8 *synthWork;
    memset(aligned, 0, 0xa2c);
    synthWork = aligned + 0x22c;
    synthWork = synthWork + 0x800;
    synthWork = (u8 *) (((u32) synthWork + 7) & ~7);
    if ((u32) (synthWork + 0x81c) < size) {
        return 0;
    }
    player->mSynth = CriMpSynCreate(synthWork, 0x81c);
    if (player->mSynth == 0) {
        return 0;
    }
    player->mSamples = (short(*)[3][32])(((u32) player + 0x23) & ~0x1f);
    player->info.b[0] = 0;
    player->info.b[1] = 0;
    player->info.b[2] = 0;
    player->info.b[3] = 0;
    player->info.b[4] = 0;
    player->info.b[5] = 0;
    player->info.b[6] = 0;
    player->info.b[7] = 0;
    player->mScaleTable = gCriSndGlob.mScaleTable;
    player->mBitsPerSample = 0x10;
    player->b1a8 = 1;
    return player;
}

void SndPlayerRelease(CriSndPlayer *player) {
    MpSyn *synth = player->mSynth;
    if (synth != 0) {
        player->mSynth = 0;
        CriMpSynDestroy(synth);
    }
    memset(player, 0, 0xa2c);
}

void SndPlayerReset(CriSndPlayer *player) {
    MpSyn *synth = player->mSynth;
    memset(&player->mFrameHdr, 0, 0x30);
    memset(&player->info, 0, 0x3c);
    memset(player->mAlloc, 0, 0x100);
    memset(player->mScaleSelect, 0, 0x100);
    memset(player->mScaleFactors, 0, 0x300);
    memset(player->mSamples, 0, 0x180);
    memset(player->a724, 0, 0x300);
    player->mFrameRead = 0;
    player->mBlockIndex = 0;
    if (player->mSynth == 0) {
        return;
    }
    {
        MpSyn *oldSynth = player->mSynth;
        player->mSynth = 0;
        CriMpSynDestroy(oldSynth);
    }
    player->mSynth = CriMpSynCreate(synth, 0x81c);
}

void SndPlayerResetAndSetSrc(CriSndPlayer *player, CriBits *src) {
    SndPlayerReset(player);
    player->src = src;
}

/* the key copy is the __memcpy intrinsic: a struct copy swaps the source and destination registers */
void SndPlayerReadHdr(CriSndPlayer *player) {
    u8 *end;
    SbInfo *info = &player->info;
    u8 *dst;
    CriBits *reader = player->src;
    if (reader == 0) {
        return;
    }
    {
        CriHdr hdr = {0};
        int len = 0;
        dst = gCriSndHdrBuf;
        end = gCriSndHdrBufBody;
        while (dst != end) {
            *dst = CriBitsRead(reader, 8);
            dst++;
        }
        CriHdrParse(gCriSndHdrBuf, 4, &len, 0);
        end += len;
        while (dst != end) {
            *dst = CriBitsRead(reader, 8);
            dst++;
        }
        if (CriHdrParse(gCriSndHdrBuf, 0x200, &len, &hdr) < 0) {
            return;
        }
        info->nch = hdr.mNumChannels;
        info->mSampleRate = hdr.mSampleRate;
        info->mTotalSamples = hdr.mTotalSamples;
        info->p1c = hdr.u.pairs[0];
        info->p20 = hdr.u.pairs[1];
        info->p24 = hdr.u.pairs[2];
        info->p28 = hdr.u.pairs[3];
        info->p2c = hdr.u.pairs[4];
        info->p30 = hdr.u.pairs[5];
        info->mHasHdrInfo = 1;
        if (hdr.mKeyType >= 0x10) {
            info->mKeyMasks[0] = 0;
            CriSndKeyGenerateDefault(&info->mKeyMasks[1], &info->mKeyMasks[2], &info->mKeyMasks[3]);
            return;
        }
        if (hdr.mKeyType >= 8) {
            __memcpy(&info->mKeyBytes, &player->mKey, 8);
            return;
        }
        info->mKeyBytes.b[0] = 0;
        info->mKeyBytes.b[1] = 0;
        info->mKeyBytes.b[2] = 0;
        info->mKeyBytes.b[3] = 0;
        info->mKeyBytes.b[4] = 0;
        info->mKeyBytes.b[5] = 0;
        info->mKeyBytes.b[6] = 0;
        info->mKeyBytes.b[7] = 0;
    }
}

int SndPlayerReadFrame(CriSndPlayer *player) {
    if (player->src == 0) {
        return -1;
    }
    {
        int sync = CriBitsFindSync(player->src);
        if (sync == -1) {
            return -1;
        }
        if (sync != 1) {
            return 1;
        }
    }
    if (CriBitsCanRead(player->src, 0x14) == 0) {
        return -1;
    }
    if (CriMpaReadFrameHdr(player->src, &player->mFrameHdr) < 0) {
        return -1;
    }
    CriMpaSetSbInfo(&player->mFrameHdr, &player->info);
    CriMpaReadAlloc(player->src, &player->info, player->mAlloc);
    CriMpaReadScaleFactors(player->src, &player->info, player->mAlloc, player->mScaleSelect, player->mScaleFactors);
    player->mFrameRead = 1;
    player->mBlockIndex = 0;
    return 0;
}

int SndPlayerIsFrameDone(CriSndPlayer *player) {
    return player->mBlockIndex == 12;
}

int SndPlayerDecodeBlock(CriSndPlayer *player, short *out, int channel, int numSamples) {
    int part;
    if (player->mBlockIndex == 12) {
        return 0;
    }
    CriMpaDecodeSamples(player->src, &player->info, player->mAlloc, player->mScaleFactors, player->mBlockIndex >> 2,
                        player->mSamples, player->mScaleTable);
    for (part = 0; part < 3; part++) {
        CriMpSynSynthesize(player->mSynth, player->mSamples[0][part], 0, out);
        out += 0x20;
    }
    player->mBlockIndex++;
    return 0x60;
}

int SndPlayerGetBitsPerSample(CriSndPlayer *player) {
    return player->mBitsPerSample;
}

int SndPlayerGetBlockSamplesInner(CriSndPlayer *player);
int SndPlayerGetBlockSamples(CriSndPlayer *player) {
    return SndPlayerGetBlockSamplesInner(player);
}

int SndPlayerGetTotalSamples(CriSndPlayer *player) {
    if (player->mFrameRead == 0) {
        return 0;
    }
    return player->info.mTotalSamples;
}

int SndPlayerGetBlockSamplesInner(CriSndPlayer *player) {
    return 0x60;
}
