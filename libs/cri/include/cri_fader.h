#ifndef CRI_FADER_H
#define CRI_FADER_H

/* CRI audio: the fader (cri_fade_grp.c) */
typedef struct PoolObj PoolObj;
typedef void (*PoolObjCb)(PoolObj *, int);

typedef struct CriFader {
    signed char mState;                   /* 0x00 */
    int mIncrement, mElapsedFrames, mTargetReachedFrame, mDelayFrameCount, mHoldFrameCount;
    signed char curve;                /* 0x18 */
    int mValue, mLinearValue, mTargetValue, mPrevTargetValue;
    PoolObjCb mRampStartCallback;                    /* 0x2c */
    PoolObj *mRampStartObj;
    int mRampStartEvent;
    PoolObjCb mEndCallback;                    /* 0x38 */
    PoolObj *mEndObj;
    int mEndEvent;
} CriFader;                           /* 0x44 */

CriFader *CriFaderCreate(void *work, unsigned size);
void CriFaderDestroy(CriFader *fader);
int CriFaderGetState(CriFader *fader);
int CriFaderGetValue(CriFader *fader);
void CriFaderSetValue(CriFader *fader, int value);
void CriFaderStart(CriFader *fader, int target, int rampFrames, int delayFrames, int holdFrames);
void CriFaderSkipToEnd(CriFader *fader);
void CriFaderAdvance(CriFader *fader);
void CriFaderSetRampStartCallback(CriFader *fader, PoolObjCb callback, PoolObj *obj, int event);
void CriFaderSetEndCallback(CriFader *fader, PoolObjCb callback, PoolObj *obj, int event);
void CriFaderReset(CriFader *fader);
int CriFaderComputeIncrement(CriFader *fader, int from, int target, int frames);
int CriFaderCallRampStartCallback(CriFader *fader);
int CriFaderCallEndCallback(CriFader *fader);
int CriFaderLinearToValue(CriFader *fader, int linear);
int CriFaderValueToLinear(CriFader *fader, int value);

#endif
