#include "Battle/BattleStatusPanels.hpp"
#include "Game/GameData.hpp"
#include "Graphics/CellAnimation.hpp"
#include "Graphics/SpriteManager.hpp"
#include "System/FileSystem.hpp"
#include "System/SoundManager.hpp"
#include "Text/TextManager.hpp"
#include "Graphics/CharacterIcons.hpp"
#include <nitro/mi.h>
#include <nitro/os.h>

BattleStatusPanels::BattleStatusPanels(u32 charBase, u8 palette, u8 mode, u8 highlightTurnPlayer) {
    mIcons = 0;
    mCellAnimC = 0;
    mCellAnimD = 0;
    mCharBase = charBase;
    mPalette = palette;
    mHighlightTurnPlayer = highlightTurnPlayer;
    mPriority = 0;
    mBufferSize = 0;
    mGlyphCount = 0;
    mMode = mode;
    mNewWinSoundPending = 0;
    MI_CpuClear32(mPanels, 0xe0);
    u8 i = 0;
    do {
        mPanels[i].mCharacterId = -1;
        mPanels[i].mMirrored = i & 1;
        mPanels[i].mCol = i & 1;
        mPanels[i].mRow = (u32) i >> 1;
        if (gGameData.mBattlePlayers->mPlayers[i]) {
            mPanels[i].mWinCount = gGameData.mBattlePlayers->mPlayers[i]->mWinCount;
        }
        if (gGameData.mHasPartners) {
            if (gGameData.mBattlePlayers->mPlayers[i]) {
                mPanels[i].mWinCount += gGameData.mBattlePlayers->mPlayers[gGameData.mPartners[i]]->mWinCount;
            }
            mPanels[i].mWinsNeeded = 3;
        } else {
            mPanels[i].mWinsNeeded = gGameData.mSlotsPerPlayer;
        }
        i++;
    } while (i < 4);
    LoadGraphics();
    InitNameText();
}

BattleStatusPanels::~BattleStatusPanels() {
    u8 i = 0;
    do {
        u8 j = 0;
        do {
            if (mPanels[i].mCellAnims[j]) {
                delete mPanels[i].mCellAnims[j];
            }
            j++;
        } while (j < 7);
        if (mPanels[i].mBuffer) {
            OS_Free(mPanels[i].mBuffer);
            mPanels[i].mBuffer = 0;
        }
        if (mPanels[i].mBuffer2) {
            OS_Free(mPanels[i].mBuffer2);
            mPanels[i].mBuffer2 = 0;
        }
        i++;
    } while (i < 4);
    if (mCellAnimC) {
        delete mCellAnimC;
    }
    if (mCellAnimD) {
        delete mCellAnimD;
    }
    if (mIcons) {
        delete mIcons;
    }
}

