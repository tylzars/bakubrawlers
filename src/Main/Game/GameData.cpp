#include "System/SoundManager.hpp"
#include "System/WirelessManager.hpp"
#include "Game/SaveData.hpp"
#include "Game/GameData.hpp"
#include "Game/SaveRankData.hpp"
#include "System/FrameTask.hpp"
#include "System/SoundManager.hpp"
#include "Game/MainFunctions.hpp"
#include "System/WirelessManager.hpp"

#include <nitro/mi.h>

// Volume tables, indexed by the 3-bit settings in gSaveData.
extern const u8 gSeqVolumes[6] = {0, 20, 40, 60, 85, 110};
extern const u8 gSeqArcVolumes[6] = {0, 25, 50, 75, 100, 127};
extern const float gFrameTaskVolumes1[6] = {0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 1.0f};
extern const float gFrameTaskVolumes0[6] = {0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 0.9f};
extern const float gFrameTaskVolumes2[6] = {0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 1.0f};
// The three bakugan of a new game, one row each: three parts of the entry index, then the values stored for its slot.
extern const u16 gStarterBakugan[3][6] = {
    {0x0000, 0x0016, 0x0000, 0x00be, 0x0013, 0x007e},
    {0x0000, 0x0017, 0x0005, 0x00d2, 0x0028, 0x008c},
    {0x0000, 0x0013, 0x0001, 0x00c8, 0x0048, 0x00ab},
};
#pragma section npdata begin
GameData gGameData;
SaveData gSaveData[1];
#pragma section npdata end
extern u16 gWirelessLocalId;
void SetInitialEntryFields(u32 index, u32 attribute);

void ResetOptions(SaveData *d);
void ApplyVolumeOptions(SaveData *d);

void ClearGameData() {
    MI_CpuFill8(&gGameData, 0, 0xb4);
}

// Also copies gSaveData[0].mRules into gGameData.mRules.
void ResetSaveData() {
    MI_CpuFill8(gSaveData, 0, 0xff4);
    ResetOptions(gSaveData);
    gSaveData[0].mMoney = 3000;
    UnlockStoreItems();
    UnlockCharacters();
    UnlockFields();
    ((SaveRankData *) (gSaveData[0].mBakuganPowerTens + 0xa0))->mPrevRank = 999;
    ((SaveRankData *) (gSaveData[0].mBakuganPowerTens + 0xa0))->mRank = 999;
    u8 i = 0;
    gSaveData[0].mSkinPalette = 1;
    gSaveData[0].mFaceKind = 0;
    gSaveData[0].mFaceVariant = 0;
    gSaveData[0].mHairKind = 0;
    gSaveData[0].mHairVariant = 0;
    gSaveData[0].mTopKind = 0;
    gSaveData[0].mTopPalette = 2;
    gSaveData[0].mDownKind = 0;
    gSaveData[0].mDownPalette = 2;
    gSaveData[0].mShoesKind = 0;
    gSaveData[0].mShoesVariant = 1;
    gSaveData[0].mRuleFieldVariant = 0;
    gSaveData[0].mRules |= 0x1c;
    gGameData.mRules = gSaveData[0].mRules;
    do {
        SetSlotEntryIndex(gSaveData, 0, i, 0xffff);
        i++;
    } while (i < 3);
    u8 n = 0;
    const u16(*tab)[6] = gStarterBakugan;
    SaveData *base = gSaveData;
    do {
        const u16 *rec = tab[n];
        int idx = GetBakuganEntryIndex(base, tab[n][0] & 0xff, rec[1] & 0xff, rec[2] & 0xff);
        SetSlotEntryIndex(base, 0, n, idx);
        SetBakuganPower(base, idx, rec[3]);
        SetInitialEntryFields(rec[1] & 0xff, rec[2] & 0xff);
        base->mSlots54Values[n] = rec[4];
        SetFlagBit((u8 *) gSaveData[0].mOwnedCardBits, rec[4]);
        base->mSlots6cValues[n] = rec[5];
        SetFlagBit((u8 *) gSaveData[0].mOwnedCardBits, rec[5]);
        n++;
    } while (n < 3);
}

// Also applies the volumes (ApplyVolumeOptions).
void ResetOptions(SaveData *d) {
    SaveData *p = gSaveData;
    p->mCommandItemXIndex = 1;
    p->mMicEnabled = 1;
    p->mVolume0Index = 5;
    p->mVolume1Index = 5;
    p->mVolume2Index = 5;
    p->mRuleMicEnabled = p->mMicEnabled;
    ApplyVolumeOptions(d);
}

