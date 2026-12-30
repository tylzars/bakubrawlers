/* CRI audio: fade group controller */
#include "cri_fade_grp.h"
#include "cri_adx_pool.h"
#include "cri_fader.h"

extern void *memset(void *, int, int);
extern double cos(double);   /* cos */
extern double sin(double);   /* sin */
extern double acos(double);   /* acos */
extern double asin(double);   /* asin */
extern double log10(double);   /* log10 */
extern double pow(double, double); /* pow */

Adx *PoolObjGetAixp(PoolObj *obj, int track) {
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052909 ACSSND_GetAixp : Not initialized.");
        return 0;
    }
    if (obj->cfg.mUseAix == 0) {
        return 0;
    }
    if (track < 0 || track >= obj->cnt) {
        return 0;
    }
    return obj->slot[track]->vt->mGetAdx(obj->slot[track]);
}

void CriFadeGrpAddVolumeOffset(PoolObj *obj, int offset) {
    obj->mVolumeOffset += offset;
    obj->mOffsetChanged = 1;
}

void CriFadeGrpClearVolumeOffset(PoolObj *obj) {
    obj->mVolumeOffset = 0;
    obj->mOffsetChanged = 0;
}

void CriFadeGrpAdvance(PoolObj *obj) {
    int entry;
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003052915 ACSSND_ApplyAllVol : Not initialized.");
        return;
    }
    PoolLockEnter();
    if (obj->state == 1) {
        CriFadeGrpAdvanceFaders(obj);
    }
    for (entry = 0; entry < obj->cnt; entry++) {
        if (obj->mOffsetChanged == 1 || obj->ent[entry].mFadeState != 0) {
            CriFadeGrpSendValue(obj, &obj->ent[entry]);
        }
    }
    CriFadeGrpCheckFadeEnd(obj);
    PoolLockLeave();
}

void CriFadeGrpReset(PoolObj *obj) {
    int entry;
    unsigned char *bytes;
    obj->cur = 0;
    obj->prev = 0;
    obj->idx = 0;
    obj->prevIdx = 0;
    for (entry = 0; entry < 2; entry++) {
        obj->slot[entry] = 0;
        bytes = (unsigned char *) &obj->ent[entry];
        bytes[0] = 0;
        bytes[1] = 0;
        bytes[2] = 0;
        bytes[3] = 0;
        bytes[4] = 0;
        bytes[5] = 0;
        bytes[6] = 0;
        bytes[7] = 0;
        bytes[8] = 0;
        bytes[9] = 0;
        bytes[10] = 0;
        bytes[11] = 0;
    }
    memset(&obj->req, 0, sizeof(obj->req));
    obj->mInitialized = 0;
    obj->mInitializing = 0;
    obj->i60 = 0;
    obj->mUseCrossFade = 0;
    obj->mPaused = 0;
    obj->mStartHeld = 0;
    obj->i70 = 0;
    obj->mAhxWork = 0;
    obj->mNameBuf = 0;
    obj->i7c = 0;
    memset(&obj->cfg, 0, sizeof(obj->cfg));
    obj->cnt = 0;
    obj->state = 0;
    obj->mFadeOutFrameCount = 30;
    obj->mFadeInFrameCount = 0;
    obj->mVolumeFrameCount = 0;
    obj->mFadeDelay = 0;
    obj->mFadeHoldFrameCount = 60;
    obj->mVolume = 0;
    obj->mTrackVolumes = 0;
    obj->mVolumeOffset = 0;
    obj->mOffsetChanged = 0;
    obj->mFadeCallback = 0;
    obj->mNextVolume = 0;
    obj->mHasNextVolume = 0;
}

