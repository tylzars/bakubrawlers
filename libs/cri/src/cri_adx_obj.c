/* CRI ADX player object create/destroy/accessors */
#include "cri_adx.h"
#include "cri_adx_obj.h"
#include "cri_stm_c.h"
#include "cri_adx_err.h"
#include "cri_stm.h"
#include "cri_misc_tail.h"
#include "cri_stm_ctl.h"
#include "cri_adx_buf.h"
#include "cri_adx_ctrl.h"
#include "cri_adx_vol.h"
#include "cri_fs.h"
#include "cri_ring.h"
typedef struct AdxGlob {
    int pad[10];
    int mExecRate;
    int i2c;
    void (*mDeallocCallback)(void *);
} AdxGlob;

extern AdxGlob gAdxServer;
extern Adx gCriDrv[4];
extern int gCriSys, gAdxInitData;
extern int gAdxHeaderReadSectors[2];

int gAdxHeaderReadSectors[2] = {25, 1};

extern void *memset(void *, int, int);
extern Adx *AdxAllocInner(int, char *, int);
extern void AdxDeallocInner(Adx *);
extern void AdxCallDeallocCallback(Adx *);
extern void AdxStopInner(Adx *);
extern void AdxDeallocAllInner(void);
extern void AdxStopPlayback(Adx *);
extern Adx *AdxAllocNch1Inner(char *, int);
extern int AdxGetStateInner(Adx *);
extern int AdxGetNumChannelsInner(Adx *);
extern void AdxSetPanInner(Adx *, int, int);
extern void AdxSetVolumeInner(Adx *, int);

Adx *AdxAlloc(int nch, char *buf, int size) {
    Adx *adx;
    CriAdxApiEnter();
    adx = AdxAllocInner(nch, buf, size);
    CriAdxApiLeave();
    return adx;
}

Adx *AdxAllocInner(int nch, char *buf, int size) {
    Adx *adx;
    int sizeLeft;
    char *aligned;
    int i, decodeShorts;
    aligned = (char *) (((int) buf + 0x3f) & ~0x3f);
    sizeLeft = size - (aligned - buf);
    if (nch < 0 || buf == 0 || size < 0) {
        SendErr("E02080804 adxt_Create: parameter error");
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (gCriDrv[i].used == 0) {
            break;
        }
    }
    if (i == 4) {
        SendErr("E03100801 adxt_Create: Too many handles.");
        return 0;
    }
    adx = &gCriDrv[i];
    memset(adx, 0, 0xc4);
    adx->nch = nch;
    decodeShorts = nch * 0x1460;
    adx->mStreamBuf = aligned + decodeShorts * 2;
    adx->mStreamBufSize = ((sizeLeft - decodeShorts * 2 - 0x124) / 2048) << 11;
    if (adx->mStreamBufSize < 0) {
        SendErr("E06022201 adxt_Create: Work size is too short.");
        return 0;
    }
    adx->mStreamBufExtra = 0x24;
    adx->mNameBuf = adx->mStreamBuf + (adx->mStreamBufSize + adx->mStreamBufExtra);
    adx->mDecodeBuf = aligned;
    adx->mDecodeRingSamples = 0x800;
    adx->mDecodeStrideSamples = 0x860;
    adx->mSource = 0;
    adx->mStreamRing = CriRingAlloc(adx->mStreamBuf, adx->mStreamBufSize, adx->mStreamBufExtra);
    if (adx->mStreamRing == 0) {
        AdxDeallocInner(adx);
        return 0;
    }
    adx->stm = StmAlloc(adx->mStreamRing, 0);
    if (adx->stm == 0) {
        AdxDeallocInner(adx);
        return 0;
    }
    i = 0;
    if (nch > 0) {
        do {
            adx->ch[i] = CriRingAlloc(adx->mDecodeBuf + adx->mDecodeStrideSamples * i * 2, adx->mDecodeRingSamples * 2,
                                      (adx->mDecodeStrideSamples - adx->mDecodeRingSamples) * 2);
            if (adx->ch[i] == 0) {
                AdxDeallocInner(adx);
                return 0;
            }
            i++;
        } while (i < nch);
    }
    adx->mDecoder = CriStmAlloc(adx->mStreamRing, nch, adx->ch);
    if (adx->mDecoder == 0) {
        AdxDeallocInner(adx);
        return 0;
    }
    adx->mOutput = RnaAlloc(adx->ch, nch, nch * 0x10c0 + aligned);
    if (adx->mOutput == 0) {
        AdxDeallocInner(adx);
        return 0;
    }
    adx->mStmHook = AdxNopCreateStmHook(adx->mStreamRing);
    if (adx->mStmHook == 0) {
        AdxDeallocInner(adx);
        return 0;
    }
    AdxNopAttachHookStm(adx->mStmHook, adx->stm);
    CriAdxLockEnter();
    adx->mExecRate = gAdxServer.mExecRate;
    adx->mStreamBufSectors = adx->mStreamBufSize / 2048;
    adx->mReadThresholdSectors = 0.85f * (float) adx->mStreamBufSectors;
    adx->mVolume = 0;
    for (i = 0; i < nch; i++) {
        adx->mPan[i] = -128;
    }
    adx->s46 = 0;
    adx->mLoopFlag = 1;
    adx->i54 = 0;
    adx->i58 = 0;
    adx->i5c = 0;
    adx->mErrorCode = 0;
    adx->i64 = 0;
    adx->s68 = 0;
    adx->s6a = 0;
    adx->b6d = 1;
    adx->mHoldOutput = 0;
    adx->i88 = 0;
    AdxSetChainFlagInner(adx, 0);
    AdxSetUseHeaderLevels(adx, 1);
    adx->used = 1;
    CriAdxLockLeave();
    return adx;
}

