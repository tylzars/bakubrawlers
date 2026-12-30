#ifndef CRI_STM_C_H
#define CRI_STM_C_H

#include "cri_state.h"
#include "cri_sj.h"
#include "cri_adx_player.h"

typedef struct CriStm {
    signed char used;          /* 0x00 */
    signed char state;         /* 0x01 */
    signed char nch;           /* 0x02 */
    signed char mEndOnEmptyInput;          /* 0x03 */
    CriObj *obj;            /* 0x04 */
    CriVObj *src;              /* 0x08 */
    CriVObj *ch[2];            /* 0x0c */
    CriSpan in;                /* 0x14 */
    CriSpan chb[2];            /* 0x1c */
    int mDecodedSamples, mDecodedBytes, mSamplePos, mMaxDecodeSamples, mEndSample, mSegmentSamples, mBytePos;
    void (*mEndCallback)(void *);         /* 0x48 */
    void *mEndArg;
    int mHeaderCallback, mHeaderArg;
    void (*mPcmCallback)(int, int, void *, int);   /* 0x58 */
    int mPcmArg;
    char mHeaderCopy[0x40];
    int mHeaderLength, mChainFlag, mSilenceSamples, mSkipSamples;
    int mIgnoreTotalSamples;
} CriStm;                      /* 0xb4 */

typedef struct CriStmSys {
    void (*post)(int);
    int preArg;
    void (*pre)(int);
    int refcnt;
    int postArg;
} CriStmSys;

CriStm *CriStmAlloc(CriVObj *owner, int nch, CriVObj **srcs);
void CriStmDealloc(CriStm *stm);
int CriStmGetState(CriStm *stm);
void CriStmSetSrc(CriStm *stm, CriVObj *source);
void CriStmSetMaxDecodeSamples(CriStm *stm, int samples);
void CriStmSetInputEnd(CriStm *stm);
void CriStmStart(CriStm *stm);
void CriStmStop(CriStm *stm);
void CriStmAdvance(CriStm *stm);
void CriStmAdvanceAll(void);
int CriStmGetDecodedBytes(CriStm *stm);
void CriStmSetChainFlag(CriStm *stm, int chain);
int CriStmGetDecodedSamples(CriStm *stm);
void CriStmSetSamplePos(CriStm *stm, int pos);
void CriStmSetEndCallback(CriStm *stm, void (*cb)(void *), void *arg);
void CriStmSetEnd(CriStm *stm, int sample);
void CriStmSetSegmentSamples(CriStm *stm, int samples);
void CriStmSetBytePos(CriStm *stm, int pos);
int CriStmGetFormat(CriStm *stm);
int CriStmGetSampleRate(CriStm *stm);
int CriStmGetNumChannels(CriStm *stm);
int CriStmGetOutputBits(CriStm *stm);
int CriStmGetBlockSamples(CriStm *stm);

#endif