void CriFadeGrpStart(PoolObj *obj, CriStartReq *req) {
    int started = 0;
    int fadeInDelay;
    int fadeOutDelay;
    if (obj->mInitialized == 0) {
        SendErrWrapper("E2003060600 ACSSND_Start : Not initialized.");
        return;
    }
    PoolLockEnter();
    fadeInDelay = obj->mFadeDelay;
    if (fadeInDelay < 0) {
        fadeOutDelay = -fadeInDelay;
        fadeInDelay = 0;
    } else {
        fadeOutDelay = 0;
    }
    if (obj->mHasNextVolume == 1) {
        obj->mVolume = obj->mNextVolume;
        obj->mNextVolume = 0;
        obj->mHasNextVolume = 0;
    }
    if (obj->mUseCrossFade != 0) {
        CriFadeGrpSwitchCurrent(obj);
        if (obj->ent[obj->prevIdx].mBlk->vt->mGetState(obj->ent[obj->prevIdx].mBlk) != 0) {
            CriFadeGrpStartFadeOut(obj, &obj->ent[obj->prevIdx], fadeOutDelay, 2);
        }
        if (obj->ent[obj->prevIdx].mBlk->vt->mGetState(obj->ent[obj->prevIdx].mBlk) == 2) {
            CriFadeGrpStartFadeIn(obj, &obj->ent[obj->idx], fadeInDelay, 0);
        } else {
            CriFadeGrpStartFadeIn(obj, &obj->ent[obj->idx], 0, 0);
        }
        started = 1;
    } else {
        if (obj->cur->vt->mGetState(obj->cur) != 0) {
            CriFadeGrpStartFadeOut(obj, &obj->ent[obj->idx], 0, 1);
        } else {
            CriFadeGrpStartFadeIn(obj, &obj->ent[obj->idx], 0, 0);
            started = 1;
        }
    }
    PoolLockLeave();
    if (started != 1) {
        return;
    }
    CriFadeGrpSendValue(obj, &obj->ent[obj->idx]);
    CriFadeGrpStartCurrent(obj, req);
}

void CriFadeGrpStartCurrent(PoolObj *obj, CriStartReq *req) {
    switch (req->kind) {
        case 0:
            obj->cur->vt->mRequestStartFile(obj->cur, req->name);
            break;
        case 1:
            obj->cur->vt->mRequestStartFileRange(obj->cur, req->name, req->off, req->len);
            break;
        case 2:
            obj->cur->vt->mStartAfs(obj->cur, req->part, req->no);
            break;
        case 3:
            obj->cur->vt->mStartBuf(obj->cur, req->buf, req->size);
            break;
        case 4:
            obj->cur->vt->mStartHdrEntry(obj->cur, req->hdr, req->idx);
            break;
    }
}

void CriFadeGrpStartFadeIn(PoolObj *obj, PoolEnt *entry, int delay, int endAction) {
    CriFader *fader = entry->mFader;
    CriFadeGrpSetState(obj, 1);
    obj->cur->vt->mPause(obj->cur, 1);
    obj->mStartHeld = 1;
    CriFaderSetValue(fader, -960);
    CriFaderStart(fader, obj->mVolume, obj->mFadeInFrameCount, delay, obj->mFadeHoldFrameCount);
    CriFaderSetRampStartCallback(fader, CriFadeGrpCallCallback, obj, 1);
    CriFaderSetEndCallback(fader, CriFadeGrpCallCallback, obj, 4);
    entry->mFadeState = 2;
    entry->mode = endAction;
}

void CriFadeGrpStartFadeOut(PoolObj *obj, PoolEnt *entry, int delay, int endAction) {
    CriFader *fader = entry->mFader;
    CriFadeGrpSetState(obj, 1);
    if (entry->mBlk == obj->cur) {
        if (obj->mPaused == 0 && obj->mStartHeld == 1) {
            obj->cur->vt->mPause(obj->cur, 0);
        }
        obj->mStartHeld = 0;
    }
    if (entry->mBlk->vt->mGetState(entry->mBlk) == 2 && obj->mPaused == 0) {
        CriFaderStart(fader, -960, obj->mFadeOutFrameCount, delay, obj->mFadeHoldFrameCount);
        CriFaderSetRampStartCallback(fader, CriFadeGrpCallCallback, obj, 0);
        CriFaderSetEndCallback(fader, CriFadeGrpCallCallback, obj, 3);
    } else {
        CriFaderStart(fader, -960, 0, 0, 0);
        CriFaderSetRampStartCallback(fader, CriFadeGrpCallCallback, obj, 0);
        CriFaderSetEndCallback(fader, CriFadeGrpCallCallback, obj, 3);
        CriFaderSkipToEnd(fader);
        entry->mBlk->vt->mStop(entry->mBlk);
    }
    entry->mFadeState = 1;
    entry->mode = endAction;
}

void CriFadeGrpStartVolumeFade(PoolObj *obj, PoolEnt *entry, int delay, int endAction, int volume) {
    CriFader *fader = entry->mFader;
    CriFadeGrpSetState(obj, 1);
    CriFaderStart(fader, volume, obj->mVolumeFrameCount, delay, obj->mFadeHoldFrameCount);
    CriFaderSetRampStartCallback(fader, CriFadeGrpCallCallback, obj, 2);
    CriFaderSetEndCallback(fader, CriFadeGrpCallCallback, obj, 5);
    entry->mFadeState = 3;
    entry->mode = endAction;
}

