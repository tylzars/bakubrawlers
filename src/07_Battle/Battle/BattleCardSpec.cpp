#include "System/InputManager.hpp"
#include "Battle/BattleCardSpec.hpp"
#include "Game/GameData.hpp"
#include "Graphics/Camera.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/SpriteManager.hpp"
#include "Scene/SceneBase.hpp"
#include "System/FileSystem.hpp"
#include "System/InputManager.hpp"
#include "System/WirelessManager.hpp"
#include <nitro/fx.h>
#include <nitro/gx.h>
#include <stdio.h>

BOOL SetMessageType0x19AndCheckAny(BattlePlayerList *list, u32 flag);
BOOL SetMessageTypeAndCheckAll(BattlePlayerList *list, u32 id);

// Copies the active camera into the 3D engine state and the camera manager's snapshot of it.
static inline void SnapshotCamera() {
    CameraManager &manager = CameraManager::Get();
    Camera *camera = manager.mCameras[manager.mCameraIndex];
    data_02211374.mCameraPosition = camera->mPosition;
    data_02211374.mCameraUp = camera->mUp;
    data_02211374.mCameraTarget = camera->mTarget;
    MTX_LookAt(&camera->mPosition, &camera->mUp, &camera->mTarget, &data_02211374.mView);
    data_02211374.mFlags &= ~0xe8;
    manager.mProjection[manager.mCameraIndex] = data_02211374.mProjection;
    manager.mView[manager.mCameraIndex] = data_02211374.mView;
    manager.mMtxA[manager.mCameraIndex] = *func_02032710();
    manager.mMtxB[manager.mCameraIndex] = *func_02032604();
    manager.mMtxC[manager.mCameraIndex] = *func_020323b8();
}

BattleCardSpec::BattleCardSpec(u32 type, u32 bakuganId, u32 variant, u8 useRealb20) : SceneBase(0x3e8, 0) {
    mCardModel = 0;
    mRealbaseModel = 0;
    mRealnormalModel = 0;
    mState = 0;
    mCloseEnabled = 0;
    mSyncOnClose = 0;
    mUseRealb20 = useRealb20;
    mCardModelType = type;
    mBakuganId = bakuganId;
    mVariant = variant;
    SpriteManager::Get().ResetSlots();
    switch (type) {
        case 0:
        case 1:
        case 2:
        case 4:
            mCloseEnabled = 1;
            mSyncOnClose = 1;
            break;
    }
}

BattleCardSpec::~BattleCardSpec() {
    ModelInstance *a = mRealbaseModel;
    if (a) {
        a->mOwnFlags = MODEL_OWN_ALL;
        delete a;
    }
    ModelInstance *b = mRealnormalModel;
    if (b) {
        b->mOwnFlags = MODEL_OWN_ALL;
        delete b;
    }
    SpriteManager::Get().ResetSlots();
}

void BattleCardSpec::Update() {
    switch (mState) {
        case 0: {
            CameraManager::Get().mCameraIndex = 0;
            CameraManager::Get().SetCamerasAndRequestMode(1, gGameData.mBattlePlayers->mCamera, 0);
            GX_SetVisiblePlane(0x11);
            G2_SetBG0Priority(0);
            LoadModels();
            mCardModel = new BattleCardModel(gGameData.mEffects, gGameData.mBattlePlayers->mCamera, mCardModelType,
                                             mBakuganId, mVariant, mUseRealb20);
            mContext->mRequest = 0;
            mState++;
            break;
        }
        case 1:
            mState++;
            break;
        case 2:
            if (mContext->mRequest != 0) {
                mState = 5;
            } else if (mCloseEnabled) {
                if (SetMessageType0x19AndCheckAny(gGameData.mBattlePlayers, 0)) {
                    mState = 4;
                } else if (InputManager::Get().IsDown(8)) {
                    mState++;
                }
            }
            break;
        case 3:
            WirelessManager::Get();
            if (IsWirelessMode(&gWirelessStateView.mState)) {
                if (SetMessageType0x19AndCheckAny(gGameData.mBattlePlayers, 1)) {
                    mState++;
                }
            } else {
                mState++;
            }
            break;
        case 4:
            CloseCardModel(mCardModel);
            mState++;
            break;
        case 5:
            SpriteManager::Get();
            if (SpriteManager::sFade[0] <= FADE_MODE_HOLD) {
                mState++;
            }
            break;
        case 6:
            if (mSyncOnClose) {
                if (!SetMessageTypeAndCheckAll(gGameData.mBattlePlayers, 0x11)) {
                    return;
                }
                RequestScene(1);
                mFinished = 1;
            } else {
                RequestScene(1);
                mFinished = 1;
            }
            return;
    }
    if (mState > 1) {
        SnapshotCamera();
        MtxFx43 mtx = gIdentityMtx43;
        VecFx32 scale = {0x1000, 0x1000, 0x1000};
        mRealbaseModel->Draw(&mtx, &scale);
        mRealnormalModel->AdvanceAnim();
        mRealnormalModel->Draw(&mtx, &scale);
    }
}

void BattleCardSpec::LoadModels() {
    ChangeDir("/Game/Battle/3d/Map/");
    TextureFile *texture = new NitroTexture("realbase_00.nsbtx");
    NitroModel *model = new NitroModel("realbase_00.nsbmd", texture);
    mRealbaseModel = model->CreateInstance(NULL);
    mRealbaseModel->mUseBoxTest = 0;
    texture->FreeFile();
    TextureFile *texture2 = new NitroTexture("realnormal_99.nsbtx");
    NitroModel *model2 = new NitroModel("realnormal_99.nsbmd", texture2);
    texture2->FreeFile();
    ModelAnimData *data = new ModelAnimData("realnormal_99_data.bin");
    ModelAnim *anim = new ModelAnim(data, model2);
    mRealnormalModel = model2->CreateInstance(anim);
    mRealnormalModel->StartAnim(0, 1);
    mRealnormalModel->mUseBoxTest = 0;
    ChangeDir("/");
}
