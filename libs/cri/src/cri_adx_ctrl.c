/* CRI ADX player control */
#include "cri_sj.h"
#include "cri_adx.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_vol.h"
#include "cri_ring2.h"
#include "cri_misc_tail.h"
#include "cri_stm_c.h"
#include "cri_adx_err.h"
#include "cri_stm.h"
#include "cri_stm_ctl.h"
#include "cri_adx_obj.h"
#include "cri_adx_buf.h"
#include "cri_fs.h"
#include "cri_slot.h"
#pragma dont_inline on

extern Adx gCriDrv[4];

extern void AdxNopSetPairInner(Adx *, int, int);
extern void AdxNopGetPairInner(Adx *, int *, int *);
extern void AdxStartAfsInner(Adx *, int, int);
extern void AdxRequestStartFileRangeInner(Adx *, const char *, int, int);
extern void AdxStartBufInner(Adx *, char *, int);
extern void AdxStartHdrEntryInner(Adx *, Hdr *, int);
extern void AdxRequestStartFileInner(Adx *, const char *);
extern void AdxPauseInner(Adx *, int);
extern int AdxGetStatePauseInner(Adx *);
extern void AdxAdvanceAllInner(void);
extern void AdxSetLoopFlagInner(Adx *, int);
extern void AdxSetExecRateInner(int);
extern void AdxTrapEntry(void *);

extern Glob gAdxServer;
int AdxGetVolumeInner(Adx *adx) {
    if (adx != 0) {
        return adx->mVolume;
    }
    SendErr("E02080824 adxt_GetOutVol: parameter error");
    return 0;
}

void AdxSetUseHeaderLevels(Adx *adx, int useHeader) {
    adx->mUseHeaderLevels = useHeader;
}

void AdxSetExecRate(int rate) {
    CriAdxApiEnter();
    AdxSetExecRateInner(rate);
    CriAdxApiLeave();
}

void AdxSetExecRateInner(int rate) {
    gAdxServer.mExecRate = rate;
    gAdxServer.i2c = rate;
}

void AdxAdvanceAll(void) {
    CriAdxApiEnter();
    AdxAdvanceAllInner();
    CriAdxApiLeave();
}

void AdxAdvanceAllInner(void) {
    int i;
    Adx *adx;
    CriAdxLockEnter();
    if (gAdxServer.mStage != 0) {
        CriAdxLockLeave();
        return;
    }
    gAdxServer.mStage = 1;
    CriAdxLockLeave();
    if (gAdxServer.mStartCallback != 0) {
        gAdxServer.mStartCallback(gAdxServer.mStartArg);
    }
    CriStmAdvanceAll();
    gAdxServer.mStage = 2;
    adx = gCriDrv;
    for (i = 0; i < 4; i++) {
        if (adx->used == 1) {
            AdxAdvance(adx);
        }
        adx++;
    }
    gAdxServer.mStage = 3;
    if (gAdxServer.mAdxDoneCallback != 0) {
        gAdxServer.mAdxDoneCallback(gAdxServer.mAdxDoneArg);
    }
    RnaAdvanceAll();
    if (gAdxServer.mOutputDoneCallback != 0) {
        gAdxServer.mOutputDoneCallback(gAdxServer.mOutputDoneArg);
    }
    gAdxServer.mStage = 0;
    if (gAdxServer.mEndCallback != 0) {
        gAdxServer.mEndCallback(gAdxServer.mEndArg);
    }
}

void AdxSetLoopFlag(Adx *adx, int loop) {
    CriAdxApiEnter();
    AdxSetLoopFlagInner(adx, loop);
    CriAdxApiLeave();
}

void AdxSetLoopFlagInner(Adx *adx, int loop) {
    int sourceSize, endBytes, startSectors, loopBytes;
    if (adx == 0) {
        SendErr("E02080828 adxt_SetLpFlg: parameter error");
        return;
    }
    if (adx->mSource == 0) {
        sourceSize = 0;
    } else {
        sourceSize = adx->mSource->vt->size(adx->mSource, 1);
    }
    if (adx->mode != 4 && adx->mLoopFlag == 1 && loop == 0) {
        endBytes = sourceSize + CriStmGetDecodedBytes(adx->mDecoder);
        startSectors = (CriStmGetLoopStartByte(adx->mDecoder) + 0x7ff) / 2048;
        loopBytes = ((CriStmGetLoopEndByte(adx->mDecoder) + 0x7ff) / 2048) * 2048 - startSectors * 2048;
        if (loopBytes <= 0) {
            adx->mLoopStopBytes = 0;
        } else {
            adx->mLoopStopBytes = loopBytes * ((endBytes - startSectors * 2048) / loopBytes) + startSectors * 2048;
        }
    }
    adx->mLoopFlag = loop;
}

