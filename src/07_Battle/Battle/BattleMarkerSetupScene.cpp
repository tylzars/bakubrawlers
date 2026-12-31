#include "System/TouchManager.hpp"
#include "System/InputManager.hpp"
#include "System/SoundManager.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/WirelessManager.hpp"
#include "Battle/BattleCommand.hpp"
#include "Battle/BattleCharaAct.hpp"
#include "Battle/BattleCommandPage.hpp"
#include "Battle/BattleCommandPrompt.hpp"
#include "Battle/BattleUnionAbility.hpp"
#include "Battle/GimmickTypes.hpp"
#include "Game/GameData.hpp"
#include "Game/SaveData.hpp"
#include "Graphics/CellAnimation.hpp"
#include "Scene/SceneBase.hpp"
#include "System/FileSystem.hpp"
#include "Graphics/Camera.hpp"
#include "Graphics/AntennaIndicator.hpp"
#include "UI/StorytalkWindow.hpp"
#include <nitro/gx.h>

struct CornerCell {
    u8 mCellX;
    u8 mCellY;
};

BOOL SetMessageTypeAndCheckAll(BattlePlayerList *list, u32 id);
BOOL SetMessageType0x19AndCheckAny(BattlePlayerList *list, u32 flag);
void AddMarker(BattlePlayerList *list, u8 x, u8 y, u8 player, u8 slot);
u8 PickUnflaggedSlot54(BattlePlayer *player);
void InitCommandSubScreen(int x, int y);
void CloseCommandMap(BattleCommandMap *map);
extern "C" void StartStartCamPath(BattleCommandMap *map);
extern "C" void SetupF00gatModelsAndCamera(BattleCommandMap *map);
extern "C" void SetCursorAndMarkerModelsVisible(BattleCommandMap *map, u32 a);

extern const CornerCell gCornerCells[10] = {{6, 0x4},  {7, 0x4}, {7, 0x5}, {6, 0x5}, {0, 0xa0},
                                            {0, 0x80}, {0, 0x0}, {0, 0x0}, {0, 0x0}, {0, 0x0}};

class BattleMarkerSetupScene : public SceneBase {
public:
    /* 0c */ CellAnimation *mCellAnims[3];
    /* 18 */ BattleCommandPage *mPage;
    /* 1c */ Camera *mCamera;
    /* 20 */ BattleCommandMap *mMap;
    /* 24 */ BattleUnionAbility *mUnion;
    /* 28 */ u16 mAddMarkerFrames;
    /* 2a */ s16 mScrollX;
    /* 2c */ s16 mScrollY;
    /* 2e */ u16 mUnk_2e;
    /* 30 */ u16 mUnk_30;
    /* 32 */ u8 mState;
    /* 33 */ u8 mUnk_33;
    /* 34 */ u8 mCornerCellX;
    /* 35 */ u8 mCornerCellY;
    /* 36 */ u8 mUnk_36;
    /* 37 */ u8 mBlendBrightness; // sub-screen G2S_SetBlendBrightness level, 0 up to 0x10 (+1 every 4th frame)
    /* 38 */ PAD(0x38, 0x39);
    // low byte of the state-13 request (1 where this class set mRequest = 1); AddMarker's slot; gSendMessage.mValue
    /* 39 */ u8 mSlot;
    /* 3a */ u8 mTurnPlayer;
    /* 3b */ PAD(0x3b, 0x3c);
    // mCorner of player BattlePlayerList::mLocalPlayer > 1; here it only picks the BG variant (LoadCommandGraphics)
    /* 3c */ u8 mFlipped;
    /* 3d */ PAD(0x3d, 0x3e);
    /* 3e */ u8 mSkipMarkerPick;
    /* 3f */ u8
        mOffsetX; // 0 or 4 by gSaveData mCommandItemXIndex; mScrollX is always 0, so the sub screen gets x -mOffsetX
    /* 40 */

    BattleMarkerSetupScene(u8 flag);
    virtual ~BattleMarkerSetupScene();
    virtual void Update();
    void LoadGraphics(); // leaves the current directory at /Game/2D/union_b
};

