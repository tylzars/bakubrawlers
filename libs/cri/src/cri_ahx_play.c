/* CRI play object */
#include "cri_sj.h"
#include "cri_ahx_play.h"
#include "cri_ahx_bitrd.h"
#include "cri_mpa_synth.h"
#include "cri_mpa_l2.h"
#include "cri_misc_tail.h"
#include "cri_mpa_dec.h"
#include "cri_snd_play.h"
#include "cri_snd_tbl.h"

extern void *memset(void *, int, int);
extern int gCriAhxRefCount;
extern const char *volatile const gCriAhxVersion;
extern short gCriMpaWindowTable[0x220];
struct CriTblRef {
    short *table;
    int size;
};
extern struct CriTblRef gCriMpaWindowTableRef;

extern void CriPlayReset(CriPlay *);
extern void CriPlaySplitSpan(CriSpan *, int, CriSpan *, CriSpan *);
extern void CriPlayAdvanceState2(CriPlay *);
extern void CriPlayAdvanceState1(CriPlay *);
extern int CriPlayGetBitsPerSample(CriPlay *);
extern int CriPlayGetBlockSamples(CriPlay *);
void CriMpaGetWindowTable(void **table, int *size);

int gCriAdxStereoDownmix; /* decoder variant, read by cri_adx_dec.c */
int gCriAhxRefCount;

void CriAhxSetScaleTable(int *table, int size) {
    CriSndSetScaleTable(table, size);
}
void CriAhxSetCosTable(char *table, int size) {
    CriSndSetCosTable(table, size);
}
void CriAhxSetWindowTable(char *table, int size) {
    CriSndSetWindowTable(table, size);
}

void CriAhxAddRef(void) {
    void *table;
    int size;
    gCriAhxVersion;
    gCriAhxVersion;
    if (gCriAhxRefCount == 0) {
        CriMpaGetAllocTable(&table, &size);
        CriAhxSetAllocTable(table, size);
        CriMpaGetScaleTable(&table, &size);
        CriAhxSetScaleTable(table, size);
        CriMpaGetCosTable(&table, &size);
        CriAhxSetCosTable(table, size);
        CriMpaGetWindowTable(&table, &size);
        CriAhxSetWindowTable(table, size);
        CriSndAddRef();
    }
    gCriAhxRefCount++;
}

void CriAhxReleaseRef(void) {
    if (gCriAhxRefCount == 1) {
        CriSndReleaseRef();
    }
    gCriAhxRefCount--;
}

void CriPlayReset(CriPlay *play) {
    play->mInputEnd = 0;
    play->i1c = 0;
    play->mDecodedSamples = 0;
    play->mConsumedBytes = 0;
    play->mOutputSamples = 0;
    play->i2c = 0;
    play->mMaxSamples = 0x7fffffff;
    play->mNotifySampleLimit = -1;
    play->mNotifySampleCount = 0;
    play->i3c = 0;
    play->mEndOnDrain = 0;
}

CriPlay *CriPlayCreate(CriVObj *src, int numChannels, CriVObj **outputs, char *buf, int size) {
    char *end;
    CriPlay *play = (CriPlay *) (((unsigned) buf + 7) & ~7);
    char *bitsWork;
    char *decWork;
    int channel;
    end = buf + size;
    memset(play, 0, 0x54);
    bitsWork = (char *) ((((unsigned) play + 0x5b)) & ~7);
    decWork = bitsWork + 0x34;
    if (decWork > end) {
        return 0;
    }
    play->bits = CriBitsCreate(src, bitsWork, 0x34);
    if (play->bits == 0) {
        return 0;
    }
    decWork = (char *) (((unsigned) decWork + 7) & ~7);
    if (decWork + 0x250 + 0x1000 > end) {
        CriBitsClear(play->bits);
        return 0;
    }
    play->dec = SndPlayerCreate(decWork, 0x1250);
    if (play->dec == 0) {
        CriBitsClear(play->bits);
        return 0;
    }
    play->nch = numChannels;
    play->src = src;
    for (channel = 0; channel < numChannels; channel++) {
        play->ch[channel] = outputs[channel];
    }
    play->state = 0;
    CriPlayReset(play);
    play->mNotifyCallback = 0;
    play->mNotifyArg = 0;
    play->mPcmCallback = 0;
    play->mPcmArg = 0;
    play->used = 1;
    return play;
}

void CriPlayRelease(CriPlay *play) {
    if (play == 0) {
        return;
    }
    if (play->bits) {
        void *bits = play->bits;
        play->bits = 0;
        CriBitsClear(bits);
    }
    if (play->dec) {
        CriSndPlayer *dec = play->dec;
        play->dec = 0;
        SndPlayerRelease(dec);
    }
    memset(play, 0, 0x54);
}

int CriPlayGetState(CriPlay *play) {
    return play->state;
}
void CriPlaySetSrc(CriPlay *play, CriVObj *src) {
    play->src = src;
}

void CriPlayStart(CriPlay *play) {
    CriPlayReset(play);
    CriBitsReset(play->bits, play->src);
    SndPlayerResetAndSetSrc(play->dec, play->bits);
    play->state = 1;
}

