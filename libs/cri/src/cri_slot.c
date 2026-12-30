/* CRI middleware: 4-slot object pool (0x3c bytes), plus AdxAdvance /
 * AdxAdvanceInner: the per-poll step of one gCriDrv Adx entry */
#include "cri_slot.h"
#include "cri_adx_err.h"
#include "cri_adx_hdr.h"
#include "cri_adx_dec.h"
#include "cri_adx.h"
#include "cri_adx_buf.h"
#include "cri_adx_ctrl2.h"

CriSlot gSlots[4];
int gCriSlotOddResult;

extern void *memset(void *, int, int);

void AdxAdvanceInner(Adx *adx);

void AdxAdvance(Adx *adx) {
    CriAdxApiEnter();
    AdxAdvanceInner(adx);
    CriAdxApiLeave();
}

void AdxAdvanceInner(Adx *adx) {
    if (adx == 0) {
        SendErr("E02080842 adxt_ExecHndl: parameter error");
        return;
    }
    {
        int state = adx->state;
        if (state == 3) {
            AdxAdvanceState3(adx);
        } else if (state == 1) {
            AdxAdvanceState1(adx);
        } else if (state == 2) {
            AdxAdvanceState2(adx);
        } else if (state == 4) {
            AdxAdvanceState4(adx);
        } else if (state == 5) {
            AdxAdvanceState5(adx);
        }
    }
    AdxCheckInputEnd(adx);
    AdxCheckError(adx);
}

void CriSlotClearAll(void) {
    __clear(gSlots, sizeof(gSlots));
}

CriSlot *CriSlotAlloc(void) {
    int index;
    CriSlot *slot;
    for (index = 0; index < 4; index++) {
        if (gSlots[index].used == 0) {
            break;
        }
    }
    if (index == 4) {
        return 0;
    }
    slot = &gSlots[index];
    memset(slot, 0, 0x3c);
    slot->used = 1;
    slot->idx = index;
    slot->i8 = 0;
    slot->state = 0;
    CriAdxComputeCoefs(0x1f4, 0xac44, &slot->mCoef1, &slot->mCoef2);
    slot->mHistory.b[0] = 0;
    slot->mHistory.b[1] = 0;
    slot->mHistory.b[2] = 0;
    slot->mHistory.b[3] = 0;
    slot->mHistory.b[4] = 0;
    slot->mHistory.b[5] = 0;
    slot->mHistory.b[6] = 0;
    slot->mHistory.b[7] = 0;
    return slot;
}

void CriSlotSetCutoff(CriSlot *slot, int sampleRate, int cutoffHz) {
    CriAdxComputeCoefs(cutoffHz, sampleRate, &slot->mCoef1, &slot->mCoef2);
}

void CriSlotSetHistory(CriSlot *slot, short *hist1, short *hist2) {
    slot->mHistory.s[0] = hist1[0];
    slot->mHistory.s[1] = hist2[0];
    slot->mHistory.s[2] = hist1[1];
    slot->mHistory.s[3] = hist2[1];
}

void CriSlotGetHistory(CriSlot *slot, short *hist1, short *hist2) {
    hist1[0] = slot->mHistory.s[0];
    hist2[0] = slot->mHistory.s[1];
    hist1[1] = slot->mHistory.s[2];
    hist2[1] = slot->mHistory.s[3];
}

void CriSlotSetKey(CriSlot *slot, int keySeed, int keyMul, int keyAdd) {
    slot->mKeySeed = keySeed;
    slot->mKeyMul = keyMul;
    slot->mKeyAdd = keyAdd;
}

void CriSlotGetKey(CriSlot *slot, short *keySeed, short *keyMul, short *keyAdd) {
    *keySeed = slot->mKeySeed;
    *keyMul = slot->mKeyMul;
    *keyAdd = slot->mKeyAdd;
}

void CriSlotDealloc(CriSlot *slot) {
    if (slot == 0) {
        return;
    }
    slot->used = 0;
    memset(slot, 0, 0x3c);
}

int CriSlotGetState(CriSlot *slot) {
    return slot->state;
}

int CriSlotSetupMode1(CriSlot *slot, unsigned char *input, int numBlocks, short *output, short *output2) {
    if (slot->state != 0) {
        return 0;
    }
    slot->mode = 1;
    slot->mInput = input;
    slot->mNumBlocks = numBlocks;
    slot->mOutput = output;
    slot->mOutput2 = output2;
    return 1;
}

int CriSlotSetupMode2(CriSlot *slot, unsigned char *input, int numBlocks, short *output, short *output2) {
    if (slot->state != 0) {
        return 0;
    }
    slot->mode = 2;
    slot->mInput = input;
    slot->mNumBlocks = numBlocks;
    slot->mOutput = output;
    slot->mOutput2 = output2;
    return 1;
}

void CriSlotStart(CriSlot *slot) {
    if (slot->state != 0) {
        return;
    }
    slot->result = 0;
    slot->state = 1;
}

void CriSlotStop(CriSlot *slot) {
    slot->state = 0;
    slot->mHistory.b[0] = 0;
    slot->mHistory.b[1] = 0;
    slot->mHistory.b[2] = 0;
    slot->mHistory.b[3] = 0;
    slot->mHistory.b[4] = 0;
    slot->mHistory.b[5] = 0;
    slot->mHistory.b[6] = 0;
    slot->mHistory.b[7] = 0;
}

void CriSlotClearDone(CriSlot *slot) {
    if (slot->state == 3) {
        slot->state = 0;
    }
}

int CriSlotGetResult(CriSlot *slot) {
    return slot->result;
}

void CriSlotSetOddResult(void) {
    gCriSlotOddResult = 1;
}

void CriSlotRun(CriSlot *slot) {
    if (slot->state == 1) {
        slot->state = 2;
    }
    if (slot->state != 2) {
        return;
    }
    if (slot->mode == 1) {
        slot->result = CriAdxDecodeMono(slot->mInput, slot->mNumBlocks, slot->mOutput, &slot->mHistory.s[0],
                                        slot->mCoef1, slot->mCoef2, &slot->mKeySeed, slot->mKeyMul, slot->mKeyAdd);
    } else {
        int result = CriAdxDecodeStereo(slot->mInput, slot->mNumBlocks, slot->mOutput, &slot->mHistory.s[0],
                                        slot->mOutput2, &slot->mHistory.s[2], slot->mCoef1, slot->mCoef2,
                                        &slot->mKeySeed, slot->mKeyMul, slot->mKeyAdd);
        slot->result = result;
        if (result % 2 == 1) {
            CriSlotSetOddResult();
        }
    }
    slot->state = 3;
}
