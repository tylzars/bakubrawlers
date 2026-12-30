/* CRI ADX player decode/stream-state code */
#include "cri_sj.h"
#include "cri_adx.h"
#include "cri_adx_ctrl2.h"
#include "cri_adx_obj.h"
#include "cri_err.h"
#include "cri_adx_vol.h"
#include "cri_adx_hdr.h"
#include "cri_adx_err.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_buf.h"
#include "cri_fs.h"
#include "cri_stm.h"
#include "cri_stm_c.h"
#include "cri_stm_ctl.h"
#pragma dont_inline on

extern int gAdxInitData;
int gAdxDrainChannelCount;
int gAdxDrainRingBytes;
int gAdxFilledSamples;
void (*gAdxHeaderCallback)(Adx *, int, int, int);
int data_0221680c[12];
void (*gAdxDetachAhxCallback)(Adx *);

extern void *memset(void *, int, int);
extern void AdxTrapChain(void *);
extern int AdxNopGetStmHookState(void *);

void AdxTrapChain(void *arg) {
    Adx *adx = arg;
    int secondSkip, firstSkip;
    CriStm *decoder = adx->mDecoder;
    CriVObj *source = adx->mSource;
    short firstOffset, secondOffset;
    CriSpan first, firstRest, second, secondRest;
    int firstResult, secondResult, consumed, secondConsumed;
    if (adx->mChainFlag == 0) {
        return;
    }
    secondOffset = 0;
    firstOffset = 0;
    CriAdxLockEnter();
    source->vt->get(source, 1, 0x7fffffff, &first);
    source->vt->get(source, 1, 0x7fffffff, &second);
    secondConsumed = 0;
    consumed = 0;
    if (CriStmGetFormat(decoder) == 0 && CriAdxReadFooterSize(first.ptr, first.len, &firstOffset) != 0) {
        AdxSetChainFlag(adx, secondConsumed);
        source->vt->put(source, 1, &second);
        source->vt->put(source, 1, &first);
        CriAdxLockLeave();
        return;
    }
    consumed += firstOffset;
    if (CriStmGetFormat(decoder) == 1) {
        firstResult = FindFourBytes(first.ptr + consumed, first.len - consumed, &firstOffset);
        if (firstResult == 0) {
            secondResult = -1;
        } else {
            secondResult = FindFourBytes(second.ptr, second.len, &secondOffset);
        }
    } else {
        firstResult = FindHalfword0x80(first.ptr + consumed, first.len - consumed, &firstOffset);
        if (firstResult == 0) {
            secondResult = -1;
        } else {
            secondResult = FindHalfword0x80(second.ptr, second.len, &secondOffset);
        }
    }
    firstSkip = firstOffset;
    secondSkip = secondOffset;
    if (firstResult != 0 && secondResult != 0) {
        source->vt->put(source, 1, &second);
        source->vt->put(source, 1, &first);
        AdxSetChainFlag(adx, 0);
        CriAdxLockLeave();
        return;
    }
    if (firstResult == 0) {
        source->vt->put(source, 1, &second);
        consumed += firstSkip;
        CriSplitSpan(&first, consumed, &first, &firstRest);
        source->vt->commit(source, 0, &first);
        source->vt->put(source, 1, &firstRest);
    } else {
        source->vt->commit(source, 0, &first);
        secondConsumed += secondSkip;
        CriSplitSpan(&second, secondConsumed, &second, &secondRest);
        source->vt->commit(source, 0, &second);
        source->vt->put(source, 1, &secondRest);
    }
    CriAdxLockLeave();
    adx->mChainedSamples += CriStmGetDecodedSamples(decoder);
    CriStmStop(decoder);
    CriStmStart(decoder);
    CriStmAdvance(decoder);
    if (CriStmGetState(decoder) != 2) {
        AdxSetChainFlag(adx, 0);
        return;
    }
    CriStmSetMaxDecodeSamples(decoder, adx->mMaxDecodeSamples);
    CriStmSetEnd(decoder, CriStmGetTotalSamples(decoder));
    CriStmSetBytePos(decoder, 0);
    CriStmSetSegmentSamples(decoder, 0);
}