void BattleStatusPanels::LoadGraphics() {
    mIcons = new CharacterIcons(mCharBase + 0x1800, (u8) (mPalette + 6), 0);
    ChangeDir("/Game/Battle/Obj/");
    u8 j;
    SpriteScreen &screen = SpriteManager::Get().mScreens[0];
    u8 i;
    screen.SetObjVramMode(1);
    screen.LoadCharacters("battle_u.nce_ncg1D.bin", mCharBase, 0);
    screen.LoadPalette("battle_u_ncl.bin", mPalette << 5, 0);
    if (gGameData.mHasPartners) {
        screen.LoadCharacters("battle_u_team.nce_ncg1D.bin", mCharBase + 0x4000, 0);
    }
    i = 0;
    do {
        j = 0;
        do {
            mPanels[i].mCellAnims[j] = new CellAnimation("battle_u_nce.bin", 0, 1, 1);
            mPanels[i].mCellAnims[j]->mCharBase = screen.GetCharBase(mCharBase);
            mPanels[i].mCellAnims[j]->mPaletteBase = mPalette;
            j++;
        } while (j < 6);
        mPanels[i].mCellAnims[0]->SetAnimation(mPanels[i].mMirrored + 6);
        mPanels[i].mCellAnims[1]->SetAnimation(0);
        mPanels[i].mCellAnims[2]->SetAnimation(mPanels[i].mMirrored + 4);
        mPanels[i].mCellAnims[3]->SetAnimation(2);
        mPanels[i].mCellAnims[3]->mFrameIndex = i;
        mPanels[i].mCellAnims[4]->SetAnimation(i + 0x12);
        mPanels[i].mCellAnims[5]->SetAnimation(3);
        mPanels[i].mCellAnims[5]->mFrameIndex = i;
        if (gGameData.mHasPartners) {
            mPanels[i].mCellAnims[6] = new CellAnimation("battle_u_team_nce.bin", 0, 1, 1);
            mPanels[i].mCellAnims[6]->mCharBase = screen.GetCharBase(mCharBase + 0x4000);
            mPanels[i].mCellAnims[6]->mPaletteBase = mPalette;
            mPanels[i].mCellAnims[6]->SetAnimation(i);
        }
        i++;
    } while (i < 4);
    if (gGameData.mHasPartners) {
        mCellAnimC = new CellAnimation("battle_u_team_nce.bin", 0, 1, 1);
        mCellAnimC->mCharBase = screen.GetCharBase(mCharBase + 0x4000);
        mCellAnimC->mPaletteBase = mPalette;
        mCellAnimC->SetAnimation(4);
    }
    mCellAnimD = new CellAnimation("battle_u_nce.bin", 0, 1, 1);
    mCellAnimD->mCharBase = screen.GetCharBase(mCharBase);
    mCellAnimD->mPaletteBase = mPalette;
    mCellAnimD->SetAnimation(1);
    ChangeDir("/");
}

void BattleStatusPanels::SetupPanel(u32 index, s32 character, u32 team, u8 side) {
    if (index >= 4) {
        return;
    }
    mPanels[index].mCharacterId = character;
    if (team == 4) {
        mPanels[index].mCol = index & 1;
        mPanels[index].mRow = index >> 1;
        team = index;
    } else {
        mPanels[index].mCol = team & 1;
        mPanels[index].mRow = team >> 1;
    }
    if (side == 2) {
        mPanels[index].mMirrored = team & 1;
    } else {
        mPanels[index].mMirrored = side & 1;
    }
    mPanels[index].mOffset[0] = 0;
    mPanels[index].mOffset[1] = 0;
    mPanels[index].mOffset[2] = 0;
    mPanels[index].mOffset[3] = 0;
    BOOL c = FALSE;
    if (mHighlightTurnPlayer == 1) {
        c = TRUE;
    }
    if (c & (index == gGameData.mBattlePlayers->mTurnPlayer)) {
        mPanels[index].mCellAnims[0]->SetAnimation(index * 2 + 10 + mPanels[index].mMirrored);
    } else {
        mPanels[index].mCellAnims[0]->SetAnimation(mPanels[index].mMirrored + 6);
    }
    mPanels[index].mCellAnims[2]->SetAnimation(mPanels[index].mMirrored + 4);
    u8 level = GetLevel(index);
    if (level >= 0x13) {
        u8 cur = gGameData.mBattlePlayers->mTurnPlayer;
        u8 cur2 = gGameData.mBattlePlayers->mLocalPlayer;
        if ((index == cur) & (cur == cur2)) {
            mPanels[index].mCellAnims[2]->SetAnimation(mPanels[index].mMirrored + 0x16);
        } else {
            mPanels[index].mCellAnims[2]->mFrameIndex = 0x12;
        }
    }
    mPanels[index].mPrevLevel = level;
    mIcons->SetCharacter(index, mPanels[index].mCharacterId, gGameData.mBattlePlayers->mPlayers[index]->NameInfo(), 0);
    PrintName(index);
    BattlePlayer *pl = gGameData.mBattlePlayers->mPlayers[index];
    if (pl->mNewWinPending != 0) {
        pl->mNewWinPending = 0;
        mPanels[index].mShowNewWin = 1;
        mNewWinSoundPending = 1;
    }
}

