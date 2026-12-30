#pragma once

#include "global.h"
#include "types.h"

#include "Scene/SceneBase.hpp"

class ParkMenu;
class SelectWindow;
class ScriptPlayer;

// Overlay 4: the park (tournament and battle lobby).
class ParkScene : public SceneBase {
public:
    /* 00 (base) */
    /* 0c */ u8 mEntryIndex;
    /* 0d */ u8 mState;
    /* 0e */ u8 mTimer;
    /* 0f */ u8 mStartKind;
    /* 10 */ u8 mPlayerCount;
    /* 11 */ u8 mWindowVisible;
    /* 12 */ u8 mRequestParkScene; // state 6: 0 requests SCENE_MAP, non-zero SCENE_PARK
    /* 14 */ ParkMenu *mMenu;
    /* 18 */ ScriptPlayer *mEvent;
    /* 1c */ void *mTextBuffer;
    /* 20 */ void *mGlyphBuffer;
    /* 24 */ u32 mUnk_24[2];
    /* 2c */ void *mMessages;
    /* 30 */ SelectWindow *mWindow;
    /* 34 */

    ParkScene();

    /* 00 */ virtual ~ParkScene() override;
    /* 08 */ virtual void Update() override;
    /* 0c */

    void Init();
    void InitDisplay();
    void LoadWindowGraphics();
    void ReloadBackground(); // sub engine: visible planes 0x11, windows off, no blend; then LoadBackground
    void LoadBackground();
    void Cleanup();
    void Draw();
    u8 GetUnlockedCharacterLevel(int index);
    // index if its gUnlockedFieldBits bit is set, else 2 if bit 2 is, else 0 untested (bit 0 is set on every new save)
    int GetUnlockedFieldId(int index);
    void ShowWindow();
    void HideWindow();
};