/* Also called by cri_mpa_dec.c's CriObjAdvanceAhxInner on every poll while CriPlayGetState is 0, and once it is 3. */
void CriPlayStop(CriPlay *play) {
    SndPlayerReset(play->dec);
    play->state = 0;
}

void CriPlayAdvanceState1(CriPlay *play) {
    if (play->src->vt->size(play->src, 1) < 0x24) {
        return;
    }
    SndPlayerReadHdr(play->dec);
    SndPlayerReadFrame(play->dec);
    play->state = 2;
}

void CriPlayAdvanceState2(CriPlay *play) {
    CriSpan in;
    CriSpan out;
    int endOnDrain = play->mEndOnDrain;
    CriSndPlayer *dec = play->dec;
    CriVObj *src = play->src;
    int unit, blockSamples, numSamples, take, lim;
    void (*cb)(int, int, void *, int);

    if (endOnDrain == 1 && src->vt->size(src, 1) == 0 && CriBitsIsEmpty(play->bits) == 1) {
        play->state = 3;
        return;
    }
    blockSamples = CriPlayGetBlockSamples(play);
    unit = CriPlayGetBitsPerSample(play) / 8;
    if ((int) (play->ch[0]->vt->size(play->ch[0], 0) / unit) < blockSamples) {
        return;
    }
    if (SndPlayerIsFrameDone(dec) != 0) {
        int r = SndPlayerReadFrame(dec);
        if (r == 1) {
            play->state = 3;
            return;
        }
        if (r == -1) {
            return;
        }
    }
    play->ch[0]->vt->get(play->ch[0], 0, blockSamples * unit, &in);
    if (blockSamples != (int) (in.len / unit)) {
        play->ch[0]->vt->put(play->ch[0], 0, &in);
        return;
    }
    numSamples = SndPlayerDecodeBlock(dec, in.ptr, 0, blockSamples);
    if (play->mDecodedSamples < 0x1e0) {
        take = 0;
    } else {
        take = numSamples;
    }
    lim = SndPlayerGetTotalSamples(play->dec);
    if (take + play->mOutputSamples > lim) {
        take = lim - play->mOutputSamples;
    }
    CriPlaySplitSpan(&in, take * unit, &in, &out);
    cb = play->mPcmCallback;
    if (cb && take > 0) {
        cb(play->mPcmArg, 0, in.ptr, in.len);
    }
    play->ch[0]->vt->commit(play->ch[0], 1, &in);
    play->ch[0]->vt->put(play->ch[0], 0, &out);
    play->mDecodedSamples += numSamples;
    play->mConsumedBytes = (CriBitsGetPos(play->bits) + 7) / 8;
    play->mOutputSamples += take;
    play->i2c += numSamples;
    play->mNotifySampleCount += numSamples;
    if (play->mNotifySampleLimit >= 0 && play->mNotifySampleCount >= play->mNotifySampleLimit) {
        if (play->mNotifyCallback) {
            play->mNotifyCallback(play->mNotifyArg);
        }
    }
    if (play->mOutputSamples >= lim) {
        play->state = 3;
    }
}

/* Same body as CriSplitSpan (cri_err.c) and CriBitsSplitSpan (cri_ahx_bitrd.c), on CriSpan. */
void CriPlaySplitSpan(CriSpan *src, int limit, CriSpan *head, CriSpan *tail) {
    int len = src->len;
    char *p = src->ptr;
    head->ptr = p;
    head->len = len;
    tail->len = len;
    if (head->len > limit) {
        head->len = limit;
    }
    tail->len = tail->len - head->len;
    if (tail->len == 0) {
        tail->ptr = 0;
    } else {
        tail->ptr = (char *) head->ptr + head->len;
    }
}

void CriPlayAdvance(CriPlay *play) {
    int state = play->state;
    if (state == 2) {
        CriPlayAdvanceState2(play);
    } else if (state == 1) {
        CriPlayAdvanceState1(play);
    }
}
int CriPlayGetConsumedBytes(CriPlay *play) {
    return play->mConsumedBytes;
}
int CriPlayGetOutputSamples(CriPlay *play) {
    return play->mOutputSamples;
}
void CriPlaySetPcmCallback(CriPlay *play, void (*callback)(int, int, void *, int), int callbackArg) {
    play->mPcmCallback = callback;
    play->mPcmArg = callbackArg;
}
int CriPlayGetBitsPerSample(CriPlay *play) {
    return SndPlayerGetBitsPerSample(play->dec);
}
int CriPlayGetBlockSamples(CriPlay *play) {
    return SndPlayerGetBlockSamples(play->dec);
}
void CriPlaySetKey(CriPlay *play, short *key) {
    SndPlayerSetKey(play->dec, key);
}
void CriPlaySetMaxSamples(CriPlay *play, int maxSamples) {
    play->mMaxSamples = maxSamples;
}
void CriPlaySetInputEnd(CriPlay *play) {
    play->mInputEnd = 1;
}
void CriMpaGetWindowTable(void **table, int *size) {
    if (table) {
        *table = gCriMpaWindowTableRef.table;
    }
    if (size) {
        *size = gCriMpaWindowTableRef.size;
    }
}

