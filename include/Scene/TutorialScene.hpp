#pragma once

#include "global.h"
#include "types.h"

#include "Scene/SceneBase.hpp"

class CellAnimation;
class MessageWindow;
class SelectWindow;
class ScriptPlayer;
struct MessageFile;

struct GlyphSlot {
    /* 0 */ void *mBuffer;
    /* 4 */ u32 mCount;
    /* 8 */
};

// Overlay 5: the tutorial list.
class TutorialScene : public SceneBase {
public:
    /* 00 (base) */
    /* 0c */ CellAnimation *mCellAnims[4];
    /* 1c */ ScriptPlayer *mEvent;
    /* 20 */ SelectWindow *mWindow;
    /* 24 */ MessageWindow *mMessageWindow;
    /* 28 */ MessageFile *mMessages[2];
    /* 30 */ GlyphSlot mGlyphs[2];
    /* 40 */ u8 mFlags[7];
    /* 47 */ u8 mState;
    /* 48 */ u8 mUnk_48;
    /* 49 */ u8 mSelection;
    /* 4a */ u8 mScroll;
    /* 4b */ u8 mExitPending;
    /* 4c */ u8 mOfferSkip;
    /* 4d */ u8 mOfferReplay;
    /* 4e */

    TutorialScene();

    /* 00 */ virtual ~TutorialScene() override;
    /* 08 */ virtual void Update() override;
    /* 0c */

    void LoadGraphics();
    void LoadListWindow(); // builds mWindow from sTutorialThreeItems (two choices), not a list
    void ShowText(int index);
    void LoadListText();
    u8 UpdateList();
    void UpdateScroll();
    void DrawList();
};
