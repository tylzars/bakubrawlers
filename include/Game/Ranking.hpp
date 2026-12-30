#pragma once

#include "global.h"
#include "types.h"

// One character's place, returned by FindEntry and GetEntry.
struct RankingEntry {
    /* 0 */ u8 mCharacterId;
    /* 1 */ u8 mUnk_01;
    /* 2 */ u16 mRank;
    /* 4 */ u32 mScore;
    /* 8 */
};

// 0x98 bytes.
class Ranking {
public:
    /* 00 (vtable) */
    /* 04 */ RankingEntry mEntries[13];
    /* 6c */ RankingEntry mExtraEntries[4];
    /* 8c */ u8 mPlayerCharacterId; // always 0x15 (set by the ctor only)
    /* 8d */ u8 mUnk_8d;
    /* 8e */ u16 mPlayerRank;
    /* 90 */ u32 mPlayerScore;
    /* 94 */ u8 mTableIndex;
    /* 95 */ PAD(0x95, 0x98);
    /* 98 */

    Ranking();
    virtual ~Ranking();
    RankingEntry *FindEntry(u32 characterId);
    RankingEntry *GetEntry(u32 index);
    void Build();
    u32 ComputeScore(u8 index);
    u16 GetRankForScore(u32 score);
};