BattleMarkerSetupScene::BattleMarkerSetupScene(u8 skipIntro) : SceneBase(0x3e8, 0) {
    mAddMarkerFrames = 0;
    mScrollX = 0;
    mScrollY = 0;
    mUnk_33 = 0;
    mCornerCellX = 0;
    mCornerCellY = 0;
    mUnk_36 = 0;
    mSkipMarkerPick = 0;
    if (gSaveData[0].mCommandItemXIndex != 0) {
        mOffsetX = 0;
    } else {
        mOffsetX = 4;
    }
    mCamera = gGameData.mBattlePlayers->mCamera;
    mCellAnims[2] = 0;
    mCellAnims[1] = 0;
    mCellAnims[0] = 0;
    mUnion = 0;
    mUnk_2e = 0;
    mUnk_30 = 0;
    mTurnPlayer = gGameData.mBattlePlayers->mTurnPlayer;
    if (skipIntro == 0) {
        mState = 0;
    } else {
        mState = 11;
    }
    u32 v = gGameData.mBattlePlayers->mPlayers[gGameData.mBattlePlayers->mLocalPlayer]->mCorner;
    if (v <= 1) {
        mFlipped = 0;
    } else {
        mFlipped = 1;
    }
    mCornerCellX = gCornerCells[v].mCellX;
    u8 b = gCornerCells[v].mCellY;
    mCornerCellY = b;
    BattlePlayerList *l = gGameData.mBattlePlayers;
    l->mCursorX = mCornerCellX;
    l->mCursorY = b;
}

BattleMarkerSetupScene::~BattleMarkerSetupScene() {
    CellAnimation *anim = mCellAnims[2];
    if (anim) {
        delete anim;
    }
    mCellAnims[2] = 0;
    anim = mCellAnims[1];
    if (anim) {
        delete anim;
    }
    mCellAnims[1] = 0;
    anim = mCellAnims[0];
    if (anim) {
        delete anim;
    }
    mCellAnims[0] = 0;
    SpriteManager::Get().ResetSlots();
}

