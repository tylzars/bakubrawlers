#include "Graphics/CellAnimation.hpp"
#include "Graphics/SpriteManager.hpp"

#include <nitro/fx.h>

CellAnimation::CellAnimation(CellAnimFile *file, u32 animIndex) {
    Init(file->mData->mFrames, animIndex);
    mFile = NULL;
}

CellAnimation::CellAnimation(const char *path, u32 animIndex, u16 scaleDen, u32 scaleNum) {
    mFile = new CellAnimFile(path, scaleDen, *(u16 *) &scaleNum);
    Init(mFile->mData->mFrames, animIndex);
}

void CellAnimation::Init(CellAnimFrame *entries, u32 index) {
    mFrames = entries;
    mAnimIndex = index;
    mCharBase = 0;
    mPaletteBase = 0;
    ResetAnimation();
}

CellAnimation::~CellAnimation() {
    CellAnimFile *file = mFile;
    if (file != NULL) {
        file->~CellAnimFile();
        operator delete(file);
    }
}

void CellAnimation::Update() {
    CellAnimFrame *entry = &mFrames[mAnimIndex];
    if (mMode == CELL_ANIM_MODE_STOP) {
        return;
    }
    mTimer = mTimer - mStep;
    if (mTimer > 0) {
        return;
    }
    switch (mMode) {
        case CELL_ANIM_MODE_FORWARD_ONCE: {
            u32 next = mFrameIndex + 1;
            if (next < entry->mFrameCount) {
                mFrameIndex = next;
            } else {
                mFinished = 1;
            }
            break;
        }
        case CELL_ANIM_MODE_FORWARD_LOOP:
            mFrameIndex++;
            mFrameIndex = mFrameIndex % entry->mFrameCount;
            break;
        case CELL_ANIM_MODE_BACKWARD_ONCE:
            if (mFrameIndex != 0) {
                mFrameIndex--;
            } else {
                mFinished = 1;
            }
            break;
        case CELL_ANIM_MODE_BACKWARD_LOOP:
            mFrameIndex--;
            if (mFrameIndex >= entry->mFrameCount) {
                mFrameIndex = entry->mFrameCount - 1;
            }
            break;
        case 4:
            mFrameIndex++;
            if (mFrameIndex == entry->mFrameCount) {
                mFrameIndex = entry->mFrameCount - 1;
                mFinished = 1;
            }
            break;
    }
    mTimer = entry->mCels[mFrameIndex].mDuration << 12;
}

void CellAnimation::ResetAnimation() {
    CellAnimFrame *entry = &mFrames[mAnimIndex];
    mFinished = 0;
    mMode = entry->mMode;
    mStep = (s32) (4096.0f * entry->mSpeed);
    Rewind();
}

void CellAnimation::SetMode(u32 mode) {
    mMode = mode;
}

void CellAnimation::Rewind() {
    CellAnimFrame *entry = &mFrames[mAnimIndex];
    mFrameIndex = entry->mStartFrame;
    mTimer = entry->mCels[mFrameIndex].mDuration << 12;
}

void CellAnimation::DrawToScreen(SpriteScreen *screen, s32 x, s32 y, u8 priority) {
    CellAnimCel *frame = &mFrames[mAnimIndex].mCels[mFrameIndex];
    if (frame->mRotation != 0 || frame->mScaleX != 0x1000 || frame->mScaleY != 0x1000) {
        SpriteTransform transform(frame->mScaleX, frame->mScaleY, frame->mRotation);
        screen->AddOam(frame->mOam, frame->mOamCount, (s16) (x + frame->mOffsetX), (s16) (y + frame->mOffsetY),
                       priority, mCharBase, mPaletteBase, (u32) &transform);
    } else {
        screen->AddOam(frame->mOam, frame->mOamCount, (s16) (x + frame->mOffsetX), (s16) (y + frame->mOffsetY),
                       priority, mCharBase, mPaletteBase, 0);
    }
}

void CellAnimation::DrawFrameToScreen(SpriteScreen *screen, u32 frameIndex, s32 x, s16 y, u8 priority) {
    CellAnimCel *frame = &mFrames[mAnimIndex].mCels[frameIndex];
    if (frame->mRotation != 0 || frame->mScaleX != 0x1000 || frame->mScaleY != 0x1000) {
        SpriteTransform transform(frame->mScaleX, frame->mScaleY, frame->mRotation);
        screen->AddOam(frame->mOam, frame->mOamCount, (s16) (x + frame->mOffsetX), (s16) (y + frame->mOffsetY),
                       priority, mCharBase, mPaletteBase, (u32) &transform);
    } else {
        screen->AddOam(frame->mOam, frame->mOamCount, (s16) (x + frame->mOffsetX), (s16) (y + frame->mOffsetY),
                       priority, mCharBase, mPaletteBase, 0);
    }
}

void CellAnimation::DrawTransformedToScreen(SpriteScreen *screen, s32 x, s32 y, u8 priority, s32 scaleX, s32 scaleY,
                                            u16 rotation) {
    CellAnimCel *frame = &mFrames[mAnimIndex].mCels[mFrameIndex];
    if (frame->mRotation != 0 || frame->mScaleX != 0x1000 || frame->mScaleY != 0x1000) {
        scaleX = FX_Mul(scaleX, frame->mScaleX);
        scaleY = FX_Mul(scaleY, frame->mScaleY);
        rotation = rotation + frame->mRotation;
    }
    SpriteTransform transform(scaleX, scaleY, rotation);
    screen->AddOam(frame->mOam, frame->mOamCount, (s16) (x + frame->mOffsetX), (s16) (y + frame->mOffsetY), priority,
                   mCharBase, mPaletteBase, (u32) &transform);
}

void CellAnimation::Draw(u8 screen, s16 x, s16 y, u8 priority) {
    DrawToScreen(&SpriteManager::Get().Screen(screen), x, y, priority);
}

void CellAnimation::DrawFrame(u8 screen, u8 frame, s16 x, s16 y, u8 priority) {
    DrawFrameToScreen(&SpriteManager::Get().Screen(screen), frame, x, y, priority);
}

void CellAnimation::DrawTransformed(u32 screen, s32 x, s32 y, u32 priority, s32 scaleX, s32 scaleY, u32 rotation) {
    DrawTransformedToScreen(&SpriteManager::Get().Screen(screen), x, y, *(u8 *) &priority, scaleX, scaleY,
                            *(u16 *) &rotation);
}

u32 CellAnimation::GetDuration() {
    CellAnimFrame *entry = &mFrames[mAnimIndex];
    CellAnimCel *frame = entry->mCels;
    u32 total = 0;
    u16 i = 0;
    do {
        total += frame->mDuration;
        frame++;
        i++;
    } while (entry->mFrameCount > i);
    return total;
}