void AdxPause(Adx *adx, int paused) {
    CriAdxApiEnter();
    AdxPauseInner(adx, paused);
    CriAdxApiLeave();
}

void AdxPauseInner(Adx *adx, int paused) {
    RnaSetPause(adx->mOutput, paused);
}

int AdxGetStatePause(Adx *adx) {
    int paused;
    CriAdxApiEnter();
    paused = AdxGetStatePauseInner(adx);
    CriAdxApiLeave();
    return paused;
}

int AdxGetStatePauseInner(Adx *adx) {
    if (adx == 0) {
        SendErr("E02080847 adxt_GetStatPause: parameter error");
        return 0;
    }
    return RnaGetStatePause(adx->mOutput);
}

void AdxNopSetPair(Adx *adx, int first, int second) {
    CriAdxApiEnter();
    AdxNopSetPairInner(adx, first, second);
    CriAdxApiLeave();
}

void AdxNopGetPair(Adx *adx, int *first, int *second) {
    CriAdxApiEnter();
    AdxNopGetPairInner(adx, first, second);
    CriAdxApiLeave();
}

void AdxNopSetPairInner(Adx *adx, int first, int second) {}
void AdxNopGetPairInner(Adx *adx, int *first, int *second) {}

void AdxSetChainFlag(Adx *adx, int chain) {
    CriAdxApiEnter();
    AdxSetChainFlagInner(adx, chain);
    CriAdxApiLeave();
}

void AdxSetChainFlagInner(Adx *adx, int chain) {
    adx->mChainFlag = chain;
    if (adx->mDecoder == 0) {
        return;
    }
    CriStmSetChainFlag(adx->mDecoder, chain);
}

void AdxStartAfs(Adx *adx, int part, int fileNo) {
    CriAdxApiEnter();
    AdxStartAfsInner(adx, part, fileNo);
    CriAdxApiLeave();
}

void AdxStartAfsInner(Adx *adx, int part, int fileNo) {
    char buf[16];
    int startSector, sectorCount, openArg;
    if (adx == 0) {
        SendErr("E02080811 adxt_StartAfs: parameter error");
        return;
    }
    AdxStop(adx);
    if (CriAfsGetFileRange(part, fileNo, adx->mNameBuf, &openArg, &startSector, &sectorCount) != 0) {
        return;
    }
    if (adx->stm == 0) {
        CriIntPairToString(part, fileNo, buf, 16);
        SendErrConcat("E8101202 adxt_StartAfs: can't open ", buf);
        *(short *) ((char *) adx + 0x60) = -1;
        adx->state = 6;
        return;
    }
    adx->mFileName = adx->mNameBuf;
    adx->mOpenArg = openArg;
    adx->mStartSector = startSector;
    adx->mSectorCount = sectorCount;
    adx->state = 1;
    adx->mOpenPending = 1;
    adx->mode = 1;
    AdxSetChainFlag(adx, 0);
}

void AdxRequestStartFileRange(Adx *adx, const char *name, int startSector, int sectorCount) {
    CriAdxApiEnter();
    AdxRequestStartFileRangeInner(adx, name, startSector, sectorCount);
    CriAdxApiLeave();
}

void AdxRequestStartFileRangeInner(Adx *adx, const char *name, int startSector, int sectorCount) {
    if (adx == 0 || name == 0) {
        SendErr("E02080807 adxt_StartFnameRange: parameter error");
        return;
    }
    AdxStop(adx);
    CriCopyString(adx->mNameBuf, 0x100, name);
    adx->mFileName = adx->mNameBuf;
    adx->mOpenArg = 0;
    adx->mStartSector = startSector;
    adx->mSectorCount = sectorCount;
    adx->state = 1;
    adx->mOpenPending = 1;
    adx->mode = 0;
    AdxSetChainFlag(adx, 0);
}

void AdxRequestStartFile(Adx *adx, const char *name) {
    CriAdxApiEnter();
    AdxRequestStartFileInner(adx, name);
    CriAdxApiLeave();
}

void AdxRequestStartFileInner(Adx *adx, const char *name) {
    AdxRequestStartFileRangeInner(adx, name, 0, 0xfffff);
}

void AdxStartBuf(Adx *adx, char *buf, int size) {
    CriAdxApiEnter();
    AdxStartBufInner(adx, buf, size);
    CriAdxApiLeave();
}

void AdxStartBufInner(Adx *adx, char *buf, int size) {
    CriVObj *source;
    if (adx == 0 || buf == 0 || size < 0) {
        SendErr("E02080809 adxt_StartMem2: parameter error");
        return;
    }
    AdxStop(adx);
    CriAdxLockEnter();
    source = CriBufAlloc(buf, size);
    if (source == 0) {
        CriAdxLockLeave();
        SendErr("E8101207: can't create sj (adxt_StartMem)");
        return;
    }
    adx->mode = 2;
    AdxStart(adx, source);
    AdxSetChainFlag(adx, 0);
    CriAdxLockLeave();
}

