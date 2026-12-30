/* CRI stream player slots */
#include "cri_state.h"
#include "cri_sj.h"
#include "cri_obj_b.h"
#include "cri_stm_c.h"
#include "cri_ring2.h"
#include "cri_adx_player.h"
#include "cri_err.h"
#include "cri_adx_hooks.h"
#include "cri_adx_buf.h"
#include "cri_adx_err.h"
#include "cri_adx_hdr.h"
#include "cri_stm.h"
struct CriStm;

                      /* 0xb4 */

CriStm gCriStm[4];
CriStmSys gCriStmSys;
CriHook gCriHook;

extern char str_cri_a[], str_cri_b[];

extern void *memset(void *, int, int);
extern void *CopyBytes(void *, void *, int);
extern void CriStmAdvanceState1(CriStm *);
extern void CriStmStartDecode(CriStm *);
extern void CriStmFinishDecode(CriStm *);
extern void CriStmCountDecoded(CriStm *);
extern void CriStmAdvanceState2(CriStm *);
extern void CriStmInsertSilence(CriStm *);
extern void CriStmSkipSamples(CriStm *);
extern void CriStmReset(CriStm *);
extern char gCriDecodeHeaderError[], gCriBadFormatMsg[], gCriDecStartError[], gCriContinuousPlayMsg[];

char gCriDecodeHeaderError[] = "E03010901 ADXB_DecodeHeader: ";
char gCriBadFormatMsg[] = "Can not decode this file format.";
char gCriDecStartError[] = "E07021901 adxsjd_decexec_start: ";
char gCriContinuousPlayMsg[] = "8 or 4bit WAV file can't playback continuously.";

void CriStmReset(CriStm *stm) {
    stm->mHeaderLength = 0;
    stm->mDecodedSamples = 0;
    stm->mDecodedBytes = 0;
    stm->mSamplePos = 0;
    stm->mMaxDecodeSamples = 0x7fffffff;
    stm->mEndSample = -1;
    stm->mSegmentSamples = 0;
    stm->mBytePos = 0;
    stm->mEndOnEmptyInput = 0;
    stm->mSilenceSamples = 0;
    stm->mSkipSamples = 0;
}

int CriStmPrepareCallback(void *arg, int *writePos, int *space, int *remaining);

CriStm *CriStmAlloc(CriVObj *owner, int nch, CriVObj **srcs) {
    CriStm *stm;
    int i, pcmSamples, pcmStride;
    short *pcm;
    CriStm *slot = gCriStm;
    CriVObj *first = srcs[0];
    for (i = 0; i < 4; i++) {
        if (slot->used == 0) {
            break;
        }
        slot++;
    }
    if (i == 4) {
        return 0;
    }
    stm = &gCriStm[i];
    pcm = CriRingGetBuf(first);
    pcmSamples = CriRingGetSize(first) / 2;
    pcmStride = pcmSamples + CriRingGetExtra(first) / 2;
    stm->obj = CriObjAlloc(nch, pcm, pcmSamples, pcmStride);
    if (stm->obj == 0) {
        return 0;
    }
    CriObjSetPrepareCallback(stm->obj, CriStmPrepareCallback, stm);
    stm->src = owner;
    stm->nch = nch;
    for (i = 0; i < nch; i++) {
        stm->ch[i] = srcs[i];
    }
    stm->state = 0;
    CriStmReset(stm);
    stm->mEndCallback = 0;
    stm->mEndArg = 0;
    stm->mPcmCallback = 0;
    stm->mPcmArg = 0;
    stm->used = 1;
    return stm;
}

void CriStmDealloc(CriStm *stm) {
    if (stm == 0) {
        return;
    }
    if (stm->obj != 0) {
        void *obj = stm->obj;
        stm->obj = 0;
        CriObjDealloc(obj);
    }
    CriAdxLockEnter();
    memset(stm, 0, 0xb4);
    CriAdxLockLeave();
}

int CriStmGetState(CriStm *stm) {
    return stm->state;
}

void CriStmSetSrc(CriStm *stm, CriVObj *source) {
    stm->src = source;
    CriObjSetAhxSrc(stm->obj, source);
}

void CriStmSetMaxDecodeSamples(CriStm *stm, int samples) {
    stm->mMaxDecodeSamples = samples;
    CriObjSetMaxSamples(stm->obj, samples);
}

void CriStmSetInputEnd(CriStm *stm) {
    CriObjSetAhxInputEnd(stm->obj);
}

void CriStmStart(CriStm *stm) {
    CriStmReset(stm);
    stm->state = 1;
}

void CriStmStop(CriStm *stm) {
    StopCriObj(stm->obj);
    stm->state = 0;
}

