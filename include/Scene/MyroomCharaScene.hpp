#pragma once

#include "global.h"
#include "types.h"

#include "Scene/SceneBase.hpp"

class CellAnimation;
class MessageWindow;
class MyroomStatusScene;
class SelectWindow;
struct MessageFile;

// Overlay 8: the character list screen. It shows the battle record of the player and of the story characters
// (names from mes_StoryCharaName, labels from mes_myroom_status) and creates the MyroomStatusScene of the player.
class MyroomCharaScene : public SceneBase {
public:
    /* 00 (base) */
    /* 0c */ MyroomStatusScene *mStatus;
    /* 10 */ u8 mState;
    /* 11 */ s8 mTab;
    /* 12 */ s8 mShownTab; // tab on screen: the old one from the mTab change (state 3) to state 5; 0 = mStatus is up
    /* 13 */ PAD(0x13, 0x14);
    /* 14 */ u32 mCellsVisible[2];
    /* 1c */ u32 mCellVisible; // set to 1 by LoadSubGraphics, never cleared
    /* 20 */ SelectWindow *mWindow;
    /* 24 */ CellAnimation *mCellAnims[2];
    /* 2c */ CellAnimation *mCell;
    /* 30 */ u32 mResult;
    /* 34 */ MessageFile *mStoryCharaNameMessages;
    /* 38 */ MessageFile *mMessages;
    /* 3c */ void *mTextBuffers[7];
    /* 58 */ void *mGlyphBuffer;
    /* 5c */ u32 mTextBufferSize;
    /* 60 */ u32 mGlyphCount;
    /* 64 */ u32 mLinesVisible[7];
    /* 80 */ u8 mPage;
    /* 81 */ u8 mPageCount;
    /* 82 */ u8 mList[17];
    /* 93 */ u8 mListCount;
    /* 94 */ MessageWindow *mMessageWindow;
    /* 98 */

    MyroomCharaScene();

    /* 00 */ virtual ~MyroomCharaScene() override;
    /* 08 */ virtual void Update() override;
    /* 0c */

    void Cleanup();
    void FreeCells();
    void SetReady();
    void InitDisplay();
    void LoadSubGraphics(); // also sets mCellVisible = 1
    void LoadMainGraphics();
    void SetupTabCells();
    void Draw();
    void DrawWindow();
    void DrawCells();
    void DrawCell();
    u8 GetRankLevel();
    void LoadText();
    void ClearTextBuffers();
    // Prints into mTextBuffers[line] only (PrintLine uploads). Message 7 replaces the number when tab 1's
    // gSaveData[0].mWinCount + mLossCount or tab 2's value is 0; message `suffix` follows unless it is -1.
    void PrintValue(u32 line, u32 value, u8 digits, s16 x, s16 suffix);
    void PrintLine(u32 line, u32 kind); // also sets mLinesVisible[line]
    void DrawText();
    void FreeText();
    void PrintLines();
    // mList = ids i < 0x11, i != 5, with gSaveData[0].mWinsAgainstCharacter[i] != 0, largest value first; mPageCount
    // pages of 7. With mListCount 0 the do-while still writes mList[0].
    void BuildList();
    void RefreshPageButtons();
};
