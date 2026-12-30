#pragma once

#include "global.h"
#include "types.h"

#include "Battle/BattleCardModel.hpp"
#include "Scene/SceneBase.hpp"

class EffectManager;
class Camera;
class ModelInstance;

// Window showing the real bakugan model of a card (realbase_00 / realnormal_99): Update loads the models and
// then draws them with the camera of the current battle.

class BattleCardSpec : public SceneBase {
public:
    /* 0c */ BattleCardModel *mCardModel;
    /* 10 */ ModelInstance *mRealbaseModel;
    /* 14 */ ModelInstance *mRealnormalModel;
    /* 18 */ u8 mState;
    /* 19 */ u8 mCloseEnabled;
    /* 1a */ u8 mCardModelType;
    /* 1b */ u8 mBakuganId;
    /* 1c */ u8 mVariant;
    /* 1d */ u8 mUseRealb20;
    /* 1e */ u8 mSyncOnClose;
    /* 1f */ PAD(0x1f, 0x20);
    /* 20 */

    BattleCardSpec(u32 type, u32 bakuganId, u32 variant, u8 useRealb20);
    virtual ~BattleCardSpec();
    virtual void Update();
    void LoadModels();
};