void BattleStatusPanels::DrawPanels() {
    int shown1 = 0;
    int shown2 = 0;
    u8 i = 0;
    do {
        if (mPanels[i].mCharacterId > -1) {
            if (mPanels[i].mOffset[0] != mPanels[i].mOffset[2]) {
                if (mPanels[i].mOffset[0] < mPanels[i].mOffset[2]) {
                    mPanels[i].mOffset[0]++;
                } else {
                    mPanels[i].mOffset[0]--;
                }
            }
            if (mPanels[i].mOffset[1] != mPanels[i].mOffset[3]) {
                if (mPanels[i].mOffset[1] < mPanels[i].mOffset[3]) {
                    mPanels[i].mOffset[1]++;
                } else {
                    mPanels[i].mOffset[1]--;
                }
            }
            s16 x = mPanels[i].mCol * 0xd8 + 6;
            s16 y = mPanels[i].mRow * 0x90 + 8;
            x += mPanels[i].mOffset[0];
            s8 dir = 1 - mPanels[i].mMirrored * 2;
            y += mPanels[i].mOffset[1];
            s16 q = x + 0xe;
            if (i == gGameData.mBattlePlayers->mLocalPlayer) {
                mPanels[i].mCellAnims[4]->Draw(0, (s16) (dir * (mPanels[i].mMirrored * 0x24 - 0x10) + q),
                                               (s16) (y + 0x22), mPriority);
            } else if (gGameData.mHasPartners &&
                       i == gGameData.mBattlePlayers->mPlayers[gGameData.mBattlePlayers->mLocalPlayer]->mPartner) {
                mPanels[i].mCellAnims[6]->Draw(0, (s16) (dir * (mPanels[i].mMirrored * 0x24 - 0x10) + q),
                                               (s16) (y + 0x22), mPriority);
            }
            if (gGameData.mHasPartners && mMode == 0) {
                if (i == 0 || i == gGameData.mBattlePlayers->mPlayers[0]->mPartner) {
                    BOOL c = TRUE;
                    if (mPanels[gGameData.mBattlePlayers->mPlayers[i]->mPartner].mShowNewWin != 0) {
                        c = FALSE;
                    }
                    if (!shown1 && c) {
                        shown1 = true;
                        if (mPanels[i].mWinsNeeded != 0) {
                            if (mPanels[i].mShowNewWin != 0) {
                                if (SpriteManager::Get().sFade[0] <= FADE_MODE_HOLD) {
                                    if (mNewWinSoundPending) {
                                        mNewWinSoundPending = 0;
                                        SoundManager::Get().StartSeqArc(6);
                                    }
                                    mCellAnimD->Update();
                                }
                                mCellAnimD->Draw(0, (s16) ((mPanels[i].mWinCount - 1) * 9 + 0x74), 0x10, mPriority);
                            }
                            u8 k = 0;
                            do {
                                u8 f;
                                if (k < mPanels[i].mWinCount) {
                                    f = 0;
                                    if (mPanels[i].mShowNewWin != 0) {
                                        if (k == mPanels[i].mWinCount - 1) {
                                            f = 1;
                                        }
                                    }
                                } else {
                                    f = 1;
                                }
                                mPanels[i].mCellAnims[1]->DrawFrame(0, f, k * 9 + 0x74, 0x10, mPriority);
                                k++;
                            } while (k < mPanels[i].mWinsNeeded);
                        }
                    }
                } else {
                    BOOL c = TRUE;
                    if (mPanels[gGameData.mBattlePlayers->mPlayers[i]->mPartner].mShowNewWin != 0) {
                        c = FALSE;
                    }
                    if (!shown2 && c) {
                        shown2 = true;
                        if (mPanels[i].mWinsNeeded != 0) {
                            if (mPanels[i].mShowNewWin != 0) {
                                if (SpriteManager::Get().sFade[0] <= FADE_MODE_HOLD) {
                                    if (mNewWinSoundPending) {
                                        mNewWinSoundPending = 0;
                                        SoundManager::Get().StartSeqArc(6);
                                    }
                                    mCellAnimD->Update();
                                }
                                mCellAnimD->Draw(0, (s16) ((mPanels[i].mWinCount - 1) * 9 + 0x74), 0xa8, mPriority);
                            }
                            u8 k = 0;
                            do {
                                u8 f;
                                if (k < mPanels[i].mWinCount) {
                                    f = 0;
                                    if (mPanels[i].mShowNewWin != 0) {
                                        if (k == mPanels[i].mWinCount - 1) {
                                            f = 1;
                                        }
                                    }
                                } else {
                                    f = 1;
                                }
                                mPanels[i].mCellAnims[1]->DrawFrame(0, f, k * 9 + 0x74, 0xa8, mPriority);
                                k++;
                            } while (k < mPanels[i].mWinsNeeded);
                        }
                    }
                }
            } else if (mPanels[i].mWinsNeeded != 0) {
                if (mPanels[i].mShowNewWin != 0) {
                    if (SpriteManager::Get().sFade[0] <= FADE_MODE_HOLD) {
                        if (mNewWinSoundPending) {
                            mNewWinSoundPending = 0;
                            SoundManager::Get().StartSeqArc(6);
                        }
                        mCellAnimD->Update();
                    }
                    mCellAnimD->Draw(0,
                                     (s16) (dir * ((mPanels[i].mMirrored + (mPanels[i].mWinCount - 1)) * 9 + 0x14) + q),
                                     (s16) (y + 0xc), mPriority);
                }
                u8 k = 0;
                do {
                    u8 f;
                    if (k < mPanels[i].mWinCount) {
                        f = 0;
                        if (mPanels[i].mShowNewWin != 0) {
                            if (k == mPanels[i].mWinCount - 1) {
                                f = 1;
                            }
                        }
                    } else {
                        f = 1;
                    }
                    u8 n25 = mPanels[i].mMirrored;
                    mPanels[i].mCellAnims[1]->DrawFrame(0, f, dir * ((n25 + k) * 9 + 0x14) + q, y + 0xc, mPriority);
                    k++;
                } while (k < mPanels[i].mWinsNeeded);
            }
            u8 level = GetLevel(i);
            if (level != 0) {
                if (mPanels[i].mPrevLevel >= 0x13) {
                    mPanels[i].mCellAnims[2]->Update();
                    mPanels[i].mCellAnims[2]->Draw(0, (s16) (x - 2), (s16) (y - 2), mPriority);
                } else {
                    mPanels[i].mCellAnims[2]->DrawFrame(0, level - 1, x - 2, y - 2, mPriority);
                    if (level >= 0x13) {
                        u8 cur = gGameData.mBattlePlayers->mTurnPlayer;
                        u8 cur2 = gGameData.mBattlePlayers->mLocalPlayer;
                        if ((i == cur) & (cur == cur2)) {
                            mPanels[i].mCellAnims[2]->SetAnimation(mPanels[i].mMirrored + 0x18);
                        } else {
                            mPanels[i].mCellAnims[2]->mFrameIndex = 0x12;
                        }
                    }
                }
            }
            mPanels[i].mPrevLevel = level;
            mPanels[i].mCellAnims[3]->Draw(0, (s16) (q + dir * mPanels[i].mMirrored * 16 + dir * -0x12), (s16) (y - 8),
                                           mPriority);
            if (gGameData.mBattlePlayers->mPlayers[i]->IsCpu()) {
                mPanels[i].mCellAnims[5]->Draw(0, (s16) (dir * (mPanels[i].mMirrored * 0x18 - 2) + q),
                                               (s16) (int) (y - 8), mPriority);
            }
            s16 px = dir * (mPanels[i].mNameWidth * mPanels[i].mMirrored + 0xe) + q;
            if (dir < 0) {
                if (px < 0x82) {
                    px = 0x82;
                }
            } else {
                int e = px + mPanels[i].mNameWidth;
                if (e >= 0x7e) {
                    e -= 0x7e;
                    px = px - e;
                }
            }
            switch (mMode) {
                case 0:
                    SpriteManager::Get().Screen(0).AddOam(mPanels[i].mBuffer2, (u8) mGlyphCount, px, (s16) (y - 1),
                                                          mPriority, (u16) ((mCharBase + 0x2000 + (i << 11)) >> 5), 0xf,
                                                          0);
                    break;
                case 1:
                    SpriteManager::Get().Screen(0).AddOam(mPanels[i].mBuffer2, (u8) mGlyphCount, px, (s16) (y - 1),
                                                          mPriority, (u16) ((mCharBase + 0x2000) >> 5), 0xf, 0);
                    break;
            }
            mIcons->SetDrawArgs(i, x, y, mPriority);
        }
        i++;
    } while (i < 4);
    mIcons->DrawIcons();
    u8 j = 0;
    do {
        s16 baseX = mPanels[j].mCol * 0xd8 + 6;
        s16 baseY = mPanels[j].mRow * 0x90 + 8;
        s8 character = mPanels[j].mCharacterId;
        s16 x = mPanels[j].mOffset[0] + baseX;
        s16 y = mPanels[j].mOffset[1] + baseY;
        if (character > -1) {
            mPanels[j].mCellAnims[0]->Update();
            mPanels[j].mCellAnims[0]->Draw(0, (s16) (x - 2), (s16) (y - 2), mPriority);
        }
        j++;
    } while (j < 4);
    if (!gGameData.mHasPartners) {
        return;
    }
    if (mMode != 0) {
        return;
    }
    mCellAnimC->Draw(0, 0x80, 0x60, mPriority);
}

