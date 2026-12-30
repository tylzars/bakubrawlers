#pragma once

#include "global.h"
#include "types.h"

#include "Scene/SceneBase.hpp"

class BattleCommandList;
class CellAnimation;
class MessageWindow;
class SelectWindow;
struct BattleCellPair;
struct MessageFile;

// Scene with cockpit cells, a BattleCommandList and a SelectWindow of seven buttons (0-4 and 5-6 enabled in turn)
// (0x6c bytes); created by LevelGaugeScene and by ListScene.
class LevelUpScene : public SceneBase {
public:
    /* 0c */ MessageFile *mBakuganNameMessages;
    /* 10 */ MessageFile *mResultMessages;
    /* 14 */ MessageWindow *mMessageWindow;
    /* 18 */ BattleCommandList *mCommandList;
    /* 1c */ CellAnimation *mBakuganSubCellAnim;
    /* 20 */ SelectWindow *mWindow;
    /* 24 */ void *mTextBuffer;
    /* 28 */ void *mGlyphBuffer;
    /* 2c */ u32 mTextBufferSize;
    /* 30 */ u32 mGlyphCount;
    /* 34 */ BattleCellPair *mSaveEntries[6];
    /* 4c */ u8 mMode;
    /* 4d */ u8 mState;
    /* 4e */ u8 mBakuganIndex;
    /* 4f */ u8 mSelectedId;
    /* 50 */ u8 mWindowResult;
    /* 51 */ u8 mTimer;
    /* 52 */ u8 mInputBlockTimer;
    /* 53 */ u8 mTextKind;
    /* 54 */ s32 mPendingPlanes;
    /* 58 */ u8 mBakuganIds[6];
    /* 5e */ u8 mAttributes[6];
    // per entry: the gain passed to SetBakugan, capped at 9; loop bound of the
    // AddLevelUpPower sum and tested in ShouldUnlockShoot; decremented once per confirmed press in
    // UpdateStatPick
    /* 64 */ u8 mRemainingPicks[6];
    /* 6a */ PAD(0x6a, 0x6c);
    /* 6c */

    LevelUpScene(u32 mode);
    virtual ~LevelUpScene();
    virtual void Update();
    void LoadGraphics(); // also creates mCommandList for the current entry (mBakuganIds / mAttributes)
    void RefreshCommandListValues();
    void AddLevelUpPower();
    void ShowIntroMessage();
    BOOL ShouldUnlockShoot();
    BOOL AreAllStatsMaxed();
    void Draw();
    void UpdateWindow();
    void RefreshItems();
    void UpdateStatPick();
    void LoadMessages(); // also creates mMessageWindow and sets the text colour
    void PrintText(); // prints nothing when the entry's mSaveEntries is NULL
    void DrawText();
    void ClearText();
    void SetBakugan(u32 index, u32 bakuganId, u32 attribute,
                    u8 levelGain); // nothing for index >= 6, bakuganId >= 0x29 or attribute >= 6; else fills entry
 // index, mBakuganIndex = 0
};