void CriStmAdvanceState1(CriStm *stm) {
    CriObj *obj;
    CriVObj *src;
    CriSpan data, skipped;
    int i, headerLength, format;
    src = stm->src;
    obj = stm->obj;
    src->vt->get(src, 1, 0xc800, &data);
    i = 0;
    if (data.len > 0) {
        signed char *ptr = (signed char *) data.ptr;
        do {
            if (*ptr != 0) {
                break;
            }
            i++;
            ptr++;
        } while (i < data.len);
    }
    CriSplitSpan(&data, i, &skipped, &data);
    src->vt->commit(src, 0, &skipped);
    if (0x10 > data.len) {
        src->vt->put(src, 1, &data);
        return;
    }
    headerLength = CriObjDecodeHeader(obj, data.ptr, data.len);
    if (headerLength == 0 || headerLength > data.len) {
        src->vt->put(src, 1, &data);
        return;
    }
    if (headerLength < 0) {
        if (obj->mDefaultFormat != 0) {
            CriObjApplyDefaultFormat(obj);
            headerLength = 0;
        } else {
            src->vt->put(src, 1, &data);
            if (CriObjGetIgnoreErrors() == 0) {
                SendErrConcat(gCriDecodeHeaderError, gCriBadFormatMsg);
            }
            stm->state = 4;
            return;
        }
    }
    stm->mHeaderLength = headerLength;
    if (stm->mHeaderCallback != 0) {
        int headerFormat = CriObjGetFormat(obj);
        int numChannels = CriObjGetNumChannels(obj);
        int sampleRate = CriObjGetSampleRate(obj);
        int totalSamples = CriObjGetTotalSamples(obj);
        ((void (*)(int, int, int, int, int)) stm->mHeaderCallback)(stm->mHeaderArg, headerFormat, numChannels,
                                                                   sampleRate, totalSamples);
    }
    if (CriObjGetFormat(obj) == 4) {
        stm->mEndOnEmptyInput = 1;
    }
    if (CriObjGetFormat(obj) == 2) {
        int length = data.len;
        if (length >= 0x40) {
            length = 0x40;
        }
        CopyBytes(stm->mHeaderCopy, data.ptr, length);
    }
    format = CriObjGetFormat(obj);
    if (format == 10 || format == 11 || format == 12 || format == 20 || format == 15) {
        src->vt->put(src, 1, &data);
    } else {
        CriSplitSpan(&data, headerLength, &data, &skipped);
        src->vt->commit(src, 0, &data);
        src->vt->put(src, 1, &skipped);
    }
    stm->state = 2;
}

int CriStmPrepareCallback(void *arg, int *writePos, int *space, int *remaining) {
    CriStm *stm = arg;
    CriVObj *first = stm->ch[0];
    int i = 0;
    int available;
    if (CriObjGetNumChannels(stm->obj) > 0) {
        CriSpan *span = stm->chb;
        do {
            stm->ch[i]->vt->get(stm->ch[i], 0, 0x4000, span);
            i++;
            span++;
        } while (i < CriObjGetNumChannels(stm->obj));
    }
    *writePos = ((int) stm->chb[0].ptr - (int) CriRingGetBuf(first)) / 2;
    available = stm->chb[0].len / 2;
    if (stm->mMaxDecodeSamples <= available) {
        available = stm->mMaxDecodeSamples;
    }
    *space = available;
    if (stm->mEndSample >= 0) {
        *remaining = stm->mEndSample - stm->mSegmentSamples;
    } else {
        *remaining = 0x1fffffff;
    }
    return CriObjGetPcmBuf(stm->obj);
}