void AdxAdvanceState1(Adx *adx) {
    CriStm *decoder = adx->mDecoder;
    int a, b, count, numLoops, samples, total, numChannels, rate;
    char buf[32];
    int state;
    a = 0;
    b = 0;
    if ((unsigned char) adx->mode <= 1 && adx->mOpenPending == 1) {
        if (StmGetState(adx->stm) == 2) {
            return;
        }
        if (adx->mStreamRing != 0) {
            adx->mStreamRing->vt->reset(adx->mStreamRing);
        }
        AdxStartFile(adx, adx->mFileName, adx->mOpenArg, adx->mStartSector, adx->mSectorCount);
        adx->mOpenPending = 0;
    }
    state = CriStmGetState(decoder);
    if (state == 2) {
        count = CriStmGetNumChannels(decoder);
        if (count > adx->nch) {
            CriIntPairToString(count, adx->nch, buf, 16);
            SendErrConcat("E9081001 adxt_stat_decinfo: can't play this number of channels", buf);
            AdxStop(adx);
            return;
        }
        samples = CriStmGetSampleRate(decoder);
        numLoops = CriStmGetNumLoops(decoder);
        if (CriStmGetFormat(decoder) == 10) {
            adx->mMaxDecodeSamples = samples / adx->mExecRate;
            samples = CriStmGetBlockSamples(decoder);
        } else {
            if (numLoops > 0) {
                adx->mMaxDecodeSamples = (samples / adx->mExecRate) * 3;
            } else {
                adx->mMaxDecodeSamples = (int) (samples / adx->mExecRate) * 3 / 2;
            }
            samples = CriStmGetBlockSamples(decoder) * 2;
        }
        adx->mMaxDecodeSamples = samples * ((adx->mMaxDecodeSamples + samples) / samples);
        CriStmSetMaxDecodeSamples(decoder, adx->mMaxDecodeSamples);
        if (numLoops > 0) {
            if (adx->mode == 2) {
                adx->mLoopPadBytes = 0;
            } else {
                int x = CriStmGetLoopEndByte(decoder);
                adx->mLoopPadBytes = 2048 - x % 2048;
                adx->mLoopPadBytes %= 2048;
                count = (x + 0x7ff) / 2048;
                adx->mLoopEndSector = count;
                StmSetReadEnd(adx->stm, count);
                StmSetReadEndCallback(adx->stm, AdxReadEndCallback, adx);
            }
            CriStmGetLoopEndSample(decoder);
            adx->mEndSample = CriStmGetLoopStartSample(decoder);
            CriStmSetEnd(decoder, adx->mEndSample);
            CriStmSetBytePos(decoder, 0);
            CriStmSetSegmentSamples(decoder, 0);
            CriStmSetEndCallback(decoder, AdxTrapLoopStart, adx);
        } else {
            if (adx->stm != 0) {
                StmSetReadEnd(adx->stm, 0x7fffffff);
            }
            CriStmSetEnd(decoder, CriStmGetTotalSamples(decoder));
            CriStmSetBytePos(decoder, 0);
            CriStmSetSegmentSamples(decoder, 0);
            CriStmSetEndCallback(decoder, AdxTrapChain, adx);
        }
        rate = CriStmGetSampleRate(decoder);
        numChannels = CriStmGetNumChannels(decoder);
        total = CriStmGetTotalSamples(decoder);
        RnaSetOutputBits(adx->mOutput, CriStmGetOutputBits(decoder));
        RnaSetSampleRate(adx->mOutput, rate);
        RnaSetNumChannels(adx->mOutput, numChannels);
        RnaNopSetTotalSamples(adx->mOutput, total);
        AdxSetVolume(adx, adx->mVolume);
        AdxNopGetPair(adx, &a, &b);
        if (a != 0 || b != 0) {
            AdxNopSetPair(adx, a, b);
        }
        AdxApplyPan(adx);
        if (adx->p74 != 0) {
            AdxNopRateHook(adx->p74, rate);
        }
        if (CriStmGetFormat(decoder) == 2) {
            RnaNopSetHeader(adx->mOutput, CriStmGetHeaderCopy(decoder));
        }
        RnaSetTransfer(adx->mOutput, 1);
        if (gAdxHeaderCallback != 0) {
            gAdxHeaderCallback(adx, rate, numChannels, total);
        }
        adx->state = 2;
    } else if (state == 4) {
        adx->state = 6;
    }
}