void ApplyVolumeOptions(SaveData *d) {
    SoundManager::Get().mSeqVolume = gSeqVolumes[d->mVolume0Index];
    SoundManager::Get().mSeqArcVolume = gSeqArcVolumes[d->mVolume1Index];
    FrameTask::Get().mVolume0 = gFrameTaskVolumes0[d->mVolume0Index];
    FrameTask::Get().mVolume1 = gFrameTaskVolumes1[d->mVolume1Index];
    FrameTask::Get().mVolume2 = gFrameTaskVolumes2[d->mVolume2Index];
    SoundManager::Get().SetSeqVolume(0x7f);
    SoundManager::Get().SetSeqArcVolume(0x7f);
    FrameTask::Get().SetChannelVolume(0, 4);
    FrameTask::Get().SetChannelVolume(1, 4);
}

s32 GetSlotBakuganAttribute(SaveData *save, u32 set, u32 slot) {
    u16 *rec = (u16 *) ((u8 *) save + set * 0x14);
    return (u8) (rec[slot] % 6);
}

u8 GetSlotBakuganId(SaveData *save, u32 set, u32 slot) {
    u16 *rec = (u16 *) ((u8 *) save + set * 0x14);
    u32 v = rec[slot];
    if (v >= 0xf6) {
        return 0xff;
    }
    u16 q = v / 6;
    return q % 41;
}

void SetSlotBakugan(SaveData *save, u32 set, u32 slot, u32 entrySet, u32 bakuganId, u32 attribute) {
    u16 *rec = (u16 *) ((u8 *) save + set * 0x14);
    rec[slot] = GetBakuganEntryIndex(save, entrySet, *(u8 *) &bakuganId, *(u8 *) &attribute);
}

void SetSlotEntryIndex(SaveData *save, u32 set, u32 slot, int entryIndex) {
    u16 *rec = (u16 *) ((u8 *) save + set * 0x14);
    rec[slot] = entryIndex;
}

int GetBakuganEntryIndex(SaveData *save, u32 set, u32 bakuganId, u32 attribute) {
    if (set >= 1) {
        return 0;
    }
    if (bakuganId >= 0x29) {
        return 0;
    }
    if (attribute >= 6) {
        return 0;
    }
    return (u16) (attribute + (bakuganId * 6 + set * 0xf6));
}

void SetBakuganPower(SaveData *save, int entryIndex, u32 power) {
    if (power >= 10) {
        power = (u16) ((int) power / 10);
    }
    save->mBakuganPowerTens[entryIndex] = power;
}

u16 GetBakuganPower(SaveData *save, u32 set, u8 bakuganId, u8 attribute) {
    int idx = GetBakuganEntryIndex(save, set, bakuganId, attribute);
    return save->mBakuganPowerTens[idx] * 10;
}

void SetBakuganEntry(SaveData *save, const u16 *src, u32 bakuganId, u32 attribute) {
    int idx = GetBakuganEntryIndex(save, 0, bakuganId, attribute);
    save->mBakuganEntries[idx][0] = src[0];
    save->mBakuganEntries[idx][1] = src[1];
}

BakuganEntry *GetBakuganEntry(SaveData *save, u32 bakuganId, u32 attribute) {
    int idx = GetBakuganEntryIndex(save, 0, bakuganId, attribute);
    return (BakuganEntry *) &save->mBakuganEntries[idx];
}

BOOL IsTournamentFinal(SaveData *save) {
    BOOL found = FALSE;
    u8 pairs[6][2] = {{1, 2}, {3, 3}, {6, 2}, {7, 4}, {8, 3}, {9, 6}};
    u8 i = 0;
    u8 flag = gGameData.mScriptMode;
    do {
        if (flag && save->mStoryStage == pairs[i][0] && save->mStoryStep == pairs[i][1]) {
            found = TRUE;
        }
        i++;
    } while (i < 6);
    return found;
}

void RefreshRecvBlockIndicesAndLocalSlot(GameData *gameData) {
    MI_CpuFill8(gameData->mRecvBlockIndices, 0, 4);
    u8 i;
    u8 n = 0;
    i = 0;
    do {
        WirelessManager::Get();
        if (i == gWirelessLocalId) {
            gameData->mLocalSlot = n;
        }
        if (WirelessManager::Get().GetRecvBlock(i)) {
            gameData->mRecvBlockIndices[n++] = i;
        }
        i++;
    } while (i < 4);
}

void RefreshLocalSlot(GameData *d) {
    u8 n = 0;
    u8 i = 0;
    do {
        WirelessManager::Get();
        if (i == gWirelessLocalId) {
            d->mLocalSlot = n;
        }
        if (WirelessManager::Get().GetRecvBlock(i)) {
            n++;
        }
        i++;
    } while (i < 4);
}
