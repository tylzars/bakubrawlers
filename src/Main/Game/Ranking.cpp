#include "Game/Ranking.hpp"

#include "Game/SaveData.hpp"

#include <nitro/fx.h>

extern const u8 gRankingCharacterIds[][13];
extern const u8 sExtraCharacterIds[4];
extern const u32 sExtraScoreOffsets[4];
extern u16 gRankingScorePercents[2][12]; // percent of the base taken off the score
extern u16 gRankingSineScales[2][12];
extern u16 gRankingSineOffsets[2][12];
extern u32 gRankingScoreOffsets[2][12];
extern u32 gRankingSineAmplitudes[2][12];

const u8 sExtraCharacterIds[4] = {0xd, 0xe, 0xf, 0x10};
const u32 sExtraScoreOffsets[4] = {0x7d0, 0x1f4, 0x55f0, 0x4e20};
const u8 gRankingCharacterIds[2][13] = {{6, 3, 0, 9, 0xa, 1, 2, 4, 0xb, 0xc, 8, 0x15, 0x15},
                                        {7, 6, 3, 0, 9, 0xa, 1, 2, 4, 0xb, 0xc, 8, 0x15}};
u16 gRankingScorePercents[2][12] = {{0x17, 0x19, 0x19, 0x19, 0x19, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e},
                                    {0x17, 0x17, 0x19, 0x19, 0x19, 0x19, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e, 0x1e}};
u16 gRankingSineScales[2][12] = {{0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64},
                                 {0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64}};
u16 gRankingSineOffsets[2][12] = {{0, 0xa, 0x14, 0x1e, 0x28, 0x32, 0x3c, 0x46, 0x50, 0x5a, 0x64, 0x6e},
                                  {0xa, 0, 0xa, 0x14, 0x1e, 0x28, 0x32, 0x3c, 0x46, 0x50, 0x5a, 0x64}};
u32 gRankingScoreOffsets[2][12] = {
    {0x1a5e0, 0x17318, 0x16b48, 0x16378, 0x14c08, 0x130b0, 0x11170, 0x101d0, 0xea60, 0xe290, 0xd6d8, 0xcb20},
    {0x1f400, 0x1a5e0, 0x17318, 0x16b48, 0x16378, 0x14c08, 0x130b0, 0x11170, 0x101d0, 0xea60, 0xe290, 0xd6d8}};
u32 gRankingSineAmplitudes[2][12] = {
    {0x3e8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8},
    {0x3e8, 0x3e8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8, 0xbb8}};

Ranking::Ranking() {
    mPlayerCharacterId = 0x15;
    mPlayerRank = 0x3e7;
    mPlayerScore = gSaveData[0].mBattleMoneyTotal;
    mTableIndex = 0;
    u32 flag = 0;
    u8 mode = gSaveData[0].mStoryStage;
    if (mode == 6) {
        if (gSaveData[0].mStoryStep > 2) {
            flag = 1;
        }
    }
    if (((mode > 6) | flag | gSaveData[0].mCreditsDone) != 0) {
        mTableIndex = 1;
    }
    Build();
}

Ranking::~Ranking() {}

// Searches mEntries then mExtraEntries by character id. When neither matches it returns &mExtraEntries[4], the player
// group at 0x8c, never NULL.
RankingEntry *Ranking::FindEntry(u32 characterId) {
    u8 i = 0;
    do {
        if (characterId == mEntries[i].mCharacterId) {
            break;
        }
        i++;
    } while (i < 13);
    if (i >= 13) {
        i = 0;
        do {
            if (characterId == mExtraEntries[i].mCharacterId) {
                break;
            }
            i++;
        } while (i < 4);
        return &mExtraEntries[i];
    }
    return &mEntries[i];
}

RankingEntry *Ranking::GetEntry(u32 index) {
    return &mEntries[index];
}

