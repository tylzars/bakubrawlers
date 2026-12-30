#pragma once

struct VideoCodeTable {
    /* 0000 */ unsigned short mCodes[0x1000];
    /* 2000 */ unsigned char mValue5Add[2][0x40];
    /* 2080 */ unsigned char mValue6Add[2][0x40];
    /* 2100 */
};

extern "C" const VideoCodeTable gMobiclipAltCodeTable;
extern "C" const VideoCodeTable gMobiclipCodeTable;