Adx *AdxAllocNch1(char *buf, int size) {
    Adx *adx;
    CriAdxApiEnter();
    adx = AdxAllocNch1Inner(buf, size);
    CriAdxApiLeave();
    return adx;
}

Adx *AdxAllocNch1Inner(char *buf, int size) {
    Adx *adx = AdxAllocInner(1, buf, size);
    if (adx == 0) {
        return 0;
    }
    return adx;
}

void AdxCallDeallocCallback(Adx *adx) {
    if (gAdxServer.mDeallocCallback) {
        gAdxServer.mDeallocCallback(adx);
    }
}

void AdxDealloc(Adx *adx) {
    CriAdxApiEnter();
    AdxDeallocInner(adx);
    CriAdxApiLeave();
}

void AdxDeallocInner(Adx *adx) {
    CriVObj *stream;
    void *handle;
    int i;
    if (adx == 0) {
        SendErr("E02080805 adxt_Destroy: parameter error");
        return;
    }
    AdxCallDeallocCallback(adx);
    if (adx->used == 1) {
        AdxStopInner(adx);
    }
    if (adx->mOutput) {
        handle = adx->mOutput;
        adx->mOutput = 0;
        RnaDealloc(handle);
    }
    if (adx->mDecoder) {
        handle = adx->mDecoder;
        adx->mDecoder = 0;
        CriStmDealloc(handle);
    }
    handle = adx->stm;
    if (handle) {
        adx->stm = 0;
        StmSetReadEndCallback(handle, 0, 0);
        StmDealloc(handle);
    }
    if (adx->mStmHook) {
        handle = adx->mStmHook;
        adx->mStmHook = 0;
        AdxNopDeallocStmHook(handle);
    }
    CriAdxLockEnter();
    stream = adx->mStreamRing;
    if (stream) {
        adx->mStreamRing = 0;
        stream->vt->destroy(stream);
    }
    for (i = 0; i < adx->nch; i++) {
        stream = adx->ch[i];
        if (stream) {
            adx->ch[i] = 0;
            stream->vt->destroy(stream);
        }
        stream = adx->p78[i];
        if (stream) {
            adx->p78[i] = 0;
            stream->vt->destroy(stream);
        }
        stream = adx->p80[i];
        if (stream) {
            adx->p80[i] = 0;
            stream->vt->destroy(stream);
        }
    }
    if (adx->p74) {
        handle = adx->p74;
        adx->p74 = 0;
        AdxNopDeallocHook(handle);
    }
    memset(adx, 0, 0xc4);
    adx->used = 0;
    CriAdxLockLeave();
}

void AdxDeallocAll(void) {
    CriAdxApiEnter();
    AdxDeallocAllInner();
    CriAdxApiLeave();
}

void AdxDeallocAllInner(void) {
    int i;
    Adx *adx = gCriDrv;
    for (i = 0; i < 4; i++, adx++) {
        if (adx->used == 1) {
            AdxDeallocInner(adx);
        }
    }
}

/* Also reached from AdxAdvanceState1 (cri_adx_ctrl2.c, the type-1 step of AdxAdvanceInner) through AdxStartFile while
   mOpenPending == 1: the cri_adx_ctrl.c set-ups that only store state 1 and ba8 = 1 start there. */
void AdxStart(Adx *adx, CriVObj *source) {
    int i;
    for (i = 0; i < adx->nch; i++) {
        adx->ch[i]->vt->reset(adx->ch[i]);
    }
    CriStmSetSrc(adx->mDecoder, source);
    adx->mSource = source;
    CriStmStart(adx->mDecoder);
    adx->state = 1;
    adx->mLoopCount = 0;
    adx->mReady = 0;
    adx->mLoopEndSector = 0x7fffffff;
    adx->mEndSample = -1;
    adx->i9c = 0;
    adx->mChainedSamples = 0;
    adx->ia0 = gAdxInitData;
    adx->mLoopStopBytes = 0;
    if (adx->mode == 4) {
        AdxSetLoopFlag(adx, 0);
    }
    if (adx->p74) {
        AdxNopStartHook(adx->p74);
    }
}

