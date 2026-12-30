#ifndef TEXT_FONT_DATA_HPP
#define TEXT_FONT_DATA_HPP

#include "Text/TextManager.hpp"

struct FontBitmaps {
    /* 0000 */ u8 mWidth;
    /* 0001 */ u8 mHeight;
    /* 0002 */ u16 mGlyphSize;
    /* 0004 */ u8 mUnk_04[4];
    /* 0008 */ u8 mBitmaps[1321][17];
};
struct FontTables {
    /* 000 */ GlyphTable mTables[8];
    /* 020 */ u16 mUnk_20;
    /* 022 */ u16 mCodeOffset;
    /* 024 */ u16 mCodeSize;
    /* 026 */ u16 mGlyphLists[0x2bf];
    /* 5a4 */ u16 mCodes[139];
};

extern u16 gTextPalette[16];
extern FontBitmaps gFontHeader;
extern FontTables gFontData;
extern GlyphMetrics gGlyphMetrics[1321];
extern u8 gFont4bppGlyphs[138][4][32];

#endif