void CriFadeGrpSetState(PoolObj *obj, int state) {
    obj->state = state;
}

void CriFadeGrpRunEndAction(PoolObj *obj, PoolEnt *entry) {
    switch (entry->mode) {
        case 0:
            break;
        case 1:
            PoolLockEnter();
            CriFadeGrpStartFadeIn(
                obj, entry, obj->mFadeDelay > obj->mFadeOutFrameCount ? obj->mFadeDelay - obj->mFadeOutFrameCount : 0,
                0);
            PoolLockLeave();
            CriFadeGrpSendValue(obj, entry);
            CriFadeGrpStartCurrent(obj, &obj->req);
            break;
        case 2:
            entry->mBlk->vt->mStop(entry->mBlk);
            break;
        case 3:
            entry->mBlk->vt->mPause(entry->mBlk, 1);
            break;
    }
}

void CriFadeGrpSwitchCurrent(PoolObj *obj) {
    PoolLockEnter();
    if (obj->mPaused == 0 && obj->mStartHeld == 1) {
        obj->cur->vt->mPause(obj->cur, 0);
    }
    obj->prevIdx = obj->idx;
    obj->idx = obj->idx + 1;
    if (obj->idx >= obj->cnt) {
        obj->idx = 0;
    }
    obj->prev = obj->ent[obj->prevIdx].mBlk;
    obj->cur = obj->ent[obj->idx].mBlk;
    PoolLockLeave();
}

void CriFadeGrpAdvanceFaders(PoolObj *obj) {
    int entry;
    if (obj->mPaused == 1) {
        return;
    }
    if (obj->mStartHeld == 1) {
        if (CriFaderGetState(obj->ent[obj->idx].mFader) != 1) {
            if (obj->cur->vt->mGetState(obj->cur) != 2) {
                return;
            }
            obj->cur->vt->mPause(obj->cur, 0);
            obj->mStartHeld = 0;
        }
    }
    for (entry = 0; entry < obj->cnt; entry++) {
        if (obj->ent[entry].mFadeState != 0) {
            CriFaderAdvance(obj->ent[entry].mFader);
        }
    }
}

void CriFadeGrpCheckFadeEnd(PoolObj *obj) {
    int index;
    PoolEnt *entry;
    CriFader *fader;
    if (obj->state != 1) {
        return;
    }
    for (index = 0; index < obj->cnt; index++) {
        entry = &obj->ent[index];
        fader = entry->mFader;
        if (obj->slot[index]->vt->mGetState(obj->slot[index]) == 3) {
            CriFaderSkipToEnd(fader);
        }
        if (CriFaderGetState(fader) == 0 && entry->mFadeState != 0) {
            entry->mFadeState = 0;
            CriFadeGrpRunEndAction(obj, entry);
        }
    }
    if (CriFadeGrpNoFaderRunning(obj) == 1) {
        if (obj->mFadeCallback != 0) {
            obj->mFadeCallback(obj, 6);
        }
        CriFadeGrpSetState(obj, 0);
    }
}

void CriFadeGrpSendValue(PoolObj *obj, PoolEnt *entry) {
    int track;
    CriFader *fader = entry->mFader;
    if (obj->cfg.mUseAix == 1) {
        for (track = 0; track < obj->cfg.mTrackCount; track++) {
            int volume = obj->mVolumeOffset + (CriFaderGetValue(fader) + obj->mTrackVolumes[track]);
            entry->mBlk->vt->mSetTrackVolume(entry->mBlk, track, volume);
        }
    } else {
        int volume = CriFaderGetValue(fader);
        entry->mBlk->vt->mSetVolume(entry->mBlk, obj->mVolumeOffset + volume);
    }
}

int CriFadeGrpNoFaderRunning(PoolObj *obj) {
    int entry;
    int result = 0;
    for (entry = 0; entry < obj->cnt; entry++) {
        if (CriFaderGetState(obj->ent[entry].mFader) != 0) {
            break;
        }
    }
    if (entry == obj->cnt) {
        result = 1;
    }
    return result;
}

