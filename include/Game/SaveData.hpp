#pragma once

#include "global.h"
#include "types.h"

struct BakuganEntry {
    /* 0 */ u16 mLevel : 4;
    /* 0 */ u16 mGauge : 12; // BattlePlayer copies the entry into BattleRecord::mHead, whose mGauge this is
    /* 2 */ u16 mShotSpeedAdjustIndex : 3;
    /* 2 */ u16 mShootCurveIndex : 3;
    /* 2 */ u16 mPushTableIndex : 3;
    /* 2 */ u16 mRestLimitIndex : 3;
    /* 2 */ u16 mStat1Level : 3;
    /* 2 */ u16 mUnk_15 : 1;
    /* 4 */
};

struct ParkSlot {
    /* 0 */ u8 mCategory;
    /* 1 */ u8 mGroup;
};

struct SaveData {
    /* 000 */ u16 mSlotEntryIndices[3];
    /* 006 */ u16 mSlots54Values[3]; // 54 / 6c: the BattlePlayer offsets of mSlots54 / mSlots6c it is copied to
    /* 00c */ u16 mSlots6cValues[3];
    /* 012 */ PAD(0x012, 0x014);
    /* 014 */ u16 mUnk_14_0 : 1;
    /* 014 */ u16 mFaceKind : 3;
    /* 014 */ u16 mFaceVariant : 3;
    /* 014 */ u16 mHairKind : 3;
    /* 014 */ u16 mHairVariant : 3;
    /* 014 */ u16 mCapHandle : 3;
    /* 016 */ u16 mUnk_16_0 : 12;
    /* 016 */ u16 mTopKind : 3;
    /* 016 */ u16 mUnk_16_15 : 1;
    /* 018 */ u16 mTopPalette : 3;
    /* 018 */ u16 mDownKind : 5;
    /* 018 */ u16 mDownPalette : 3;
    /* 018 */ u16 mShoesVariant : 3;
    /* 018 */ u16 mShoesKind : 2;
    /* 01a */ u16 mSkinPalette : 3;
    /* 01a */ u16 mUnk_1a_3 : 5;
    /* 01a */ u16 mAttribute : 8; // AttrSelScene's choice (sAttribToSaved[mAttrib]); 0..5
    /* 01c */ u32 mMoney;
    /* 020 */ u32 mBattleMoneyTotal;
    /* 024 */ u8 mStoreVisited;
    /* 025 */ u8 mRematchOpponentSet;
    /* 026 */ u8 mLanguage; // written by SaveWindow; nothing in this build reads it back
    union {
        /* 027 */ u8 mRules; // copied to and from gGameData.mRules; mRuleMicEnabled mirrors mMicEnabled
        struct {
            /* 027 */ u8 mRuleMicEnabled : 1;
            /* 027 */ u8 mUnk_27_1 : 1;
            /* 027 */ u8 mUnk_27_2 : 3;
            /* 027 */ u8 mRuleFieldVariant : 2;
            /* 027 */ u8 mUnk_27_7 : 1;
        };
    };
    /* 028 */ u16 mUnk_28_0 : 5;
    /* 028 */ u16 mCommandItemXIndex : 1;
    /* 028 */ u16 mMicEnabled : 1;
    /* 028 */ u16 mVolume0Index : 3; // also selects gSeqVolumes -> SoundManager::mSeqVolume
    /* 028 */ u16 mVolume1Index : 3; // also selects gSeqArcVolumes -> SoundManager::mSeqArcVolume
    /* 028 */ u16 mVolume2Index : 3;
    /* 02a */ u16 mName[12]; // player name, UTF-16
    /* 042 */ u8
        mStoryStage; // indexes gStoryStages (ScriptPlayer::ProcessStoryStep) and the unlock tables; 10 = past the last
    /* 043 */ u8 mStoryStep; // entry position inside gStoryStages[mStoryStage], reset with each mStoryStage step
    /* 044 */ u32 mPlayFrames; // play time in frames (60 per second)
    // Counters BattleResult raises (capped): its mWon is set when BattlePlayer::mWinCount of player
    // BattlePlayerList::mLocalPlayer (plus the partner's) reaches gGameData.mSlotsPerPlayer.
    /* 048 */ u16 mWinCount; // +1 when mWon is set
    /* 04a */ u16 mLossCount; // +1 when mWon is clear
    /* 04c */ PAD(0x04c, 0x04e);
    // Counted per shot of the local player in script mode; a shot that is handed back is not a successful one.
    /* 04e */ u16 mShotCount;
    /* 050 */ u16 mSuccessfulShotCount;
    /* 052 */ u16 mOwnUnitWinCount;
    /* 054 */ PAD(0x054, 0x05a);
    // Smallest / largest (mTurnCount - 1) / players + 1 (at most 99) of a battle with mWon set; 0 = none yet.
    /* 05a */ u8 mFewestRounds;
    /* 05b */ u8 mMostRounds;
    /* 05c */ u16 mUnitTakeWinCount;
    // [character id] +1 for each opponent that is not a partner, with mWon set; also read as gWinsAgainstCharacter
    /* 05e */ u16 mWinsAgainstCharacter[17];
    /* 080 */ u16 mBattleWinCount; // +1 with mWon set, no partners, fewer than 4 players
    /* 082 */ u16 mTeamBattleWinCount; // +1 with mWon set and partners (gGameData.mHasPartners)
    /* 084 */ u16 mBattleRoyaleWinCount; // +1 with mWon set, no partners, 4 players
    /* 086 */ PAD(0x086, 0x088);
    /* 088 */ u16 mBakuganEntries[0xf6][2]; // also reached as gBakuganEntries (gSaveData + 0x88)
    /* 460 */ u8 mBakuganPowerTens[0xf6];
    /* 556 */ u8 mOwnedCardBits[0x22];
    /* 578 */ volatile u8 mUnlockedFieldBits;
    /* 579 */ PAD(0x579, 0x580);
    /* 580 */ u8 mUnlockedCharacterLevel2Bits;
    /* 581 */ PAD(0x581, 0x586);
    // Flag arrays read and written as `(u8 *) gSaveData[0].mUnlockedBakuganBits` (UnlockStoreItems,
    // UnlockProgressEntry): the cast gives them their own pool word, hoisted after the loop's other tables, while still
    // aliasing gSaveData so the following mStoreItemsUnlocked load stays after the store. Some callers address the same
    // bytes through the gUnlockedBakuganBits and gUnlockedCardBits externs and match that way.
    /* 586 */ u8 mUnlockedBakuganBits[5];
    /* 58b */ u8 mUnlockedCardBits[0x21];
    /* 5ac */ u8 mUnlockedTipBits0;
    /* 5ad */ u8 mUnlockedTipBits1;
    /* 5ae */ PAD(0x5ae, 0x5b6);
    /* 5b6 */ u8 mUnlockedEmblemBits0;
    /* 5b7 */ u8 mUnlockedEmblemBits1;
    // 1..5 by the ranking's mRank, 6 for rank 1 after the credits, 8 with all ten emblems
    /* 5b8 */ u8 mRankLevel;
    /* 5b9 */ u8 mStoreItemsUnlocked : 1;
    /* 5b9 */ u8 mParkSlotHasProgressEntry : 1;
    /* 5b9 */ u8 mUnk_5b9_2 : 6;
    /* 5ba */ PAD(0x5ba, 0x5be); // SaveRankData::mRank / mPrevRank (gSaveRankData = gSaveData + 0x500)
    /* 5be */ u8 mTutorialBits;
    union {
        /* 5bf */ u8 mClearFlags;
        struct {
            /* 5bf */ u8 mCreditsDone : 1;
            /* 5bf */ u8 mRematchClearBits : 7;
        };
    };
    /* 5c0 */ PAD(0x5c0, 0x5c1);
    /* 5c1 */ u8 mParkSlotCount;
    /* 5c2 */ ParkSlot mParkSlots[8];
    /* 5d2 */ u8 mSpecialNameCode0Used;
    /* 5d3 */ PAD(0x5d3, 0xff4);
};