void BattleMarkerSetupScene::Update() {
    switch (mState) {
        case 0: {
            if (!SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0x10)) {
                return;
            }
            u8 player = gGameData.mBattlePlayers->mLocalPlayer;
            new BattleCharaAct(mCamera, player, 0, 0, 0);
            mContext->mRequest = 0;
            mState = 1;
            return;
        }
        case 1:
            mAddMarkerFrames = 0;
            mState++;
            return;
        case 2:
            if (mContext->mRequest != 0) {
                mState++;
            }
            return;
        case 3:
            if (!SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0xf)) {
                return;
            }
            SpriteManager::Get().SetupMode(1, 7);
            mMap = new BattleCommandMap(gGameData.mFieldId);
            mMap->Init();
            gGameData.mGimmicks->mState = 1;
            StartStartCamPath(mMap);
            mState++;
            return;
        case 4:
            if (gGameData.mAntenna) {
                gGameData.mAntenna->SetupLayout(0xd);
            }
            SpriteManager::Get().StartFade(FADE_MODE_TO_ZERO);
            mState++;
            return;
        case 5: {
            if (SpriteManager::Get().IsFading()) {
                return;
            }
            BattlePlayerList *list = gGameData.mBattlePlayers;
            Camera *camera = list->mCamera;
            if (((camera->mFrameIndex + 1 >= camera->mFrameCount) & 0xffff) != 0) {
                mState = 7;
                return;
            }
            if (SetMessageType0x19AndCheckAny(list, 0)) {
                mState = 7;
                return;
            }
            if (!InputManager::Get().IsPressed(8)) {
                return;
            }
            mState++;
            return;
        }
        case 6:
            WirelessManager::Get();
            if (IsWirelessMode(&gWirelessStateView.mState)) {
                if (!SetMessageType0x19AndCheckAny(gGameData.mBattlePlayers, 1)) {
                    return;
                }
                mState++;
            } else {
                mState++;
            }
            return;
        case 7:
            CloseCommandMap(mMap);
            mContext->mRequest = 0;
            mState++;
            return;
        case 8:
            if (mContext->mRequest != 0) {
                mState++;
            }
            return;
        case 9: {
            u8 player = gGameData.mBattlePlayers->mLocalPlayer;
            new BattleCharaAct(mCamera, player, 0xe, 0, 0);
            mContext->mRequest = 0;
            mState++;
            return;
        }
        case 10:
            if (mContext->mRequest == 0) {
                return;
            }
            if (!SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0xf)) {
                return;
            }
            InitCommandSubScreen((s16) (mScrollX - mOffsetX), mScrollY);
            LoadCommandGraphics(mFlipped);
            if (gGameData.mAutoMarkerCardPick) {
                mContext->mRequest = 1;
                mState = 0x10;
                BattlePlayerList *list = gGameData.mBattlePlayers;
                if (list->mPlayers[list->mLocalPlayer]->mSlots54Remaining == 0) {
                    mSkipMarkerPick = 1;
                }
                return;
            }
            SpriteManager::Get().StartSubFade(FADE_MODE_TO_ZERO);
            mState = 0xc;
            return;
        case 11:
            InitCommandSubScreen((s16) (mScrollX - mOffsetX), mScrollY);
            LoadCommandGraphics(mFlipped);
            LoadGraphics();
            if (gGameData.mAutoMarkerCardPick) {
                mContext->mRequest = 1;
                mState = 0x10;
                BattlePlayerList *list = gGameData.mBattlePlayers;
                if (list->mPlayers[list->mLocalPlayer]->mSlots54Remaining == 0) {
                    mSkipMarkerPick = 1;
                }
                return;
            }
            SpriteManager::Get().StartSubFade(FADE_MODE_TO_ZERO);
            mState = 0xc;
            return;
        case 12:
            if (gGameData.mLastBattle != 0) {
                BattlePlayerList *list = gGameData.mBattlePlayers;
                if ((u8) (list->mPlayers[0]->mWinCount + list->mPlayers[1]->mWinCount) % 2 == 0) {
                    mPage = new BattleCommandPage(0, -1);
                    SetCommandPageCardHidden(mPage, 1);
                    CreateCommandPageWindowDefault(mPage, 0x18000, 0xe, 0);
                    new BattleCommandPrompt(0, mPage, 0, 0, 0);
                    mContext->mRequest = 0;
                } else {
                    mPage = new BattleCommandPage(0, -1);
                    SetCommandPageCardHidden(mPage, 1);
                    CreateCommandPageWindowDefault(mPage, 0x18000, 0xe, 0);
                    mSkipMarkerPick = 1;
                    mContext->mRequest = 1;
                }
                mState++;
                return;
            } else {
                BattlePlayerList *list = gGameData.mBattlePlayers;
                if (list->mPlayers[list->mLocalPlayer]->mSlots54Remaining == 0) {
                    mPage = new BattleCommandPage(0, -1);
                    SetCommandPageCardHidden(mPage, 1);
                    CreateCommandPageWindowDefault(mPage, 0x18000, 0xe, 0);
                    mSkipMarkerPick = 1;
                    mContext->mRequest = 1;
                } else {
                    mPage = new BattleCommandPage(0, -1);
                    SetCommandPageCardHidden(mPage, 1);
                    CreateCommandPageWindowDefault(mPage, 0x18000, 0xe, 0);
                    if (gGameData.mAutoMarkerCardPick) {
                        mContext->mRequest = 1;
                    } else {
                        new BattleCommandPrompt(0, mPage, 0, 0, 0);
                        mContext->mRequest = 0;
                    }
                }
            }
            mState++;
            return;
        case 13: {
            u32 v = (u16) mContext->mRequest;
            if (v == 0) {
                return;
            }
            mSlot = GetLowByte(v);
            mState++;
            WirelessManager::Get();
            if (!IsWirelessMode(&gWirelessStateView.mState)) {
                return;
            }
            mUnion = new BattleUnionAbility(4, 0x1a000, 0xc);
            return;
        }
        case 14:
            if (!SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0xf)) {
                return;
            }
            SpriteManager::Get().StartFade(FADE_MODE_DOWN);
            if (mUnion) {
                mUnion->Close(0);
            }
            mState++;
            return;
        case 15:
            if (SpriteManager::Get().IsFading()) {
                return;
            }
            CloseCommandPage(mPage, 1);
            mContext->mRequest = 0;
            mState = 0x10;
            return;
        case 16: {
            if (mContext->mRequest == 0) {
                return;
            }
            if (mSkipMarkerPick != 0) {
                u8 idx = 0;
                if (gGameData.mLastBattle != 0) {
                    idx = 1;
                } else {
                    u8 i = 0;
                    do {
                        if (gGameData.mBattlePlayers->mPlayers[i]->mSlots54Remaining != 0) {
                            idx = i;
                            break;
                        }
                        i++;
                    } while (i < gGameData.mPlayerCount);
                }
                new BattleCharaAct(mCamera, idx, 1, 0, 0);
                mContext->mRequest = 0;
            } else {
                u8 player = gGameData.mBattlePlayers->mLocalPlayer;
                new BattleCharaAct(mCamera, player, 1, 0, 0);
                mContext->mRequest = 0;
            }
            mState = 0x11;
            return;
        }
        case 17:
            if (mContext->mRequest == 0) {
                return;
            }
            WirelessManager::Get();
            if (IsWirelessMode(&gWirelessStateView.mState)) {
                gSendMessage.mValue = mSlot;
                if (SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 7)) {
                    mState = 0x12;
                }
            } else {
                gSendMessage.mValue = mSlot;
                mState = 0x12;
            }
            return;
        case 18:
            InitCommandSubScreen((s16) (mScrollX - mOffsetX), mScrollY);
            LoadCommandGraphics(mFlipped);
            mBlendBrightness = 0;
            mAddMarkerFrames = 0;
            GXS_SetVisibleWnd(4);
            G2S_SetWndOBJInsidePlane(0x21, FALSE);
            G2S_SetWndOutsidePlane(0x11, FALSE);
            mMap = new BattleCommandMap(gGameData.mFieldId);
            mMap->mUseStatusPanels = 0;
            mMap->Init();
            SetupF00gatModelsAndCamera(mMap);
            gGameData.mGimmicks->mState = 0;
            mState = 0x13;
            SpriteManager::Get().StartFade(FADE_MODE_TO_ZERO);
            return;
        case 19: {
            if (SpriteManager::Get().sFade[0] > FADE_MODE_HOLD) {
                return;
            }
            mAddMarkerFrames = mAddMarkerFrames + 1;
            if (mAddMarkerFrames % 4 == 0 && mBlendBrightness < 0x10) {
                mBlendBrightness = mBlendBrightness + 1;
                G2S_SetBlendBrightness(0x11, mBlendBrightness);
            }
            if (mAddMarkerFrames == 1) {
                SoundManager::Get().StartSeqArc(6);
            }
            if ((s32) mAddMarkerFrames <= 150) {
                return;
            }
            mUnk_36 = 0;
            G2S_SetBlendBrightness(0x11, 0);
            GXS_SetVisibleWnd(0);
            if (gGameData.mLastBattle != 0) {
                if (mSkipMarkerPick != 0) {
                    AddMarker(gGameData.mBattlePlayers, 6, 4, 1,
                              PickUnflaggedSlot54(gGameData.mBattlePlayers->mPlayers[1]));
                } else {
                    AddMarker(gGameData.mBattlePlayers, 6, 4, 0, mSlot);
                }
            } else {
                u8 i = 0;
                BattlePlayer *p;
                u8 kind;
                do {
                    p = gGameData.mBattlePlayers->mPlayers[i];
                    kind = p->mCorner;
                    if (p->mSlots54Remaining != 0) {
                        if (p->IsCpu() || gGameData.mAutoMarkerCardPick) {
                            AddMarker(gGameData.mBattlePlayers, gCornerCells[kind].mCellX, gCornerCells[kind].mCellY, i,
                                      PickUnflaggedSlot54(p));
                        } else {
                            if (IsWirelessMode((const u8 *) &WirelessManager::Get().mState)) {
                                AddMarker(gGameData.mBattlePlayers, gCornerCells[kind].mCellX,
                                          gCornerCells[kind].mCellY, i,
                                          (u8) * (u32 *) ((u8 *) gGameData.mBattlePlayers->mPlayers[i] + 0x104));
                            } else {
                                AddMarker(gGameData.mBattlePlayers, gCornerCells[kind].mCellX,
                                          gCornerCells[kind].mCellY, i, mSlot);
                            }
                        }
                    }
                    i++;
                } while (i < gGameData.mPlayerCount);
            }
            if (gGameData.mTutorialId != 0) {
                mState = 0x14;
                gGameData.mBattlePlayers->mStorytalkWindow->LoadGraphics();
                BattlePlayerList *list = gGameData.mBattlePlayers;
                list->mStorytalkWindow->SetMessage(list->mStorytalkMessageIndex, 0x64, 0, 0);
                G2S_SetBlendBrightness(0x1f, -10);
                SetCursorAndMarkerModelsVisible(mMap, 0);
                return;
            }
            CloseCommandMap(mMap);
            mContext->mRequest = 0;
            mState = 0x16;
            return;
        }
        case 20:
            if (InputManager::Get().IsPressed(1) || TouchManager::Get().mReleased) {
                gGameData.mBattlePlayers->mStorytalkWindow->NextPage(1);
            }
            if (gGameData.mBattlePlayers->mStorytalkWindow->IsOpen()) {
                return;
            }
            gGameData.mBattlePlayers->mStorytalkMessageIndex++;
            if (gGameData.mBattlePlayers->mStorytalkMessageIndex == 2) {
                mState++;
                G2S_SetBlendBrightness(0x1f, 0);
                return;
            }
            gGameData.mBattlePlayers->mStorytalkWindow->SetMessage(gGameData.mBattlePlayers->mStorytalkMessageIndex,
                                                                   0x64, 0, 0);
            return;
        case 21:
            CloseCommandMap(mMap);
            mContext->mRequest = 0;
            mState = 0x16;
            return;
        case 22:
            if (mContext->mRequest != 0) {
                mState++;
            }
            return;
        case 23:
            mState++;
            SpriteManager::Get().StartFade(FADE_MODE_DOWN);
            return;
        case 24:
            if (!SpriteManager::Get().IsFading()) {
                mState = 0x19;
            }
            return;
        case 25:
            RequestScene(1);
            mFinished = 1;
            return;
    }
}

