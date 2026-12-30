#pragma once

#include "global.h"
#include "types.h"

#include "Scene/SceneBase.hpp"

class MessageScreen;

// Filled by OS_GetOwnerInfo; the first byte is a kind (1 or 2 skips the scene).
struct OwnerInfo {
    /* 00 */ u8 mKind;
    /* 01 */ PAD(0x01, 0x54);
    /* 54 */
};

extern "C" void OS_GetOwnerInfo(OwnerInfo *info);

// Overlay 0 scene. OwnerInfo::mKind 1 or 2 sets gGameData.mLanguage to 0 / 1 and calls
// RequestScene(1) at once; any other kind sets 0, shows MessageScreen(MESSAGE_SCREEN_TITLE_8) until IsPressed(1) or a
// stylus press, then calls RequestScene(1). mObj10 is never set (only deleted).
class LanguageScene : public SceneBase {
public:
    /* 00 (base) */
    /* 0c */ MessageScreen *mMessageScreen;
    /* 10 */ MessageScreen *mSecondMessageScreen;
    /* 14 */ u8 mState;
    /* 15 */

    LanguageScene();

    /* 00 */ virtual ~LanguageScene() override;
    /* 08 */ virtual void Update() override;
    /* 0c */

    void InitDisplay(); // 0221c524
};