void CriStmStartDecode(CriStm *stm) {
    CriObj *obj;
    CriVObj *src;
    int flag, i, length, total;
    short headerLength;
    CriSpan rest;
    CriSpan excess;
    short swapped;
    obj = stm->obj;
    src = stm->src;
    flag = 0;
    if (stm->mEndSample >= 0 && stm->mSegmentSamples >= stm->mEndSample) {
        if (stm->mEndCallback != 0) {
            stm->mEndCallback(stm->mEndArg);
        }
    }
    if (stm->mEndOnEmptyInput == 1) {
        if (src->vt->size(src, 1) == 0) {
            stm->state = 3;
            return;
        }
    }
    src->vt->get(src, 1, 0x7fffffff, &stm->in);
    if (CriObjGetFormat(obj) == 0 && stm->in.len >= 4) {
        short word = *(short *) stm->in.ptr;
        swapped = ((word >> 8) & 0xff) | ((word << 8) & 0xff00);
        if ((unsigned short) swapped == 0x8001) {
            stm->state = 3;
            if (CriAdxReadFooterSize(stm->in.ptr, stm->in.len, &headerLength) == 0) {
                if (headerLength > stm->in.len) {
                    src->vt->put(src, 1, &stm->in);
                    return;
                }
                CriSplitSpan(&stm->in, headerLength, &stm->in, &rest);
                src->vt->commit(src, 0, &stm->in);
                src->vt->put(src, 1, &rest);
            }
            if (stm->mChainFlag == 0) {
                return;
            }
            do {
                src->vt->get(src, 1, 0x7fffffff, &stm->in);
                length = stm->in.len;
                if (length == 0) {
                    return;
                }
                i = 0;
                if (length > 0) {
                    signed char *ptr = (signed char *) stm->in.ptr;
                    do {
                        if (*ptr != 0) {
                            break;
                        }
                        i++;
                        ptr++;
                    } while (i < length);
                }
                CriSplitSpan(&stm->in, i, &stm->in, &rest);
                src->vt->commit(src, 0, &stm->in);
                src->vt->put(src, 1, &rest);
            } while (i >= length);
            return;
        }
    }
    total = CriStmGetTotalSamples(stm);
    if (stm->mSamplePos >= total) {
        if (CriObjGetFormat(obj) == 1 && CriStmGetIgnoreTotalSamples(stm) == 1) {
        } else {
            flag = 1;
        }
    } else {
        if (CriObjGetFormat(obj) == 10) {
            if (stm->mSamplePos + 0x240 >= total) {
                flag = 1;
            }
        }
    }
    if (flag != 0) {
        stm->state = 3;
        src->vt->put(src, 1, &stm->in);
        return;
    }
    length = CriStmGetBlockSamples(stm);
    i = stm->ch[0]->vt->size(stm->ch[0], 0);
    if (length > i / 2) {
        src->vt->put(src, 1, &stm->in);
        return;
    }
    if (CriStmGetIgnoreTotalSamples(stm) != 1 && CriObjGetFormat(obj) == 1) {
        if (CriObjGetBitsPerSample(obj) == 16) {
            int nch = CriObjGetNumChannels(stm->obj);
            int base = stm->mSamplePos;
            int half = (int) (stm->in.len / (nch)) / 2;
            if (base + half > total) {
                CriSplitSpan(&stm->in, nch * (total - base) * 2, &stm->in, &excess);
                src->vt->put(src, 1, &excess);
            }
        } else {
            SendErrConcat(gCriDecStartError, gCriContinuousPlayMsg);
        }
    }
    if (CriObjGetFormat(obj) == 10) {
        src->vt->put(src, 1, &stm->in);
    }
    CriObjSetInput(obj, stm->in.ptr, stm->in.len);
    StartCriObj(obj);
}

void CriStmFinishDecode(CriStm *stm) {
    CriObj *obj = stm->obj;
    CriVObj *src = stm->src;
    int total, bytes, samples, i;
    CriSpan head, tail;
    total = CriObjGetTotalSamples(obj);
    bytes = CriObjGetDecodedBytes(obj);
    samples = CriObjGetDecodedSamples(obj);
    if (CriObjGetFormat(obj) == 1 && CriStmGetIgnoreTotalSamples(stm) == 1) {
    } else {
        int rest = total - stm->mSamplePos;
        samples = samples < rest ? samples : rest;
    }
    CriSplitSpan(&stm->in, bytes, &head, &tail);
    src->vt->commit(src, 0, &head);
    src->vt->put(src, 1, &tail);
    i = 0;
    if (CriObjGetNumChannels(stm->obj) > 0) {
        CriSpan *span = stm->chb;
        do {
            CriSplitSpan(span, samples * 2, &head, &tail);
            if (stm->mPcmCallback != 0) {
                stm->mPcmCallback(stm->mPcmArg, i, head.ptr, head.len);
            }
            stm->ch[i]->vt->commit(stm->ch[i], 1, &head);
            stm->ch[i]->vt->put(stm->ch[i], 0, &tail);
            i++;
            span++;
        } while (i < CriObjGetNumChannels(stm->obj));
    }
    stm->mDecodedSamples += samples;
    stm->mDecodedBytes += bytes;
    stm->mSamplePos += samples;
    stm->mSegmentSamples += samples;
    stm->mBytePos += bytes;
    CriObjClearDecodeDone(obj);
}

void CriStmCountDecoded(CriStm *stm) {
    CriObj *obj = stm->obj;
    int total = CriObjGetTotalSamples(obj);
    int bytes = CriObjGetDecodedBytes(obj);
    int samples = CriObjGetDecodedSamples(obj);
    int rest = total - stm->mSamplePos;
    if (samples >= rest) {
        samples = rest;
    }
    stm->mDecodedSamples += samples;
    stm->mDecodedBytes += bytes;
    stm->mSamplePos += samples;
}