// Declared as an array: code that stores through it only matches when indexed (`gSaveData[0]`).
extern SaveData gSaveData[1];

// Bit-flag arrays inside gSaveData (at +0x578, +0x57d, +0x580) that code addresses directly.
extern u8 gUnlockedFieldBits[]; // SaveData::mUnlockedFieldBits onward; bit = field id (UnlockFields, FieldSelectScene,
                                // ParkScene)
extern u8 gUnlockedCharacterLevel1Bits[];
extern u8 gUnlockedCharacterLevel2Bits[];
extern u8 gFieldNotNewBits[];
extern u8 gUnlockedCharacterLevel0Bits[];
extern u8 gCharacterNotNewBits[];
extern u8 gTutorialBits[];
extern u8 gCharacterLook[]; // gSaveData + 0x14, read as a CharacterLook (the same bits as the fields above)

// Records reached through gSaveData by the helpers below.
struct BakuganEntryView {
    /* 0 */ u16 mLevel : 4;
    /* 0 */ u16 mGauge : 12;
    /* 2 */ u16 mPad;
    /* 4 */
};

extern BakuganEntryView gBakuganEntries[];
extern u8 gBakuganPowerTens[];
extern u8 gUnlockedShootBits[];

// attribute + id * 6 + set * 0xf6 (id, attribute); 0, entry 0, for set >= 1, id >= 0x29 or attribute >= 6
int GetBakuganEntryIndex(SaveData *save, u32 set, u32 bakuganId, u32 attribute);
u16 GetBakuganPower(SaveData *save, u32 set, u8 bakuganId, u8 attribute);
void SetSlotEntryIndex(SaveData *save, u32 set, u32 slot, int entryIndex); // sets the slot entry index; 0xffff = empty
void SetBakuganPower(SaveData *save, int entryIndex, u32 power);
BakuganEntry *GetBakuganEntry(SaveData *save, u32 bakuganId, u32 attribute);

static inline BOOL TestFlagBit(const u8 *flags, int index) {
    return flags[(u32) index >> 3] & (1 << (index % 8));
}

static inline void SetFlagBit(u8 *flags, int index) {
    flags[(u32) index >> 3] |= 1 << (index % 8);
}
