#pragma once

#include "Scene/SceneBase.hpp"
#include "global.h"
#include "types.h"

class CellAnimation;

// Window that shows one message of a .mes file at a time (0x4c bytes, ctor 02087898, vtable 020baa50): loaded with
// LoadMessageFile, given a message with SetMessage (-1 clears it) and polled with IsOpen. The battle scene
// keeps one at BattlePlayerList::mStorytalkWindow, the script player one at ScriptPlayer::mStorytalkWindow.
class StorytalkWindow : public SceneBase {
public:
    /* 0c */ CellAnimation *mCellAnims[3];
    /* 18 */ void *mMessages;
    /* 1c */ void *mStoryCharaNameMessages;
    /* 20 */ void *mTextBuffers[2];
    /* 28 */ u32 mTextBufferSizes[2];
    /* 30 */ u8 mState; // state
    /* 31 */ u8 mUnk_31;
    /* 32 */ u8
        mSlideTimer; // 12 when the slide-in starts, -1 per Update in state 3; the box is drawn t * t / 8 pixels higher
    /* 33 */ PAD(0x33, 0x34);
    /* 34 */ s16 mMessageIndex;
    /* 36 */ u8 mUnk_36;
    /* 37 */ u8 mTextPage;
    // last page found so far: printing a page sets it to mTextPage + 1 when the text runs past that page;
    // equal to mTextPage on the final page
    /* 38 */ u8 mLastTextPage;
    // set when two line starts are recorded past this page (the text runs onto another page); cleared by Reset and
    // NextPage, not when SetMessage restarts the same index, so a reprint raises mLastTextPage again
    /* 39 */ u8 mHasNextPage;
    /* 3a */ u8 mTextOnlyX;
    /* 3b */ u8 mTextOnlyY;
    /* 3c */ u16 mPageTextTimer;
    // index into gStorytalkTextYOffsets (added to the text's base y): lines on the page - 1, or 2 when the text runs on
    /* 3e */ u8 mTextYOffsetIndex;
    /* 3f */ u8 mCell2Frame; // set only by SetCell2FrameAndX (not the ctor); 3 or more: cell 2 not drawn
    /* 40 */ u16 mCell2X;
    /* 42 */ s16 mCharacterId;
    // set when a message index >= 0 is set, cleared for -1 and when its last page is done
    /* 44 */ u8 mHasMessage;
    /* 45 */ u8 mLastPageDone; // set by NextPage on the last page; Update then (with mKeepLastPage == 0) clears
                               // mHasMessage, state 2
    /* 46 */ u8
        mCell1Visible; // draw gate of mCellAnims[1]; it is also hidden while mTextOnly is set and on blink frames
    /* 47 */ u8 mCloseRequested;
    /* 48 */ u8 mBlink;
    /* 49 */ u8 mBlinkHidden;
    /* 4a */ u8 mKeepLastPage;
    /* 4b */ u8 mTextOnly;
    /* 4c */

    StorytalkWindow();
    virtual ~StorytalkWindow();
    virtual void Update();
    BOOL IsOpen();
    void Close();
    void LoadMessageFile(const char *path);
    void LoadGraphics();
    void SetCell2FrameAndX(u32 frame, u32 posX);
    BOOL NextPage(u32 playSound); // sound 0x6b only when playSound != 0; FALSE (and mLastPageDone) on the last page
    // messageIndex = message index, -1 = none; characterId = character, 0x64 becomes 0 or 5 by
    // gGameData.mTutorialFromGame; restartSlide restarts the slide-in (state 2); textOnly is stored in mTextOnly.
    void SetMessage(s32 messageIndex, s32 characterId, u32 restartSlide, u32 textOnly);
    void SetCell1Visible(u32 visible);
    u32 GetPageTextTimer();
    BOOL HasMorePages();
    BOOL IsTextShown(); // mState == 5; also TRUE on blink frames when nothing is drawn
};
