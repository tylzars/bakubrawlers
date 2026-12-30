#include "Graphics/Model.hpp"
#include "Graphics/Camera.hpp"
#include "Graphics/ModelInternal.hpp"
#include <nitro/os.h>

extern MtxFx33 gG3dGlbBaseRot; // G3dGlb base rotation

ModelInstance::ModelInstance(ModelFile *model) {
    mUseBoxTest = 1;
    mModelFile = model;
    InitRenderObj(mRenderObj, model->mResModel);
    mUserData = this;
    mExtraAnim = NULL;
    mAnim = NULL;
    mCallbackMtx = NULL;
    mAnimStarted = 0;
}

ModelInstance::~ModelInstance() {
    DisableCallbackMtx();
    DetachAllAnims();
    if (mAnim != NULL) {
        if (mOwnFlags & MODEL_OWN_ANIM_DATA) {
            mAnim->FreeAnimData();
        }
        if ((mOwnFlags & MODEL_OWN_ANIM) && mAnim != NULL) {
            delete mAnim;
        }
    }
    TextureFile *texture;
    ModelFile *file = mModelFile;
    if (file != NULL) {
        texture = file->mTexture;
        if ((mOwnFlags & MODEL_OWN_FILE) && file != NULL) {
            file->Release();
            delete file;
        }
        if (texture != NULL) {
            if ((mOwnFlags & MODEL_OWN_TEXTURE) && texture != NULL) {
                texture->Release();
                delete texture;
            }
        }
    }
}

BOOL ModelInstance::AdvanceAnim() {
    BOOL result = TRUE;
    if (mAnim != NULL) {
        result = mAnim->Advance();
    }
    return result;
}

BOOL ModelInstance::AdvanceExtraAnim() {
    BOOL result = TRUE;
    if (mExtraAnim != NULL) {
        ModelAnim *anim = mAnim;
        if (anim->mPaused == 0) {
            result = anim->StepAnimObj(mExtraAnim) == 0;
        }
    }
    return result;
}

void ModelInstance::SetAnim(ModelAnim *anim) {
    mAnim = anim;
}

void ModelInstance::StartAnim(u32 animSet, u32 loop) {
    DetachAllAnims();
    mAnim->SelectSet(animSet);
    mAnim->ResetFrames();
    for (u8 i = 0; i < 5; i++) {
        NNSG3dAnmObj *obj = mAnim->GetAnimObj(i);
        if (obj != NULL) {
            AddAnmObjToRenderObj(mRenderObj, obj);
        }
    }
    mAnim->mLoop = loop;
    mAnimStarted = 1;
}

void ModelInstance::StartAnimWithIncrement(u32 animSet, u32 loop, fx32 framePerFrame) {
    StartAnim(animSet, loop);
    mAnim->mFramePerFrame = framePerFrame;
}

void ModelInstance::SetAnimFrame(s32 frame) {
    for (u8 i = 0; i < 5; i++) {
        mAnim->SetFrame(frame, i);
    }
}

s32 ModelInstance::GetAnimFrame() {
    s32 max = 0;
    for (u8 i = 0; i < 5; i++) {
        NNSG3dAnmObj *obj = mAnim->GetAnimObj(i);
        s32 frame;
        if (obj == NULL) {
            frame = 0;
        } else {
            frame = obj->mFrame;
        }
        if (frame > max) {
            max = frame;
        }
    }
    return max;
}

void ModelInstance::DetachAllAnims() {
    if (mAnimStarted != 0 && mAnim != NULL) {
        for (u8 i = 0; i < 5; i++) {
            NNSG3dAnmObj *obj = mAnim->GetAnimObj(i);
            if (obj != NULL) {
                RemoveAnmObjFromRenderObj(mRenderObj, obj);
            }
        }
    }
    DetachExtraAnim();
}

s32 ModelInstance::IsAnimFinished() {
    return mAnim->mReachedEnd;
}

void ModelInstance::AttachExtraAnim(NNSG3dAnmObj *obj) {
    DetachExtraAnim();
    if (obj == NULL) {
        return;
    }
    AddAnmObjToRenderObj(mRenderObj, obj);
    mExtraAnim = obj;
    obj->mFrame = 0;
}

void ModelInstance::DetachExtraAnim() {
    if (mExtraAnim == NULL) {
        return;
    }
    RemoveAnmObjFromRenderObj(mRenderObj, mExtraAnim);
    mExtraAnim = NULL;
}

void ModelInstance::StoreCallbackMtx(NNSG3dRS *rs) {
    ModelInstance *instance = (ModelInstance *) rs->mRenderObj->mUserData;
    s32 index;
    if (rs->mFlags & 0x10) {
        index = rs->mNodeIndex;
    } else {
        index = -1;
    }
    NNS_G3dGetCurrentMtx(&instance->mCallbackMtx[index], NULL);
    instance->mCallbackMtxStored = 1;
}

void ModelInstance::EnableCallbackMtx() {
    if (mCallbackMtx != NULL) {
        return;
    }
    mCallbackMtx = new MtxFx43[((u8 *) mModelFile->mResModel)[0x17]];
    NNS_G3dRenderObjSetCallBack(mRenderObj, StoreCallbackMtx, 0, 6, 3);
    mCallbackMtxStored = 0;
}

void ModelInstance::DisableCallbackMtx() {
    if (mCallbackMtx == NULL) {
        return;
    }
    ClearRenderObjCallback(mRenderObj);
    delete[] mCallbackMtx;
    mCallbackMtx = NULL;
}

MtxFx43 *ModelInstance::GetCallbackMtx(s32 index) {
    if (mCallbackMtxStored != 0 && index <= ((u8 *) mModelFile->mResModel)[0x17] && mCallbackMtx != NULL) {
        return &mCallbackMtx[index];
    }
    return NULL;
}

BOOL ModelInstance::BoxTest() {
    if (mUseBoxTest == 0) {
        return TRUE;
    }
    FlushFifoCommandBuffer();
    u8 *model = (u8 *) mModelFile->mResModel;
    *(vu32 *) 0x040004a4 = 0x30c1;
    *(vu32 *) 0x04000500 = 0;
    *(vu32 *) 0x04000504 = 0;
    *(vu32 *) 0x04000444 = 0;
    u32 scale = *(u32 *) (model + 0x38);
    *(vu32 *) 0x0400046c = scale;
    *(vu32 *) 0x0400046c = scale;
    *(vu32 *) 0x0400046c = scale;
    *(vu32 *) 0x040005c0 = *(u32 *) (model + 0x2c);
    *(vu32 *) 0x040005c0 = *(u32 *) (model + 0x30);
    *(vu32 *) 0x040005c0 = *(u32 *) (model + 0x34);
    s32 result;
    while (G3X_GetBoxTestResult(&result) != 0) {
    }
    *(vu32 *) 0x04000448 = 1;
    return result != 0;
}

BOOL ModelInstance::Draw(MtxFx43 *mtx, VecFx32 *scale) {
    if (mtx != NULL) {
        MI_Copy36B(mtx, &gG3dGlbBaseRot);
        NNS_G3dGlb.mFlags &= ~0xa4;
        SetG3dGlbTrans((VecFx32 *) &mtx->_[9]);
    }
    if (scale != NULL) {
        SetG3dGlbScale(scale);
    }
    FlushG3dGlb();
    if (!BoxTest()) {
        return FALSE;
    }
    if (!CameraManager::Get().mModelsVisible) {
        return TRUE;
    }
    NNS_G3dDraw(mRenderObj);
    return TRUE;
}
