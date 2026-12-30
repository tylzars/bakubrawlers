#include "Game/SaveData.hpp"
#include "Game/GameData.hpp"
#include "Game/Random.hpp"
#include "Game/MainFunctions.hpp"
#include <nitro/mi.h>

// One record of the park character table (12 bytes).
struct ParkEntry {
    /* 00 */ s32 mType;
    /* 04 */ u8 mPlayerAnimIndex;
    /* 05 */ u8 mCharacterAnimIndex;
    /* 06 */ u8 mProgressEntryIndex; // 0xff = none; same byte as ParkScene.cpp's copy and ParkMenu's +0x12
    /* 07 */ u8 mMinCategory;
    /* 08 */ u8 mFieldId;
    /* 09 */ u8 mFieldVariant;
    // team battle and battle royale: character ids of players 2 and 3 (low, high byte); tutorial: selects the tutorial
    /* 0a */ u16 mTypeData;
};

struct ParkGroup {
    /* 00 */ u16 mId;
    /* 02 */ u8 mDefault;
    /* 03 */ u8 mCount;
    /* 04 */ ParkEntry *mEntries;
};

struct ParkCategory {
    /* 00 */ u8 mCount;
    /* 04 */ ParkGroup *mGroups;
};

extern const ParkEntry sParkEntriesCharacter11[3];
extern const ParkEntry sParkEntriesCharacter8[4];
extern const ParkEntry sParkEntriesCharacter12[5];
extern const ParkEntry sParkEntriesCharacter15[5];
extern const ParkEntry sParkEntriesCharacter7[6];
extern const ParkEntry sParkEntriesCharacter9[6];
extern const ParkEntry sParkEntriesCharacter10[6];
extern const ParkEntry sParkEntriesCharacter13[6];
extern const ParkEntry sParkEntriesCharacter14[6];
extern const ParkEntry sParkEntriesCharacter6[7];
extern const ParkEntry sParkEntriesCharacter16[8];
extern const ParkEntry sParkEntriesCharacter2[9];
extern const ParkEntry sParkEntriesCharacter3[10];
extern const ParkEntry sParkEntriesCharacter4[10];
extern const ParkEntry sParkEntriesCharacter1[11];
extern const ParkEntry sParkEntriesCharacter0[12];
extern const ParkGroup sParkGroupsCategory4[3];
extern const ParkGroup sParkGroupsCategory3[3];
extern const ParkGroup sParkGroupsCategory5[3];
extern const ParkGroup sParkGroupsCategory0[3];
extern const ParkGroup sParkGroupsCategory1[3];
extern const ParkGroup sParkGroupsCategory9[4];
extern const ParkGroup sParkGroupsCategory2[4];
extern const ParkGroup sParkGroupsCategory8[4];
extern const ParkGroup sParkGroupsCategory6[6];
extern const ParkGroup sParkGroupsCategory7[6];
extern const ParkGroup sParkGroupsCategory11[6];
extern const ParkGroup sParkGroupsCategory10[6];
extern const ParkGroup sParkGroupsCategory12[7];
extern const ParkGroup sParkGroupsCategory13[7];
extern const ParkGroup sParkGroupsCategory16[8];
extern const ParkGroup sParkGroupsCategory17[8];
extern const ParkGroup sParkGroupsCategory24[8];
extern const ParkGroup sParkGroupsCategory18[8];
extern const ParkGroup sParkGroupsCategory19[8];
extern const ParkGroup sParkGroupsCategory25[8];
extern const ParkGroup sParkGroupsCategory26[8];
extern const ParkGroup sParkGroupsCategory20[8];
extern const ParkGroup sParkGroupsCategory21[8];
extern const ParkGroup sParkGroupsCategory22[8];
extern const ParkGroup sParkGroupsCategory27[8];
extern const ParkGroup sParkGroupsCategory14[8];
extern const ParkGroup sParkGroupsCategory15[8];
extern const ParkGroup sParkGroupsCategory23[8];