void BattleStatusPanels::InitNameText() {
    mBufferSize = TextManager::Get().BufferSize(0x10, 2);
    u8 i = 0;
    do {
        mPanels[i].mBuffer = OS_Alloc(mBufferSize);
        MI_CpuClear16(mPanels[i].mBuffer, mBufferSize);
        i++;
    } while (i < 4);
    mGlyphCount = TextManager::Get().GlyphCount(0x10, 2, 0x21);
    i = 0;
    do {
        mPanels[i].mBuffer2 = OS_Alloc(mGlyphCount * 0xc);
        TextManager::Get().Init(mPanels[i].mBuffer2, 0, 0, 0x10, 2, 0x21);
        i++;
    } while (i < 4);
    TextManager::Get().SetColor(0, 0, 0xf);
}

void BattleStatusPanels::ClearNameText(u32 index) {
    if (mPanels[index].mBuffer) {
        MI_CpuClear16(mPanels[index].mBuffer, mBufferSize);
    }
}

void BattleStatusPanels::PrintName(u32 index) {
    s16 height;
    s16 width;
    height = 0;
    width = 0;
    mPanels[index].mNameWidth = 0;
    ClearNameText(index);
    TextManager::Get().mUse4bppFont = 1;
    TextManager::Get().Print(gGameData.mBattlePlayers->mPlayers[index]->NameText(),
                             gGameData.mBattlePlayers->mPlayers[index]->mNameLength, mPanels[index].mBuffer, 0x10, 2,
                             &height, &width, &mPanels[index].mNameWidth, 0, 2, 0x21, 0, 0, 0, 0, 1, 1);
    TextManager::Get().mUse4bppFont = 0;
    switch (mMode) {
        case 0:
            QueueUpload(SpriteManager::Get().Screen(0).mBgIndex, UPLOAD_KIND_OBJ, mCharBase + 0x2000 + (index << 11),
                        mPanels[index].mBuffer, mBufferSize, 0);
            break;
        case 1:
            QueueUpload(SpriteManager::Get().Screen(0).mBgIndex, UPLOAD_KIND_OBJ, mCharBase + 0x2000,
                        mPanels[index].mBuffer, mBufferSize, 0);
            break;
    }
}

u8 BattleStatusPanels::GetLevel(u32 index) {
    int level = gGameData.mBattlePlayers->mPlayers[index]->mSpGauge / 10;
    if (level > 0x13) {
        level = 0x13;
    }
    return level;
}
