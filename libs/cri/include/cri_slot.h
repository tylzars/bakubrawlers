#ifndef CRI_SLOT_H
#define CRI_SLOT_H

#include "cri_adx.h"

typedef struct CriSlot {
    int used; /* 0x00 */
    int idx; /* 0x04 */
    int i8; /* 0x08 */
    int state; /* 0x0c */
    int result; /* 0x10 */
    int mode; /* 0x14 */
    unsigned char *mInput;
    int mNumBlocks;
    short *mOutput, *mOutput2;
    union {
        short s[4];
        signed char b[8];
    } mHistory; /* 0x28 */
    short mCoef1, mCoef2, mKeySeed, mKeyMul, mKeyAdd;
    short pad3a;
} CriSlot;

void AdxAdvance(Adx *adx);
void CriSlotClearAll(void);
CriSlot *CriSlotAlloc(void);
void CriSlotSetCutoff(CriSlot *slot, int sampleRate, int cutoffHz);
void CriSlotSetHistory(CriSlot *slot, short *hist1, short *hist2);
void CriSlotGetHistory(CriSlot *slot, short *hist1, short *hist2);
void CriSlotSetKey(CriSlot *slot, int keySeed, int keyMul, int keyAdd);
void CriSlotGetKey(CriSlot *slot, short *keySeed, short *keyMul, short *keyAdd);
void CriSlotDealloc(CriSlot *slot);
int CriSlotGetState(CriSlot *slot);
int CriSlotSetupMode1(CriSlot *slot, unsigned char *input, int numBlocks, short *output, short *output2);
int CriSlotSetupMode2(CriSlot *slot, unsigned char *input, int numBlocks, short *output, short *output2);
void CriSlotStart(CriSlot *slot);
void CriSlotStop(CriSlot *slot);
void CriSlotClearDone(CriSlot *slot);
int CriSlotGetResult(CriSlot *slot);
void CriSlotRun(CriSlot *slot);

#endif