extern const ParkEntry sParkEntriesCharacter11[3] = {
    {0, 0, 0, 0xff, 0, 5, 2, 0},
    {1, 0, 0, 0xff, 0, 5, 2, 0x201},
    {2, 0, 0, 0xff, 0, 4, 2, 0x908},
};
extern const ParkGroup sParkGroupsCategory10[6] = {
    {9, 4, 6, (ParkEntry *) sParkEntriesCharacter9},   {14, 1, 6, (ParkEntry *) sParkEntriesCharacter14},
    {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13}, {8, 2, 4, (ParkEntry *) sParkEntriesCharacter8},
    {15, 0, 5, (ParkEntry *) sParkEntriesCharacter15}, {12, 2, 5, (ParkEntry *) sParkEntriesCharacter12},
};
extern const ParkEntry sParkEntriesCharacter15[5] = {
    {0, 0, 0, 0xff, 0, 4, 0, 0},     {1, 0, 0, 0xff, 0, 2, 0, 0xe0d}, {2, 0, 0, 0xff, 0, 5, 0, 0xe02},
    {2, 0, 0, 0xff, 0, 2, 1, 0xa01}, {3, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter12[5] = {
    {0, 0, 0, 0xff, 0, 6, 1, 0},      {1, 0, 0, 0xff, 0, 3, 1, 0x1003}, {2, 0, 0, 0xff, 0, 1, 1, 0xf0e},
    {1, 0, 0, 4, 0x11, 3, 0, 0x100f}, {3, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter14[6] = {
    {0, 0, 0, 0xff, 0, 0, 0, 0},     {1, 0, 0, 0xff, 0, 0, 1, 0x80c}, {2, 0, 0, 0xff, 0, 4, 1, 0xb09},
    {1, 0, 0, 0xff, 0, 4, 1, 0x607}, {0, 0, 0, 2, 0x11, 4, 1, 0},     {3, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter7[6] = {
    {0, 0, 0, 0xff, 0, 3, 2, 0},        {1, 0, 0, 0xff, 0, 6, 2, 6},    {2, 0, 0, 0xff, 0, 1, 2, 0xa00},
    {2, 0, 0, 0x18, 0x1b, 6, 2, 0x306}, {0, 0, 0, 0x19, 0x1b, 6, 2, 0}, {3, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter9[6] = {
    {0, 0, 0, 0xff, 0, 3, 1, 0},     {1, 0, 0, 0xff, 0, 2, 1, 0x300}, {2, 0, 0, 0xff, 0, 1, 2, 0x204},
    {2, 0, 0, 0xff, 0, 1, 2, 0x107}, {3, 0, 0, 0xff, 0, 0, 0, 0},     {4, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter10[6] = {
    {0, 0, 0, 0xff, 0, 5, 2, 0}, {1, 0, 0, 0xff, 0, 1, 2, 0xf09}, {2, 0, 0, 0xff, 0, 3, 2, 0xe0d},
    {3, 0, 0, 0xff, 0, 0, 0, 0}, {4, 0, 0, 0xff, 0, 0, 0, 0},     {5, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter13[6] = {
    {0, 0, 0, 0xff, 0, 0, 0, 0},     {1, 0, 0, 0xff, 0, 4, 0, 0x100f}, {2, 0, 0, 0xff, 0, 3, 0, 0x1008},
    {1, 0, 0, 0xff, 0, 4, 2, 0x600}, {2, 0, 0, 0, 0x11, 4, 0, 0x100e}, {3, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter6[7] = {
    {0, 0, 0, 0xff, 0, 5, 2, 0},     {1, 0, 0, 0xff, 0, 6, 2, 0x20a}, {2, 0, 0, 0xff, 0, 6, 2, 0x700},
    {1, 0, 0, 0xff, 0, 6, 2, 0x300}, {0, 0, 0, 0xf, 0x1b, 6, 2, 0},   {2, 0, 0, 0x15, 0x1b, 6, 2, 0xd0b},
    {3, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter16[8] = {
    {0, 0, 0, 0xff, 0, 1, 0, 0},     {1, 0, 0, 0xff, 0, 4, 0, 0xe0f}, {2, 0, 0, 0xff, 0, 2, 0, 0xc02},
    {1, 0, 0, 0xff, 0, 4, 1, 0x80c}, {2, 0, 0, 0xff, 0, 1, 1, 0xd09}, {3, 0, 0, 0xff, 0, 0, 0, 0},
    {4, 0, 0, 0xff, 0, 0, 0, 0},     {0, 0, 0, 5, 0x11, 2, 1, 0},
};
extern const ParkEntry sParkEntriesCharacter2[9] = {
    {0, 0, 0, 0xff, 0, 3, 2, 0},         {1, 0, 0, 0xff, 0, 2, 1, 0x80b}, {2, 0, 0, 0xff, 0, 4, 0, 0xc0e},
    {1, 0, 0, 1, 0x11, 1, 0, 0xd0a},     {1, 0, 0, 7, 0x15, 1, 1, 0xa09}, {0, 0, 0, 0xc, 0x1b, 2, 2, 0},
    {2, 0, 0, 0x13, 0x1b, 2, 2, 0x1009}, {3, 0, 0, 0xff, 0, 0, 0, 0},     {4, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter3[10] = {
    {0, 0, 0, 0xff, 0, 2, 0, 0},     {1, 0, 0, 0xff, 0, 3, 0, 0x108},    {2, 0, 0, 0xff, 0, 5, 0, 0x204},
    {1, 0, 0, 0xff, 0, 3, 0, 0x407}, {2, 0, 0, 0xff, 0, 1, 0, 0xf06},    {1, 0, 0, 0xa, 0x15, 4, 0, 0x80c},
    {0, 0, 0, 0x10, 0x1b, 3, 2, 0},  {2, 0, 0, 0x16, 0x1b, 3, 2, 0x80c}, {3, 0, 0, 0xff, 0, 0, 0, 0},
    {4, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter4[10] = {
    {0, 0, 0, 0xff, 0, 1, 0, 0},        {1, 0, 0, 0xff, 0, 4, 0, 0x908}, {2, 0, 0, 0xff, 0, 6, 0, 0x103},
    {1, 0, 0, 0xff, 0, 2, 0, 0xa0d},    {1, 0, 0, 8, 0x15, 3, 0, 0xc08}, {0, 0, 0, 0xd, 0x1b, 4, 2, 0},
    {2, 0, 0, 0x14, 0x1b, 4, 2, 0xc08}, {3, 0, 0, 0xff, 0, 0, 0, 0},     {4, 0, 0, 0xff, 0, 0, 0, 0},
    {5, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter1[11] = {
    {0, 0, 0, 0xff, 0, 1, 1, 0},     {1, 0, 0, 0xff, 0, 5, 1, 0xb03},    {2, 0, 0, 0xff, 0, 2, 1, 0xc0b},
    {1, 0, 0, 0xff, 0, 4, 1, 0x40a}, {2, 0, 0, 3, 0x11, 5, 0, 0xf10},    {1, 0, 0, 9, 0x15, 6, 1, 0xd0b},
    {0, 0, 0, 0xe, 0x1b, 5, 2, 0},   {2, 0, 0, 0x12, 0x1b, 5, 2, 0x60b}, {3, 0, 0, 0xff, 0, 0, 0, 0},
    {4, 0, 0, 0xff, 0, 0, 0, 0},     {5, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkEntry sParkEntriesCharacter0[12] = {
    {0, 0, 0, 0xff, 0, 5, 2, 0},        {1, 0, 0, 0xff, 0, 1, 2, 0x20c},    {2, 0, 0, 0xff, 0, 2, 2, 0x302},
    {1, 0, 0, 0xff, 0, 6, 2, 0x607},    {1, 0, 0, 6, 0x15, 2, 2, 0x90a},    {0, 0, 0, 0xb, 0x1b, 1, 2, 0},
    {2, 0, 0, 0x11, 0x1b, 1, 2, 0x90a}, {1, 0, 0, 0x17, 0x1b, 0, 2, 0x607}, {3, 0, 0, 0xff, 0, 0, 0, 0},
    {4, 0, 0, 0xff, 0, 0, 0, 0},        {6, 0, 0, 0xff, 0, 0, 0, 0},        {6, 0, 0, 0xff, 0, 0, 1, 0},
};
extern const ParkGroup sParkGroupsCategory5[3] = {
    {8, 3, 4, (ParkEntry *) sParkEntriesCharacter8},
    {13, 1, 6, (ParkEntry *) sParkEntriesCharacter13},
    {16, 0, 8, (ParkEntry *) sParkEntriesCharacter16},
};
extern const ParkGroup sParkGroupsCategory1[3] = {
    {0, 10, 12, (ParkEntry *) sParkEntriesCharacter0},
    {1, 8, 11, (ParkEntry *) sParkEntriesCharacter1},
    {14, 0, 6, (ParkEntry *) sParkEntriesCharacter14},
};
extern const ParkGroup sParkGroupsCategory4[3] = {
    {16, 5, 8, (ParkEntry *) sParkEntriesCharacter16},
    {14, 0, 6, (ParkEntry *) sParkEntriesCharacter14},
    {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
};
extern const ParkGroup sParkGroupsCategory0[3] = {
    {0, 10, 12, (ParkEntry *) sParkEntriesCharacter0},
    {13, 5, 6, (ParkEntry *) sParkEntriesCharacter13},
    {14, 0, 6, (ParkEntry *) sParkEntriesCharacter14},
};
extern const ParkGroup sParkGroupsCategory3[3] = {
    {16, 5, 8, (ParkEntry *) sParkEntriesCharacter16},
    {14, 0, 6, (ParkEntry *) sParkEntriesCharacter14},
    {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
};
extern const ParkGroup sParkGroupsCategory8[4] = {
    {14, 5, 6, (ParkEntry *) sParkEntriesCharacter14},
    {15, 0, 5, (ParkEntry *) sParkEntriesCharacter15},
    {16, 3, 8, (ParkEntry *) sParkEntriesCharacter16},
    {12, 0, 5, (ParkEntry *) sParkEntriesCharacter12},
};
extern const ParkGroup sParkGroupsCategory9[4] = {
    {14, 5, 6, (ParkEntry *) sParkEntriesCharacter14},
    {15, 0, 5, (ParkEntry *) sParkEntriesCharacter15},
    {16, 3, 8, (ParkEntry *) sParkEntriesCharacter16},
    {12, 0, 5, (ParkEntry *) sParkEntriesCharacter12},
};
extern const ParkGroup sParkGroupsCategory2[4] = {
    {0, 10, 12, (ParkEntry *) sParkEntriesCharacter0},
    {2, 7, 9, (ParkEntry *) sParkEntriesCharacter2},
    {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
    {14, 0, 6, (ParkEntry *) sParkEntriesCharacter14},
};
extern const ParkGroup sParkGroupsCategory6[6] = {
    {10, 3, 6, (ParkEntry *) sParkEntriesCharacter10}, {14, 0, 6, (ParkEntry *) sParkEntriesCharacter14},
    {15, 1, 5, (ParkEntry *) sParkEntriesCharacter15}, {12, 0, 5, (ParkEntry *) sParkEntriesCharacter12},
    {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13}, {16, 0, 8, (ParkEntry *) sParkEntriesCharacter16},
};
extern const ParkEntry sParkEntriesCharacter8[4] = {
    {0, 0, 0, 0xff, 0, 6, 0, 0},
    {1, 0, 0, 0xff, 0, 4, 1, 0xc0b},
    {2, 0, 0, 0xff, 0, 5, 1, 0x100d},
    {3, 0, 0, 0xff, 0, 0, 0, 0},
};
extern const ParkGroup sParkGroupsCategory7[6] = {
    {1, 9, 11, (ParkEntry *) sParkEntriesCharacter1},  {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
    {16, 1, 8, (ParkEntry *) sParkEntriesCharacter16}, {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},
    {11, 0, 3, (ParkEntry *) sParkEntriesCharacter11}, {14, 1, 6, (ParkEntry *) sParkEntriesCharacter14},
};
extern const ParkGroup sParkGroupsCategory11[6] = {
    {4, 7, 10, (ParkEntry *) sParkEntriesCharacter4},  {16, 0, 8, (ParkEntry *) sParkEntriesCharacter16},
    {12, 0, 5, (ParkEntry *) sParkEntriesCharacter12}, {10, 1, 6, (ParkEntry *) sParkEntriesCharacter10},
    {13, 2, 6, (ParkEntry *) sParkEntriesCharacter13}, {15, 0, 5, (ParkEntry *) sParkEntriesCharacter15},
};
extern const ParkGroup sParkGroupsCategory12[7] = {
    {16, 6, 8, (ParkEntry *) sParkEntriesCharacter16}, {1, 0, 11, (ParkEntry *) sParkEntriesCharacter1},
    {2, 1, 9, (ParkEntry *) sParkEntriesCharacter2},   {9, 0, 6, (ParkEntry *) sParkEntriesCharacter9},
    {14, 2, 6, (ParkEntry *) sParkEntriesCharacter14}, {11, 1, 3, (ParkEntry *) sParkEntriesCharacter11},
    {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},
};
extern const ParkGroup sParkGroupsCategory13[7] = {
    {15, 4, 5, (ParkEntry *) sParkEntriesCharacter15}, {1, 0, 11, (ParkEntry *) sParkEntriesCharacter1},
    {2, 1, 9, (ParkEntry *) sParkEntriesCharacter2},   {11, 0, 3, (ParkEntry *) sParkEntriesCharacter11},
    {14, 2, 6, (ParkEntry *) sParkEntriesCharacter14}, {16, 2, 8, (ParkEntry *) sParkEntriesCharacter16},
    {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},
};
extern const ParkGroup sParkGroupsCategory27[8] = {
    {7, 5, 6, (ParkEntry *) sParkEntriesCharacter7},  {0, 2, 12, (ParkEntry *) sParkEntriesCharacter0},
    {3, 1, 10, (ParkEntry *) sParkEntriesCharacter3}, {4, 0, 10, (ParkEntry *) sParkEntriesCharacter4},
    {1, 2, 11, (ParkEntry *) sParkEntriesCharacter1}, {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
    {2, 0, 9, (ParkEntry *) sParkEntriesCharacter2},  {10, 0, 6, (ParkEntry *) sParkEntriesCharacter10},
};
extern const ParkGroup sParkGroupsCategory15[8] = {
    {4, 8, 10, (ParkEntry *) sParkEntriesCharacter4},  {1, 2, 11, (ParkEntry *) sParkEntriesCharacter1},
    {16, 0, 8, (ParkEntry *) sParkEntriesCharacter16}, {0, 1, 12, (ParkEntry *) sParkEntriesCharacter0},
    {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},   {15, 2, 5, (ParkEntry *) sParkEntriesCharacter15},
    {2, 0, 9, (ParkEntry *) sParkEntriesCharacter2},   {9, 0, 6, (ParkEntry *) sParkEntriesCharacter9},
};
extern const ParkGroup sParkGroupsCategory16[8] = {
    {3, 8, 10, (ParkEntry *) sParkEntriesCharacter3},  {4, 1, 10, (ParkEntry *) sParkEntriesCharacter4},
    {2, 2, 9, (ParkEntry *) sParkEntriesCharacter2},   {14, 0, 6, (ParkEntry *) sParkEntriesCharacter14},
    {1, 0, 11, (ParkEntry *) sParkEntriesCharacter1},  {11, 0, 3, (ParkEntry *) sParkEntriesCharacter11},
    {13, 2, 6, (ParkEntry *) sParkEntriesCharacter13}, {0, 1, 12, (ParkEntry *) sParkEntriesCharacter0},
};
extern const ParkGroup sParkGroupsCategory17[8] = {
    {12, 4, 5, (ParkEntry *) sParkEntriesCharacter12}, {3, 1, 10, (ParkEntry *) sParkEntriesCharacter3},
    {2, 0, 9, (ParkEntry *) sParkEntriesCharacter2},   {15, 0, 5, (ParkEntry *) sParkEntriesCharacter15},
    {4, 0, 10, (ParkEntry *) sParkEntriesCharacter4},  {1, 1, 11, (ParkEntry *) sParkEntriesCharacter1},
    {11, 0, 3, (ParkEntry *) sParkEntriesCharacter11}, {8, 2, 4, (ParkEntry *) sParkEntriesCharacter8},
};
extern const ParkGroup sParkGroupsCategory18[8] = {
    {10, 5, 6, (ParkEntry *) sParkEntriesCharacter10}, {4, 0, 10, (ParkEntry *) sParkEntriesCharacter4},
    {1, 1, 11, (ParkEntry *) sParkEntriesCharacter1},  {11, 0, 3, (ParkEntry *) sParkEntriesCharacter11},
    {16, 0, 8, (ParkEntry *) sParkEntriesCharacter16}, {12, 1, 5, (ParkEntry *) sParkEntriesCharacter12},
    {3, 2, 10, (ParkEntry *) sParkEntriesCharacter3},  {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},
};
extern const ParkGroup sParkGroupsCategory19[8] = {
    {9, 5, 6, (ParkEntry *) sParkEntriesCharacter9},   {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
    {12, 1, 5, (ParkEntry *) sParkEntriesCharacter12}, {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},
    {1, 0, 11, (ParkEntry *) sParkEntriesCharacter1},  {3, 0, 10, (ParkEntry *) sParkEntriesCharacter3},
    {2, 0, 9, (ParkEntry *) sParkEntriesCharacter2},   {11, 0, 3, (ParkEntry *) sParkEntriesCharacter11},
};
extern const ParkGroup sParkGroupsCategory26[8] = {
    {6, 6, 7, (ParkEntry *) sParkEntriesCharacter6},  {1, 2, 11, (ParkEntry *) sParkEntriesCharacter1},
    {2, 0, 9, (ParkEntry *) sParkEntriesCharacter2},  {9, 1, 6, (ParkEntry *) sParkEntriesCharacter9},
    {3, 2, 10, (ParkEntry *) sParkEntriesCharacter3}, {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
    {4, 2, 10, (ParkEntry *) sParkEntriesCharacter4}, {0, 0, 12, (ParkEntry *) sParkEntriesCharacter0},
};
extern const ParkGroup sParkGroupsCategory22[8] = {
    {4, 9, 10, (ParkEntry *) sParkEntriesCharacter4},  {15, 1, 5, (ParkEntry *) sParkEntriesCharacter15},
    {2, 2, 9, (ParkEntry *) sParkEntriesCharacter2},   {9, 0, 6, (ParkEntry *) sParkEntriesCharacter9},
    {16, 0, 8, (ParkEntry *) sParkEntriesCharacter16}, {14, 0, 6, (ParkEntry *) sParkEntriesCharacter14},
    {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},   {10, 2, 6, (ParkEntry *) sParkEntriesCharacter10},
};
extern const ParkGroup sParkGroupsCategory21[8] = {
    {2, 8, 9, (ParkEntry *) sParkEntriesCharacter2},   {16, 4, 8, (ParkEntry *) sParkEntriesCharacter16},
    {8, 1, 4, (ParkEntry *) sParkEntriesCharacter8},   {10, 0, 6, (ParkEntry *) sParkEntriesCharacter10},
    {15, 0, 5, (ParkEntry *) sParkEntriesCharacter15}, {11, 0, 3, (ParkEntry *) sParkEntriesCharacter11},
    {12, 2, 5, (ParkEntry *) sParkEntriesCharacter12}, {9, 0, 6, (ParkEntry *) sParkEntriesCharacter9},
};
extern const ParkGroup sParkGroupsCategory14[8] = {
    {10, 4, 6, (ParkEntry *) sParkEntriesCharacter10}, {1, 2, 11, (ParkEntry *) sParkEntriesCharacter1},
    {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},   {0, 1, 12, (ParkEntry *) sParkEntriesCharacter0},
    {12, 0, 5, (ParkEntry *) sParkEntriesCharacter12}, {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
    {11, 2, 3, (ParkEntry *) sParkEntriesCharacter11}, {14, 1, 6, (ParkEntry *) sParkEntriesCharacter14},
};
extern const ParkGroup sParkGroupsCategory24[8] = {
    {3, 9, 10, (ParkEntry *) sParkEntriesCharacter3},  {14, 2, 6, (ParkEntry *) sParkEntriesCharacter14},
    {2, 0, 9, (ParkEntry *) sParkEntriesCharacter2},   {1, 3, 11, (ParkEntry *) sParkEntriesCharacter1},
    {15, 0, 5, (ParkEntry *) sParkEntriesCharacter15}, {4, 2, 10, (ParkEntry *) sParkEntriesCharacter4},
    {8, 0, 4, (ParkEntry *) sParkEntriesCharacter8},   {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
};
extern const ParkGroup sParkGroupsCategory25[8] = {
    {0, 9, 12, (ParkEntry *) sParkEntriesCharacter0}, {13, 0, 6, (ParkEntry *) sParkEntriesCharacter13},
    {3, 2, 10, (ParkEntry *) sParkEntriesCharacter3}, {12, 1, 5, (ParkEntry *) sParkEntriesCharacter12},
    {4, 0, 10, (ParkEntry *) sParkEntriesCharacter4}, {2, 0, 9, (ParkEntry *) sParkEntriesCharacter2},
    {1, 2, 11, (ParkEntry *) sParkEntriesCharacter1}, {9, 0, 6, (ParkEntry *) sParkEntriesCharacter9},
};
extern const ParkGroup sParkGroupsCategory20[8] = {
    {0, 8, 12, (ParkEntry *) sParkEntriesCharacter0}, {14, 1, 6, (ParkEntry *) sParkEntriesCharacter14},
    {3, 0, 10, (ParkEntry *) sParkEntriesCharacter3}, {15, 2, 5, (ParkEntry *) sParkEntriesCharacter15},
    {2, 0, 9, (ParkEntry *) sParkEntriesCharacter2},  {11, 1, 3, (ParkEntry *) sParkEntriesCharacter11},
    {4, 0, 10, (ParkEntry *) sParkEntriesCharacter4}, {1, 0, 11, (ParkEntry *) sParkEntriesCharacter1},
};
extern const ParkGroup sParkGroupsCategory23[8] = {
    {1, 10, 11, (ParkEntry *) sParkEntriesCharacter1}, {16, 0, 8, (ParkEntry *) sParkEntriesCharacter16},
    {8, 2, 4, (ParkEntry *) sParkEntriesCharacter8},   {4, 1, 10, (ParkEntry *) sParkEntriesCharacter4},
    {13, 2, 6, (ParkEntry *) sParkEntriesCharacter13}, {11, 0, 3, (ParkEntry *) sParkEntriesCharacter11},
    {12, 0, 5, (ParkEntry *) sParkEntriesCharacter12}, {9, 2, 6, (ParkEntry *) sParkEntriesCharacter9},
};
extern const ParkCategory gParkCategories[28] = {
    {3, (ParkGroup *) sParkGroupsCategory0},  {3, (ParkGroup *) sParkGroupsCategory1},
    {4, (ParkGroup *) sParkGroupsCategory2},  {3, (ParkGroup *) sParkGroupsCategory3},
    {3, (ParkGroup *) sParkGroupsCategory4},  {3, (ParkGroup *) sParkGroupsCategory5},
    {6, (ParkGroup *) sParkGroupsCategory6},  {6, (ParkGroup *) sParkGroupsCategory7},
    {4, (ParkGroup *) sParkGroupsCategory8},  {4, (ParkGroup *) sParkGroupsCategory9},
    {6, (ParkGroup *) sParkGroupsCategory10}, {6, (ParkGroup *) sParkGroupsCategory11},
    {7, (ParkGroup *) sParkGroupsCategory12}, {7, (ParkGroup *) sParkGroupsCategory13},
    {8, (ParkGroup *) sParkGroupsCategory14}, {8, (ParkGroup *) sParkGroupsCategory15},
    {8, (ParkGroup *) sParkGroupsCategory16}, {8, (ParkGroup *) sParkGroupsCategory17},
    {8, (ParkGroup *) sParkGroupsCategory18}, {8, (ParkGroup *) sParkGroupsCategory19},
    {8, (ParkGroup *) sParkGroupsCategory20}, {8, (ParkGroup *) sParkGroupsCategory21},
    {8, (ParkGroup *) sParkGroupsCategory22}, {8, (ParkGroup *) sParkGroupsCategory23},
    {8, (ParkGroup *) sParkGroupsCategory24}, {8, (ParkGroup *) sParkGroupsCategory25},
    {8, (ParkGroup *) sParkGroupsCategory26}, {8, (ParkGroup *) sParkGroupsCategory27},
};
extern BOOL IsProgressEntryUnlocked(u32 index);
void GetParkEntry(u32 index, void *out);
BOOL CanUnlockProgressEntry(u32 id);
BOOL AreProgressEntries6To10Unlocked();
BOOL AreProgressEntries11To15Unlocked();

u8 GetStageParkCategory() {
    u8 stage = gSaveData[0].mStoryStage;
    if (stage == 0 || (stage == 1 && gSaveData[0].mStoryStep == 0)) {
        return 0;
    }
    if (stage == 1 && gSaveData[0].mStoryStep == 1) {
        return 1;
    }
    if (stage == 1 && gSaveData[0].mStoryStep == 2) {
        return 2;
    }
    if (stage == 2) {
        return 3;
    }
    if (stage == 3 && gSaveData[0].mStoryStep == 0) {
        return 4;
    }
    if (stage == 3 && gSaveData[0].mStoryStep == 1) {
        return 5;
    }
    if (stage == 3 && gSaveData[0].mStoryStep == 2) {
        return 6;
    }
    if (stage == 3 && gSaveData[0].mStoryStep == 3) {
        return 7;
    }
    if (stage == 4 && gSaveData[0].mStoryStep == 0) {
        return 8;
    }
    if (stage == 5 || (stage == 6 && gSaveData[0].mStoryStep == 0)) {
        return 9;
    }
    if (stage == 6 && gSaveData[0].mStoryStep == 1) {
        return 10;
    }
    if (stage == 6 && gSaveData[0].mStoryStep == 2) {
        return 11;
    }
    if (stage == 7 && gSaveData[0].mStoryStep == 0) {
        return 12;
    }
    if (stage == 7 && gSaveData[0].mStoryStep == 1) {
        return 13;
    }
    if (stage == 7 && gSaveData[0].mStoryStep == 2) {
        return 14;
    }
    if (stage == 7 && gSaveData[0].mStoryStep == 3) {
        return 15;
    }
    if (stage == 7 && gSaveData[0].mStoryStep == 4) {
        return 16;
    }
    if ((stage == 7 && gSaveData[0].mStoryStep == 5) || (stage == 8 && gSaveData[0].mStoryStep == 0)) {
        return 17;
    }
    if (stage == 8 && gSaveData[0].mStoryStep == 1) {
        return 18;
    }
    if (stage == 8 && gSaveData[0].mStoryStep == 2) {
        return 19;
    }
    if (stage == 8 && gSaveData[0].mStoryStep == 3) {
        return 20;
    }
    if ((stage == 8 && gSaveData[0].mStoryStep == 4) || (stage == 9 && gSaveData[0].mStoryStep == 0)) {
        return 21;
    }
    if (stage == 9 && gSaveData[0].mStoryStep == 1) {
        return 22;
    }
    if (stage == 9 && gSaveData[0].mStoryStep == 2) {
        return 23;
    }
    if (stage == 9 && gSaveData[0].mStoryStep == 3) {
        return 24;
    }
    if (stage == 9 && gSaveData[0].mStoryStep == 4) {
        return 25;
    }
    if (stage == 9 && gSaveData[0].mStoryStep == 5) {
        return 26;
    }
    return 27;
}

void RefreshParkSlotProgressEntryFlag() {
    u8 i = 0;
    u8 buf[12];
    gSaveData[0].mParkSlotHasProgressEntry = 0;
    do {
        GetParkEntry(i, buf);
        if (buf[6] != 0xff) {
            gSaveData[0].mParkSlotHasProgressEntry = 1;
            return;
        }
        i++;
    } while (i < gSaveData[0].mParkSlotCount);
}

// One chosen character group while the park list is built (4 bytes).
struct ParkPick {
    /* 00 */ u8 mCategory;
    /* 01 */ u8 mGroup;
    /* 02 */ u8 mId;
    /* 03 */ u8 mValue;
};

// Also writes gGameData.mParkGroupEntryIndices (the entry picked for each slot).
void FillParkSlots() {
    ParkGroup *group;
    u8 k;
    ParkEntry *entry;
    ParkCategory *category;
    u8 count;
    u8 cat;
    u8 g;
    u8 e;
    BOOL flag;
    s32 last;
    u8 i;
    u8 j = 0;
    if (gSaveData[0].mCreditsDone) {
        ParkPick picks[26] = {0};
        count = 0;
        cat = 0;
        do {
            g = 0;
            category = (ParkCategory *) &gParkCategories[cat];
            group = category->mGroups;
            do {
                entry = group->mEntries;
                e = 0;
                do {
                    if (entry->mProgressEntryIndex != 0xff && CanUnlockProgressEntry(entry->mProgressEntryIndex)) {
                        flag = FALSE;
                        for (k = 0; k < count; k++) {
                            if (group->mId == picks[k].mId) {
                                flag = TRUE;
                                break;
                            }
                        }
                        if (!flag) {
                            ParkPick *pick = &picks[count];
                            pick->mCategory = cat;
                            pick->mGroup = g;
                            pick->mId = group->mId;
                            count++;
                            pick->mValue = entry->mProgressEntryIndex;
                            if (count >= 0x1a) {
                                cat = 0x1c;
                                g = category->mCount;
                                break;
                            }
                        }
                    }
                    e++;
                    entry++;
                } while (e < group->mCount);
                g++;
                group++;
            } while (g < category->mCount);
            cat++;
        } while (cat < 0x1c);
        if (count > 1) {
            last = count - 1;
            for (i = 0; i < last; i++) {
                for (j = last; j > i; j--) {
                    u8 d = picks[j].mValue;
                    if (d < picks[j - 1].mValue) {
                        u8 a = picks[j].mCategory;
                        u8 b = picks[j].mGroup;
                        u8 c = picks[j].mId;
                        picks[j].mCategory = picks[j - 1].mCategory;
                        picks[j].mGroup = picks[j - 1].mGroup;
                        picks[j].mId = picks[j - 1].mId;
                        picks[j].mValue = picks[j - 1].mValue;
                        picks[j - 1].mCategory = a;
                        picks[j - 1].mGroup = b;
                        picks[j - 1].mId = c;
                        picks[j - 1].mValue = d;
                    }
                }
            }
        }
        if (count > 8) {
            count = 8;
        }
        for (i = 0; i < count; i++) {
            gSaveData[0].mParkSlots[i].mCategory = picks[i].mCategory;
            gSaveData[0].mParkSlots[i].mGroup = picks[i].mGroup;
        }
        if (count < 8) {
            u8 pool[16] = {0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
            u8 chosen[16] = {0};
            u8 used = 0;
            u8 n;
            i = 0;
            do {
                for (j = 0; j < count; j++) {
                    if (pool[i] == picks[j].mId) {
                        pool[i] = 0xff;
                    }
                }
                u8 v = pool[i];
                i++;
                if (v != 0xff) {
                    chosen[used++] = v;
                }
            } while (i < 16);
            i = 0;
            do {
                u8 r = MATH_Rand32(&gRandom, used);
                u8 t = chosen[i];
                chosen[i] = chosen[r];
                chosen[r] = t;
                i++;
            } while (i < used);
            j = 0;
            do {
                cat = 0;
                do {
                    category = (ParkCategory *) &gParkCategories[cat];
                    group = category->mGroups;
                    g = 0;
                    do {
                        if (chosen[j] == group->mId) {
                            entry = group->mEntries;
                            n = 0;
                            do {
                                if (entry->mType <= PARK_ENTRY_TYPE_BATTLE_ROYALE) { // one of the three battle types
                                    gSaveData[0].mParkSlots[count].mCategory = cat;
                                    gSaveData[0].mParkSlots[count].mGroup = g;
                                    count++;
                                    g = category->mCount;
                                    cat = 0x1c;
                                    if (count >= 8) {
                                        j = used;
                                    }
                                    break;
                                }
                                entry++;
                                n++;
                            } while (n < group->mCount);
                        }
                        group++;
                        g++;
                    } while (g < category->mCount);
                    cat++;
                } while (cat < 0x1c);
                j++;
            } while (j < used);
        }
        gSaveData[0].mParkSlotCount = 8;
        i = 0;
        do {
            u8 r = MATH_Rand32(&gRandom, 8);
            u8 t0 = gSaveData[0].mParkSlots[i].mCategory;
            u8 t1 = gSaveData[0].mParkSlots[i].mGroup;
            gSaveData[0].mParkSlots[i].mCategory = gSaveData[0].mParkSlots[r].mCategory;
            gSaveData[0].mParkSlots[i].mGroup = gSaveData[0].mParkSlots[r].mGroup;
            gSaveData[0].mParkSlots[r].mCategory = t0;
            gSaveData[0].mParkSlots[r].mGroup = t1;
            i++;
        } while (i < gSaveData[0].mParkSlotCount);
        // Entry types to pick from (BATTLE twice); after the shuffle perm[0] is the type looked for.
        u8 perm[4] = {PARK_ENTRY_TYPE_BATTLE, PARK_ENTRY_TYPE_BATTLE, PARK_ENTRY_TYPE_TEAMBATTLE,
                      PARK_ENTRY_TYPE_BATTLE_ROYALE};
        g = 0;
        do {
            u8 grp;
            cat = gSaveData[0].mParkSlots[g].mCategory;
            grp = gSaveData[0].mParkSlots[g].mGroup;
            entry = gParkCategories[cat].mGroups[grp].mEntries;
            j = 0;
            do {
                u8 r = MATH_Rand32(&gRandom, 4);
                u8 t = perm[j];
                perm[j] = perm[r];
                perm[r] = t;
                j++;
            } while (j < 4);
            e = 0;
            do {
                if (entry->mType == perm[0]) {
                    gGameData.mParkGroupEntryIndices[g] = e;
                    break;
                }
                e++;
                entry++;
            } while (e < gParkCategories[cat].mGroups[grp].mCount);
            g++;
        } while (g < gSaveData[0].mParkSlotCount);
    } else {
        ParkGroup *stageGroup;
        ParkEntry *stageEntry;
        u8 stage;
        stage = GetStageParkCategory();
        category = (ParkCategory *) &gParkCategories[stage];
        stageGroup = category->mGroups;
        count = 0;
        g = 0;
        do {
            stageEntry = &stageGroup->mEntries[stageGroup->mDefault];
            flag = FALSE;
            if (stageEntry->mType == PARK_ENTRY_TYPE_TUTORIAL) {
                if (stageEntry->mTypeData == 0) {
                    if ((gSaveData[0].mTutorialBits & 8) && (gSaveData[0].mTutorialBits & 0x10)) {
                        flag = TRUE;
                    }
                } else if (gSaveData[0].mTutorialBits & 0x10) {
                    flag = TRUE;
                }
            }
            if (!flag) {
                gSaveData[0].mParkSlots[count].mCategory = stage;
                gSaveData[0].mParkSlots[count].mGroup = g;
                count++;
            }
            g++;
            stageGroup++;
        } while (g < category->mCount);
        gSaveData[0].mParkSlotCount = count;
    }
    RefreshParkSlotProgressEntryFlag();
}

void GetParkEntry(u32 index, void *out) {
    u8 group;
    ParkGroup *groups;
    BOOL found;
    u8 i;
    u8 category;
    category = gSaveData[0].mParkSlots[index].mCategory;
    ParkCategory *cat = (ParkCategory *) &gParkCategories[category];
    group = gSaveData[0].mParkSlots[index].mGroup;
    groups = cat->mGroups;
    found = FALSE;
    u32 type = groups[group].mEntries[groups[group].mDefault].mType;
    if ((type != PARK_ENTRY_TYPE_MES_ONLY_1 && type != PARK_ENTRY_TYPE_MES_ONLY_2 &&
         type != PARK_ENTRY_TYPE_MES_ONLY_3) ||
        gSaveData[0].mCreditsDone) {
        ParkEntry *entries = groups[group].mEntries;
        i = 0;
        if (gSaveData[0].mCreditsDone) {
            category = 0xff;
        }
        do {
            if (entries->mProgressEntryIndex != 0xff && category >= entries->mMinCategory &&
                CanUnlockProgressEntry(entries->mProgressEntryIndex)) {
                MIi_CpuCopyFast(entries, out, 12);
                found = TRUE;
                break;
            }
            i++;
            entries++;
        } while (i < groups[group].mCount);
    }
    if (found) {
        return;
    }
    ParkEntry *list = groups[group].mEntries;
    if (gSaveData[0].mCreditsDone) {
        MIi_CpuCopyFast(&list[gGameData.mParkGroupEntryIndices[index]], out, 12);
    } else {
        MIi_CpuCopyFast(&list[groups[group].mDefault], out, 12);
    }
}

u8 GetParkGroupId(u32 index) {
    ParkCategory *category = (ParkCategory *) &gParkCategories[gSaveData[0].mParkSlots[index].mCategory];
    return (u8) category->mGroups[gSaveData[0].mParkSlots[index].mGroup].mId;
}

void RetireParkSlot(u32 index) {
    ParkEntry entry;
    GetParkEntry(index, &entry);
    u32 flag = gSaveData[0].mCreditsDone;
    if (flag && entry.mType != PARK_ENTRY_TYPE_BATTLE && entry.mType != PARK_ENTRY_TYPE_TEAMBATTLE &&
        entry.mType != PARK_ENTRY_TYPE_BATTLE_ROYALE) {
        entry.mType = PARK_ENTRY_TYPE_BATTLE; // with the flag set, every other type is handled as a battle
    }
    switch (entry.mType) {
        case PARK_ENTRY_TYPE_BATTLE:
        case PARK_ENTRY_TYPE_TEAMBATTLE:
        case PARK_ENTRY_TYPE_BATTLE_ROYALE: {
            if (gSaveData[0].mParkSlotCount <= 4) {
                return;
            }
            u8 i;
            u8 slotCat = gSaveData[0].mParkSlots[index].mCategory;
            u8 slotGroup = gSaveData[0].mParkSlots[index].mGroup;
            u8 charSlot;
            if (flag) {
                charSlot = gGameData.mParkGroupEntryIndices[index];
            }
            gSaveData[0].mParkSlots[index].mCategory = gSaveData[0].mParkSlots[4].mCategory;
            gSaveData[0].mParkSlots[index].mGroup = gSaveData[0].mParkSlots[4].mGroup;
            if (gSaveData[0].mCreditsDone) {
                gGameData.mParkGroupEntryIndices[index] = gGameData.mParkGroupEntryIndices[4];
            }
            i = 4;
            do {
                gSaveData[0].mParkSlots[i].mCategory = gSaveData[0].mParkSlots[i + 1].mCategory;
                gSaveData[0].mParkSlots[i].mGroup = gSaveData[0].mParkSlots[i + 1].mGroup;
                if (gSaveData[0].mCreditsDone) {
                    gGameData.mParkGroupEntryIndices[i] = gGameData.mParkGroupEntryIndices[i + 1];
                }
                i++;
            } while (i < gSaveData[0].mParkSlotCount - 1);
            gSaveData[0].mParkSlots[gSaveData[0].mParkSlotCount - 1].mCategory = slotCat;
            gSaveData[0].mParkSlots[gSaveData[0].mParkSlotCount - 1].mGroup = slotGroup;
            if (gSaveData[0].mCreditsDone) {
                gGameData.mParkGroupEntryIndices[gSaveData[0].mParkSlotCount - 1] = charSlot;
            }
            break;
        }
        case PARK_ENTRY_TYPE_TUTORIAL: {
            if (entry.mTypeData == 0 && !(gSaveData[0].mTutorialBits & 0x10)) {
                return;
            }
            do {
                gSaveData[0].mParkSlots[index].mCategory = gSaveData[0].mParkSlots[index + 1].mCategory;
                gSaveData[0].mParkSlots[index].mGroup = gSaveData[0].mParkSlots[index + 1].mGroup;
                index = (index + 1) & 0xff;
            } while (index < gSaveData[0].mParkSlotCount);
            gSaveData[0].mParkSlotCount--;
            break;
        }
    }
}

BOOL CanUnlockProgressEntry(u32 id) {
    BOOL result = TRUE;
    if (IsProgressEntryUnlocked(id)) {
        return FALSE;
    }
    switch (id) {
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            if (gSaveData[0].mRankLevel < 4) {
                result = FALSE;
            }
            break;
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
            if (!gSaveData[0].mCreditsDone) {
                result = FALSE;
            }
            break;
        case 17:
            if (!(((u8 *) gSaveData)[0x586] & 1) || !AreProgressEntries6To10Unlocked() || gSaveData[0].mRankLevel < 5) {
                result = FALSE;
            }
            break;
        case 18:
            if (!(((u8 *) gSaveData)[0x586] & 4) || !AreProgressEntries6To10Unlocked() || gSaveData[0].mRankLevel < 5) {
                result = FALSE;
            }
            break;
        case 19:
            if (!(((u8 *) gSaveData)[0x586] & 0x10) || !AreProgressEntries6To10Unlocked() ||
                gSaveData[0].mRankLevel < 5) {
                result = FALSE;
            }
            break;
        case 20:
            if (!(((u8 *) gSaveData)[0x586] & 0x80) || !AreProgressEntries6To10Unlocked() ||
                gSaveData[0].mRankLevel < 5) {
                result = FALSE;
            }
            break;
        case 21:
            if (!(((u8 *) gSaveData)[0x587] & 0x8) || !AreProgressEntries6To10Unlocked() ||
                gSaveData[0].mRankLevel < 5) {
                result = FALSE;
            }
            break;
        case 22:
            if (!(((u8 *) gSaveData)[0x587] & 0x2) || !AreProgressEntries6To10Unlocked() ||
                gSaveData[0].mRankLevel < 5) {
                result = FALSE;
            }
            break;
        case 23:
        case 24:
            if (gSaveData[0].mRankLevel < 6 || !AreProgressEntries11To15Unlocked()) {
                result = FALSE;
            }
            break;
        case 25: {
            u8 i = 6;
            do {
                if (!IsProgressEntryUnlocked(i)) {
                    result = FALSE;
                    break;
                }
                i++;
            } while (i < 0x19);
            break;
        }
    }
    return result;
}

BOOL AreProgressEntries6To10Unlocked() {
    if (!IsProgressEntryUnlocked(6) || !IsProgressEntryUnlocked(7) || !IsProgressEntryUnlocked(8) ||
        !IsProgressEntryUnlocked(9) || !IsProgressEntryUnlocked(10)) {
        return FALSE;
    }
    return TRUE;
}

BOOL AreProgressEntries11To15Unlocked() {
    if (!IsProgressEntryUnlocked(11) || !IsProgressEntryUnlocked(12) || !IsProgressEntryUnlocked(13) ||
        !IsProgressEntryUnlocked(14) || !IsProgressEntryUnlocked(15)) {
        return FALSE;
    }
    return TRUE;
}
