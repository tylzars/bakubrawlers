#pragma once

#include "global.h"
#include "types.h"

struct SaveRankData {
    /* 00 */ PAD(0x00, 0xba);
    /* ba */ u16 mRank;
    /* bc */ u16 mPrevRank;
    /* be */ PAD(0xbe, 0xd4);
    /* d4 */ u16 mConfrontWinCount;
    /* d6 */ PAD(0xd6, 0x180); // the real extent is unknown
    /* 180 */
};

extern SaveRankData gSaveRankData;