void CriStmAdvanceState2(CriStm *stm) {
    CriObj *obj = stm->obj;
    int format;
    if (CriObjGetState(obj) == 0) {
        CriStmStartDecode(stm);
    }
    CriObjAdvance(obj);
    if (CriObjGetState(obj) == 3) {
        CriStmFinishDecode(stm);
    }
    format = obj->mFormat;
    if (format == 10 || format == 20 || format == 11 || format == 12 || format == 15) {
        CriStmCountDecoded(stm);
    }
}

void CriStmAdvance(CriStm *stm) {
    if (stm->mSilenceSamples > 0) {
        CriAdxLockEnter();
        CriStmInsertSilence(stm);
        CriAdxLockLeave();
    }
    if (stm->state == 2) {
        CriStmAdvanceState2(stm);
    } else if (stm->state == 1) {
        CriStmAdvanceState1(stm);
    }
    if (stm->mSkipSamples > 0) {
        CriAdxLockEnter();
        CriStmSkipSamples(stm);
        CriAdxLockLeave();
    }
}

void CriStmInsertSilence(CriStm *stm) {
    CriSpan span;
    int bytes = stm->mSilenceSamples * 2;
    int i = 0;
    int half, len;
    if (stm->nch > 0) {
        do {
            stm->ch[i]->vt->get(stm->ch[i], 0, 0x7fffffff, &span);
            bytes = bytes < span.len ? bytes : span.len;
            stm->ch[i]->vt->put(stm->ch[i], 0, &span);
            i++;
        } while (i < stm->nch);
    }
    half = bytes / 2;
    len = half * 2;
    if (len <= 0) {
        return;
    }
    i = 0;
    if (stm->nch > 0) {
        do {
            stm->ch[i]->vt->get(stm->ch[i], 0, len, &span);
            memset(span.ptr, 0, len);
            stm->ch[i]->vt->commit(stm->ch[i], 1, &span);
            i++;
        } while (i < stm->nch);
    }
    stm->mSilenceSamples -= half;
}

void CriStmSkipSamples(CriStm *stm) {
    CriSpan span;
    int bytes = stm->mSkipSamples * 2;
    int i = 0;
    int half, len;
    if (stm->nch > 0) {
        do {
            stm->ch[i]->vt->get(stm->ch[i], 1, 0x7fffffff, &span);
            bytes = bytes < span.len ? bytes : span.len;
            stm->ch[i]->vt->put(stm->ch[i], 1, &span);
            i++;
        } while (i < stm->nch);
    }
    half = bytes / 2;
    len = half * 2;
    if (len <= 0) {
        return;
    }
    i = 0;
    if (stm->nch > 0) {
        do {
            stm->ch[i]->vt->get(stm->ch[i], 1, len, &span);
            stm->ch[i]->vt->commit(stm->ch[i], 0, &span);
            i++;
        } while (i < stm->nch);
    }
    stm->mSkipSamples -= half;
}

void CriStmAdvanceAll(void) {
    int i;
    CriStm *slot;
    if (gCriStmSys.pre != 0) {
        gCriStmSys.pre(gCriStmSys.preArg);
    }
    slot = gCriStm;
    for (i = 0; i < 4; i++) {
        if (slot->used == 1) {
            CriStmAdvance(slot);
        }
        slot++;
    }
    if (gCriStmSys.post != 0) {
        gCriStmSys.post(gCriStmSys.postArg);
    }
}

int CriStmGetDecodedBytes(CriStm *stm) {
    return stm->mDecodedBytes;
}
int CriStmGetDecodedSamples(CriStm *stm) {
    return stm->mDecodedSamples;
}
void CriStmSetSamplePos(CriStm *stm, int pos) {
    stm->mSamplePos = pos;
}
void CriStmSetChainFlag(CriStm *stm, int chain) {
    stm->mChainFlag = chain;
}
void CriStmSetEndCallback(CriStm *stm, void (*cb)(void *), void *arg) {
    stm->mEndCallback = cb;
    stm->mEndArg = arg;
}
void CriStmSetEnd(CriStm *stm, int sample) {
    stm->mEndSample = sample;
}
void CriStmSetSegmentSamples(CriStm *stm, int samples) {
    stm->mSegmentSamples = samples;
}
void CriStmSetBytePos(CriStm *stm, int pos) {
    stm->mBytePos = pos;
}
int CriStmGetFormat(CriStm *stm) {
    return CriObjGetFormat(stm->obj);
}
int CriStmGetSampleRate(CriStm *stm) {
    return CriObjGetSampleRate(stm->obj);
}
int CriStmGetNumChannels(CriStm *stm) {
    return CriObjGetNumChannels(stm->obj);
}
int CriStmGetOutputBits(CriStm *stm) {
    return CriObjGetOutputBits(stm->obj);
}
int CriStmGetBlockSamples(CriStm *stm) {
    return CriObjGetBlockSamples(stm->obj);
}
