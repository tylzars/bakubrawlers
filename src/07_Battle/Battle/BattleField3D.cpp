#include "Battle/BattleBase.hpp"

#include "Game/GameData.hpp"
#include "Graphics/Camera.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/FileSystem.hpp"
#include <nitro/fx.h>
#include <nitro/os.h>
#include <stdio.h>

extern const BattleCamRow gRealBakuPositions[40] = {
    {-0x3f2a, -0xf802, 0x253000},  {-0xa429, -0xe83a, 0x25370c},  {-0x3117, -0x60d3, 0x251cc8},
    {-0x605e, -0xadc5, 0x253886},  {-0x4197, -0x959f, 0x2531a6},  {-0x42a2, -0xa715, 0x253cb1},
    {-0x3f89, -0x8421, 0x252556},  {-0x77c9, -0x17cc8, 0x24e000}, {-0x82cf, -0x192cb, 0x24f2e3},
    {-0x8268, -0xe40e, 0x24b73d},  {-0x9249, -0xda9d, 0x24fa18},  {-0xd58c, -0x8421, 0x253627},
    {-0x7751, -0xce9a, 0x253a28},  {-0x2c0e, -0xc5cb, 0x254491},  {-0x3967, -0xef6f, 0x2546f8},
    {-0x311f, -0xf771, 0x2536f4},  {-0x4dad, -0xb9c8, 0x25308c},  {-0x3c10, -0x70e9, 0x25355a},
    {-0x3dad, -0x9024, 0x253627},  {-0x7f25, -0x68d3, 0x253000},  {-0x3a75, -0xbe96, 0x2533c0},
    {-0x5f33, -0x8a69, 0x253000},  {-0x80ed, -0x7e86, 0x25422a},  {-0x47fe, -0xb20f, 0x2531ae},
    {-0xca99, -0x8354, 0x247b92},  {-0x1284a, -0x7b52, 0x243c4f}, {-0x5415, -0xc698, 0x2523bc},
    {-0x7350, -0xc364, 0x248dfd},  {-0x55af, -0x89bc, 0x254e2d},  {-0x4344, -0x99c0, 0x254892},
    {-0x8354, -0x9358, 0x24af9f},  {-0x6018, -0x8755, 0x253ef6},  {-0xb072, -0x5a7d, 0x2522ef},
    {-0x5415, -0xc765, 0x252bbe},  {-0x4453, -0xd69c, 0x2527bd},  {-0x362a, -0x90f1, 0x253bc2},
    {-0x928a, -0xdd04, 0x252957},  {-0x6e80, -0xe506, 0x251c87},  {-0x71b6, -0x1277d, 0x252623},
    {-0xa42c, -0x13de9, 0x2512eb},
};
extern const ModelLightEntry gField3DLights[];

extern const VecFx32 gAuraFollowPosition = {0, 0, 0x260000};

extern const VecFx32 gRealBakuScale = {0x1000, 0x1000, 0x1000};

extern const VecFx32 gAuraCreatePosition = {0, 0, 0x260000};

extern "C" void MTX_ApplyRotY43(MtxFx43 *mtx, u16 angle);
void FreeAuras(BattleField3D *obj);

// Effect (particle) system functions: effects are loaded by name into numbered slots, spawned as emitters addressed by
// a 16-bit handle, and moved by handle.
void LoadEffectGroup(EffectManager *manager, u32 slot, const char *name);
void FreeEffectGroup(EffectManager *manager, u32 slot);
u16 StartEffect(EffectManager *manager, u32 a, u32 b, u32 c, u32 d);
void FreeEffect(EffectManager *manager, u16 handle);
void SetEffectPosition(EffectManager *manager, u16 handle, VecFx32 *position);

const ModelLightEntry gField3DLights[4] = {
    {1, {0}, 0x4a52, {0, 0, -0x1000}},
    {0, {0}, 0, {0, 0, 0}},
    {0, {0}, 0, {0, 0, 0}},
    {0, {0}, 0, {0, 0, 0}},
};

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