void AdxStartHdrEntry(Adx *adx, Hdr *header, int index) {
    CriAdxApiEnter();
    AdxStartHdrEntryInner(adx, header, index);
    CriAdxApiLeave();
}

#define BSWAP(x) ((((x) >> 24) & 0xff) | (((x) >> 8) & 0xff00) | (((x) << 8) & 0xff0000) | ((x) << 24))

void AdxStartHdrEntryInner(Adx *adx, Hdr *header, int index) {
    CriVObj *source;
    int offset;
    if (adx == 0 || header == 0 || index < 0) {
        SendErr("E02080810 adxt_StartMemIdx: parameter error");
        return;
    }
    AdxStop(adx);
    if (index >= BSWAP(header->mEntryCount)) {
        return;
    }
    if (index < 0) {
        return;
    }
    CriAdxLockEnter();
    offset = header->mEntries[index].mOffset;
    source = CriBufAlloc((char *) header + BSWAP(offset), 0x40000000);
    if (source == 0) {
        CriAdxLockLeave();
        SendErr("E8101207: can't create sj (adxt_StartMemIdx)");
        return;
    }
    adx->mode = 2;
    AdxStart(adx, source);
    AdxSetChainFlag(adx, 0);
    CriAdxLockLeave();
}

void AdxTrapLoopStart(void *arg) {
    Adx *adx = arg;
    CriStm *decoder = adx->mDecoder;
    int startSample = CriStmGetLoopStartSample(decoder);
    int startByte = CriStmGetLoopStartByte(decoder);
    int endSample = CriStmGetLoopEndSample(decoder);
    int length;
    CriStmSaveSlotValues(decoder);
    CriStmSetSegmentSamples(decoder, 0);
    length = endSample - startSample;
    adx->mEndSample = length;
    CriStmSetEnd(decoder, length);
    CriStmSetBytePos(decoder, startByte);
    CriStmSetSamplePos(decoder, startSample);
    CriStmSetEndCallback(decoder, AdxTrapEntry, adx);
}

void AdxTrapEntry(void *arg) {
    Adx *adx = arg;
    CriSpan span;
    CriStm *decoder = adx->mDecoder;
    CriVObj *source = adx->mSource;
    int startSample = CriStmGetLoopStartSample(decoder);
    int startByte = CriStmGetLoopStartByte(decoder);
    int endSample = CriStmGetLoopEndSample(decoder);
    if ((unsigned char) (signed char) (adx->mode - 2) <= 1 && adx->mLoopFlag == 0) {
        CriStmSetEnd(adx->mDecoder, -1);
        return;
    }
    source->vt->get(source, 1, adx->mLoopPadBytes, &span);
    if (span.len < adx->mLoopPadBytes) {
        SendErr("E8101201 adxt_trap_entry: not enough data");
    }
    source->vt->commit(source, 0, &span);
    CriStmSetSegmentSamples(decoder, 0);
    CriStmSetEnd(decoder, adx->mEndSample = endSample - startSample);
    CriStmSetBytePos(decoder, startByte);
    CriStmSetSamplePos(decoder, startSample);
    if (adx->mode == 2) {
        source->vt->reset(source);
        source->vt->get(source, 1, startByte, &span);
        source->vt->commit(source, 0, &span);
    }
    CriStmRestoreSlotValues(decoder);
    adx->mLoopCount++;
}

void AdxReadEndCallback(void *arg) {
    Adx *adx = arg;
    CriStm *decoder = adx->mDecoder;
    Stm *stream = adx->stm;
    int startByte;
    if (stream == 0 || decoder == 0) {
        return;
    }
    startByte = CriStmGetLoopStartByte(decoder);
    if (adx->mode == 4) {
        StmSetReadEnd(adx->stm, 0x7fffffff);
        return;
    }
    if (adx->mLoopFlag == 0) {
        if (CriStmGetDecodedBytes(adx->mDecoder) >= adx->mLoopStopBytes) {
            CriStmSetEnd(adx->mDecoder, -1);
        }
        StmSetReadEnd(adx->stm, 0x7fffffff);
        return;
    }
    StmSetPos(stream, startByte / 2048);
}

void AdxApplyPan(Adx *adx) {
    if (CriStmGetNumChannels(adx->mDecoder) == 1) {
        AdxSetPan(adx, 0, adx->mPan[0]);
    } else {
        AdxSetPan(adx, 0, adx->mPan[0]);
        AdxSetPan(adx, 1, adx->mPan[1]);
    }
}

Glob gAdxServer;
