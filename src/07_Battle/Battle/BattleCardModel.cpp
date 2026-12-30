#include "Battle/BattleCardModel.hpp"
#include <nitro/fx.h>

#include "Battle/BattleBase.hpp"
#include "Text/TextManager.hpp"
#include "Graphics/Effect.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/ModelResource.hpp"
#include "System/SoundManager.hpp"
#include "System/FileSystem.hpp"
#include "System/FrameTask.hpp"
#include "Graphics/SpriteManager.hpp"
#include "Graphics/Camera.hpp"

const ModelLightEntry gCardModelLights[4] = {
    {1, {0}, 0x7fff, {-0x733, -0xd9a, -0x3d7}},
    {0, {0}, 0, {0, 0, 0}},
    {0, {0}, 0, {0, 0, 0}},
    {0, {0}, 0, {0, 0, 0}},
};
const u8 gCardModelAnimDataIndices[16] = {0, 0xa, 1, 2, 0x63, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0};
const u8 gCardModelAnimLoops[16] = {0, 0, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0};
const u8 gCardModelCamNumbers[16] = {0, 0xa, 1, 2, 0x63, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0};

// Game system singleton (instance 0x020c1884, destructor 0x020219c0); this file reads only mWirelessWaitFrames.
class GameSystem {
public:
    /* 00 */ PAD(0x00, 0x15);
    /* 15 */ u8 mWirelessWaitFrames;
    /* 16 */ PAD(0x16, 0x18);
    /* 18 */

    ~GameSystem();

    static GameSystem &Get() {
        static GameSystem instance;
        return instance;
    }
};

#include <nitro/mi.h>
#include <nitro/os.h>
#include <stdio.h>

extern const u8 gCardModelAnimLoops[];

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

struct BattleCardModelKey {
    s32 mX;
    s32 mY;
};

// Whole number of frames in 20.12 fixed point, rounded (as a float, the caller converts).
static inline float FramesToFloat(u32 frames) {
    fx32 raw = frames << 12;
    if (frames != 0) {
        return (float) raw + 0.5f;
    }
    return (float) raw - 0.5f;
}