void BattleMarkerSetupScene::LoadGraphics() {
    ChangeDir("/Game/Battle/Obj");
    LoadAndQueueUpload(0, UPLOAD_KIND_OBJ, 0, "battle_u.nce_ncg1D.bin", 0, 0, 0);
    LoadAndQueueUpload(0, UPLOAD_KIND_OBJ_PLTT, 0, "battle_u_ncl.bin", 0, 0, 0);
    ChangeDir("/");
    SpriteScreen &screen = SpriteManager::Get().Screen(1);
    screen.SetObjVramMode(3);
    ChangeDir("/Game/Battle/Obj");
    mCellAnims[0] = new CellAnimation("battle_b_obj_00_nce.bin", 0x15, 1, 1);
    mCellAnims[0]->mCharBase = screen.GetCharBase(0x10000);
    mCellAnims[0]->mPaletteBase = 0;
    mCellAnims[1] = new CellAnimation("battle_b_obj_00_nce.bin", 0x16, 1, 1);
    mCellAnims[1]->mCharBase = screen.GetCharBase(0x10000);
    mCellAnims[1]->mPaletteBase = 0;
    mCellAnims[2] = new CellAnimation("battle_b_obj_00_nce.bin", 0x1b, 1, 1);
    mCellAnims[2]->mCharBase = screen.GetCharBase(0x10000);
    mCellAnims[2]->mPaletteBase = 0;
    ChangeDir("/Game/2D/union_b");
}
