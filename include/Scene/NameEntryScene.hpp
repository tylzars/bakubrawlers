#pragma once

#include "global.h"
#include "types.h"

#include "Scene/SceneBase.hpp"

class CellAnimation;
class MessageWindow;
class SelectWindow;
struct MessageFile;

// Keyboard tabs: the values of mTab, named after the _nsc and _ncg files UploadTabNsc / UploadTabNcg upload for each
// (keyboard_b_bg_font_a_* / keyboard_b_bg_font_b_*). Keyboard item 4 toggles them with `+ 1` and `&= 1`.
#define NAME_ENTRY_TAB_FONT_A 0
#define NAME_ENTRY_TAB_FONT_B 1

// Overlay 0: player name entry (8x4 character grid over two tabs, up to 12 UTF-16 characters).
class NameEntryScene : public SceneBase {
public:
    /* 00 (base) */
    /* 0c */ MessageFile *mCharTable; // mes_Alphabet.mes
    /* 10 */ MessageFile *mMessages;  // mes_name.mes
    /* 14 */ MessageWindow *mMessageWindow;
    /* 18 */ void *mTextBuffer;
    /* 1c */ void *mGlyphBuffer;
    /* 20 */ u32 mTextBufferSize;
    /* 24 */ u32 mGlyphCount;
    /* 28 */ CellAnimation *mCellAnims[3];
    /* 34 */ SelectWindow *mKeyboard;
    /* 38 */ SelectWindow *mConfirm;
    /* 3c */ u8 *mFontANsc;
    /* 40 */ u8 *mFontBNsc;
    /* 44 */ u8 *mFontANcg;
    /* 48 */ u8 *mFontBNcg;
    /* 4c */ u8 mMaxLength;
    /* 4d */ u8 mLength;
    /* 4e */ u16 mName[12];
    /* 66 */ u8 mScroll;
    /* 67 */ u8 mCursorArea; // mCellAnims[2] drawn at: 0 grid cell mCol / mRow; 1-3 x 0x20 / 0x50 / 0xb0, y 0xa0
    /* 68 */ u8 mCol;
    /* 69 */ u8 mRow;
    /* 6a */ u8 mUnk_6a;
    /* 6b */ u8 mTab;
    /* 6c */ u8 mState;
    /* 6d */ u8 mMode;
    /* 6e */ PAD(0x6e, 0x70);
    /* 70 */ s32 mPendingSubPlanes;
    /* 74 */ u8 mSpecialNameHandle; // index + 1 into sSpecialNameCodes / sSpecialNameMoney, 0 = none
    /* 75 */

    NameEntryScene(u8 mode);

    /* 00 */ virtual ~NameEntryScene() override;
    /* 08 */ virtual void Update() override; // not decompiled yet
    /* 0c */

    void InitDisplay(); // 02219844
    void LoadGraphics(); // 02219a08
    void UploadTabNsc(); // only 0x300 bytes, from + 0x1c0 + mScroll * 0xc0 of the tab's buffer to screen offset 0x1c0
    void UploadTabNcg();
    void AddTouchedChar();
    void Backspace(); // 0221b438
    void AddChar(s32 index); // 0221b4a8
    void Load(); // 0221b6b4
    void PrintName(); // 0221b9e8
    void DrawMessageAndText();
    void ClearTextBuffer(); // 0221bd54
    void CheckSpecialName(); // 0221bd88
    void PrintMessage(); // 0221c024
    void DrawConfirmText();
};
