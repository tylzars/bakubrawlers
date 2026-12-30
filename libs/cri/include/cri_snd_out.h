#ifndef CRI_SND_OUT_H
#define CRI_SND_OUT_H

#include "cri_types.h"
#include <nnsys/private/nns_snd_types.h>

typedef struct SndOut SndOut;

/* CRI audio: PCM output stream (ring buffer fed to a sound timer, with rate conversion) */

struct SndOut {
    u16 flags;      /* 0x00: 2 = updating, 4 = measure level, 8 = set up (SndOutSetup) until SndOutStop */
    s16 id;         /* 0x02 */
    u8 *buf;        /* 0x04 */
    int mTimerPeriod;        /* 0x08 */
    u32 played;     /* 0x0c */
    u32 mWrittenBytes;       /* 0x10 */
    u32 mPlayedSamples;
    u16 size;       /* 0x18 */
    u16 wpos;       /* 0x1a */
    u16 filled;     /* 0x1c */
    u16 space;      /* 0x1e */
    u16 mChannelPan;
    s16 mVolume;      /* 0x22 */
    u16 level;      /* 0x24 */
    s16 resample;   /* 0x26 */
    u16 mode;       /* 0x28: 1..6 = upsampling ratio, 8 = copy */
    s16 prev;       /* 0x2a */
    s16 mStrmFrames;
    void (*cb)(int, u8 *, int);  /* 0x30 */
    SndStrm strm;      /* 0x34 */
};

int SndOutSetup(SndOut *sndOut);
int SndOutSetSampleRate(SndOut *sndOut, int rate);
void SndOutStart(SndOut *sndOut);
void SndOutStop(SndOut *sndOut);
u16 SndOutComputeWriteSize(SndOut *sndOut, u32 inSize, u16 *outSize);
u32 SndOutWrite(SndOut *sndOut, s16 *src, u32 size);
u32 SndOutClearSpace(SndOut *sndOut);
u32 SndOutGetFilledSamples(SndOut *sndOut);
u32 SndOutGetSpaceSamples(SndOut *sndOut);
int SndOutSetVolume(SndOut *sndOut, int volume);
void SndOutSetPan(SndOut *sndOut, int pan);

#endif