BattleField3D::BattleField3D(BattleData *data, int skipMode) {
    mFollowEnabled = 0;
    mSide0ModelHidden = 1;
    mSide1ModelHidden = 1;
    mAura[0] = -1;
    mAura[1] = -1;
    mSide0EndX = 0;
    mSide1EndX = 0;
    mAuraX = 0;
    mFollowOffset = 0;
    mMovePerFrame = 10240.0f;
    mMapObj = 0;
    mLights = 0;
    mCamFile = 0;
    mEffects = gGameData.mEffects;
    mData = data;
    Camera *camera = gGameData.mBattlePlayers->mCamera;
    mMapObj = new BattleMapObj(MAP_OBJ_KIND_COMMANDFILED0);
    mMapObj->Load();
    camera->SetFov(0x1555);
    CameraManager::Get().SetCamerasAndRequestMode(1, camera, 0);
    ChangeDir("/Game/Battle/3d/MapCam");
    mCamFile = LoadFile("commandfiled0.cam", 0, 0, 0, 0, 0);
    ChangeDir("/");
    camera->SetPath(mCamFile, 0);
    camera->ApplyPath();
    SnapshotCamera();
    mLights = new ModelLightGroup(gField3DLights);
    BattleEntry *entries = data->mEntries;
    mSide0RealBaku =
        new BattleRealBaku(entries[0].mBakuganId, 0xb, entries[0].mAttribute, 1, 0, 0, entries[0].mCharacterId == 0x15);
    mSide1RealBaku =
        new BattleRealBaku(entries[1].mBakuganId, 0xb, entries[1].mAttribute, 1, 0, 0, entries[1].mCharacterId == 0x15);
    const BattleCamRow *row = &gRealBakuPositions[entries[0].mBakuganId];
    s32 z0 = row->mZ;
    s32 y0 = row->mY;
    mPos[0].x = -0x1a000;
    mPos[0].y = y0;
    mPos[0].z = z0;
    mSide0EndX = row->mX;
    row = &gRealBakuPositions[entries[1].mBakuganId];
    s32 z1 = row->mZ;
    s32 y1 = row->mY;
    mPos[1].x = 0x1a000;
    mPos[1].y = y1;
    mPos[1].z = z1;
    mSide1EndX = -row->mX;
    char name[0x30];
    sprintf(name, "aura%02d", entries[0].mAttribute);
    LoadEffectGroup(mEffects, 0, name);
    sprintf(name, "aura%02d", entries[1].mAttribute);
    LoadEffectGroup(mEffects, 1, name);
    mAuraX = -1556;
    switch (skipMode) {
        case 1:
            mPos[0].x = mSide0EndX;
            mPos[1].x = mSide1EndX;
            mSide0ModelHidden = 0;
            mSide1ModelHidden = 0;
            CreateAuras();
            mFollowEnabled = 1;
        case 2:
            camera->SetFrameIndex(camera->mFrameCount);
            camera->ApplyPath();
            SnapshotCamera();
            break;
    }
}

BattleField3D::~BattleField3D() {
    FreeAuras(this);
    FreeEffectGroup(mEffects, 1);
    FreeEffectGroup(mEffects, 0);
    if (mSide1RealBaku) {
        delete mSide1RealBaku;
    }
    if (mSide0RealBaku) {
        delete mSide0RealBaku;
    }
    ModelLightGroup *lights = mLights;
    if (lights) {
        delete lights;
    }
    OS_Free(mCamFile);
    BattleMapObj *map = mMapObj;
    if (map) {
        delete map;
    }
    SpriteManager::Get().ResetSlots();
}

// The caller passes its BattleField3D, which the function doesn't use.
BOOL UpdateCameraPath(BattleField3D *field) {
    Camera *camera = gGameData.mBattlePlayers->mCamera;
    camera->AdvanceFrame(0);
    camera->ApplyPath();
    SnapshotCamera();
    return camera->mFrameIndex + 1 >= camera->mFrameCount;
}

void ShowModels(BattleField3D *obj) {
    obj->mSide0ModelHidden = 0;
    obj->mSide1ModelHidden = 0;
}

BOOL MoveToEndThenCreateAuras(BattleField3D *obj) {
    obj->mPos[1].x -= 0x1000;
    obj->mPos[0].x += 0x1000;
    BOOL reached = 0;
    BOOL done = 0;
    if (obj->mPos[0].x >= obj->mSide0EndX) {
        obj->mPos[0].x = obj->mSide0EndX;
        reached = 1;
    }
    if (obj->mPos[1].x <= obj->mSide1EndX) {
        if (reached) {
            done = 1;
        }
        obj->mPos[1].x = obj->mSide1EndX;
    }
    if (!done) {
        return 0;
    }
    obj->CreateAuras();
    obj->mFollowEnabled = 1;
    return 1;
}

