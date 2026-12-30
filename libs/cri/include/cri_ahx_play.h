#ifndef CRI_AHX_PLAY_H
#define CRI_AHX_PLAY_H

#include "cri_sj.h"

typedef struct CriPlay {
    struct CriSndPlayer *dec;  /* 0x00 */
    struct CriBits *bits;      /* 0x04 */
    signed char used;          /* 0x08 */
    signed char state;         /* 0x09 */
    signed char nch;           /* 0x0a */
    signed char mEndOnDrain;           /* 0x0b */
    int mInputEnd;
    CriVObj *src;              /* 0x10 */
    CriVObj *ch[2];            /* 0x14 */
    int i1c, mDecodedSamples, mConsumedBytes, mOutputSamples, i2c;
    int mMaxSamples, mNotifySampleLimit, mNotifySampleCount, i3c, i40;
    void (*mNotifyCallback)(int);
    int mNotifyArg;
    void (*mPcmCallback)(int, int, void *, int);
    int mPcmArg;
} CriPlay;

void CriAhxAddRef(void);
void CriAhxReleaseRef(void);
CriPlay *CriPlayCreate(CriVObj *src, int numChannels, CriVObj **outputs, char *buf, int size);
void CriPlayRelease(CriPlay *play);
int CriPlayGetState(CriPlay *play);
void CriPlaySetSrc(CriPlay *play, CriVObj *src);
void CriPlayStart(CriPlay *play);
void CriPlayStop(CriPlay *play);
void CriPlayAdvance(CriPlay *play);
int CriPlayGetConsumedBytes(CriPlay *play);
int CriPlayGetOutputSamples(CriPlay *play);
void CriPlaySetPcmCallback(CriPlay *play, void (*callback)(int, int, void *, int), int callbackArg);
void CriPlaySetKey(CriPlay *play, short *key);
void CriPlaySetMaxSamples(CriPlay *play, int maxSamples);
void CriPlaySetInputEnd(CriPlay *play);

#endif
