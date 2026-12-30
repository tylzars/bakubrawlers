#include "Battle/BattleBase.hpp"
#include "Game/Random.hpp"
#include "Game/GameData.hpp"

extern const u8 gMode5Rows[10][4] = {{100, 23, 33, 10}, {100, 21, 30, 20}, {100, 19, 27, 30}, {100, 17, 24, 40},
                                     {100, 15, 21, 50}, {100, 13, 18, 60}, {100, 11, 15, 70}, {100, 10, 12, 80},
                                     {100, 10, 10, 90}, {100, 10, 8, 100}};
extern const u8 gMode3Rows[10][4] = {{60, 1, 40, 15}, {65, 1, 35, 15}, {70, 1, 35, 15}, {75, 1, 30, 15},
                                     {80, 1, 30, 15}, {85, 1, 25, 15}, {95, 1, 25, 15}, {95, 1, 20, 15},
                                     {95, 1, 15, 15}, {95, 1, 10, 15}};
extern const u8 gMode0Rows[10][4] = {{60, 1, 30, 30}, {65, 2, 30, 30}, {75, 2, 30, 20}, {80, 3, 30, 30},
                                     {85, 3, 30, 20}, {90, 4, 30, 25}, {95, 4, 30, 20}, {95, 4, 20, 20},
                                     {95, 4, 20, 15}, {95, 4, 20, 12}};
extern const u8 gMode4Rows[10][4] = {{90, 30, 75, 100}, {90, 25, 55, 100}, {90, 20, 50, 100}, {90, 15, 33, 100},
                                     {90, 10, 20, 100}, {90, 4, 7, 100},   {90, 2, 3, 50},    {90, 1, 1, 30},
                                     {90, 1, 1, 25},    {90, 1, 1, 20}};
extern const u8 gMode1Rows[10][4] = {{20, 30, 55, 45}, {20, 25, 60, 40}, {20, 20, 65, 35}, {20, 15, 70, 30},
                                     {20, 15, 75, 25}, {20, 15, 80, 20}, {20, 15, 85, 15}, {20, 10, 90, 10},
                                     {20, 10, 95, 5},  {20, 5, 100, 0}};
extern const u8 gMode2Rows[10][4] = {{10, 50, 20, 80}, {10, 45, 30, 70}, {10, 40, 40, 60}, {10, 35, 50, 50},
                                     {10, 30, 60, 40}, {10, 25, 70, 30}, {10, 20, 80, 20}, {10, 15, 90, 10},
                                     {10, 13, 95, 5},  {10, 11, 100, 0}};

// Per battle mode, its ten 4-byte rows (the ctor picks BattleSlot::mModeRow).
u8 *gModeRowTables[6] = {
    (u8 *) gMode0Rows, (u8 *) gMode1Rows, (u8 *) gMode2Rows, (u8 *) gMode3Rows, (u8 *) gMode4Rows, (u8 *) gMode5Rows,
};

#include "System/SoundManager.hpp"
#include "System/WirelessManager.hpp"
#include <nitro/math.h>

u8 GetCardInfo(u32 id, u32 kind);

int GetCounteredCardKind(int side, BattleEntry *entry) {
    int result = -1;
    u16 *ids = &entry->mCardId;
    int off = side * sizeof(BattleEntry);
    if (GetCardInfo(*(u16 *) ((u8 *) ids + off), 3) == 4) {
        switch (*(u16 *) ((u8 *) ids + off)) {
            case 0x88:
                result = 2;
                break;
            case 0x89:
                result = 0;
                break;
            case 0x8a:
                result = 1;
                break;
            case 0x8b:
                result = 3;
                break;
            case 0x8c:
            case 0x8d:
                result = 5;
                break;
        }
    }
    return result;
}

u32 BattleRand32(u32 max);

extern const u8 gIntervalRows[8][2] = {{50, 50}, {45, 45}, {40, 40}, {35, 35}, {30, 30}, {25, 25}, {20, 20}, {15, 15}};