extern const u8 gBakuganNumbers[];
extern const BattleCardModelPart data_ov007_0227c8a0[2] = {
    {0, {0, 0, 0x3000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x78000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227c8f0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227c918[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227c940[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227c968[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227c990[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227c9b8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227c9e0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ca08[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ca30[2] = {
    {0, {0, 0, 0}, {0xc000, 0, 0xc000}, 0, {2}, "Bip01_Spine2", {0, 0, 0}},
    {0x32000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ca80[2] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x8c000, {0, 0, -0x14000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cad0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {6}, "Bip01_L_Calf", {0, 0, 0}},
    {0x8c000, {0, 0, -0x14000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cb20[1] = {
    {0x18000, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cb48[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cb70[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cb98[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cbc0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cbe8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cc10[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cc38[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cc60[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x6c000, {0, 0, -0x6000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ccb0[2] = {
    {0x9c000, {0, 0, -0x8000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x6f000, {0, 0, -0x14000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cd00[1] = {
    {0x16000, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cd28[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cd50[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cd78[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cda0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cdc8[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cdf0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ce18[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ce40[2] = {
    {0, {0, -0x333, 0x800}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0x14000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ce90[2] = {
    {0xbe000, {0, 0, -0x6000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x82000, {0, 0, -0x2000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cee0[1] = {
    {0, {0, 0, -0xa000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cf08[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cf30[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cf58[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cf80[1] = {
    {0, {0x1000, 0x333, 0x1000}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cfa8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cfd0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227cff8[1] = {
    {0, {0x1000, 0x333, 0x1000}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d020[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0x1e000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d070[2] = {
    {0x4d000, {0, 0, -0x5000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0x2000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d0c0[1] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d0e8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d110[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d138[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d160[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d188[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d1b0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d1d8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d200[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d250[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d278[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d2a0[1] = {
    {0, {0, 0x333, 0x2000}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d2c8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d2f0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d318[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d340[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d368[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d390[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0x5000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d3e0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0x1e000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d430[2] = {
    {0x78000, {0, 0, -0x8000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x64000, {0, 0, -0x1e000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d480[1] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d4a8[1] = {
    {0, {0, 0xa000, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d4d0[1] = {
    {0, {0, 0x12000, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d4f8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d520[1] = {
    {0, {0, 0xa000, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d548[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d570[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d598[1] = {
    {0, {0, 0xa000, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d5c0[2] = {
    {0, {0, 0x333, 0xa000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x35000, {0, 0, -0x5000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d610[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0xf000, {0, 0, -0x5000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d660[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d688[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d6b0[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d6d8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d700[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d728[1] = {
    {0, {0, 0x4cd, 0x3000}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d750[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d778[1] = {
    {0, {0, 0x333, 0x2000}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d7a0[2] = {
    {0, {0, 0, 0x5000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x66000, {0, 0, -0x5000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d7f0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x3e000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d840[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d868[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d890[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d8b8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d8e0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d908[1] = {
    {0, {0, 0x4cd, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d930[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d958[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d980[2] = {
    {0, {0, 0, 0x5000}, {0, 0, 0}, 0, {0}, 0, {0, 0, 0}},
    {0xc8000, {0, 0, -0x5000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227d9d0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {2}, "Bip01_L_Hand", {0, 0, 0}},
    {0x2a000, {0, 0, -0xa000}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227da20[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227da48[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 3, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227da70[1] = {
    {0, {-0x1000, 0x333, 0x4cd}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227da98[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dac0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dae8[1] = {
    {0, {-0x2800, 0x333, 0x5000}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227db10[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227db38[1] = {
    {0, {-0x2800, 0x333, 0x5000}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227db60[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x2c000, {0, 0, -0x2000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dbb0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x23000, {0, 0, -0x2000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dc00[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dc28[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dc50[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dc78[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dca0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dcc8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dcf0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dd18[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dd40[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x19000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dd90[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dde0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227de08[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227de30[1] = {
    {0, {0x2000, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227de58[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227de80[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dea8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ded0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227def8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227df20[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {0}, 0, {0, 0, 0}},
    {0xa0000, {0, 0, -0x2000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227df70[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0x2000}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dfc0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227dfe8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 3, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e010[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e038[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e060[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e088[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e0b0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e0d8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e100[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {0}, 0, {0, 0, 0}},
    {0x6e000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e150[1] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e178[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 3, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e1a0[1] = {
    {0, {-0x1000, 0xc000, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e1c8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e1f0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e218[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e240[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e268[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e290[2] = {
    {0, {0, 0, 0}, {0xc000, 0, 0xc000}, 4, {2}, "Bip01_Head", {0, 0, 0}},
    {0x41000, {0, 0, -0x2000}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e2e0[2] = {
    {0, {0, 0, 0x5000}, {0, 0, 0}, 0, {0}, 0, {0, 0, 0}},
    {0x82000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e330[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
    {0x37000, {0, 0, -0xa000}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e380[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e3a8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 3, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e3d0[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e3f8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e420[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e448[1] = {
    {0, {0, 0x333, 0x2000}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e470[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e498[1] = {
    {0, {0, 0x333, 0x2000}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e4c0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0xcd000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e510[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x5c000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e560[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e588[1] = {
    {0, {0, 0xa000, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e5b0[1] = {
    {0, {0, 0x8000, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e5d8[1] = {
    {0, {0, 0, -0xa000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e600[1] = {
    {0, {0, 0, -0xa000}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e628[1] = {
    {0, {0, 0xf000, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e650[1] = {
    {0, {0, -0x4cd, -0x3000}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e678[1] = {
    {0, {0, 0xa000, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e6a0[2] = {
    {0, {0, 0, -0x8000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x86000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e6f0[2] = {
    {0x8f000, {0, 0, -0x2000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x64000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e740[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e768[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e790[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e7b8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e7e0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e808[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e830[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e858[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e880[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x8a000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e8d0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e920[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e948[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e970[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e998[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e9c0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227e9e8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ea10[1] = {
    {0, {0, -0xb33, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ea38[1] = {
    {0, {0, 0, 0x1000}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ea60[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0xc8000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eab0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ead8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eb00[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eb28[1] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eb50[1] = {
    {0, {0, 0, -0xa000}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eb78[1] = {
    {0, {0, -0x800, -0x4000}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eba0[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 10, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ebc8[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ebf0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x66000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ec40[2] = {
    {0, {-0x1000, 0, -0x3000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0x14000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ec90[2] = {
    {0x82000, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x5a000, {0, 0, -0x1e000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ece0[1] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ed08[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ed30[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ed58[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ed80[1] = {
    {0xce000, {0, 0, -0x6000}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eda8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227edd0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227edf8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ee20[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 12, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ee48[2] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 1, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0x2000}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ee98[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eec0[1] = {
    {0, {0, 0, -0xb000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227eee8[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 4, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ef10[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
    {0x46000, {0, 0, -0xa000}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ef60[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ef88[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227efb0[1] = {
    {0, {0, 0x333, 0x3000}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227efd8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f000[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f028[1] = {
    {0, {0, 0x19a, 0x3000}, {0, 0, 0}, 12, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f050[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {0}, 0, {0, 0, 0}},
    {0x34000, {0, 0, -0xf000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f0a0[1] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f0c8[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f0f0[1] = {
    {0, {0, 0x333, 0x2800}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f118[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f140[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f168[1] = {
    {0, {0, 0x400, 0x219a}, {0, 0, 0}, 10, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f190[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f1b8[1] = {
    {0, {0, 0, 0x219a}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f1e0[2] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0x2000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f230[2] = {
    {0, {0, -0x1000, 0x1000}, {0xc000, 0, 0xc000}, 6, {6}, "Bip01_Head", {0, 0, 0}},
    {0x82000, {0, 0, -0xa000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f280[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x73000, {0, 0, -0x2000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f2d0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0x14000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f320[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f348[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f370[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f398[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f3c0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f3e8[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f410[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f438[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f460[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f4b0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {0}, 0, {0, 0, 0}},
    {0x32000, {0, 0, -0x2000}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f500[2] = {
    {0x77000, {0, 0, -0x8000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x3c000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f550[1] = {
    {0, {0, 0, -0x7000}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f578[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 7, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f5a0[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f5c8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f5f0[1] = {
    {0, {0, 0x4cd, 0}, {0, 0, 0}, 10, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f618[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f640[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f668[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f690[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
    {0x1e000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f6e0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0x14000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f730[2] = {
    {0xb6000, {0, 0, -0x2000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x7f000, {0, 0, -0x14000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f780[1] = {
    {0, {0, 0, -0x1b000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f7a8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f7d0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f7f8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f820[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f870[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f898[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f8c0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f8e8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f910[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {0}, 0, {0, 0, 0}},
    {0xad000, {0, 0, -0x2000}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f960[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f988[1] = {
    {0, {0, 0x19000, -0xa000}, {0, 0, 0}, 7, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f9b0[1] = {
    {0, {0, 0x32000, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227f9d8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fa00[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fa28[1] = {
    {0, {0, 0x19000, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fa50[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fa78[1] = {
    {0, {0, 0x19000, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227faa0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0x2000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227faf0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
    {0, {0, 0, 0}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fb40[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 10, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fb68[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fb90[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fbb8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fbe0[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fc08[1] = {
    {0, {0, 0x19a, 0x5000}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fc30[1] = {
    {0, {0, 0, -0xa000}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fc58[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x8a000, {0, 0, -0x6000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fca8[1] = {
    {0, {0, 0, -0x7000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fcd0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x15000, {0, 0, -0x6000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fd20[2] = {
    {0, {-0x666, -0x1800, 0}, {0xc000, 0, 0xc000}, 6, {6}, "Bip01_Head", {0x7800, 0, 0}},
    {0x78000, {0, 0, -0x6000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fd70[2] = {
    {0, {0, -0x19a, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x82000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fdc0[2] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x3f000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fe10[1] = {
    {0, {0, 0, -0x4000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fe38[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fe60[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fe88[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227feb0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fed8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ff00[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ff28[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ff50[2] = {
    {0, {-0x666, -0x1800, 0}, {0xc000, 0, 0xc000}, 6, {6}, "Bip01_Head_R", {0, 0, 0}},
    {0x79000, {0, 0, -0x2000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227ffa0[2] = {
    {0, {0x3000, 0, 0x2000}, {0, 0, 0}, 0, {0}, 0, {0, 0, 0}},
    {0x5e000, {0, 0, -0x6000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_0227fff0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
    {0x43000, {0, 0, -0x6000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280040[1] = {
    {0, {0, 0, -0xa000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280068[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280090[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022800b8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022800e0[1] = {
    {0, {0, 0x99a, 0}, {0, 0, 0}, 10, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280108[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280130[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280158[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280180[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
    {0x5c000, {0, 0, -0xa000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022801d0[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 10, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022801f8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280220[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280248[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280270[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280298[1] = {
    {0, {0, 0x333, 0x1000}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022802c0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022802e8[2] = {
    {0, {0, 0, 0x5000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x5f000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280338[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0xf000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280388[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022803b0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
    {0x35000, {0, 0, -0xa000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280400[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x78000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280450[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x4b000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022804a0[1] = {
    {0x5000, {0, 0, -0x2000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022804c8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022804f0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280518[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280540[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280568[1] = {
    {0, {0, 0x5000, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280590[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022805b8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022805e0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
    {0x5f000, {0, 0, -0xa000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280630[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x5a000, {0, 0, -0x5000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280680[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x44000, {0, 0, -0x5000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022806d0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022806f8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280720[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280748[1] = {
    {0, {0, 0, -0xa000}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280770[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280798[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022807c0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022807e8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280810[2] = {
    {0, {0, 0, 0}, {0xc000, 0x4000, 0}, 6, {6}, "Bip01_Spine", {0, 0, 0}},
    {0x52000, {0, 0, -0xa000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280860[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {0}, 0, {0, 0, 0}},
    {0xb3000, {0, 0, -0x5000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022808b0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
    {0, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280900[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280928[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280950[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280978[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022809a0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022809c8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022809f0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280a18[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280a40[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
    {0x77000, {0, 0, -0xa000}, {0, 0, 0}, 13, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280a90[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {0}, 0, {0, 0, 0}},
    {0xa5000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280ae0[1] = {
    {0, {0, 0, -0x2000}, {0, 0, 0}, 2, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280b08[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 3, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280b30[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280b58[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280b80[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280ba8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280bd0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280bf8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280c20[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
    {0x7e000, {0, 0, -0xa000}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280c70[2] = {
    {0, {0, 0, -0xc000}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
    {0x32000, {0, 0, -0xa000}, {0, 0, 0}, 13, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280cc0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x85000, {0, 0, -0x14000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280d10[2] = {
    {0x7d000, {0, 0, -0x6000}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x5b000, {0, 0, -0x14000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280d60[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280d88[1] = {
    {0, {0, 0x266, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280db0[1] = {
    {0, {0, 0x19a, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280dd8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280e00[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280e28[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280e50[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280e78[1] = {
    {0, {0, 0x266, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280ea0[2] = {
    {0x96000, {0, 0, -0x5e66}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x5b000, {0, 0, -0x14000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280ef0[2] = {
    {0, {0, 0, 0x5000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x1b000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280f40[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280f68[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280f90[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 6, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280fb8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02280fe0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281008[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 9, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281030[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281058[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281080[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x62000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022810d0[2] = {
    {0, {0, 0, 0}, {0xc000, 0, 0xc000}, 12, {6}, "Bip01_Head", {0, 0, 0}},
    {0x3c000, {0, 0, -0xa000}, {0, 0, 0}, 13, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281120[2] = {
    {0, {0, 0, 0x5000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x3f000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281170[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281198[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022811c0[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022811e8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281210[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281238[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281260[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281288[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022812b0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x41000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281300[2] = {
    {0, {0, 0, 0}, {0xc000, 0, 0xc000}, 6, {6}, "Bip01_Head", {0, 0, 0}},
    {0x6f000, {0, 0, -0x2000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281350[2] = {
    {0, {0, 0, 0xa000}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0x7c000, {0, 0, -0xa000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022813a0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022813c8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022813f0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281418[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281440[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281468[1] = {
    {0, {0, 0x666, 0}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281490[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022814b8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022814e0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x37000, {0, 0, -0x2000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281530[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
    {0, {0, 0, 0}, {0xc000, 0, 0xc000}, 7, {6}, "Bip01_R_Hand", {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281580[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0x2000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022815d0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 6, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022815f8[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 7, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281620[1] = {
    {0, {0, 0x333, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281648[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281670[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281698[1] = {
    {0, {0x2800, 0x4cd, 0x5000}, {0, 0, 0}, 11, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022816c0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022816e8[1] = {
    {0, {0x2800, 0x333, 0x5000}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281710[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0x53000, {0, 0, -0xa000}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281760[2] = {
    {0x74000, {0, 0, -0xa000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
    {0xfc000, {0, 0, -0xa000}, {0, 0, 0}, 5, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022817b0[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 2, {0}, 0, {0, 0, 0}},
    {0, {0, 0, -0x14000}, {0, 0, 0}, 3, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281800[2] = {
    {0, {0, 0, 0}, {0, 0, 0}, 0, {4}, 0, {0, 0, 0}},
    {0, {0, 0, 0}, {0, 0, 0}, 1, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281850[1] = {
    {0, {0, 0, -0x7000}, {0, 0, 0}, 4, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281878[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 5, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022818a0[2] = {
    {0x7b000, {0, -0x28c3, 0x158b}, {0xc000, 0xfc21, 0xc000}, 6, {6}, "Bip01_Head", {0x1000, -0x1000, 0}},
    {0x67000, {0, 0, -0x14000}, {0, 0, 0}, 7, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022818f0[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 8, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281918[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 9, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281940[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 10, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281968[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 11, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_02281990[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 12, {4}, 0, {0, 0, 0}},
};
extern const BattleCardModelPart data_ov007_022819b8[1] = {
    {0, {0, 0, 0}, {0, 0, 0}, 13, {0}, 0, {0, 0, 0}},
};
extern const BattleCardModelKey data_ov007_0227c448[41] = {
    {-0x800, 0}, {-0x800, 0}, {-0x800, 0}, {-0x800, 0}, {0, 0},   {0, 0},      {0, 0},      {0, 0},      {-0x666, 0},
    {-0x666, 0}, {-0x666, 0}, {-0x666, 0}, {0, 0},      {0, 0},   {0, 0},      {0, 0},      {-0x4cd, 0}, {-0x4cd, 0},
    {-0x4cd, 0}, {-0x4cd, 0}, {0, 0},      {0, 0},      {0, 0},   {0, 0},      {-0x333, 0}, {-0x333, 0}, {-0x333, 0},
    {-0x333, 0}, {0, 0},      {0, 0},      {0, 0},      {0, 0},   {-0x19a, 0}, {-0x19a, 0}, {-0x19a, 0}, {-0x19a, 0},
    {0, 0},      {0, 0},      {0, 0},      {0, 0},      {-1, -1},
};
extern const BattleCardModelKey data_ov007_0227c590[49] = {
    {-0xb33, 0}, {-0xb33, 0}, {-0xb33, 0}, {-0xb33, 0}, {0, 0},      {0, 0},      {0, 0},      {0, 0},      {-0x99a, 0},
    {-0x99a, 0}, {-0x99a, 0}, {-0x99a, 0}, {0, 0},      {0, 0},      {0, 0},      {0, 0},      {-0x666, 0}, {-0x666, 0},
    {-0x666, 0}, {-0x666, 0}, {0, 0},      {0, 0},      {0, 0},      {0, 0},      {-0x4cd, 0}, {-0x4cd, 0}, {-0x4cd, 0},
    {-0x4cd, 0}, {0, 0},      {0, 0},      {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {-0x333, 0}, {-0x333, 0},
    {0, 0},      {0, 0},      {0, 0},      {0, 0},      {-0x19a, 0}, {-0x19a, 0}, {-0x19a, 0}, {-0x19a, 0}, {0, 0},
    {0, 0},      {0, 0},      {0, 0},      {-1, -1},
};
extern const BattleCardModelKey data_ov007_0227c718[49] = {
    {-0x1800, 0}, {-0x1800, 0}, {-0x1800, 0}, {-0x1800, 0}, {0, 0},       {0, 0},      {0, 0},
    {0, 0},       {-0x1333, 0}, {-0x1333, 0}, {-0x1333, 0}, {-0x1333, 0}, {0, 0},      {0, 0},
    {0, 0},       {0, 0},       {-0xe66, 0},  {-0xe66, 0},  {-0xe66, 0},  {-0xe66, 0}, {0, 0},
    {0, 0},       {0, 0},       {0, 0},       {-0x99a, 0},  {-0x99a, 0},  {-0x99a, 0}, {-0x99a, 0},
    {0, 0},       {0, 0},       {0, 0},       {0, 0},       {-0x4cd, 0},  {-0x4cd, 0}, {-0x4cd, 0},
    {-0x4cd, 0},  {0, 0},       {0, 0},       {0, 0},       {0, 0},       {-0x19a, 0}, {-0x19a, 0},
    {-0x19a, 0},  {-0x19a, 0},  {0, 0},       {0, 0},       {0, 0},       {0, 0},      {-1, -1},
};
extern const BattleCardModelKey data_ov007_022819e0[97] = {
    {-0x2000, 0}, {-0x2000, 0}, {-0x2000, 0}, {-0x2000, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x1800, 0}, {-0x1800, 0}, {-0x1800, 0}, {-0x1800, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x1000, 0}, {-0x1000, 0}, {-0x1000, 0}, {-0x1000, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0xe66, 0},  {-0xe66, 0},  {-0xe66, 0},  {-0xe66, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0xccd, 0},  {-0xccd, 0},  {-0xccd, 0},  {-0xccd, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0xb33, 0},  {-0xb33, 0},  {-0xb33, 0},  {-0xb33, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x99a, 0},  {-0x99a, 0},  {-0x99a, 0},  {-0x99a, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x800, 0},  {-0x800, 0},  {-0x800, 0},  {-0x800, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x666, 0},  {-0x666, 0},  {-0x666, 0},  {-0x666, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x4cd, 0},  {-0x4cd, 0},  {-0x4cd, 0},  {-0x4cd, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x333, 0},  {-0x333, 0},  {-0x333, 0},  {-0x333, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x19a, 0},  {-0x19a, 0},  {-0x19a, 0},  {-0x19a, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-1, -1},
};
extern const BattleCardModelKey data_ov007_02281ce8[97] = {
    {-0x12000, 0}, {-0x12000, 0}, {-0x12000, 0}, {-0x12000, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x10000, 0}, {-0x10000, 0}, {-0x10000, 0}, {-0x10000, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0xe000, 0},  {-0xe000, 0},  {-0xe000, 0},  {-0xe000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0xc000, 0},  {-0xc000, 0},  {-0xc000, 0},  {-0xc000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0xa000, 0},  {-0xa000, 0},  {-0xa000, 0},  {-0xa000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x8000, 0},  {-0x8000, 0},  {-0x8000, 0},  {-0x8000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x6000, 0},  {-0x6000, 0},  {-0x6000, 0},  {-0x6000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x4000, 0},  {-0x4000, 0},  {-0x4000, 0},  {-0x4000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x3000, 0},  {-0x3000, 0},  {-0x3000, 0},  {-0x3000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x2000, 0},  {-0x2000, 0},  {-0x2000, 0},  {-0x2000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x1000, 0},  {-0x1000, 0},  {-0x1000, 0},  {-0x1000, 0},  {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-0x800, 0},   {-0x800, 0},   {-0x800, 0},   {-0x800, 0},   {0, 0}, {0, 0}, {0, 0}, {0, 0},
    {-1, -1},
};
extern const BattleCardModelKey data_ov007_02281ff0[101] = {
    {-0xcd, 0},  {-0xcd, 0},  {0, 0},      {0, 0},      {-0x19a, 0}, {-0x19a, 0}, {0, 0},      {0, 0},      {-0x333, 0},
    {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0},
    {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},
    {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},
    {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0},
    {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0},
    {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},
    {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},
    {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0}, {-0x333, 0}, {0, 0},      {0, 0},      {-0x333, 0},
    {-0x333, 0}, {0, 0},      {0, 0},      {-0x19a, 0}, {-0x19a, 0}, {0, 0},      {0, 0},      {-0x19a, 0}, {-0x19a, 0},
    {0, 0},      {0, 0},      {-0xcd, 0},  {-0xcd, 0},  {0, 0},      {0, 0},      {-0xcd, 0},  {-0xcd, 0},  {0, 0},
    {0, 0},      {-1, -1},
};
extern const u32 data_ov007_0227c0d0[5] = {0x1b, 0x1c, 0x1e, 0x1ee, 0x1d};
extern const u32 data_ov007_0227c0e4[5] = {0x98, 0x99, 0x9b, 0x1ee, 0x9a};
extern const u32 data_ov007_0227c0f8[5] = {0x1f, 0x20, 0x22, 0x1ee, 0x21};
extern const u32 data_ov007_0227c10c[5] = {0x6e, 0x6f, 0x70, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c120[5] = {0x9c, 0x9d, 0x9f, 0x1ee, 0x9e};
extern const u32 data_ov007_0227c134[5] = {0x45, 0x46, 0x48, 0x1ee, 0x47};
extern const u32 data_ov007_0227c148[5] = {0x71, 0x72, 0x73, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c15c[5] = {0x77, 0x78, 0x79, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c170[5] = {0x23, 0x24, 0x26, 0x1ee, 0x25};
extern const u32 data_ov007_0227c184[5] = {0x27, 0x28, 0x2a, 0x1ee, 0x29};
extern const u32 data_ov007_0227c198[5] = {0x7d, 0x7e, 0x7f, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c1ac[5] = {0x2f, 0x30, 0x31, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c1c0[5] = {0x32, 0x33, 0x34, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c1d4[5] = {0x83, 0x84, 0x85, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c1e8[5] = {0x35, 0x36, 0x38, 0x1ee, 0x37};
extern const u32 data_ov007_0227c1fc[5] = {0x39, 0x3a, 0x3c, 0x1ee, 0x3b};
extern const u32 data_ov007_0227c210[5] = {0x2b, 0x2c, 0x2e, 0x1ee, 0x2d};
extern const u32 data_ov007_0227c224[5] = {0x80, 0x81, 0x82, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c238[5] = {0x3d, 0x3e, 0x40, 0x1ee, 0x3f};
extern const u32 data_ov007_0227c24c[5] = {0x86, 0x87, 0x88, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c260[5] = {0x41, 0x42, 0x44, 0x1ee, 0x43};
extern const u32 data_ov007_0227c274[5] = {0x89, 0x8a, 0x8b, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c288[5] = {0xa4, 0xa5, 0xa7, 0x1ee, 0xa6};
extern const u32 data_ov007_0227c29c[5] = {0x49, 0x4a, 0x4c, 0x1ee, 0x4b};
extern const u32 data_ov007_0227c2b0[5] = {0xa0, 0xa1, 0xa3, 0x1ee, 0xa2};
extern const u32 data_ov007_0227c2c4[5] = {0x74, 0x75, 0x76, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c2d8[5] = {0x8c, 0x8d, 0x8e, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c2ec[5] = {0x4d, 0x4e, 0x50, 0x1ee, 0x4f};
extern const u32 data_ov007_0227c300[5] = {0x51, 0x52, 0x54, 0x1ee, 0x53};
extern const u32 data_ov007_0227c314[5] = {0x8f, 0x90, 0x91, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c328[5] = {0x55, 0x56, 0x58, 0x1ee, 0x57};
extern const u32 data_ov007_0227c33c[5] = {0x7a, 0x7b, 0x7c, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c350[5] = {0x59, 0x5a, 0x5c, 0x1ee, 0x5b};
extern const u32 data_ov007_0227c364[5] = {0x92, 0x93, 0x94, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c378[5] = {0x5d, 0x5e, 0x60, 0x1ee, 0x5f};
extern const u32 data_ov007_0227c38c[5] = {0x61, 0x62, 0x64, 0x1ee, 0x63};
extern const u32 data_ov007_0227c3a0[5] = {0x68, 0x69, 0x6a, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c3b4[5] = {0x6b, 0x6c, 0x6d, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c3c8[5] = {0x65, 0x66, 0x67, 0x1ee, 0x1ee};
extern const u32 data_ov007_0227c3dc[5] = {0x95, 0x96, 0x97, 0x1ee, 0x1ee};
extern const BattleCardModelEntry data_ov007_02282318[66] = {
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022817b0, 0x91, 0xf5, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f050, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ee48, 0x57, 0xbb, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f280, 0x57, 0xbb, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ec40, 0x9a, 0xb4, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ca80, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227cc60, 0xbc, 0xf0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f4b0, 0x32, 0x96, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280cc0, 0xab, 0xf0, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f6e0, 0x64, 0xc8, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f910, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227fc58, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227fd70, 0xa0, 0xf0, (u32) data_ov007_02281ff0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ffa0, 0xa0, 0xdd, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022802e8, 0x5f, 0xd7, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280400, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280630, 0xd8, 0xfa, (u32) data_ov007_0227c448},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280860, 0xb4, 0xfb, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280a90, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ce40, 0xb2, 0x116, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227c8a0, 0xa0, 0xdc, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d020, 0x7c, 0xe0, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d200, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d3e0, 0x3e7, 0x3e7, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d5c0, 0xbc, 0xf0, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d7a0, 0x93, 0xf0, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d980, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e6a0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227db60, 0xaf, 0xc8, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227dd40, 0xa8, 0xf0, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227df20, 0xd3, 0xf0, (u32) data_ov007_02281ff0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e100, 0x78, 0xc3, (u32) data_ov007_02281ff0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e2e0, 0x89, 0xe1, (u32) data_ov007_02281ff0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e4c0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e880, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ea60, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280ef0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281120, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281350, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281580, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02282738[66] = {
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281800, 0x5f, 0x72, (u32) data_ov007_0227c590},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f1e0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ee98, 0x76, 0x84, (u32) data_ov007_0227c590},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f2d0, 0x5f, 0x89, (u32) data_ov007_0227c718},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ec90, 0x82, 0x8c, (u32) data_ov007_0227c590},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227cad0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ccb0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f500, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280d10, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f730, 0xb6, 0xdc, (u32) data_ov007_02281ce8},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227faa0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227fcd0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227fdc0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227fff0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280338, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280450, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280680, 0x76, 0x99, (u32) data_ov007_0227c448},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022808b0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280c70, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ce90, 0xb2, 0xdd, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ca30, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d070, 0x4d, 0x66, (u32) data_ov007_0227c448},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d390, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d430, 0x7a, 0x91, (u32) data_ov007_0227c590},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d610, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d7f0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227d9d0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e6f0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227dbb0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227dd90, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227df70, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e290, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e330, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e510, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227e8d0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ebf0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281080, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022812b0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022814e0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281710, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02282b58[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281850, 0, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f0a0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eec0, 0, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f320, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ece0, 0, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cb20, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cd00, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f550, 0, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280d60, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f780, 0, 0x30, (u32) data_ov007_0227c718},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f960, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fca8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fe10, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280040, 0, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280388, 0, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022804a0, 5, 0x2b, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022806d0, 0, 0x1a, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280900, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280ae0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cee0, 0, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227c8f0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d0c0, 5, 0x23, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d250, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d480, 0, 0x14, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d660, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d840, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227da20, 0, 0x28, (u32) data_ov007_02281ff0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e740, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dc00, 0, 0x1e, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dde0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dfc0, 0, 0x1d, (u32) data_ov007_0227c448},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e150, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e380, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e560, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e920, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eab0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280f40, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281170, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022813a0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022815d0, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02282f78[66] = {
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0x3e7, 0x30, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0x3e7, 0x30, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x30, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},        {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0}, {0, 0, {0}, 0, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02283398[66] = {
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022818a0, 0xdc, 0xf1, (u32) data_ov007_0227c590},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f230, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ef10, 0x3e7, 0x3e7, (u32) data_ov007_0227c448},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f460, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ed80, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 0, {0}, 0, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0x3e7, 0x30, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f690, 0x1b, 0x49, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280ea0, 0x96, 0xb4, (u32) data_ov007_022819e0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227f820, 0x239, 0x258, (u32) data_ov007_0227c590},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227faf0, 0x3e7, 0x30, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227fd20, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_0227ff50, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280180, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022803b0, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022805e0, 0x86, 0xb4, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280810, 0x3e7, 0x28, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280a40, 0x3e7, 0x30, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02280c20, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_022810d0, 0x57, 0xb4, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281300, 0x3e7, 0x30, 0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281530, 0, 0x7c, (u32) data_ov007_02281ff0},
    {0, 2, {0}, (BattleCardModelPart *) data_ov007_02281760, 0x3e7, 0x30, 0},
};
extern const BattleCardModelEntry data_ov007_022837b8[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281878, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f0c8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eee8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f348, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ed08, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cb48, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cd28, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f578, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280d88, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f7a8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f988, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fbe0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fe38, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280068, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280270, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022804c8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022806f8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280928, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280b08, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cf08, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227c918, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d0e8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d278, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d4a8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d688, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d868, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227da48, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e768, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dc28, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227de08, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dfe8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e178, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e3a8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e588, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e948, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ead8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280f68, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281198, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022813c8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022815f8, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02283bd8[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022818f0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f0f0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ef60, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f370, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ed30, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cb70, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cd50, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f5a0, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280db0, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f7d0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f9b0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fc08, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fe60, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280090, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280298, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280518, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280720, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280950, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280b30, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cf30, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227c940, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d110, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d2a0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d4d0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d6b0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d890, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227da70, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e790, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dc50, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227de30, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e010, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e1a0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e3d0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e5b0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e970, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eb00, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280f90, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022811c0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281418, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281620, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02283ff8[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281918, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f118, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ef88, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f398, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ed58, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cb98, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cd78, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f5c8, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280dd8, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f7f8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f9d8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fc30, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fe88, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022800b8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022802c0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022804f0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280748, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280978, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280b58, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cf58, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227c968, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d138, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d2c8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d4f8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d6d8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d8b8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227da98, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e7b8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dc78, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227de58, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e038, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e1c8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e3f8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e5d8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e998, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eb28, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280fb8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022811e8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022813f0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281648, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02284418[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281878, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f0c8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eee8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f348, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ed08, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cb48, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cd28, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f578, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280d88, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f7a8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f988, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fbe0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fe38, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280068, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280270, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022804c8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022806f8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280928, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280b08, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cf08, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227c918, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d0e8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d278, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d4a8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d688, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d868, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227da48, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e768, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dc28, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227de08, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dfe8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e178, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e3a8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e588, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e948, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ead8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280f68, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281198, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022813c8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022815f8, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02284838[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281968, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f140, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227efd8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f3c0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227edd0, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cbc0, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cda0, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f618, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280e00, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f898, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fa00, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fb68, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227feb0, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280108, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022801f8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280540, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280770, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022809a0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280b80, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cfa8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227c990, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d188, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d2f0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d548, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d700, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d8e0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dac0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e7e0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dca0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227de80, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e060, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e1f0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e420, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e600, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e9c0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eb50, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280fe0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281210, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281440, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281670, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02284c58[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281940, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f168, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227efb0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f3e8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eda8, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cbe8, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cdc8, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f5f0, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280e28, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f870, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fa28, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fb40, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fed8, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022800e0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022801d0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280568, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280798, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022809c8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280ba8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cf80, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227c9b8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d160, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d318, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d520, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d728, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d908, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dae8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e808, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dcc8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dea8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e088, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e218, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e448, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e628, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e9e8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eba0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281008, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281238, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281468, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281698, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02285078[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281990, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f190, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f000, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f410, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227edf8, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cc10, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cdf0, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f640, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280e50, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f8c0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fa50, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fb90, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ff00, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280130, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280220, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280590, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022807c0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022809f0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280bd0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cfd0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227c9e0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d1b0, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d340, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d570, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d750, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d930, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227db10, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e830, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dcf0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ded0, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e0b0, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e240, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e470, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e650, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ea10, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227eb78, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281030, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281260, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281490, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022816c0, 0x3e7, 0x28, 0},
};
extern const BattleCardModelEntry data_ov007_02285498[66] = {
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022819b8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f1b8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f028, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f438, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ee20, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cc38, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ce18, 0x3e7, 0x28, (u32) data_ov007_0227c448},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f668, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280e78, 0x3e7, 0x30, (u32) data_ov007_0227c590},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227f8e8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fa78, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227fbb8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ff28, 0x3e7, 0x30, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280158, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280248, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022805b8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022807e8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280a18, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02280bf8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227cff8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ca08, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d1d8, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d368, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d598, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d778, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227d958, 0x3e7, 0x30, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227db38, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e858, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227dd18, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227def8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e0d8, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e268, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e498, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227e678, 0x3e7, 0x28, 0},
    {0, 0, {0}, 0, 0, 0, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ea38, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_0227ebc8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281058, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_02281288, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022814b8, 0x3e7, 0x28, 0},
    {0, 1, {0}, (BattleCardModelPart *) data_ov007_022816e8, 0x3e7, 0x28, 0},
};
BattleCardModelEntry *gCardModelEntryTables[13] = {
    (BattleCardModelEntry *) data_ov007_02282318, (BattleCardModelEntry *) data_ov007_02282738,
    (BattleCardModelEntry *) data_ov007_02282b58, (BattleCardModelEntry *) data_ov007_02282f78,
    (BattleCardModelEntry *) data_ov007_02283398, (BattleCardModelEntry *) data_ov007_022837b8,
    (BattleCardModelEntry *) data_ov007_02283bd8, (BattleCardModelEntry *) data_ov007_02283ff8,
    (BattleCardModelEntry *) data_ov007_02284418, (BattleCardModelEntry *) data_ov007_02284838,
    (BattleCardModelEntry *) data_ov007_02284c58, (BattleCardModelEntry *) data_ov007_02285078,
    (BattleCardModelEntry *) data_ov007_02285498,
};
extern MtxFx43 gIdentityMtx43;
extern const u8 gCardModelAnimDataIndices[];
extern const u8 gCardModelCamNumbers[];
extern const ModelLightEntry gCardModelLights[];
u32 *gCardModelFrameTaskIds[66] = {
    (u32 *) data_ov007_0227c0d0,
    (u32 *) data_ov007_0227c0f8,
    0,
    0,
    (u32 *) data_ov007_0227c170,
    (u32 *) data_ov007_0227c184,
    (u32 *) data_ov007_0227c210,
    (u32 *) data_ov007_0227c1ac,
    (u32 *) data_ov007_0227c1c0,
    (u32 *) data_ov007_0227c1e8,
    (u32 *) data_ov007_0227c1fc,
    (u32 *) data_ov007_0227c238,
    (u32 *) data_ov007_0227c260,
    (u32 *) data_ov007_0227c134,
    (u32 *) data_ov007_0227c29c,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    (u32 *) data_ov007_0227c2ec,
    (u32 *) data_ov007_0227c300,
    (u32 *) data_ov007_0227c328,
    (u32 *) data_ov007_0227c350,
    (u32 *) data_ov007_0227c378,
    (u32 *) data_ov007_0227c38c,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    (u32 *) data_ov007_0227c3c8,
    (u32 *) data_ov007_0227c3a0,
    (u32 *) data_ov007_0227c3b4,
    (u32 *) data_ov007_0227c10c,
    (u32 *) data_ov007_0227c148,
    (u32 *) data_ov007_0227c2c4,
    (u32 *) data_ov007_0227c15c,
    (u32 *) data_ov007_0227c33c,
    (u32 *) data_ov007_0227c198,
    (u32 *) data_ov007_0227c224,
    (u32 *) data_ov007_0227c1d4,
    (u32 *) data_ov007_0227c24c,
    0,
    (u32 *) data_ov007_0227c274,
    0,
    0,
    0,
    (u32 *) data_ov007_0227c2d8,
    0,
    (u32 *) data_ov007_0227c314,
    0,
    (u32 *) data_ov007_0227c364,
    (u32 *) data_ov007_0227c3dc,
    (u32 *) data_ov007_0227c0e4,
    (u32 *) data_ov007_0227c120,
    (u32 *) data_ov007_0227c2b0,
    (u32 *) data_ov007_0227c288,
};

extern "C" s32 FindDictIndexByName(void *dict, const char *name);
extern "C" void MTX_ApplyRotX43(MtxFx43 *m, u16 angle);
extern "C" void MTX_ApplyRotY43(MtxFx43 *m, u16 angle);
extern "C" void MTX_ApplyRotZ43(MtxFx43 *m, u16 angle);
extern "C" void MTX_SetTranslation43(MtxFx43 *m, VecFx32 *v);
extern "C" void MTX_Concat43(MtxFx43 *a, MtxFx43 *b, MtxFx43 *out);
extern "C" void MTX_Inverse43(MtxFx43 *src, MtxFx43 *dst);
extern "C" void MTX_MultVec33(VecFx32 *vec, MtxFx33 *m, VecFx32 *out);
extern "C" s32 FX_AsinIdx(s32 value);
extern "C" s32 FX_AcosIdx(s32 value);
extern "C" void func_020122f4(char *dst, const char *name);

BattleCardModel::BattleCardModel(EffectManager *effects, Camera *camera, u32 a, u32 b, u32 c, u32 d) : SceneBase(2, 0) {
    mEffects = effects;
    mCamera = camera;
    mUseRealb20 = d;
    mTextBuffer = 0;
    mTextBuffer2 = 0;
    mTextBufferSize = 0;
    mGlyphCount = 0;
    mTextWidth = 0;
    if (a == 4) {
        switch (b) {
            case 4:
            case 5:
            case 6:
                a = 1;
                break;
            default:
                if ((b >= 0x13) & (b <= 0x23)) {
                    a = 1;
                }
                break;
        }
    }
    Init(a, b, *(u8 *) &c); // narrow read of a stack argument (placeholder, see docs/decompiling.md)
}

void BattleCardModel::Init(u32 type, u32 id, u32 c) {
    mAnimRestarted = 0;
    mBakuganId = id;
    u8 charId = gBakuganNumbers[id];
    mVariant = c;
    mType = type;
    mId = charId;
    BattleCardModelEntry *entry = gCardModelEntryTables[mType] + charId;
    mEntry = entry;
    mCurrentCamKey = entry->mCamKeys;
    mParts = mEntry->mParts;
    mCount = mEntry->mCount;
    mBaku = 0;
    mCamFile = 0;
    mLights = 0;
    mState = 0;
    MI_CpuClear8(mHandles, 5);
    mUnk_96 = 0;
    mLastFrame = 0;
}

BattleCardModel::~BattleCardModel() {
    ModelLightGroup *lights = mLights;
    if (lights) {
        delete lights;
    }
    if (mBaku) {
        delete mBaku;
    }
    if (mTextBuffer) {
        OS_Free(mTextBuffer);
    }
    if (mTextBuffer2) {
        OS_Free(mTextBuffer2);
    }
    if (mCamFile) {
        OS_Free(mCamFile);
    }
    FreeEffectGroup(mEffects, 0);
    FreeEffectGroup(mEffects, 1);
}

void BattleCardModel::Update() {
    mPasses = GameSystem::Get().mWirelessWaitFrames + 1;
    mEffects->SetPasses(mPasses);
    mUnk_96 = 0;
    u8 state;
    u8 i = 0;
    do {
        state = mState;
        if (UpdateState()) {
            RequestScene(1);
            mFinished = 1;
            return;
        }
        i++;
    } while (i < mPasses);
    switch (state) {
        case 0:
        case 1:
            break;
        case 2:
        case 3: {
            MtxFx43 mtx = gIdentityMtx43;
            VecFx32 scale = {0x1000, 0x1000, 0x1000};
            mBaku->mModel->Draw(&mtx, &scale);
            DrawName();
            UpdateEffects();
            break;
        }
    }
}

BOOL BattleCardModel::UpdateState() {
    switch (mState) {
        case 0:
            SpriteManager::Get();
            SpriteManager::sFade[0] = FADE_MODE_HOLD;
            SpriteManager::sBrightness[0] = -16;
            LoadNameText();
            LoadGraphics();
            mState++;
            break;
        case 1:
            StartSeqArcOrChannel();
            SpriteManager::Get();
            SpriteManager::sFade[0] = FADE_MODE_TO_ZERO;
            mState++;
            break;
        case 2:
            if (gCardModelAnimLoops[mType] != 0) {
                if (!mBaku->mModel->AdvanceAnim()) {
                    mBaku->mModel->StartAnim(0, 0);
                    mBaku->mModel->SetAnimFrame((s32) FramesToFloat(mEntry->mRestartFrame));
                    mAnimRestarted = 1;
                }
                mCamera->AdvanceFrame(1);
            } else {
                if (!mBaku->mModel->AdvanceAnim()) {
                    mState++;
                }
                if (mBaku->mModel->GetAnimFrame() >= mLastFrame) {
                    SpriteManager::Get();
                    if (SpriteManager::sFade[0] <= FADE_MODE_HOLD) {
                        SpriteManager::Get();
                        SpriteManager::sFade[0] = FADE_MODE_DOWN;
                    } else {
                        s8 brightness = -(s8) ((mBaku->mModel->GetAnimFrame() - mLastFrame) >> 12);
                        if (brightness < -16) {
                            brightness = -16;
                        }
                        SpriteManager::Get();
                        SpriteManager::sFade[0] = FADE_MODE_HOLD;
                        SpriteManager::sBrightness[0] = brightness;
                        SpriteManager::Get();
                        SpriteManager::sFade[0] = FADE_MODE_DOWN;
                    }
                }
                mCamera->AdvanceFrame(0);
            }
            mCamera->ApplyPath();
            SnapshotCamera();
            if (mCurrentCamKey != 0) {
                if (mBaku->mModel->GetAnimFrame() >= (s32) FramesToFloat(mEntry->mCamKeyEndFrame)) {
                    mCurrentCamKey = 0;
                } else if (mBaku->mModel->GetAnimFrame() >= (s32) FramesToFloat(mEntry->mCamKeyStartFrame)) {
                    VecFx32 offset;
                    VecFx32 delta;
                    Camera *camA = mCamera;
                    delta.x = camA->mPosition.x;
                    delta.y = camA->mPosition.y;
                    delta.z = camA->mPosition.z;
                    BattleCardModelKey *key = (BattleCardModelKey *) mCurrentCamKey;
                    s32 kx = key->mX;
                    s32 ky = key->mY;
                    offset.x = kx;
                    offset.y = ky;
                    offset.z = 0;
                    MTX_MultVec43(&offset, CameraManager::Get().mMtxC, &offset);
                    VEC_Subtract(&offset, &delta, &offset);
                    Camera *camB = mCamera;
                    delta.x = camB->mTarget.x;
                    delta.y = camB->mTarget.y;
                    delta.z = camB->mTarget.z;
                    VEC_Add(&delta, &offset, &delta);
                    Camera *camC = mCamera;
                    camC->mTarget.x = delta.x;
                    camC->mTarget.y = delta.y;
                    camC->mTarget.z = delta.z;
                    SnapshotCamera();
                    mCurrentCamKey += 8;
                    key = (BattleCardModelKey *) mCurrentCamKey;
                    if ((key->mX == -1) & (key->mY == -1)) {
                        mCurrentCamKey = mEntry->mCamKeys;
                    }
                }
            }
            StartEffectsAtFrame();
            break;
        case 3:
            SpriteManager::Get();
            if (SpriteManager::sFade[0] > FADE_MODE_HOLD) {
                mCamera->AdvanceFrame(1);
                mCamera->ApplyPath();
                SnapshotCamera();
                StartEffectsAtFrame();
            } else {
                mEffects->FreeAllEffects();
                MI_CpuFill8(mHandles, 0, 5);
                mEffects->SetPasses(1);
                return TRUE;
            }
            break;
    }
    return FALSE;
}

// Part `index` of a parts table passed by reference; reading the table through it reloads mParts, as the
// original does for each part read of LoadGraphics.
static inline BattleCardModelPart *PartAt(BattleCardModelPart *&parts, int index) {
    return &parts[index];
}

void BattleCardModel::LoadGraphics() {
    char name[0x80];
    char bone[0x11];
    sprintf(name, "realb%02d", mId);
    LoadEffectGroup(mEffects, 0, name);
    LoadEffectGroup(mEffects, 1, "union");
    ChangeDir("/Game/Realbaku/Mdl");
    sprintf(name, "realb%02d_M_%02d.cam", mId, gCardModelCamNumbers[mType]);
    mCamFile = LoadFile(name, 0, 0, 0, 0, 0);
    mCamera->SetPath(mCamFile, 0);
    ChangeDir("/");
    mBaku = new BattleRealBaku(mBakuganId, gCardModelAnimDataIndices[mType], mVariant, 0, 0, 1, mUseRealb20);
    mLastFrame = mBaku->mAnim->GetFrameCountForSet(0) - 0x10000;
    mCamera->ApplyPath();
    if (mCount) {
        u8 i = 0;
        do {
            // Placeholder: the (u32) conversion keeps this index product apart from the first read's (the original
            // computes mParts + i * 0x28 separately for all three reads).
            if ((mParts[i].mKind == CARD_MODEL_PART_KIND_BONE) |
                (PartAt(mParts, (u32) i)->mKind == CARD_MODEL_PART_KIND_BONE_TARGET)) {
                MI_CpuFill8(bone, 0, 0x11);
                func_020122f4(bone, PartAt(mParts, i)->mName);
                u8 *model = *(u8 **) &mBaku->mModel->mRenderObj[4];
                void *dict = model ? model + 0x40 : 0;
                s32 index = dict ? FindDictIndexByName(dict, bone) : -1;
                mBones[i] = index;
            }
            i++;
        } while (i < mCount);
    }
    mLights = new ModelLightGroup(gCardModelLights);
}

void BattleCardModel::StartEffectsAtFrame() {
    if (mCount) {
        u8 i = 0;
        do {
            if (mAnimRestarted == 0) {
                s32 frame = Part(i)->mFrame;
                if (frame == 0) {
                    frame = 0x1000;
                }
                if (frame == mBaku->mModel->GetAnimFrame()) {
                    if (mHandles[i]) {
                        FreeEffect(mEffects, mHandles[i]);
                    }
                    u32 group = 1;
                    if (!Part(i)->mUseUnionGroup) {
                        group = 0;
                    }
                    mHandles[i] = StartEffect(mEffects, group, Part(i)->mScript, 0, 0);
                }
            }
            i++;
        } while (i < mCount);
    }
}

void BattleCardModel::UpdateEffects() {
    MtxFx43 rot;
    VecFx32 dir;
    u16 angles[3];
    if (mCount) {
        u8 i = 0;
        do {
            if (mHandles[i] != 0) {
                BattleCardModelPart *part = &mParts[i];
                switch (part->mKind) {
                    case CARD_MODEL_PART_KIND_POS:
                        mPos[i].x = part->mPos.x;
                        mPos[i].y = part->mPos.y;
                        mPos[i].z = part->mPos.z;
                        SetEffectPosition(mEffects, mHandles[i], &mPos[i]);
                        break;
                    case CARD_MODEL_PART_KIND_BONE:
                        MoveEffectToBone(i);
                        break;
                    case CARD_MODEL_PART_KIND_ROT:
                        rot = gIdentityMtx43;
                        MTX_ApplyRotX43(&rot, mParts[i].mRot[0]);
                        MTX_ApplyRotY43(&rot, mParts[i].mRot[1]);
                        MTX_ApplyRotZ43(&rot, mParts[i].mRot[2]);
                        MTX_SetTranslation43(&rot, &mParts[i].mPos);
                        MTX_Concat43(&rot, &CameraManager::Get().mMtxC[0], &rot);
                        SetEffectMatrix(mEffects, mHandles[i], &rot);
                        break;
                    case CARD_MODEL_PART_KIND_BONE_TARGET:
                        MoveEffectToBone(i);
                        MTX_MultVec43(&mParts[i].mTarget, &CameraManager::Get().mMtxC[0], &dir);
                        VEC_Subtract(&mPos[i], &dir, &dir);
                        VEC_Normalize(&dir, &dir);
                        angles[0] = FX_AsinIdx(dir.y);
                        angles[1] = FX_AcosIdx(dir.x) - 0x4000;
                        angles[2] = 0;
                        SetEffectRotation(mEffects, mHandles[i], angles);
                        break;
                }
            }
            i++;
        } while (i < mCount);
    }
}

void BattleCardModel::MoveEffectToBone(u32 index) {
    MtxFx43 world;
    MtxFx43 rot;
    MtxFx43 *bone = mBaku->mModel->GetCallbackMtx(mBones[index]);
    MTX_Concat43(bone, &CameraManager::Get().mMtxC[0], &world);
    rot = gIdentityMtx43;
    MTX_ApplyRotX43(&rot, mParts[index].mRot[0]);
    MTX_ApplyRotY43(&rot, mParts[index].mRot[1]);
    MTX_ApplyRotZ43(&rot, mParts[index].mRot[2]);
    MTX_Inverse43(&rot, &rot);
    MTX_Concat43(&rot, &world, &world);
    BattleCardModelPart *part = &mParts[index];
    mPos[index].x = part->mPos.x;
    mPos[index].y = part->mPos.y;
    mPos[index].z = part->mPos.z;
    MTX_MultVec33(&mPos[index], (MtxFx33 *) &world, &mPos[index]);
    mPos[index].x += world._[9];
    mPos[index].y += world._[10];
    mPos[index].z += world._[11];
    SetEffectPosition(mEffects, mHandles[index], &mPos[index]);
}

void BattleCardModel::StartSeqArcOrChannel() {
    if (mId > 0x41) {
        return;
    }
    switch (mType) {
        case 5:
        case 6:
        case 7:
        case 8:
            SoundManager::Get().StartSeqArc(9);
            return;
        case 9:
            SoundManager::Get().StartSeqArc(0x6d);
            return;
        case 10:
            SoundManager::Get().StartSeqArc(0x6e);
            return;
        case 11:
            SoundManager::Get().StartSeqArc(0x6f);
            return;
        case 12:
            SoundManager::Get().StartSeqArc(0x6c);
            return;
    }
    if (mType > 4) {
        return;
    }
    u32 *sounds = gCardModelFrameTaskIds[mId];
    if (sounds && sounds[mType] != 0x1ee) {
        FrameTask::Get().StartChannel(2, (u16) gCardModelFrameTaskIds[mId][mType]);
    }
}

void CloseCardModel(BattleCardModel *model) {
    if (model->mState >= 3) {
        return;
    }
    model->mState = 3;
    SpriteManager::Get();
    SpriteManager::sFade[0] = FADE_MODE_DOWN;
}

void BattleCardModel::LoadNameText() {
    if (mType != 0) {
        return;
    }
    MessageFile *file = (MessageFile *) LoadFile("/font/mes_BakuganName.mes", 0, 0, 0, 0, 0);
    mTextBufferSize = TextManager::Get().BufferSize(0x20, 2);
    mGlyphCount = TextManager::Get().GlyphCount(8);
    mTextBuffer = OS_Alloc(mTextBufferSize);
    mTextBuffer2 = OS_Alloc(mGlyphCount * 0xc);
    TextManager::Get().Init(mTextBuffer2, 0, 0, 0x20, 2, 0x21);
    TextManager::Get().SetColor(0, 0, 0xf);
    MI_CpuClear16(mTextBuffer, mTextBufferSize);
    u16 index = mBakuganId;
    if ((index == 5) | (index == 6)) {
        index += 0x24;
    }
    TextManager::Get().mUse4bppFont = 1;
    TextManager &text = TextManager::Get();
    s16 width;
    s16 height;
    height = 0;
    width = 0;
    text.Print(file->GetText(index), file->GetLength(index), mTextBuffer, 0x20, 2, &width, &height, &mTextWidth, 0, 2,
               0x21, 0x10, 0, 0, 0, 1, 1);
    QueueUpload(SpriteManager::Get().mScreens[0].mBgIndex, UPLOAD_KIND_OBJ, 0, mTextBuffer, mTextBufferSize, 0);
    TextManager::Get().mUse4bppFont = 0;
    OS_Free(file);
}

void BattleCardModel::DrawName() {
    if (mUnk_96) {
        return;
    }
    if (mType == 0) {
        SpriteManager::Get().mScreens[0].AddOam(mTextBuffer2, 8, (s16) (0x80 - ((u32) mTextWidth >> 1)), 0xb0, 0, 0,
                                                0xf, 0);
    }
    mUnk_96 = 1;
}
