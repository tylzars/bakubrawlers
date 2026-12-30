#pragma once

#include "global.h"
#include "types.h"

#include "Scene/SceneBase.hpp"

class SelectWindow;
struct MessageFile;

// A SceneBase task, created with new and left to run itself (the result is not kept). Item 1 skips the save; item 0
// starts SaveWriter, and a result of SAVE_STATUS_ERROR creates MessageScreen(MESSAGE_SCREEN_SYSTEM_4_HALT);
// otherwise it fades out and ends with RequestScene(1). Every caller passes
// mScreen = 1, so the mScreen == 0 branch of Load never runs.
class SaveWindow : public SceneBase {
public:
    /* 0c */ SelectWindow *mWindow;
    /* 10 */ MessageFile *mMessages;
    /* 14 */ void *mTextBuffer;
    /* 18 */ u32 mWindowCharOffset;
    /* 1c */ u32 mWindowPaletteOffset;
    /* 20 */ u32 mTextCharOffset;
    /* 24 */ u32 mTextPaletteOffset;
    /* 28 */ u32 mCellCharOffset;
    /* 2c */ u16 mCellPaletteOffset;
    /* 2e */ u16 mTextBufferSize;
    /* 30 */ u8 mScreen;
    /* 31 */ u8 mWindowBg;
    /* 32 */ u8 mTextBg;
    /* 33 */ u8 mState;
    /* 34 */

    SaveWindow(u32 screen, u32 windowBg, u32 windowCharOffset, u32 windowPaletteOffset, u32 textBg, u32 textCharOffset,
               u32 textPaletteOffset, u32 cellCharOffset, u32 cellPaletteOffset);
    virtual ~SaveWindow();
    virtual void Update();
    void Load();
    void
    PrintMessage(u32 index); // centres the line with a BG offset, always on the sub screen (G2S_) whatever mScreen is
};