extern const u8 gExtraRows[8][8] = {
    {12, 20, 5, 150, 10, 0, 0, 0}, {11, 20, 5, 150, 10, 0, 0, 0}, {10, 20, 4, 140, 10, 0, 0, 0},
    {9, 20, 4, 140, 10, 0, 0, 0},  {8, 20, 3, 130, 10, 0, 0, 0},  {7, 20, 3, 130, 20, 0, 0, 0},
    {6, 20, 2, 120, 20, 0, 0, 0},  {5, 20, 1, 110, 20, 0, 0, 0},
};

// Per-character slot settings. modeBases[mode] plus BattlePlayer::mCharacterLevel gives the ctor's mModeRow row (after
// its +1 / +2 cases, at most 9) and GetCharacterBattleLevel's result (at most 7), which BattleConfrontCard multiplies a
// power by.
struct SlotCharacterRecord {
    /* 00 */ u8 modeBases[6];
    /* 06 */ u8 bg01ExtraRowBase;
    /* 07 */ u8 bg04ExtraRowBase;
    /* 08 */ u8 intervalRowBase;
    /* 09 */ u8 cardDelayFrames;
    /* 0a */ u8 cardDelayRandomRange;
    /* 0b */ PAD(0x0b, 0x0c);
};

extern const SlotCharacterRecord gSlotCharacterRecords[17] = {
    {{4, 4, 4, 4, 4, 4}, 4, 4, 5, 110, 60}, {{1, 3, 3, 1, 2, 2}, 1, 1, 3, 150, 10},
    {{2, 1, 1, 2, 3, 4}, 2, 2, 3, 120, 30}, {{3, 4, 4, 3, 3, 4}, 3, 3, 4, 100, 40},
    {{3, 2, 2, 3, 4, 2}, 3, 3, 3, 120, 10}, {{0, 0, 0, 0, 0, 0}, 0, 0, 0, 0, 0},
    {{4, 4, 4, 4, 3, 3}, 4, 4, 5, 95, 30},  {{5, 5, 5, 5, 5, 5}, 5, 5, 5, 70, 20},
    {{3, 2, 2, 3, 2, 2}, 3, 3, 2, 120, 20}, {{3, 3, 3, 4, 4, 4}, 3, 4, 4, 100, 10},
    {{4, 3, 3, 3, 3, 3}, 4, 3, 4, 80, 10},  {{4, 2, 2, 4, 2, 4}, 4, 4, 3, 120, 50},
    {{4, 4, 4, 2, 2, 2}, 4, 2, 2, 100, 10}, {{1, 2, 2, 1, 0, 0}, 1, 1, 0, 150, 20},
    {{0, 0, 0, 0, 0, 0}, 0, 0, 0, 140, 20}, {{1, 3, 1, 1, 2, 2}, 1, 1, 1, 100, 10},
    {{2, 1, 1, 2, 3, 1}, 2, 2, 1, 120, 10},
};