const char *volatile const gCriAhxVersion = "\nAHX/NITRO Ver.1.85 Build:Apr 28 2008 14:12:47\n";
struct CriTblRef gCriMpaWindowTableRef = {gCriMpaWindowTable, 0x440};
short gCriMpaWindowTable[0x220] = {
    0,  -1,  13,  -28,  127,  -322, 410,   -2343, 4689, 2343, 410, 322,  127, 28,  13, 1,
    0,  -1,  13,  -32,  125,  -344, 372,   -2458, 4686, 2227, 445, 299,  128, 25,  12, 1,
    0,  -2,  13,  -36,  122,  -367, 330,   -2573, 4678, 2111, 477, 276,  130, 21,  12, 1,
    0,  -2,  14,  -40,  118,  -389, 285,   -2687, 4664, 1996, 505, 253,  130, 18,  12, 1,
    0,  -2,  14,  -44,  113,  -411, 236,   -2801, 4644, 1882, 530, 231,  130, 15,  11, 1,
    0,  -2,  14,  -48,  108,  -433, 183,   -2913, 4619, 1768, 552, 209,  129, 12,  11, 1,
    0,  -3,  14,  -52,  102,  -454, 127,   -3024, 4588, 1655, 571, 187,  128, 9,   11, 1,
    0,  -3,  14,  -57,  95,   -474, 67,    -3133, 4552, 1543, 586, 166,  127, 6,   10, 0,
    0,  -3,  14,  -61,  88,   -494, 4,     -3240, 4510, 1433, 599, 145,  125, 4,   10, 0,
    0,  -3,  13,  -66,  80,   -513, -62,   -3345, 4463, 1324, 609, 125,  122, 2,   9,  0,
    0,  -4,  13,  -71,  70,   -530, -132,  -3448, 4411, 1217, 616, 105,  119, 0,   9,  0,
    0,  -4,  12,  -75,  60,   -547, -206,  -3548, 4354, 1112, 620, 86,   116, -1,  8,  0,
    0,  -4,  12,  -80,  49,   -562, -283,  -3645, 4293, 1009, 622, 68,   113, -3,  8,  0,
    0,  -5,  11,  -84,  37,   -576, -363,  -3739, 4226, 909,  622, 50,   109, -5,  7,  0,
    0,  -5,  11,  -89,  25,   -588, -447,  -3830, 4155, 811,  619, 34,   106, -6,  7,  0,
    0,  -6,  10,  -93,  11,   -599, -533,  -3917, 4080, 715,  614, 17,   102, -7,  6,  0,
    0,  -6,  9,   -97,  -2,   -607, -623,  -4001, 4001, 623,  607, 2,    97,  -9,  6,  0,
    0,  -6,  7,   -102, -17,  -614, -715,  -4080, 3917, 533,  599, -11,  93,  -10, 6,  0,
    0,  -7,  6,   -106, -34,  -619, -811,  -4155, 3830, 447,  588, -25,  89,  -11, 5,  0,
    0,  -7,  5,   -109, -50,  -622, -909,  -4226, 3739, 363,  576, -37,  84,  -11, 5,  0,
    0,  -8,  3,   -113, -68,  -622, -1009, -4293, 3645, 283,  562, -49,  80,  -12, 4,  0,
    0,  -8,  1,   -116, -86,  -620, -1112, -4354, 3548, 206,  547, -60,  75,  -12, 4,  0,
    0,  -9,  0,   -119, -105, -616, -1217, -4411, 3448, 132,  530, -70,  71,  -13, 4,  0,
    0,  -9,  -2,  -122, -125, -609, -1324, -4463, 3345, 62,   513, -80,  66,  -13, 3,  0,
    0,  -10, -4,  -125, -145, -599, -1433, -4510, 3240, -4,   494, -88,  61,  -14, 3,  0,
    0,  -10, -6,  -127, -166, -586, -1543, -4552, 3133, -67,  474, -95,  57,  -14, 3,  0,
    -1, -11, -9,  -128, -187, -571, -1655, -4588, 3024, -127, 454, -102, 52,  -14, 3,  0,
    -1, -11, -12, -129, -209, -552, -1768, -4619, 2913, -183, 433, -108, 48,  -14, 2,  0,
    -1, -11, -15, -130, -231, -530, -1882, -4644, 2801, -236, 411, -113, 44,  -14, 2,  0,
    -1, -12, -18, -130, -253, -505, -1996, -4664, 2687, -285, 389, -118, 40,  -14, 2,  0,
    -1, -12, -21, -130, -276, -477, -2111, -4678, 2573, -330, 367, -122, 36,  -13, 2,  0,
    -1, -12, -25, -128, -299, -445, -2227, -4686, 2458, -372, 344, -125, 32,  -13, 1,  0,
    0,  0,   0,   0,    0,    0,    0,     0,     0,    0,    0,   0,    0,   0,   0,  0,
    0,  0,   0,   0,    0,    0,    0,     0,     0,    0,    0,   0,    0,   0,   0,  0,
};
