#include "Graphics/CharacterIcons.hpp"

#include "Graphics/CellAnimation.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/FileSystem.hpp"

#include <stdio.h>

extern u8 gCharacterLook[];
extern const u8 gBakuganNumbers[];
void LoadEditedIcon(u8 screen, u32 offset, u32 palette, const void *lookData, u32 grayscale);

/* a Bakugan kind to the number in its file names */
const u8 gBakuganNumbers[] = {
    0,  1,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 25, 26, 27, 28, 29, 30, 39, 40,
    41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 52, 56, 58, 60, 61, 62, 63, 64, 65, 83,
};

CharacterIcons::CharacterIcons(u32 vramOffset, u32 paletteRow, s32 screenIndex) {
    mUnk_30 = 0;
    mVram = vramOffset;
    mPalette = paletteRow;
    mScreen = screenIndex % 2;
    for (u8 i = 0; i < 4; i++) {
        mSlots[i].mCharacterId = -1;
        mSlots[i].mCellAnim = NULL;
        mSlots[i].mX = 0;
        mSlots[i].mY = 0;
        mSlots[i].mPriority = 0;
        mSlots[i].mVisible = 0;
    }
}

CharacterIcons::~CharacterIcons() {
    for (u8 i = 0; i < 4; i++) {
        CellAnimation *anim = mSlots[i].mCellAnim;
        if (anim != NULL) {
            delete anim;
        }
    }
}

void CharacterIcons::SetCharacter(u32 slot, s32 character, u32 look, u32 grayscale) {
    char path[0x80];
    if (slot >= 4) {
        return;
    }
    if (character == mSlots[slot].mCharacterId) {
        return;
    }
    mSlots[slot].mCharacterId = character;
    if (mSlots[slot].mCharacterId < 0) {
        mSlots[slot].mVisible = 0;
        return;
    }
    u8 number = mSlots[slot].mCharacterId + 1;
    ChangeDir("/Game/Character/Icon/");
    SpriteScreen &screen = SpriteManager::Get().Screen(mScreen);
    u32 offset = mVram + slot * 0x200;
    u8 palette = mPalette + slot;
    if (mSlots[slot].mCharacterId != 0x15) {
        sprintf(path, "icon_ch_%02d.nce_ncg1D.bin", number);
        screen.LoadCharacters(path, offset, 0);
        sprintf(path, "icon_ch_%02d_ncl.bin", number);
        screen.LoadPalette(path, palette << 5, 0);
    } else {
        if (look != 0) {
            LoadEditedIcon(mScreen, offset, palette, (const void *) look, grayscale);
        } else {
            LoadEditedIcon(mScreen, offset, palette, gCharacterLook, grayscale);
        }
        ChangeDir("/Game/Character/Icon/");
    }
    if (mSlots[slot].mCellAnim != NULL) {
        delete mSlots[slot].mCellAnim;
    }
    mSlots[slot].mCellAnim = NULL;
    sprintf(path, "icon_ch_%02d_nce.bin", number);
    mSlots[slot].mCellAnim = new CellAnimation(path, 0, 1, 1);
    mSlots[slot].mCellAnim->mCharBase = screen.GetCharBase(offset);
    mSlots[slot].mCellAnim->mPaletteBase = palette;
    mSlots[slot].mVisible = 1;
    ChangeDir("/");
}

void CharacterIcons::SetDrawArgs(u8 slot, s16 x, s16 y, u32 priority) {
    if (slot >= 4) {
        return;
    }
    mSlots[slot].mX = x;
    mSlots[slot].mY = y;
    mSlots[slot].mPriority = *(u8 *) &priority;
}

void CharacterIcons::DrawIcons() {
    for (u8 i = 0; i < 4; i++) {
        CharacterIconSlot *slot = &mSlots[i];
        if (slot->mVisible != 0) {
            slot->mCellAnim->Draw(mScreen, slot->mX, slot->mY, slot->mPriority);
        }
    }
}

void CharacterIcons::SetVisible(u32 slot, u32 visible) {
    CharacterIconSlot *s = &mSlots[slot];
    if (s != NULL) {
        s->mVisible = visible;
    }
}