BattleSlot::BattleSlot(BattleData *data, u8 index, u8 mode, u8 characterId, u8 side0Player, u8 side1Player,
                       BattleParam *param, u8 sidePlayerValue) {
    mMode = mode;
    mCharacterId = characterId;
    mStartTimer = 0;
    mSidePlayerValue = sidePlayerValue;
    mIntervalFrames = 0;
    mIntervalFrameCount = 0;
    mValue = 0;
    mValueFrames = 0;
    mRollFrames = 0;
    mRollFrameCount = 0;
    mExtraEnabled = 0;
    mExtraRunning = 0;
    mBothEntriesCpu = 0;
    mBelowHalfFrames = 0;
    mExtraTimer = 0;
    mIndex = index;
    mCardDelayTimer = 0;
    mSoundTimer = 0;
    mParam = param;
    mHelper = 0;
    mData = data;
    BattleEntry *entries = mData->mEntries;
    mModeRow = gModeRowTables[mode];
    int row = characterId;
    BattlePlayer *player = gGameData.mBattlePlayers->mPlayers[index];
    u8 base = player->mCharacterLevel;
    const u8 *rowp = gSlotCharacterRecords[row].modeBases;
    u32 a = rowp[mode];
    a = (u8) (a + base);
    u8 interval = gSlotCharacterRecords[row].intervalRowBase;
    u32 b = (u8) (interval + base);
    if (gGameData.mScriptMode) {
        if (gGameData.mHasPartners) {
            if (player->mPartner == 0 && player->mCharacterId != 13 && player->mCharacterId != 14) {
                a = (u8) (a + 1);
                b = (u8) (b + 1);
            }
        }
    } else if (base == 1) {
        a = (u8) (a + 1);
    } else if (base == 2) {
        a = (u8) (a + 2);
    }
    u8 *p = mModeRow;
    if (a >= 10) {
        a = 9;
    }
    if (b >= 8) {
        b = 7;
    }
    mModeRow = p + a * 4;
    mIntervalRow = (u8 *) gIntervalRows[b];
    if (mMode == BATTLE_MODE_CONFRONT_BG01 || mMode == BATTLE_MODE_CONFRONT_BG04) {
        u8 c;
        if (mMode == BATTLE_MODE_CONFRONT_BG01) {
            c = gSlotCharacterRecords[row].bg01ExtraRowBase;
        } else {
            c = gSlotCharacterRecords[row].bg04ExtraRowBase;
        }
        c += base;
        if (c >= 8) {
            c = 7;
        }
        mExtraRow = (u8 *) gExtraRows[c];
        mExtraEnabled = 1;
    }
    BattlePlayerList *list = gGameData.mBattlePlayers;
    u8 la = list->mPlayers[side0Player]->mWinCount;
    u8 lb = list->mPlayers[side1Player]->mWinCount;
    if (index == side0Player) {
        mRole = 2;
    } else if (index == side1Player) {
        mRole = 3;
    } else if (gGameData.mHasPartners) {
        if (side0Player == list->mPlayers[index]->mPartner) {
            mRole = 0;
        } else {
            mRole = 1;
        }
    } else if (la > lb) {
        mRole = 1;
    } else if (lb > la) {
        mRole = 0;
    } else {
        mRole = 4;
    }
    if (mRole != 2 && mRole != 3) {
        mIntervalFrameCount = mIntervalRow[0];
        mIntervalFrameCount += BattleRand32(mIntervalRow[1]);
        return;
    }
    switch (mMode) {
        case BATTLE_MODE_CONFRONT_BG02:
            if (mMode == BATTLE_MODE_CONFRONT_BG02) {
                mStartTimer = 50;
            }
        case BATTLE_MODE_CONFRONT_03:
            mIntervalFrameCount = mModeRow[0];
            mIntervalFrameCount += BattleRand32(mModeRow[1]);
            break;
        case BATTLE_MODE_CONFRONT_BG06:
            mRollFrameCount = mModeRow[1];
            mRollFrameCount += BattleRand32(mModeRow[2]);
            break;
    }
    u8 side = mRole - 2;
    mHelper = new BattleSideHelper(side, characterId, entries);
}

BattleSlot::~BattleSlot() {
    if (mHelper) {
        delete mHelper;
    }
}

BOOL BattleSlot::UpdateInterval() {
    BOOL ret = 0;
    switch (mMode) {
        case BATTLE_MODE_CONFRONT_BG02:
        case BATTLE_MODE_CONFRONT_03:
            mIntervalFrames++;
            if (mIntervalFrames < mIntervalFrameCount) {
                return ret;
            }
            mIntervalFrames = 0;
            mIntervalFrameCount = mModeRow[0];
            mIntervalFrameCount += BattleRand32(mModeRow[1]);
            ret = 1;
            break;
        case BATTLE_MODE_CONFRONT_BG01:
        case BATTLE_MODE_CONFRONT_BG04:
        case BATTLE_MODE_CONFRONT_BG05:
        case BATTLE_MODE_CONFRONT_BG06:
            ret = 1;
            break;
    }
    return ret;
}