// Does not reset mPlayerRank to 0x3e7, so a second call (ParkMenu.cpp, after the constructor's own call) starts from
// the first call's value.
void Ranking::Build() {
    s8 i;
    s8 k;
    s8 j;
    for (i = 0; i < 13; i++) {
        u8 id = gRankingCharacterIds[mTableIndex][i];
        mEntries[i].mCharacterId = id;
        if (id == 0x15) {
            mEntries[i].mScore = 0;
        } else {
            mEntries[i].mScore = ComputeScore((u8) i);
        }
    }
    for (i = 1; i < 13; i++) {
        j = i;
        k = i - 1;
        do {
            u32 scoreA = mEntries[k].mScore;
            u32 scoreB = mEntries[j].mScore;
            if (scoreB > scoreA) {
                mEntries[k].mScore = scoreB;
                mEntries[j].mScore = scoreA;
                u8 idA = mEntries[k].mCharacterId;
                u8 idB = mEntries[j].mCharacterId;
                mEntries[k].mCharacterId = idB;
                mEntries[j].mCharacterId = idA;
                j = k;
            }
            k--;
        } while (k >= 0);
    }
    u8 rank = 1;
    mEntries[0].mRank = 1;
    for (i = 1; i < 13; i++) {
        if (mEntries[i].mScore < mEntries[i - 1].mScore) {
            rank = i + 1;
        }
        mEntries[i].mRank = rank;
    }
    for (i = 0; (u32) i < 10; i++) {
        if (mPlayerScore >= mEntries[i].mScore) {
            s8 j = 12;
            do {
                mEntries[j].mRank = mEntries[j - 1].mRank;
                if (mPlayerScore > mEntries[j - 1].mScore) {
                    mEntries[j].mRank++;
                }
                mEntries[j].mCharacterId = mEntries[j - 1].mCharacterId;
                mEntries[j].mScore = mEntries[j - 1].mScore;
                j--;
            } while (i < j);
            mEntries[i].mScore = mPlayerScore;
            mEntries[i].mCharacterId = mPlayerCharacterId;
            mPlayerRank = mEntries[i].mRank;
            break;
        }
    }
    if (mPlayerRank > 10) {
        if (mPlayerScore > 0x30bb0) {
            mPlayerRank = 11;
        } else {
            mPlayerRank = GetRankForScore(mPlayerScore);
        }
    }
    u32 base;
    u32 score = mPlayerScore;
    if (score <= 100000) {
        base = score * 10 / 100;
    } else {
        base = 10000;
        if (score > 1000000) {
            base += 9000;
        } else {
            base += (score - 100000) / 100;
        }
    }
    for (i = 0; i < 4; i++) {
        mExtraEntries[i].mCharacterId = sExtraCharacterIds[i];
        mExtraEntries[i].mScore = base + sExtraScoreOffsets[i];
        mExtraEntries[i].mScore /= 10;
        mExtraEntries[i].mScore *= 10;
        mExtraEntries[i].mRank = GetRankForScore(mExtraEntries[i].mScore);
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (i != j && mExtraEntries[i].mRank == mExtraEntries[j].mRank) {
                if (mExtraEntries[i].mScore > mExtraEntries[j].mScore) {
                    mExtraEntries[i].mRank--;
                } else {
                    mExtraEntries[j].mRank--;
                }
            }
        }
    }
    if (mPlayerRank > 10) {
        for (k = 12; k > 10; k--) {
            if (mEntries[k - 1].mScore != 0) {
                if (mEntries[k - 1].mScore <= mPlayerScore) {
                    mPlayerRank = mEntries[k - 1].mRank;
                    mEntries[k].mCharacterId = mEntries[k - 1].mCharacterId;
                    mEntries[k].mUnk_01 = mEntries[k - 1].mUnk_01;
                    mEntries[k].mRank = mEntries[k - 1].mRank;
                    mEntries[k].mScore = mEntries[k - 1].mScore;
                    if (mEntries[k].mScore < mPlayerScore) {
                        mEntries[k].mRank++;
                    }
                    mEntries[k - 1].mCharacterId = mPlayerCharacterId;
                    mEntries[k - 1].mUnk_01 = mUnk_8d;
                    mEntries[k - 1].mRank = mPlayerRank;
                    mEntries[k - 1].mScore = mPlayerScore;
                } else {
                    u16 prevRank = mEntries[k - 1].mRank;
                    if (prevRank >= mPlayerRank) {
                        mPlayerRank = prevRank + 1;
                    }
                    break;
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (mPlayerRank == mExtraEntries[i].mRank) {
            if (mExtraEntries[i].mScore > mPlayerScore) {
                mExtraEntries[i].mRank--;
            } else {
                mExtraEntries[i].mRank++;
            }
        }
    }
}

u32 Ranking::ComputeScore(u8 index) {
    u32 base = mPlayerScore / 2000 * 2000;
    u8 mode = mTableIndex;
    s32 x = (base + gRankingSineOffsets[mode][index]) * gRankingSineScales[mode][index];
    double angle = (double) x - (double) (u32) ((double) x / 6.283185308) * 6.283185308;
    s32 step = (u32) (angle * 10430.378349108529);
    s32 sinv = FX_SinCosTable_[(step >> 4) * 2];
    u32 adj;
    if (sinv >= 0) {
        adj = (sinv * (gRankingSineAmplitudes[mode][index] / 100) >> 12) * 100;
    } else {
        adj = -((-sinv * (gRankingSineAmplitudes[mode][index] / 100)) >> 12) * 100;
    }
    u32 sub = base * gRankingScorePercents[mode][index];
    return (base + gRankingScoreOffsets[mode][index] + adj - sub / 100) / 10 * 10;
}

// (0x30bb0 - score) is unsigned, so a score above 0x30bb0 wraps; Build guards the mPlayerScore call but not the
// mExtraEntries call.
u16 Ranking::GetRankForScore(u32 score) {
    u32 t = (0x30bb0 - score) / 1000;
    u32 cube = t * t * t;
    u16 rank = cube / 7968 + 11;
    if (rank <= 10) {
        rank = 11;
    }
    if (rank > 999) {
        rank = 999;
    }
    return rank;
}
