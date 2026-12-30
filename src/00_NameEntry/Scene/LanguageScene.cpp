
#include "Scene/LanguageScene.hpp"
#include "System/SaveManager.hpp"
#include "Game/GameData.hpp"
#include "Graphics/Display.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/TouchManager.hpp"
#include "System/InputManager.hpp"
#include "UI/MessageScreen.hpp"
#include <nitro/gx.h>
#include "System/FileSystem.hpp"

LanguageScene::LanguageScene() : SceneBase(1000, 0) {
    mMessageScreen = NULL;
    mSecondMessageScreen = NULL;
    mState = 0;
}

LanguageScene::~LanguageScene() {
    delete mSecondMessageScreen;
    delete mMessageScreen;
}

void LanguageScene::Update() {
    switch (mState) {
        case 0: {
            InitDisplay();
            OwnerInfo info;
            OS_GetOwnerInfo(&info);
            if (info.mKind == 1) {
                gGameData.mLanguage = 0;
                mState = 8;
            } else if (info.mKind == 2) {
                gGameData.mLanguage = 1;
                mState = 8;
            } else {
                gGameData.mLanguage = 0;
                mMessageScreen = new MessageScreen(MESSAGE_SCREEN_TITLE_8);
                mState = 3;
            }
            break;
        }
        case 3:
            if (InputManager::Get().IsPressed(1) | TouchManager::Get().mPressed) {
                delete mMessageScreen;
                mMessageScreen = NULL;
                mState = 8;
            }
            break;
        case 8:
            RequestScene(1);
            mFinished = 1;
            break;
    }
}

void LanguageScene::InitDisplay() {
    GX_SetDispSelect(1);
    SpriteManager::Get().SetupMode(1, 1);
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    G2_SetBG0Control(0, 1, 0, 1, 0);
    G2S_SetBG0Control(0, 1, 0, 1, 0);
    G2_SetBG0Offset(0, 0);
    G2S_SetBG0Offset(0, 0);
    G2_SetBG0Priority(0);
    G2S_SetBG0Priority(0);
    GX_SetVisiblePlane(0x11);
    GXS_SetVisiblePlane(0x11);
    G2_SetBlendBrightness(0x1f, 0);
    G2S_SetBlendBrightness(0x1f, 0);
    GX_SetVisibleWnd(0);
    G2_SetWndOutsidePlane(0x1f, FALSE);
    GXS_SetVisibleWnd(0);
    G2S_SetWndOutsidePlane(0x1f, FALSE);
    G2_BlendNone();
    G2S_BlendNone();
}
