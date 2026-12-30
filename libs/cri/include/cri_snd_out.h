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
    int i08;        /* 0x08 */
    u32 played;     /* 0x0c */
    u32 mark;       /* 0x10 */
    u32 i14;
    u16 size;       /* 0x18 */
    u16 wpos;       /* 0x1a */
    u16 filled;     /* 0x1c */
    u16 space;      /* 0x1e */
    u16 u20;
    s16 pan;        /* 0x22: the value NNS_SndStrmSetVolume gets (SndOutSetVolume), a volume, not a pan */
    u16 level;      /* 0x24 */
    s16 resample;   /* 0x26 */
    u16 mode;       /* 0x28: 1..6 = upsampling ratio, 8 = copy */
    s16 prev;       /* 0x2a */
    s16 s2c;
    void (*cb)(int, u8 *, int);  /* 0x30 */
    SndStrm strm;      /* 0x34 */
};

int SndOutSetup(SndOut *o);
int func_02049e08(SndOut *o, int rate);
void SndOutStart(SndOut *o);
void SndOutStop(SndOut *o);
u16 func_0204a05c(SndOut *o, u32 n, u16 *out);
u32 func_0204a244(SndOut *o, s16 *src, u32 n);
u32 SndOutClearSpace(SndOut *o);
u32 SndOutGetFilledSamples(SndOut *o);
u32 SndOutGetSpaceSamples(SndOut *o);
int SndOutSetVolume(SndOut *o, int pan);
void func_0204aab0(SndOut *o, int v);

#endif