void AdxAdvanceState2(Adx *adx) {
    Ch *output;
    int filled, space;
    CriStm *decoder;
    int limit, channels, i, bytes;
    CriSpan span;
    output = adx->mOutput;
    decoder = adx->mDecoder;
    filled = RnaGetFilledSamples(output);
    space = RnaGetSpaceSamples(output);
    limit = adx->mMaxDecodeSamples;
    if (limit >= 0x800) {
        limit = 0x800;
    }
    if (filled >= limit || space <= CriStmGetBlockSamples(decoder) || CriStmGetState(adx->mDecoder) == 3) {
        if (adx->mHoldStart == 0) {
            if (adx->mHoldOutput == 0) {
                RnaSetSndOutStarted(output, 1);
                adx->i9c = 0;
                adx->ia0 = gAdxInitData;
            }
            adx->state = 3;
        }
        adx->mReady = 1;
    }
    if (CriStmGetState(adx->mDecoder) != 3) {
        return;
    }
    channels = AdxGetNumChannels(adx);
    bytes = adx->mMaxDecodeSamples * channels * 2;
    for (i = 0; i < channels; i++) {
        CriVObj *ch = adx->ch[i];
        ch->vt->get(ch, 0, bytes, &span);
        memset((void *) span.ptr, 0, span.len);
        ch->vt->commit(ch, 1, &span);
    }
}

void AdxAdvanceState3(Adx *adx) {
    int i, channels, ringSize;
    if (adx->mLoopFlag == 0 && adx->mLoopStopBytes != 0) {
        if (CriStmGetDecodedBytes(adx->mDecoder) >= adx->mLoopStopBytes) {
            CriStmSetEnd(adx->mDecoder, -1);
        }
    }
    if (CriStmGetState(adx->mDecoder) != 3) {
        return;
    }
    channels = CriStmGetNumChannels(adx->mDecoder);
    gAdxDrainChannelCount = channels;
    RnaSetEndOfData(adx->mOutput);
    for (i = 0; i < channels; i++) {
        ringSize = adx->ch[i]->vt->size(adx->ch[i], 1);
        gAdxDrainRingBytes = ringSize;
        if (ringSize >= 0x40) {
            break;
        }
    }
    if (i != channels) {
        return;
    }
    RnaSetTransfer(adx->mOutput, 0);
    adx->state = 4;
}

void AdxAdvanceState4(Adx *adx) {
    gAdxFilledSamples = RnaGetFilledSamples(adx->mOutput);
    if (RnaGetState(adx->mOutput) != 2) {
        adx->state = 5;
    }
}

void AdxAdvanceState5(Adx *adx) {}

void AdxCheckError(Adx *adx) {
    if (adx->stm != 0 && StmGetState(adx->stm) == 4) {
        *(short *) ((char *) adx + 0x60) = -1;
        adx->state = 6;
    }
    if (adx->mStmHook == 0) {
        return;
    }
    if (AdxNopGetStmHookState(adx->mStmHook) != 3) {
        return;
    }
    *(short *) ((char *) adx + 0x60) = -1;
    adx->state = 6;
}

void AdxCheckInputEnd(Adx *adx) {
    if (adx->stm == 0) {
        return;
    }
    if (AdxGetState(adx) == 0) {
        return;
    }
    switch (adx->mode) {
        case 0:
        case 1:
            if (StmGetState(adx->stm) == 3) {
                CriStmSetInputEnd(adx->mDecoder);
            }
            break;
        case 2:
            CriStmSetInputEnd(adx->mDecoder);
            break;
        case 3:
        case 4:
            break;
    }
}