/* g->mFadeCallback(g, ev): the callback the group installs as its faders' ramp-start and end callbacks
   (CriFadeGrpStartFadeIn, CriFadeGrpStartFadeOut, CriFadeGrpStartVolumeFade). */
void CriFadeGrpCallCallback(PoolObj *obj, int event) {
    if (obj != 0 && obj->mFadeCallback != 0) {
        obj->mFadeCallback(obj, event);
    }
}

CriFader *CriFaderCreate(void *work, unsigned size) {
    CriFader *fader = work;
    if (fader == 0) {
        SendErrWrapper("E2003052803 ACSFDR_Create : Work pointor is NULL.");
        return 0;
    }
    if (size < 0x44) {
        SendErrWrapper("E2003091202 ACSFDR_Create : Work size is too small.");
        return 0;
    }
    CriFaderReset(fader);
    return fader;
}

void CriFaderDestroy(CriFader *fader) {
    if (fader == 0) {
        return;
    }
    CriFaderReset(fader);
}

int CriFaderGetState(CriFader *fader) {
    return fader->mState;
}

int CriFaderGetValue(CriFader *fader) {
    return fader->mValue;
}

void CriFaderSetValue(CriFader *fader, int value) {
    fader->mValue = value;
    fader->mLinearValue = CriFaderValueToLinear(fader, value);
}

void CriFaderStart(CriFader *fader, int target, int rampFrames, int delayFrames, int holdFrames) {
    fader->mPrevTargetValue = fader->mTargetValue;
    fader->mTargetValue = target;
    fader->mIncrement = CriFaderComputeIncrement(fader, fader->mValue, target, rampFrames);
    fader->mDelayFrameCount = delayFrames;
    fader->mHoldFrameCount = holdFrames;
    fader->mElapsedFrames = 0;
    fader->mTargetReachedFrame = 0;
    if (rampFrames > 0 || delayFrames > 0) {
        fader->mState = 1;
        return;
    }
    fader->mState = 2;
    CriFaderSetValue(fader, target);
}

void CriFaderSkipToEnd(CriFader *fader) {
    CriFaderSetValue(fader, fader->mTargetValue);
    fader->mState = 0;
    CriFaderCallEndCallback(fader);
}

void CriFaderAdvance(CriFader *fader) {
    int state = CriFaderGetState(fader);
    if (state == 0) {
        return;
    }
    fader->mElapsedFrames++;
    if (fader->mElapsedFrames < fader->mDelayFrameCount) {
        return;
    }
    if (state == 1) {
        state = 2;
        fader->mState = 2;
        CriFaderCallRampStartCallback(fader);
    }
    if (state == 2) {
        int linear = fader->mLinearValue + fader->mIncrement;
        fader->mLinearValue = linear;
        if (linear <= 0) {
            linear = 0;
        }
        fader->mLinearValue = linear;
        if (linear >= 0x316938) {
            linear = 0x316938;
        }
        fader->mLinearValue = linear;
        fader->mValue = CriFaderLinearToValue(fader, linear);
        if ((fader->mIncrement > 0 && fader->mValue >= fader->mTargetValue) ||
            (fader->mIncrement < 0 && fader->mValue <= fader->mTargetValue) || fader->mIncrement == 0) {
            CriFaderSetValue(fader, fader->mTargetValue);
            fader->mTargetReachedFrame = fader->mElapsedFrames;
            state = 3;
            fader->mState = 3;
        }
    }
    if (state == 3) {
        if (fader->mElapsedFrames - fader->mTargetReachedFrame >= fader->mHoldFrameCount) {
            fader->mState = 0;
            CriFaderCallEndCallback(fader);
        }
    }
}

/* The callback runs when CriFaderAdvance moves state 1 to 2; a CriFaderStart without ramp and delay (b, c <= 0)
   enters state 2 at once and never calls it. */
void CriFaderSetRampStartCallback(CriFader *fader, PoolObjCb callback, PoolObj *obj, int event) {
    fader->mRampStartCallback = callback;
    fader->mRampStartObj = obj;
    fader->mRampStartEvent = event;
}

void CriFaderSetEndCallback(CriFader *fader, PoolObjCb callback, PoolObj *obj, int event) {
    fader->mEndCallback = callback;
    fader->mEndObj = obj;
    fader->mEndEvent = event;
}