int BattleSlot::ComputeValue(u8 pushPercent, u16 *side0Push, u16 *side1Push) {
    u32 ret = 0;
    if (mRole == 2 || mRole == 3) {
        mValueFrames++;
        if (mValueFrames >= mParam->mValueFrameCount) {
            mValueFrames = 0;
            switch (mMode) {
                case BATTLE_MODE_CONFRONT_BG01:
                case BATTLE_MODE_CONFRONT_BG04: {
                    u8 *p = mModeRow;
                    if (p[2] >= BattleRand32(100)) {
                        mValue = mValue - p[3];
                        if (mValue < 0) {
                            mValue = 0;
                        }
                    } else {
                        mValue = mValue + p[1];
                        if (mValue >= mModeRow[0]) {
                            mValue = mModeRow[0];
                        }
                    }
                    break;
                }
                case BATTLE_MODE_CONFRONT_BG05: {
                    if (mSoundTimer != 0) {
                        mSoundTimer--;
                    }
                    u8 *p = mModeRow;
                    if (p[2] >= BattleRand32(100)) {
                        mValue = mValue - p[3];
                        if (mValue < 0) {
                            mValue = 0;
                        }
                    } else {
                        mValue = mValue + p[1];
                        if (mValue >= mModeRow[0]) {
                            mValue = mModeRow[0];
                        }
                        if (mSoundTimer == 0) {
                            u8 i = 0;
                            s16 sum = 0;
                            if (mRole == 3) {
                                do {
                                    sum += side0Push[i];
                                    i++;
                                } while (i < gGameData.mPlayerCount);
                            } else {
                                do {
                                    sum += side1Push[i];
                                    i++;
                                } while (i < gGameData.mPlayerCount);
                            }
                            if (mValue - sum > 80) {
                                SoundManager::Get().StartSeqArc(0x6c);
                                SetSeqArcPitch(&SoundManager::Get(), 0x312);
                                mSoundTimer = 60;
                            }
                        }
                    }
                    break;
                }
                case BATTLE_MODE_CONFRONT_BG02:
                case BATTLE_MODE_CONFRONT_03:
                    mValue = mModeRow[2];
                    mValue += BattleRand32(mModeRow[3]);
                    if (mValue >= 50) {
                        SoundManager::Get().StartSeqArc(0x6c);
                        SetSeqArcPitch(&SoundManager::Get(), 0x312);
                        mSoundTimer = 60;
                    }
                    break;
                case BATTLE_MODE_CONFRONT_BG06:
                    mValue = 0;
                    mRollFrames++;
                    if (mRollFrames >= mRollFrameCount) {
                        mRollFrames = 0;
                        mRollFrameCount = mModeRow[1];
                        mRollFrameCount += BattleRand32(mModeRow[2]);
                        if (mModeRow[0] >= BattleRand32(100)) {
                            mValue = 100;
                            SoundManager::Get().StartSeqArc(0x6c);
                            SetSeqArcPitch(&SoundManager::Get(), 0x312);
                        } else {
                            mValue = 10;
                        }
                    } else if (mModeRow[3] >= BattleRand32(100)) {
                        mValue = 10;
                    }
                    break;
            }
            ret = mValue;
        }
    } else {
        mIntervalFrames++;
        if (mIntervalFrames >= mIntervalFrameCount) {
            mIntervalFrames = 0;
            mIntervalFrameCount = mIntervalRow[0];
            mIntervalFrameCount += BattleRand32(mIntervalRow[1]);
            ret = mSidePlayerValue;
        }
    }
    if (ret > 100) {
        ret = 100;
    }
    return ret;
}

