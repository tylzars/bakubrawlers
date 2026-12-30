#include "Battle/GimmickTypes.hpp"
#include "System/FileSystem.hpp"

GimmickTornado::GimmickTornado(u8 id, u8 variant) : Gimmick(id, 0) {
    mAngle = 0;
    mState = 0;
    mType = GIMMICK_TYPE_TORNADO;
    mMoveMode = variant;
}

GimmickTornado::~GimmickTornado() {
    Unload();
}

void GimmickTornado::Finish() {
    mState = 2;
}

void GimmickTornado::Load() {
    if (mModel) {
        return;
    }
    ChangeDir("/Game/Gimmick");
    LoadFiles("vne_tornado.nsbtx", "vne_tornado.nsbmd", "vne_tornado_data.bin", 1);
    ChangeDir("/");
}

void GimmickTornado::Unload() {
    if (mModel) {
        ModelInstance *m = mModel;
        m->mOwnFlags = MODEL_OWN_ALL;
        delete m;
        mModel = 0;
    }
}

void GimmickTornado::Update() {
    VecFx32 in;
    VecFx32 out;
    switch (mState) {
        case 0:
            LoadCollision(0x33, COLLISION_GROUP_GIMMICK);
            mState++;
            break;
        case 1:
            gGameData.mFlags &= 8;
            if (!gGameData.mFlags) {
                switch (mMoveMode) {
                    case 0:
                        break;
                    case 1:
                        mAngle -= 0x5b;
                        in.x = 0x66000;
                        in.y = 0;
                        in.z = 0;
                        RotateVecY(&in, mAngle, &out);
                        mPosition.x = out.x;
                        mPosition.y = out.y;
                        mPosition.z = out.z;
                        break;
                    case 2:
                        break;
                    case 3:
                        break;
                }
                mCollision->mPosition = mPosition;
            }
            if (!mModel) {
                return;
            }
            if ((int) gGameData.mGimmicks->mState < 2) {
                return;
            }
            DrawInstance();
            break;
        case 2:
            mFinished = 1;
            break;
    }
}