void CriFaderReset(CriFader *fader) {
    unsigned char *bytes;
    fader->mState = 0;
    fader->mIncrement = 0;
    fader->mElapsedFrames = 0;
    fader->mTargetReachedFrame = 0;
    fader->mDelayFrameCount = 0;
    fader->mHoldFrameCount = 0;
    fader->curve = 0;
    fader->mValue = -960;
    fader->mLinearValue = 0;
    fader->mTargetValue = -960;
    fader->mPrevTargetValue = -960;
    bytes = (unsigned char *) &fader->mRampStartCallback;
    bytes[0] = 0;
    bytes[1] = 0;
    bytes[2] = 0;
    bytes[3] = 0;
    bytes[4] = 0;
    bytes[5] = 0;
    bytes[6] = 0;
    bytes[7] = 0;
    bytes[8] = 0;
    bytes[9] = 0;
    bytes[10] = 0;
    bytes[11] = 0;
    bytes[12] = 0;
    bytes[13] = 0;
    bytes[14] = 0;
    bytes[15] = 0;
    bytes[16] = 0;
    bytes[17] = 0;
    bytes[18] = 0;
    bytes[19] = 0;
    bytes[20] = 0;
    bytes[21] = 0;
    bytes[22] = 0;
    bytes[23] = 0;
}

int CriFaderComputeIncrement(CriFader *fader, int from, int target, int frames) {
    if (frames <= 0) {
        return 0x316938;
    }
    return (CriFaderValueToLinear(fader, target) - CriFaderValueToLinear(fader, from)) / frames;
}

int CriFaderLinearToValue(CriFader *fader, int linear) {
    float value;
    float factor;
    if (linear == 0) {
        return -960;
    }
    if (linear == 0x316938) {
        return 0;
    }
    switch (fader->curve) {
        case 0:
        default:
            value = (float) (200.0 * log10((double) ((float) linear / 3238200.0f)));
            break;
        case 1:
            value = -960.0f + 960.0f * ((float) linear / 3238200.0f);
            break;
        case 2:
            factor = (float) sin((double) (1.5707964f * (float) linear / 3238200.0f));
            value = (float) (200.0 * log10((double) (3238200.0f * factor / 3238200.0f)));
            break;
        case 3:
            factor = (float) cos((double) (1.5707964f * (float) linear / 3238200.0f));
            value = (float) (200.0 * log10((double) (3238200.0f * (1.0f - factor) / 3238200.0f)));
            break;
        case 4:
            factor = (float) log10(960.0);
            value = 0.0f - (float) pow(10.0, (double) (factor * (float) (0x316938 - linear) / 3238200.0f));
            break;
    }
    if (!(value > -960.0f)) {
        value = -960.0f;
    }
    if (!(value < 0.0f)) {
        value = 0.0f;
    }
    return (int) value;
}

int CriFaderValueToLinear(CriFader *fader, int value) {
    float linear;
    float ratio;
    float logMax;
    if (value == 0) {
        return 0x316938;
    }
    if (value == -960) {
        return 0;
    }
    switch (fader->curve) {
        case 0:
        default:
            linear = 3238200.0f * (float) pow(10.0, (double) ((float) value / 200.0f));
            break;
        case 1:
            linear = 3238200.0f * ((float) (value + 960) / 960.0f);
            break;
        case 2:
            linear = 3238200.0f * (float) pow(10.0, (double) ((float) value / 200.0f));
            ratio = linear / 3238200.0f;
            linear = 3238200.0f * ((float) asin((double) ratio) / 1.5707964f);
            break;
        case 3:
            linear = 3238200.0f * (float) pow(10.0, (double) ((float) value / 200.0f));
            ratio = linear / 3238200.0f;
            linear = 3238200.0f * ((float) acos((double) (1.0f - ratio)) / 1.5707964f);
            break;
        case 4:
            logMax = (float) log10(960.0);
            linear = 3238200.0f * (float) log10((double) -value) / logMax;
            break;
    }
    if (!(linear > 0.0f)) {
        linear = 0.0f;
    }
    if (!(linear < 3238200.0f)) {
        linear = 3238200.0f;
    }
    return (int) linear;
}

int CriFaderCallRampStartCallback(CriFader *fader) {
    if (fader->mRampStartCallback == 0) {
        return 0;
    }
    fader->mRampStartCallback(fader->mRampStartObj, fader->mRampStartEvent);
    return 1;
}

int CriFaderCallEndCallback(CriFader *fader) {
    if (fader->mEndCallback == 0) {
        return 0;
    }
    fader->mEndCallback(fader->mEndObj, fader->mEndEvent);
    return 1;
}