u32 BattleSlot::UpdateExtraValue(u16 value, u8 pushPercent) {
    if (mExtraEnabled) {
        if (!mExtraRunning) {
            if (mRole == 3) {
                pushPercent = 100 - pushPercent;
            }
            if (mBothEntriesCpu) {
                pushPercent = 0;
            }
            if (pushPercent < 50) {
                mBelowHalfFrames++;
                if (mBelowHalfFrames >= mExtraRow[0]) {
                    mBelowHalfFrames = 0;
                    if (mExtraRow[1] >= BattleRand32(100)) {
                        mExtraRunning = 1;
                        mExtraTimer = mExtraRow[2];
                        if (!mBothEntriesCpu) {
                            SoundManager::Get().StartSeqArc(0x6c);
                            SetSeqArcPitch(&SoundManager::Get(), 0x312);
                        }
                    }
                }
            } else {
                mBelowHalfFrames = 0;
            }
        } else {
            value = value + mExtraRow[3];
            value = BattleRand32(mExtraRow[4]) + value;
            if (mExtraTimer != 0) {
                mExtraTimer--;
            } else {
                mExtraRunning = 0;
                mValue = mModeRow[0];
            }
        }
    }
    return value;
}

int BattleSlot::Update(u16 *side0Push, u16 *side1Push, u16 *cardTriggers, s8 (*sidePlayers)[2], u8 pushPercent,
                       u8 *cardBlockEndHandle) {
    int role = mRole;
    if (role == 4) {
        return -1;
    }
    BattleData *data = mData;
    int ret = -1;
    if (role == 2 || role == 3) {
        if (mCardDelayTimer) {
            mCardDelayTimer--;
            if (mCardDelayTimer == 0) {
                u8 other = (u8) (mRole - 2) ^ 1;
                WirelessManager::Get();
                if (!IsWirelessMode(&gWirelessStateView.mState)) {
                    SetBlocksOpponentCard(mData, other, 0);
                } else {
                    *cardBlockEndHandle = other + 1;
                }
            }
        } else if (mStartTimer) {
            mStartTimer--;
        } else {
            u8 side = role - 2;
            if (mHelper->RollForCard(side, pushPercent)) {
                cardTriggers[side] = 1;
                ret = 1;
            }
            if (cardTriggers[side] == 0) {
                if (UpdateInterval()) {
                    u16 v = ComputeValue(pushPercent, side0Push, side1Push);
                    u32 w = UpdateExtraValue(v, pushPercent);
                    if (mIndex == data->mEntries[0].mPlayer) {
                        side0Push[mIndex] = w;
                    } else {
                        side1Push[mIndex] = w;
                    }
                }
            }
        }
    } else {
        u16 v = ComputeValue(pushPercent, side0Push, side1Push);
        if (mRole == 0) {
            side0Push[mIndex] = v;
        } else {
            side1Push[mIndex] = v;
        }
    }
    if (mRole <= 1) {
        if (sidePlayers[mRole][0] == -1) {
            sidePlayers[mRole][0] = mIndex;
        } else {
            sidePlayers[mRole][1] = mIndex;
        }
    }
    return ret;
}

void BattleSlot::StartCardDelay(int sel) {
    if ((sel == 0 && mRole == 3) || (sel == 1 && mRole == 2)) {
        mCardDelayTimer = gSlotCharacterRecords[mCharacterId].cardDelayFrames;
        mCardDelayTimer += BattleRand32(gSlotCharacterRecords[mCharacterId].cardDelayRandomRange);
    }
}

u32 GetCharacterBattleLevel(int player, u8 mode, u8 characterId) {
    const u8 *rowp = gSlotCharacterRecords[characterId].modeBases;
    u32 v = (u8) (gGameData.mBattlePlayers->mPlayers[player]->mCharacterLevel + rowp[mode]);
    if (v >= 8) {
        v = 7;
    }
    return v;
}