void AdxStartFile(Adx *adx, char *name, int openArg, int startSector, int sectorCount) {
    StmSetReadLimits(adx->stm, adx->mReadThresholdSectors << 11, adx->mStreamBufSectors << 11);
    StmSetReadEnd(adx->stm, gAdxHeaderReadSectors[0]);
    StmSetReadEndCallback(adx->stm, 0, 0);
    StmSetPos(adx->stm, 0);
    StmStop(adx->stm);
    StmCloseFile(adx->stm);
    StmRequestOpenFile(adx->stm, name, openArg, startSector, (long long) sectorCount << 11);
    StmStart(adx->stm);
    AdxStart(adx, adx->mStreamRing);
}

void AdxStopPlayback(Adx *adx) {
    CriAdxLockEnter();
    RnaSetTransfer(adx->mOutput, 0);
    RnaSetSndOutStarted(adx->mOutput, 0);
    CriStmStop(adx->mDecoder);
    if (adx->mode == 2 && adx->mSource) {
        CriVObj *source = adx->mSource;
        adx->mSource = 0;
        source->vt->destroy(source);
    }
    if (adx->p74) {
        AdxNopStopHook(adx->p74);
    }
    adx->mSource = 0;
    adx->state = 0;
    adx->mOpenPending = 0;
    CriAdxLockLeave();
}

void AdxStop(Adx *adx) {
    CriAdxApiEnter();
    AdxStopInner(adx);
    CriAdxApiLeave();
}

void AdxStopInner(Adx *adx) {
    if (adx == 0) {
        SendErr("E02080813 adxt_Stop: parameter error");
        return;
    }
    if (adx->stm) {
        StmCloseFile(adx->stm);
    }
    if (adx->mode == 4) {
        AdxNopStopStmHook(adx->mStmHook);
        if (adx->mSource) {
            adx->mSource->vt->reset(adx->mSource);
        }
    }
    AdxStopPlayback(adx);
}

int AdxGetState(Adx *adx) {
    int state;
    CriAdxApiEnter();
    state = AdxGetStateInner(adx);
    CriAdxApiLeave();
    return state;
}

/* -1 and a report when adx is 0. */
int AdxGetStateInner(Adx *adx) {
    if (adx) {
        return adx->state;
    }
    SendErr("E02080814 adxt_GetStat: parameter error");
    return -1;
}

int AdxGetNumChannels(Adx *adx) {
    int count;
    CriAdxApiEnter();
    count = AdxGetNumChannelsInner(adx);
    CriAdxApiLeave();
    return count;
}

int AdxGetNumChannelsInner(Adx *adx) {
    if (adx == 0) {
        SendErr("E02080820 adxt_GetNumChan: parameter error");
        return -1;
    }
    if (adx->state < 2) {
        return 0;
    }
    return CriStmGetNumChannels(adx->mDecoder);
}

void AdxSetPan(Adx *adx, int channel, int pan) {
    CriAdxApiEnter();
    AdxSetPanInner(adx, channel, pan);
    CriAdxApiLeave();
}

void AdxSetPanInner(Adx *adx, int channel, int pan) {
    int basePan, outPan;
    if (adx == 0) {
        SendErr("E02080825 adxt_SetOutPan: Null pointer is passed");
        return;
    }
    if (channel != 0 && channel != 1) {
        SendErr("E07041801 adxt_SetOutPan: parameter error");
        return;
    }
    if (pan != -128) {
        if (pan < -15) {
            pan = -15;
        } else if (pan > 15) {
            pan = 15;
        }
    }
    if (adx->mUseHeaderLevels == 1) {
        basePan = CriStmGetDefaultPan(adx->mDecoder, channel);
        if (basePan == -128) {
            basePan = 0;
        }
    } else {
        basePan = 0;
    }
    if (gCriSys == 0) {
        if (pan == -128) {
            if (CriStmGetNumChannels(adx->mDecoder) == 2) {
                outPan = (channel == 0) ? -15 : 15;
            } else {
                outPan = 0;
            }
            outPan += basePan;
        } else {
            outPan = pan + basePan;
        }
    } else {
        outPan = 0;
    }
    adx->mPan[channel] = pan;
    if (channel < adx->nch) {
        RnaSetPan(adx->mOutput, channel, outPan);
        return;
    }
    SendErr("E8101208 adxt_SetOutPan: parameter error");
}

void AdxSetVolume(Adx *adx, int volume) {
    CriAdxApiEnter();
    AdxSetVolumeInner(adx, volume);
    CriAdxApiLeave();
}

void AdxSetVolumeInner(Adx *adx, int volume) {
    int baseVolume;
    if (adx == 0) {
        SendErr("E02080823 adxt_SetOutVol: parameter error");
        return;
    }
    adx->mVolume = volume;
    if (adx->mUseHeaderLevels == 1) {
        baseVolume = CriStmGetDefaultVolume(adx->mDecoder);
    } else {
        baseVolume = 0;
    }
    RnaSetVolume(adx->mOutput, adx->mVolume + baseVolume);
}

int AdxGetVolume(Adx *adx) {
    int volume;
    CriAdxApiEnter();
    volume = AdxGetVolumeInner(adx);
    CriAdxApiLeave();
    return volume;
}