BOOL MoveModelsThenHideOne(BattleField3D *obj) {
    BattleData *data = obj->mData;
    if (data->mEntries[0].mWon) {
        float a = 0.0f - obj->mMovePerFrame / 3.0f;
        obj->MoveModels(a, 0.0f - obj->mMovePerFrame);
    } else {
        obj->MoveModels(obj->mMovePerFrame, obj->mMovePerFrame / 3.0f);
    }
    obj->mMovePerFrame -= 1229.0f;
    if (obj->mMovePerFrame < -4096.0f) {
        obj->mMovePerFrame = 0;
    }
    if (obj->mMovePerFrame == 0.0f) {
        if (data->mEntries[0].mWon) {
            obj->mSide1ModelHidden = 1;
        } else {
            obj->mSide0ModelHidden = 1;
        }
        return 1;
    }
    return 0;
}

void BattleField3D::MoveModels(float side0Distance, float side1Distance) {
    mPos[0].x = (s32) ((float) mPos[0].x - side0Distance);
    mPos[1].x = (s32) ((float) mPos[1].x - side1Distance);
}

void BattleField3D::CreateAuras() {
    mAura[0] = StartEffect(mEffects, 0, 0, 0, 0);
    mAura[1] = StartEffect(mEffects, 1, 1, 0, 0);
    VecFx32 pos = gAuraCreatePosition;
    pos.x = mAuraX;
    SetEffectPosition(mEffects, mAura[0], &pos);
    pos.x = mAuraX + 0xccd;
    SetEffectPosition(mEffects, mAura[1], &pos);
}

void FreeAuras(BattleField3D *obj) {
    if (obj->mAura[0] != -1) {
        FreeEffect(obj->mEffects, obj->mAura[0]);
        obj->mAura[0] = -1;
    }
    if (obj->mAura[1] != -1) {
        FreeEffect(obj->mEffects, obj->mAura[1]);
        obj->mAura[1] = -1;
    }
}

void BattleField3D::FollowPushPercent(u32 percent) {
    if (percent < 0x14) {
        percent = 0x14;
    } else if (percent > 0x50) {
        percent = 0x50;
    }
    float k = 4.0f;
    float t = (float) (u8) (percent - 0x14) * k / 60.0f;
    float f;
    if (t > 0.0f) {
        f = 0.5f + 4096.0f * t;
    } else {
        f = 4096.0f * t - 0.5f;
    }
    s32 target = (s32) f - 0x2000;
    s32 delta = target - mFollowOffset;
    mPos[0].x += delta;
    mPos[1].x += delta;
    mAuraX += delta / 4;
    VecFx32 pos = gAuraFollowPosition;
    pos.x = mAuraX;
    if (mAura[0] != -1) {
        SetEffectPosition(mEffects, mAura[0], &pos);
    }
    if (mAura[1] != -1) {
        pos.x = mAuraX + 0xccd;
        SetEffectPosition(mEffects, mAura[1], &pos);
    }
    mFollowOffset = target;
}

void BattleField3D::Draw(u32 percent) {
    VecFx32 scale = gRealBakuScale;
    MtxFx43 mtx = gIdentityMtx43;
    if (mFollowEnabled) {
        FollowPushPercent(percent);
    }
    if (!mSide0ModelHidden) {
        MTX_SetTranslation43(&mtx, &mPos[0]);
        MTX_ApplyRotY43(&mtx, 0x3fff);
        mSide0RealBaku->mModel->AdvanceAnim();
        mSide0RealBaku->mModel->Draw(&mtx, &scale);
    }
    if (!mSide1ModelHidden) {
        mtx = gIdentityMtx43;
        MTX_SetTranslation43(&mtx, &mPos[1]);
        MTX_ApplyRotY43(&mtx, 0xc001);
        mSide1RealBaku->mModel->AdvanceAnim();
        mSide1RealBaku->mModel->Draw(&mtx, &scale);
    }
    mMapObj->Draw();
}
